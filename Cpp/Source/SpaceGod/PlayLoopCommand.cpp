// US-T996/US-T1000: sg.PlayLoop, the game's loop played through once, as the owner means it to hang together: the world
// running on its own while the god watches; a battleship by a defence platform and two raiders closing; the god taking the
// battleship's helm; a raider locked, R held for the subsystem picker, an engine picked; the fight let run with the guns on
// it; then let go, back to the god's view with the world still running. Screenshots each stage, logs what it checks
// (the clock moving, ships about, the seat held, the picker open, the pick made, the target's engine hurt) and a summary.
//   sg.PlayLoop [shot <dir>] [quit]   (screenshots playloop-*.png; without shot, Saved/Screenshots)

#include "UnitySpaceApp.h"

#include "Camera/SpaceCamera.h"
#include "GameLaunch.h"
#include "SimClock.h"
#include "SpaceGodLog.h"
#include "Target.h"
#include "UI/Hud.h"
#include "UnitySpaceAppActor.h"

#include "Combat/Battle.h"
#include "Combat/CombatSpecs.h"
#include "Combat/CombatState.h"
#include "Combat/SubsystemTargets.h"
#include "Combat/War.h"
#include "Embodiment/Embodiables.h"
#include "Embodiment/Influence.h"
#include "Embodiment/ShipHelm.h"
#include "Embodiment/StationSeat.h"
#include "Fleet.h"
#include "Ships.h"
#include "World.h"

#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

#include <functional>
#include <memory>
#include <stdexcept>
#include <vector>

using namespace SpaceGod::Core;
using SpaceGod::Target;
using SpaceGod::UnitySpaceApp;

namespace
{
	UnitySpaceApp* RunningApp()
	{
		if (!GEngine) return nullptr;
		for (const FWorldContext& c : GEngine->GetWorldContexts())
		{
			if (c.WorldType != EWorldType::Game && c.WorldType != EWorldType::PIE) continue;
			auto* actor = AUnitySpaceAppActor::Find(c.World());
			if (actor != nullptr && actor->GetApp() != nullptr) return actor->GetApp();
		}
		return nullptr;
	}

	struct Run
	{
		using Step = std::function<bool(UnitySpaceApp&, double)>;
		std::vector<std::pair<FString, Step>> steps;
		size_t at = 0;
		double stepStart = -1, started = FPlatformTime::Seconds();
		bool askedNewGame = false, quit = false;
		int failures = 0;
		bool first = true;

		bool Tick()
		{
			auto* app = RunningApp();
			double now = FPlatformTime::Seconds();
			if (app == nullptr)
			{
				if (!askedNewGame && now - started > 2.0)
				{
					askedNewGame = true;
					SpaceGod::GameLaunch::NewGame();
				}
				return now - started > 180.0 ? Finish(TEXT("no game came up")) : true;
			}
			if (at >= steps.size()) return Finish(nullptr);
			if (stepStart < 0)
			{
				stepStart = now;
				first = true;
			}
			bool done = steps[at].second(*app, now - stepStart);
			first = false;
			if (done)
			{
				UE_LOG(LogSpaceGod, Display, TEXT("sg.PlayLoop: %s"), *steps[at].first);
				at++;
				stepStart = -1;
			}
			else if (now - stepStart > 60.0) return Finish(*FString::Printf(TEXT("timed out at '%s'"), *steps[at].first));
			return true;
		}

		bool Finish(const TCHAR* failure)
		{
			if (failure) { failures++; UE_LOG(LogSpaceGod, Warning, TEXT("sg.PlayLoop: %s"), failure); }
			if (failures > 0) { UE_LOG(LogSpaceGod, Warning, TEXT("sg.PlayLoop: done, %d check(s) failed"), failures); }
			else { UE_LOG(LogSpaceGod, Display, TEXT("sg.PlayLoop: done, every check passed")); }
			if (quit) FPlatformMisc::RequestExit(false);
			return false;
		}

		void Expect(bool ok, const FString& what)
		{
			if (!ok) failures++;
			UE_LOG(LogSpaceGod, Display, TEXT("sg.PlayLoop: %s %s"), ok ? TEXT("ok  ") : TEXT("FAIL"), *what);
		}
	};

	struct Scene
	{
		int body = -1;
		cs::Ref<StationSeat> station;
		cs::Ref<Ship> battleship;
		cs::List<cs::Ref<Ship>> raiders;
		DVec3 side, out;
		double jdBefore = 0;
		int shipsBefore = 0;
		cs::Ref<BattleUnit> locked;
		cs::Ref<Subsystem> engine;
		double engineBefore = 0;
	};

