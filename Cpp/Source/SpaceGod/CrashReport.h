#pragma once

// US-T1203: what a crash leaves behind. While the game runs a marker file (Saved/Running/<process id>.txt: when it started,
// which build) stands on the disk; a clean exit takes it away, and a crash first writes the engine's last error and its
// call stack into it. The next start finds a marker whose process is gone, gathers it with that run's log and the engine's
// crash dump (Saved/Crashes) into one folder, Saved/CrashReports/<date>, and the main menu says so with a button that
// opens the folder. Nothing is sent anywhere. A shipped build writes no log (US-T1172), so there the report holds the error,
// the call stack and the dump. Scripted runs, the editor and commandlets leave no marker.

#include "CoreMinimal.h"

namespace SpaceGod
{
	class CrashReport final
	{
	public:
		/// Once, as the module starts: gathers what earlier runs left, then marks this one as running.
		static void Install();

		/// The folder made at this start for the run that did not close properly (the newest, if several did not); empty when
		/// all is well, or once Dismiss is called.
		static const FString& Folder() { return folder; }
		static void Dismiss() { folder.Empty(); }
		/// Opens it in the file manager.
		static void Show();

		/// How many reports are kept; the oldest go first.
		static constexpr int Kept = 5;

	private:
		static void Gather();
		static void GatherOne(const FString& marker);
		static inline FString folder;
	};
}
