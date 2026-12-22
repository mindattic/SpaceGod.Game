// US-T1224: photo mode. The photo key stops the world where it is, takes the HUD away and frees the camera: it swims as the
// god view does, tilts, zooms its lens and blurs what is out of focus, and takes a picture to the player's own Photos folder
// (Saved/Photos). A picture needs no -capture. Nothing in the simulation or the rewind log steps meanwhile, and leaving it
// puts the camera back where it was. Single-player: a co-op session's time is everyone's.

#include "UnitySpaceApp.h"

#include "BodyCatalog.h"
#include "Camera/SpaceCamera.h"
#include "Camera/StarTravel.h"
#include "Coop/CoopPeer.h"
#include "DevScene/DevScene.h"
#include "Ephemeris.h"
#include "GraphicsEffects.h"
#include "Input/Gamepad.h"
#include "Input/InputDevice.h"
#include "Input/KeyBindings.h"
#include "ScaleModel.h"
#include "SimClock.h"
#include "Tour/ShowcaseTour.h"
#include "UI/Icons.h"
#include "UI/PauseMenu.h"
#include "UI/UiStyle.h"
#include "UnityCompat/UnityGui.h"
#include "UnityCompat/UnityRuntime.h"
#include "UnrealSpace.h"
#include "Views/ShipView.h"
#include "Views/SkyView.h"
#include "Views/StructureViews.h"

#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "Misc/DateTime.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

namespace SpaceGod
{
	using namespace Core;
	using namespace UnityCompat;
	using ::SpaceGod::Input::GamepadDevice;
	using ::SpaceGod::Input::InputDevice;
	using ::SpaceGod::Input::Key;
	using ::SpaceGod::Input::KeyAction;
	using ::SpaceGod::Input::KeyBindings;
	using ::SpaceGod::Input::PadButton;

	namespace
	{
		constexpr float MinLensDeg = 5.0f, MaxLensDeg = 110.0f;
		/// The lens and the tilt while their key is held: a share of the lens and degrees, a second; a wheel notch's share.
		constexpr float LensPerS = 0.9f, TiltDegPerS = 40.0f, LensPerNotch = 1.08f;
		/// The swim's pace as a share of the distance to the nearest surface a second, and Shift's and Ctrl's part of it.
		constexpr double SwimShare = 0.6, FastTimes = 5.0, FineTimes = 0.15;
		constexpr float SwimResponseHz = 7.0f, NoteS = 4.0f;
		constexpr const char* BlurNames[] = { "off", "light", "medium", "strong" };

		FString PhotoFolder() { return FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Photos"))); }
	}

