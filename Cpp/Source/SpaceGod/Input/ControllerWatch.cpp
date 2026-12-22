// US-T1199: a pad or a joystick unplugged in play (Input/ControllerWatch.h).

#include "Input/ControllerWatch.h"
#include "Input/Gamepad.h"
#include "Input/Joystick.h"
#include "Input/JoystickButtons.h"

#include "CoreMinimal.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"

#if PLATFORM_WINDOWS
#include "Windows/AllowWindowsPlatformTypes.h"
#include <windows.h>
#include "Windows/HideWindowsPlatformTypes.h"
#endif

namespace SpaceGod::Input
{
	int ControllerWatch::Joysticks()
	{
#if PLATFORM_WINDOWS
		UINT count = 0;
		if (::GetRawInputDeviceList(nullptr, &count, sizeof(RAWINPUTDEVICELIST)) != 0 || count == 0) return 0;
		TArray<RAWINPUTDEVICELIST> list;
		list.SetNumZeroed(count);
		const UINT got = ::GetRawInputDeviceList(list.GetData(), &count, sizeof(RAWINPUTDEVICELIST));
		if (got == static_cast<UINT>(-1)) return 0;
		int n = 0;
		for (UINT i = 0; i < got; i++)
		{
			if (list[i].dwType != RIM_TYPEHID) continue;
			RID_DEVICE_INFO info = {};
			info.cbSize = sizeof(info);
			UINT size = sizeof(info);
			if (::GetRawInputDeviceInfoW(list[i].hDevice, RIDI_DEVICEINFO, &info, &size) == static_cast<UINT>(-1)) continue;
			// Generic desktop page: a joystick (4) or a game pad that is not an XInput one (5).
			if (info.hid.usUsagePage != 1 || (info.hid.usUsage != 4 && info.hid.usUsage != 5)) continue;
			WCHAR name[512] = {};
			UINT letters = UE_ARRAY_COUNT(name) - 1;
			if (::GetRawInputDeviceInfoW(list[i].hDevice, RIDI_DEVICENAME, name, &letters) == static_cast<UINT>(-1)) continue;
			if (FCString::Stristr(name, TEXT("IG_")) == nullptr) n++;
		}
		return n;
#else
		return 0;
#endif
	}

	void ControllerWatch::Update(float realSeconds)
	{
		if (!listening)
		{
			listening = true;
			IPlatformInputDeviceMapper::Get().GetOnInputDeviceConnectionChange().AddLambda(
				[](EInputDeviceConnectionState state, FPlatformUserId, FInputDeviceId)
				{
					if (state == EInputDeviceConnectionState::Disconnected) padLost = padLost || Gamepad::LastUsed;
					else if (state == EInputDeviceConnectionState::Connected) padLost = false;
				});
		}
		countIn -= realSeconds;
		if (countIn > 0) return;
		countIn = CountEveryS;
		const int now = Joysticks();
		if (sticks >= 0 && now < sticks && JoystickDevice::current().present && !stickLost)
		{
			stickLost = true;
			sticksWanted = sticks;
		}
		if (stickLost && now >= sticksWanted) stickLost = false;
		if (now != sticks) JoystickButtons::Forget(); // US-T1223
		sticks = now;
	}

	const char* ControllerWatch::Lost() { return padLost ? "gamepad" : stickLost ? "joystick" : nullptr; }

	void ControllerWatch::Forgive() { padLost = stickLost = false; }
}
