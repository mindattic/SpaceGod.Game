// US-T1223: joystick buttons and hats (Input/JoystickButtons.h).

#include "Input/JoystickButtons.h"
#include "Input/Joystick.h"

#include "CoreMinimal.h"

#if PLATFORM_WINDOWS
#include "HAL/PlatformApplicationMisc.h"
#include "RawInput.h"
#include "Windows/AllowWindowsPlatformTypes.h"
#include <windows.h>
#include <hidsdi.h>
#include "Windows/HideWindowsPlatformTypes.h"
#endif

namespace SpaceGod::Input
{
#if PLATFORM_WINDOWS
	namespace
	{
		constexpr USAGE ButtonPage = 0x09, DesktopPage = 0x01, HatUsage = 0x39;
		constexpr int Controls = JoystickDevice::ButtonCount + JoystickDevice::HatCount * 4;

		/// One device as its reports last left it: every button, then each hat's up, down, left and right.
		struct RawStick
		{
			bool ours = false;
			unsigned id = 0;
			TArray<uint8> preparsed;
			TArray<HIDP_BUTTON_CAPS> buttonCaps;
			TArray<HIDP_VALUE_CAPS> hatCaps;
			bool down[Controls] = {}, pressed[Controls] = {}, released[Controls] = {};

			PHIDP_PREPARSED_DATA Data() { return reinterpret_cast<PHIDP_PREPARSED_DATA>(preparsed.GetData()); }

			void Set(int control, bool now)
			{
				if (now == down[control]) return;
				down[control] = now;
				(now ? pressed : released)[control] = true;
			}

			void LetGo()
			{
				for (int i = 0; i < Controls; i++) Set(i, false);
			}
		};

		TMap<HANDLE, RawStick>& Sticks()
		{
			static TMap<HANDLE, RawStick> sticks;
			return sticks;
		}

		void Describe(HANDLE device, RawStick& s)
		{
			RID_DEVICE_INFO info = {};
			info.cbSize = sizeof(info);
			UINT size = sizeof(info);
			if (::GetRawInputDeviceInfoW(device, RIDI_DEVICEINFO, &info, &size) == static_cast<UINT>(-1)) return;
			if (info.dwType != RIM_TYPEHID || info.hid.usUsagePage != DesktopPage || (info.hid.usUsage != 4 && info.hid.usUsage != 5)) return;
			WCHAR name[512] = {};
			UINT letters = UE_ARRAY_COUNT(name) - 1;
			if (::GetRawInputDeviceInfoW(device, RIDI_DEVICENAME, name, &letters) == static_cast<UINT>(-1)) return;
			if (FCString::Stristr(name, TEXT("IG_")) != nullptr) return; // an XInput pad
			size = 0;
			::GetRawInputDeviceInfoW(device, RIDI_PREPARSEDDATA, nullptr, &size);
			if (size == 0) return;
			s.preparsed.SetNumZeroed(static_cast<int32>(size));
			if (::GetRawInputDeviceInfoW(device, RIDI_PREPARSEDDATA, s.preparsed.GetData(), &size) == static_cast<UINT>(-1)) return;
			HIDP_CAPS caps = {};
			if (::HidP_GetCaps(s.Data(), &caps) != HIDP_STATUS_SUCCESS) return;

			USHORT n = caps.NumberInputButtonCaps;
			TArray<HIDP_BUTTON_CAPS> buttons;
			buttons.SetNumZeroed(n);
			if (n > 0 && ::HidP_GetButtonCaps(HidP_Input, buttons.GetData(), &n, s.Data()) == HIDP_STATUS_SUCCESS)
				for (const HIDP_BUTTON_CAPS& c : buttons)
					if (c.UsagePage == ButtonPage) s.buttonCaps.Add(c);
			n = caps.NumberInputValueCaps;
			TArray<HIDP_VALUE_CAPS> values;
			values.SetNumZeroed(n);
			if (n > 0 && ::HidP_GetValueCaps(HidP_Input, values.GetData(), &n, s.Data()) == HIDP_STATUS_SUCCESS)
				for (const HIDP_VALUE_CAPS& c : values)
					if (c.UsagePage == DesktopPage && (c.IsRange ? c.Range.UsageMin : c.NotRange.Usage) == HatUsage && s.hatCaps.Num() < JoystickDevice::HatCount)
						s.hatCaps.Add(c);
			s.id = (static_cast<unsigned>(info.hid.dwVendorId & 0xFFFF) << 16) | static_cast<unsigned>(info.hid.dwProductId & 0xFFFF);
			s.ours = s.id != 0;
		}