	bool UnitySpaceApp::UpdatePhotoMode(float dt)
	{
		const InputDevice& kb = InputDevice::current();
		const GamepadDevice& pad = GamepadDevice::current();
		auto hit = [&](Key k, PadButton b) { return (kb.present && kb[k].wasPressedThisFrame) || (pad.present && pad[b].wasPressedThisFrame); };
		auto held = [&](Key k, PadButton b) { return (kb.present && kb[k].isPressed) || (pad.present && pad[b].isPressed); };
		const bool key = KeyBindings::Pressed(KeyAction::PhotoMode, kb);

		if (!photo.On)
		{
			if (!key || pauseMenu->IsOpen || Tour::ShowcaseTour::Filming() || DevScene::DevScene::Active()) return false;
			if (Coop::CoopPeer::Current() != nullptr) { ShowToast("Photo mode stops time: not while others play"); return false; }
			if (Travel->Active || InFtlCruise()) { ShowToast("Photo mode: not between the stars"); return false; }
			photo = PhotoState();
			photo.On = true;
			photo.CameraWas = SpaceCamera->ScenePosition;
			photo.RotationWas = SpaceCamera->Rotation;
			photo.TimeScaleWas = Time::timeScale;
			photo.FrozenAt = Time::unscaledTime;
			photo.Position = photo.CameraWas;
			photo.LensWas = photo.Lens = Mathf::Clamp(UnityCamera->fieldOfView, MinLensDeg, MaxLensDeg);
			// The view as turns about the level frame, its tilt with it (a craft's own bank).
			auto local = Quaternion::Inverse(SpaceCamera->UpFrame) * SpaceCamera->Rotation;
			auto f = local * Vector3::forward();
			photo.Yaw = Mathf::Atan2(f.x, f.z) * Mathf::Rad2Deg;
			photo.Pitch = -Mathf::Asin(Mathf::Clamp(f.y, -1.0f, 1.0f)) * Mathf::Rad2Deg;
			auto up = Quaternion::Inverse(Quaternion::Euler(photo.Pitch, photo.Yaw, 0)) * (local * Vector3::up());
			photo.TiltWas = photo.Tilt = Mathf::Atan2(-up.x, up.y) * Mathf::Rad2Deg;
			Time::timeScale = 0; // the world's sounds and effects stand still with it, as under the pause menu
		}
		else if (key || hit(Key::Escape, PadButton::B))
		{
			LeavePhotoMode();
			return true;
		}

		// The real clock the effects burn on is held too; the strip's own timings run on the frame's step.
		Time::unscaledTime = photo.FrozenAt;
		photo.NoteLeft = Mathf::Max(0.0f, photo.NoteLeft - dt);

		if (hit(Key::H, PadButton::Y)) photo.Strip = !photo.Strip;
		if (hit(Key::B, PadButton::X)) photo.Blur = (photo.Blur + 1) % static_cast<int>(std::size(BlurNames));
		if (hit(Key::Backspace, PadButton::View))
		{
			photo.Lens = photo.LensWas;
			photo.Tilt = photo.TiltWas;
		}
		float zoom = (held(Key::UpArrow, PadButton::DPadUp) ? 1.0f : 0.0f) - (held(Key::DownArrow, PadButton::DPadDown) ? 1.0f : 0.0f);
		photo.Lens = Mathf::Clamp(photo.Lens * Mathf::Exp(-zoom * LensPerS * dt) * Mathf::Pow(LensPerNotch, -Input.Scroll), MinLensDeg, MaxLensDeg);
		float tilt = (held(Key::RightArrow, PadButton::DPadRight) ? 1.0f : 0.0f) - (held(Key::LeftArrow, PadButton::DPadLeft) ? 1.0f : 0.0f);
		photo.Tilt -= tilt * TiltDegPerS * dt;

		// The mouse turns the view as it is tilted, slower through a longer lens.
		float turn = Cameras::SpaceCamera::LookSensitivity() * Mathf::Min(1.0f, photo.Lens / 60.0f);
		float lookX = Input.MouseDelta.x * turn, lookY = Cameras::SpaceCamera::LookY(Input.MouseDelta.y) * turn;
		float c = Mathf::Cos(photo.Tilt * Mathf::Deg2Rad), s = Mathf::Sin(photo.Tilt * Mathf::Deg2Rad);
		photo.Yaw += lookX * c - lookY * s;
		photo.Pitch = Mathf::Clamp(photo.Pitch - (lookX * s + lookY * c), -89.0f, 89.0f);
		auto rotation = SpaceCamera->UpFrame * Quaternion::Euler(photo.Pitch, photo.Yaw, photo.Tilt);

		double pace = cs::Math::Max(SwimDistance(photo.Position), 1e-6) * SwimShare * (Input.Boost ? FastTimes : 1.0) * (Input.Slow ? FineTimes : 1.0);
		photo.Velocity = Vector3::Lerp(photo.Velocity, rotation * Vector3::ClampMagnitude(Input.Move, 1.0f) * static_cast<float>(pace), 1.0f - Mathf::Exp(-dt * SwimResponseHz));
		photo.Position = photo.Position + DVec3(photo.Velocity.x, photo.Velocity.y, photo.Velocity.z) * dt;

		// The frame is drawn from there; the camera's own state (its mode, its place about what it follows) is not touched.
		SpaceCamera->ScenePosition = photo.Position;
		SpaceCamera->Rotation = rotation;
		UpdateClipPlanes(0);
		UnityCamera->transform->SetPositionAndRotation(Vector3::zero(), rotation);
		UnityCamera->fieldOfView = photo.Lens;
		GraphicsEffects::SetPhotoFocus(photo.Blur, PhotoFocusCm());
		UpdateStreaming(dt);
		Sky->Update(0);
		UpdateViews(0);
		UpdateGodInterior();
		Cursor::lockState = CursorLockMode::Locked;
		Cursor::visible = false;

		if (hit(Key::Enter, PadButton::A) || (kb.present && kb.leftButton.wasPressedThisFrame))
		{
			const FString file = FPaths::Combine(PhotoFolder(), FString::Printf(TEXT("SpaceGod %s.png"), *FDateTime::Now().ToString(TEXT("%Y-%m-%d %H.%M.%S.%s"))));
			IFileManager::Get().MakeDirectory(*PhotoFolder(), true);
			FScreenshotRequest::RequestScreenshot(file, /*bShowUI*/ false, /*bAddFilenameSuffix*/ false);
			photo.Note = cs::Cat("Saved ", TCHAR_TO_UTF8(*file));
			photo.NoteLeft = NoteS;
		}
		if (kb.present && kb[Key::O].wasPressedThisFrame)
		{
			IFileManager::Get().MakeDirectory(*PhotoFolder(), true);
			FPlatformProcess::ExploreFolder(*PhotoFolder());
		}
		return true;
	}