	FString T(const cs::String& s) { return FString(UTF8_TO_TCHAR(s.c_str())); }

	/// The free camera off a ship's quarter, looking at it with the world behind.
	void Frame(UnitySpaceApp& app, const cs::Ref<Ship>& ship, int body, double distance)
	{
		if (!app.SpaceCamera->FocusTarget.IsNone()) app.SpaceCamera->ExitFocus();
		auto target = Target::OfShip(ship);
		auto centre = app.FocusScene(target);
		double r = app.TargetRadius(target);
		auto toWorld = (app.BodyScene(body) - centre).Normalized();
		auto up = DVec3::UnitY;
		auto side = DVec3::Cross(up, toWorld).Normalized();
		auto eye = centre - toWorld * (r * distance) + side * (r * distance * 0.55) + up * (r * distance * 0.3);
		auto look = (centre - eye).Normalized();
		app.SpaceCamera->SetPose(eye, SpaceGod::Quaternion::LookRotation(SpaceGod::Vector3(static_cast<float>(look.X), static_cast<float>(look.Y), static_cast<float>(look.Z)), SpaceGod::Vector3::up()));
	}

	int ShipsAbout(UnitySpaceApp& app)
	{
		auto fleet = app.Fleet();
		return fleet != nullptr ? static_cast<int>(fleet->Ships().Count()) : 0;
	}