		void ReadReport(RawStick& s, PCHAR report, ULONG length)
		{
			// A device with several kinds of report says which this is in its first byte, and says nothing of the others' controls.
			const UCHAR reportId = static_cast<UCHAR>(report[0]);
			bool now[JoystickDevice::ButtonCount] = {};
			TArray<USAGE, TInlineAllocator<JoystickDevice::ButtonCount>> usages;
			for (const HIDP_BUTTON_CAPS& c : s.buttonCaps)
			{
				if (c.ReportID != 0 && c.ReportID != reportId) continue;
				ULONG count = ::HidP_MaxUsageListLength(HidP_Input, ButtonPage, s.Data());
				usages.SetNumZeroed(static_cast<int32>(count));
				if (count == 0 || ::HidP_GetUsages(HidP_Input, ButtonPage, c.LinkCollection, usages.GetData(), &count, s.Data(), report, length) != HIDP_STATUS_SUCCESS) continue;
				for (ULONG i = 0; i < count; i++)
					if (usages[static_cast<int32>(i)] >= 1 && usages[static_cast<int32>(i)] <= JoystickDevice::ButtonCount) now[usages[static_cast<int32>(i)] - 1] = true;
				const int first = c.IsRange ? c.Range.UsageMin : c.NotRange.Usage, last = c.IsRange ? c.Range.UsageMax : c.NotRange.Usage;
				for (int b = FMath::Max(1, first); b <= FMath::Min(last, static_cast<int>(JoystickDevice::ButtonCount)); b++) s.Set(b - 1, now[b - 1]);
			}
			for (int32 h = 0; h < s.hatCaps.Num(); h++)
			{
				const HIDP_VALUE_CAPS& c = s.hatCaps[h];
				if (c.ReportID != 0 && c.ReportID != reportId) continue;
				ULONG value = 0;
				if (::HidP_GetUsageValue(HidP_Input, DesktopPage, c.LinkCollection, HatUsage, &value, s.Data(), report, length) != HIDP_STATUS_SUCCESS) continue;
				// Clockwise from up over its range (eight places, or four); outside the range it is centred.
				const int places = static_cast<int>(c.LogicalMax - c.LogicalMin) + 1, at = static_cast<int>(value) - static_cast<int>(c.LogicalMin);
				const bool pushed = places >= 4 && at >= 0 && at < places;
				const int eighth = pushed ? at * 8 / places : -1;
				const int base = JoystickDevice::ButtonCount + h * 4;
				s.Set(base + 0, eighth == 7 || eighth == 0 || eighth == 1);
				s.Set(base + 1, eighth >= 3 && eighth <= 5);
				s.Set(base + 2, eighth >= 5 && eighth <= 7);
				s.Set(base + 3, eighth >= 1 && eighth <= 3);
			}
		}

		/// The plugin's hook, called with each raw report before it reads the axes from it: always false, so it does.
		bool Received(int32 size, const tagRAWINPUT* data)
		{
			if (data == nullptr || data->header.dwType != RIM_TYPEHID || data->data.hid.dwSizeHid == 0) return false;
			RawStick* s = Sticks().Find(data->header.hDevice);
			if (s == nullptr)
			{
				s = &Sticks().Add(data->header.hDevice);
				Describe(data->header.hDevice, *s);
			}
			if (!s->ours) return false;
			for (DWORD i = 0; i < data->data.hid.dwCount; i++)
				ReadReport(*s, reinterpret_cast<PCHAR>(const_cast<BYTE*>(data->data.hid.bRawData + i * data->data.hid.dwSizeHid)), data->data.hid.dwSizeHid);
			return false;
		}
	}

	void JoystickButtons::Feed(JoystickDevice& stick)
	{
		static bool listening = false;
		if (!listening && FRawInputPlugin::IsAvailable())
			if (const auto& raw = FRawInputPlugin::Get().GetRawInputDevice(); raw.IsValid())
			{
				raw->GetDataReceivedHandler().BindStatic(&Received);
				listening = true;
			}

		const bool front = FPlatformApplicationMisc::IsThisApplicationForeground();
		stick.ClearButtons();
		for (auto& entry : Sticks())
		{
			RawStick& s = entry.Value;
			if (!s.ours) continue;
			if (!front) s.LetGo();
			// Two of the same model are one device here: nothing tells them apart that lasts a restart.
			if (JoystickDevice::Stick* into = stick.StickOf(s.id, true))
				for (int i = 0; i < Controls; i++)
				{
					ButtonControl& c = i < JoystickDevice::ButtonCount ? into->buttons[i] : into->hats[i - JoystickDevice::ButtonCount];
					c.isPressed = c.isPressed || s.down[i];
					c.wasPressedThisFrame = c.wasPressedThisFrame || s.pressed[i];
					c.wasReleasedThisFrame = c.wasReleasedThisFrame || s.released[i];
				}
			for (int i = 0; i < Controls; i++) s.pressed[i] = s.released[i] = false;
		}
	}

	void JoystickButtons::Forget() { Sticks().Empty(); }
#else
	void JoystickButtons::Feed(JoystickDevice&) {}

	void JoystickButtons::Forget() {}
#endif
}