	void UnitySpaceApp::LeavePhotoMode()
	{
		photo.On = false;
		SpaceCamera->ScenePosition = photo.CameraWas;
		SpaceCamera->Rotation = photo.RotationWas;
		Time::timeScale = photo.TimeScaleWas;
		GraphicsEffects::SetPhotoFocus(-1, 0);
	}

	float UnitySpaceApp::PhotoFocusCm()
	{
		auto forward = SpaceCamera->Rotation * Vector3::forward();
		DVec3 dir(forward.x, forward.y, forward.z);
		double best = 0;
		// What the middle of the picture meets, as spheres: a hull is as wide as a fifth of its length.
		auto meet = [&](DVec3 at, double radius)
		{
			auto to = at - photo.Position;
			double along = DVec3::Dot(to, dir);
			if (along <= 0 || (to - dir * along).Length() > radius) return;
			if (best <= 0 || along < best) best = along;
		};
		for (int i = 0; i < shipViews.Count(); i++)
			if (shipViews[i] != nullptr && shipViews[i]->Shown()) meet(shipScene[i], shipLength[i] * 0.2);
		for (const auto& [structure, at] : Structures->Scenes) meet(at, Structures->Sizes.At(structure) * 0.3);
		for (int i = 0; i < bodyScene.Count(); i++)
			if ((*Catalog())[i]->IsVisible()) meet(bodyScene[i], bodyRadius[i]);
		return static_cast<float>(best * UnrealSpace::CmPerUnit());
	}

	bool UnitySpaceApp::DrawPhotoMode()
	{
		if (!photo.On) return false;
		if (!photo.Strip && photo.NoteLeft <= 0) return true;
		if (photoStyle == nullptr)
		{
			photoStyle = UI::UiStyle::TextStyle(14, UI::UiStyle::Text);
			photoStyle->alignment = TextAnchor::MiddleCenter;
		}
		cs::String keys = cs::Cat("Click / Enter  picture     W A S D  move     mouse  turn     wheel / Up Down  lens ", cs::Fmt(static_cast<double>(photo.Lens), "0"), " deg");
		keys = cs::Cat(keys, "     Left Right  tilt     B  blur ", BlurNames[photo.Blur], "     Backspace  reset     O  folder     H  hide this     Esc  back");
		float w = static_cast<float>(Screen::width), y = static_cast<float>(Screen::height) - 60;
		auto line = [&](const cs::String& text)
		{
			auto content = GUIContent(text);
			float tw = Mathf::Min(photoStyle->CalcSize(content).x + 28, w - 16);
			Rect box((w - tw) * 0.5f, y, tw, 28);
			auto old = GUI::color;
			GUI::color = Color(UI::UiStyle::Ink.r, UI::UiStyle::Ink.g, UI::UiStyle::Ink.b, 0.75f);
			GUI::DrawTexture(box, UI::Icons::White());
			GUI::color = old;
			GUI::Label(box, content, photoStyle);
			y -= 32;
		};
		if (photo.Strip) line(keys);
		if (photo.NoteLeft > 0) line(photo.Note);
		return true;
	}
}