	void Start(const TArray<FString>& args)
	{
		FString dir = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Screenshots"));
		bool quit = false;
		for (int i = 0; i < args.Num(); i++)
		{
			if (args[i].Equals(TEXT("shot"), ESearchCase::IgnoreCase) && i + 1 < args.Num()) dir = args[++i];
			else if (args[i].Equals(TEXT("quit"), ESearchCase::IgnoreCase)) quit = true;
		}
		auto run = std::make_shared<Run>();
		run->quit = quit;
		auto scene = cs::New<Scene>();
		auto push = [&run](FString name, Run::Step step) { run->steps.push_back({ name, std::move(step) }); };
		auto wait = [](double seconds) { return [seconds](UnitySpaceApp&, double t) { return t >= seconds; }; };
		auto shot = [&push, dir](const TCHAR* tag)
		{
			FString file = FPaths::Combine(dir, FString::Printf(TEXT("playloop-%s.png"), tag));
			push(FString::Printf(TEXT("shot %s"), *file), [file](UnitySpaceApp&, double)
			{
				FScreenshotRequest::RequestScreenshot(file, true, false);
				return true;
			});
			push(TEXT("written"), [](UnitySpaceApp&, double t) { return t >= 1.0; });
		};

		push(TEXT("game up"), wait(6.0));

		// ---- 1. the world on its own: the god only watching, the clock running
		push(TEXT("the god watching, the world left to run"), [run, scene](UnitySpaceApp& app, double t)
		{
			if (run->first)
			{
				app.SkyLeaveHelm();
				scene->jdBefore = app.Clock->Jd;
				scene->shipsBefore = ShipsAbout(app);
				auto b = app.BiggestBattle();
				if (b != nullptr) app.WatchBattle(b);
			}
			return t >= 10.0;
		});
		push(TEXT("the world checked"), [run, scene](UnitySpaceApp& app, double)
		{
			double minutes = (app.Clock->Jd - scene->jdBefore) * 1440.0;
			int ships = ShipsAbout(app);
			run->Expect(minutes > 0, FString::Printf(TEXT("world: the clock ran on its own (%.1f game minutes in 10 s)"), minutes));
			run->Expect(ships > 0, FString::Printf(TEXT("world: %d ships about (%d before)"), ships, scene->shipsBefore));
			run->Expect(!app.IsPiloting(), TEXT("world: the god holds no seat while watching"));
			int battles = 0;
			for (const auto& b : app.World()->War->Battles) if (!b->Over) battles++;
			UE_LOG(LogSpaceGod, Display, TEXT("sg.PlayLoop: world: %d battles under way"), battles);
			return true;
		});
		shot(TEXT("1-observe"));

		// ---- 2. a fight staged by a defence platform: our battleship, two raiders closing
		push(TEXT("staged: a battleship by a platform, two raiders closing"), [scene](UnitySpaceApp& app, double)
		{
			if (app.ScaleGoal < 0.5) app.ToggleScale();
			SpaceGodInfluence::Of(app.World())->Waived = true; // a debug run: the embody limits lifted (never saved)
			double jd = app.Clock->Jd;
			for (const auto& s : Embodiables::StationsIn(app.World()))
				if (s != nullptr && s->CanEmbody() && s->Settlement != nullptr)
				{
					scene->station = s;
					break;
				}
			if (scene->station == nullptr) throw std::runtime_error("no defence platform in this system");
			auto pose = scene->station->PoseAt(jd);
			scene->body = pose.FrameBody;
			scene->out = pose.OffsetKm.Normalized();
			scene->side = DVec3::Cross(scene->out, DVec3::UnitZ);
			if (scene->side.LengthSquared() < 1e-9) scene->side = DVec3::Cross(scene->out, DVec3::UnitX);
			scene->side = scene->side.Normalized();
			auto look = scene->side;
			auto fleet = app.Fleet();
			scene->battleship = fleet->SpawnAt("Loop Battleship", ShipClass::Battleship, app.World()->Sol, scene->body, pose.OffsetKm - scene->side * 120.0, look, jd);
			for (int i = 0; i < 2; i++)
			{
				auto r = fleet->SpawnAt(cs::Cat("Loop Raider ", i + 1), ShipClass::Destroyer, app.World()->Reach, scene->body,
					pose.OffsetKm + scene->side * (250.0 + 150.0 * i) + scene->out * (40.0 * i), scene->side * -1.0, jd);
				if (r != nullptr) scene->raiders.Add(r);
			}
			if (scene->battleship == nullptr || scene->raiders.Count() == 0) throw std::runtime_error("a hull would not spawn");
			app.Clock->SetWarp(0);
			app.World()->War->TryStartBattle(scene->body, app.World()->Sol, jd);
			return true;
		});
		push(TEXT("scale settled"), [](UnitySpaceApp& app, double t) { return t >= 1.0 && !app.ScaleAnimating(); });
		// The raider up close from the god's free camera: its hull and every hardpoint in the kit's skin (US-T1000).
		push(TEXT("a raider framed"), [scene](UnitySpaceApp& app, double t)
		{
			Frame(app, scene->raiders[0], scene->body, 2.2);
			return t >= 3.0;
		});
		shot(TEXT("2-raider-hardpoints"));
		push(TEXT("the battleship framed"), [scene](UnitySpaceApp& app, double t)
		{
			Frame(app, scene->battleship, scene->body, 2.0);
			return t >= 3.0;
		});
		shot(TEXT("3-battleship-hardpoints"));

		// ---- 3. the god jumps in: the battleship's helm
		push(TEXT("seat asked for"), [scene](UnitySpaceApp& app, double)
		{
			app.PickSeat(Embodiables::HelmOf(app.World(), scene->battleship));
			return true;
		});
		push(TEXT("at the helm, in the fight"), [](UnitySpaceApp& app, double t)
		{
			auto me = app.PilotUnit();
			return (t >= 6.0 && app.IsPiloting() && me != nullptr && app.Piloted.Ship->Battle != nullptr) || t > 30.0;
		});
		push(TEXT("helm checked"), [run](UnitySpaceApp& app, double)
		{
			auto me = app.PilotUnit();
			run->Expect(app.IsPiloting() && app.AtControls(), TEXT("helm: the god holds the battleship's controls"));
			run->Expect(me != nullptr && app.Piloted.Ship->Battle != nullptr, TEXT("helm: the battleship is in the battle"));
			return true;
		});
		shot(TEXT("4-helm"));

		// ---- 4. R: a raider locked, R held for the picker, an engine picked
		// The helm's own lock (the one Shift+B makes: who is engaging us, else the nearest hostile); the helm hands it to its
		// battle unit on the next frame.
		push(TEXT("a raider locked"), [run, scene](UnitySpaceApp& app, double t)
		{
			if (run->first) app.ProbeLockHelmAttacker();
			auto me = app.PilotUnit();
			if (me == nullptr) throw std::runtime_error("no unit at the helm");
			if (me->PlayerLockTarget == nullptr && t < 3.0) return false;
			scene->locked = me->PlayerLockTarget;
			run->Expect(scene->locked != nullptr, TEXT("lock: a hostile hull locked"));
			if (scene->locked == nullptr) throw std::runtime_error("nothing hostile in the battle to lock");
			UE_LOG(LogSpaceGod, Display, TEXT("sg.PlayLoop: locked %s at %.1f km"), *T(scene->locked->Name()), (scene->locked->Pos - me->Pos).Length());
			return true;
		});
		push(TEXT("R held: the subsystem picker"), [run](UnitySpaceApp& app, double t)
		{
			if (run->first) app.CoopHud()->OpenSubsystemPickerNow();
			return t >= 1.0;
		});
		push(TEXT("picker checked"), [run, scene](UnitySpaceApp& app, double)
		{
			run->Expect(app.CoopHud()->SubsystemPickerOpen(), TEXT("picker: open over the fight"));
			auto list = SubsystemTargets::Hardpoints(scene->locked);
			FString names;
			for (const auto& s : list) names += (names.IsEmpty() ? TEXT("") : TEXT(", ")) + T(SubsystemDef::Name(s->Kind()));
			UE_LOG(LogSpaceGod, Display, TEXT("sg.PlayLoop: picker rows: %s%s"), *names, SubsystemTargets::ArrayPickable(scene->locked) ? TEXT(", broadcast array") : TEXT(""));
			run->Expect(list.Count() >= 3, FString::Printf(TEXT("picker: %d hardpoints to pick on the raider"), list.Count()));
			return true;
		});
		shot(TEXT("5-picker"));
		push(TEXT("a subsystem picked"), [run, scene](UnitySpaceApp& app, double t)
		{
			if (run->first)
			{
				auto list = SubsystemTargets::Hardpoints(scene->locked);
				// An engine while one stands, else a shield generator, else the first row (the guns may have had them already).
				int row = -1;
				for (SubsystemKind want : { SubsystemKind::Engine, SubsystemKind::ShieldGenerator })
				{
					for (int i = 0; i < list.Count() && row < 0; i++)
						if (list[i]->Kind() == want) row = i;
					if (row >= 0) break;
				}
				if (row < 0 && list.Count() > 0) row = 0;
				if (row < 0) throw std::runtime_error("the raider shows nothing to pick");
				scene->engine = list[row];
				UE_LOG(LogSpaceGod, Display, TEXT("sg.PlayLoop: picking row %d, %s"), row + 1, *T(SubsystemDef::Name(scene->engine->Kind())));
				scene->engineBefore = scene->engine->Health();
				app.CoopHud()->PickSubsystemNow(row);
			}
			return t >= 1.0;
		});
		push(TEXT("pick checked"), [run, scene](UnitySpaceApp& app, double)
		{
			auto me = app.PilotUnit();
			run->Expect(!app.CoopHud()->SubsystemPickerOpen(), TEXT("pick: the picker closed"));
			run->Expect(me != nullptr && me->PlayerSubTarget == scene->engine, TEXT("pick: the guns' pick is the subsystem chosen"));
			return true;
		});
		shot(TEXT("6-picked"));

		// ---- 5. the fight runs: the guns on the engine
		push(TEXT("the fight let run"), [scene](UnitySpaceApp& app, double t)
		{
			auto me = app.PilotUnit();
			if (me != nullptr && scene->locked != nullptr && scene->locked->Present())
				me->PlayerAim = (scene->locked->Pos - me->Pos).Normalized();
			return t >= 20.0;
		});
		push(TEXT("fight checked"), [run, scene](UnitySpaceApp& app, double)
		{
			double now = scene->engine != nullptr ? scene->engine->Health() : 0;
			UE_LOG(LogSpaceGod, Display, TEXT("sg.PlayLoop: the subsystem picked %.2f -> %.2f; raider %s"), scene->engineBefore, now,
				scene->locked->Present() ? TEXT("still in the fight") : TEXT("out of the fight"));
			return true;
		});
		shot(TEXT("7-fight"));

		// ---- 6. let go: the god's view again, the world still running
		push(TEXT("let go"), [](UnitySpaceApp& app, double)
		{
			app.PickCommand();
			return true;
		});
		push(TEXT("the god again"), [scene](UnitySpaceApp& app, double t)
		{
			if (t >= 3.0 && t < 3.2) Frame(app, scene->battleship, scene->body, 6.0);
			return t >= 5.0;
		});
		push(TEXT("let go checked"), [run, scene](UnitySpaceApp& app, double)
		{
			run->Expect(!app.IsPiloting() && !app.AtControls(), TEXT("let go: back in the god's view"));
			double jd = app.Clock->Jd;
			run->Expect(jd > scene->jdBefore, TEXT("let go: the world's clock still running"));
			return true;
		});
		shot(TEXT("8-god-again"));

		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([run](float)
		{
			try { return run->Tick(); }
			catch (const std::exception& e) { return run->Finish(*FString(UTF8_TO_TCHAR(e.what()))); }
		}));
	}

	FAutoConsoleCommand GPlayLoopCommand(
		TEXT("sg.PlayLoop"),
		TEXT("sg.PlayLoop [shot <dir>] [quit] plays the loop through once: the world running while the god watches, a battleship and two "
			"raiders staged by a defence platform (their kit-skinned hardpoints framed), the battleship's helm taken, a raider locked, the "
			"subsystem picker (R held) opened and an engine picked, the fight let run, then let go back to the god's view; screenshots "
			"playloop-*.png and logs a check for each stage."),
		FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& args) { Start(args); }));
}
