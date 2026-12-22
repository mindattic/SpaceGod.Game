// US-T1203: what a crash leaves behind (CrashReport.h).

#include "CrashReport.h"

#include "BuildInfo.h"
#include "PlayerOptions.h"
#include "SpaceGodLog.h"

#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "Misc/CoreDelegates.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace SpaceGod
{
	namespace
	{
		FString Under(const TCHAR* name) { return FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(), name)); }

		/// This run's marker; empty when it keeps none.
		FString marker;

		void Append(const FString& line)
		{
			if (!marker.IsEmpty())
				FFileHelper::SaveStringToFile(line, *marker, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), FILEWRITE_Append);
		}

		void OnCrash()
		{
			static bool written = false;
			if (written) return;
			written = true;
			Append(FString::Printf(TEXT("Crashed %s\n\n%s\n"), *FDateTime::Now().ToString(TEXT("%Y-%m-%d %H:%M:%S")), GErrorHist));
		}

		void OnCleanExit()
		{
			if (!marker.IsEmpty()) IFileManager::Get().Delete(*marker, false, true, true);
			marker.Empty();
		}

		/// The newest file or folder that <paramref name="pattern"/> matches and that was written after <paramref name="since"/>.
		FString Newest(const FString& dir, const TCHAR* pattern, bool folders, FDateTime since)
		{
			TArray<FString> found;
			IFileManager::Get().FindFiles(found, *FPaths::Combine(dir, pattern), !folders, folders);
			FString best;
			FDateTime bestAt = since;
			for (const FString& f : found)
			{
				const FString full = FPaths::Combine(dir, f);
				const FDateTime at = IFileManager::Get().GetStatData(*full).ModificationTime;
				if (at < bestAt) continue;
				best = full;
				bestAt = at;
			}
			return best;
		}
	}

	void CrashReport::GatherOne(const FString& from)
	{
		IFileManager& files = IFileManager::Get();
		const FFileStatData stat = files.GetStatData(*from);
		const FString to = FPaths::Combine(Under(TEXT("CrashReports")), stat.ModificationTime.ToString(TEXT("%Y%m%d-%H%M%S")));
		if (!files.MakeDirectory(*to, true)) return;
		files.Move(*FPaths::Combine(to, TEXT("report.txt")), *from, true, true);

		// That run's log: this start has just put it aside under a dated name.
		const FString log = Newest(FPaths::ConvertRelativePathToFull(FPaths::ProjectLogDir()), TEXT("*-backup-*.log"), false, stat.CreationTime);
		if (!log.IsEmpty()) files.Copy(*FPaths::Combine(to, FPaths::GetCleanFilename(log)), *log);

		// The engine's dump of the crash and what it wrote beside it.
		const FString dump = Newest(Under(TEXT("Crashes")), TEXT("*"), true, stat.CreationTime);
		if (!dump.IsEmpty())
		{
			TArray<FString> parts;
			files.FindFiles(parts, *FPaths::Combine(dump, TEXT("*")), true, false);
			for (const FString& p : parts) files.Copy(*FPaths::Combine(to, p), *FPaths::Combine(dump, p));
		}
		folder = to;
		UE_LOG(LogSpaceGod, Display, TEXT("The game did not close properly last time: its report is in %s"), *to);
	}

	void CrashReport::Gather()
	{
		IFileManager& files = IFileManager::Get();
		const FString running = Under(TEXT("Running"));
		TArray<FString> left;
		files.FindFiles(left, *FPaths::Combine(running, TEXT("*.txt")), true, false);
		left.Sort();
		for (const FString& f : left)
		{
			// Another copy of the game running now (two on one machine play co-op) keeps its marker.
			const uint32 process = static_cast<uint32>(FCString::Atoi(*FPaths::GetBaseFilename(f)));
			if (process != FPlatformProcess::GetCurrentProcessId() && FPlatformProcess::IsApplicationRunning(process)
				&& FPlatformProcess::GetApplicationName(process).Contains(FPaths::GetBaseFilename(FPlatformProcess::ExecutableName()))) continue;
			GatherOne(FPaths::Combine(running, f));
		}

		const FString reports = Under(TEXT("CrashReports"));
		TArray<FString> kept;
		files.FindFiles(kept, *FPaths::Combine(reports, TEXT("*")), false, true);
		kept.Sort();
		for (int i = 0; i < kept.Num() - Kept; i++) files.DeleteDirectory(*FPaths::Combine(reports, kept[i]), false, true);
	}

	void CrashReport::Install()
	{
		if (PlayerOptions::ScriptedRun()) return;
		Gather();
		marker = FPaths::Combine(Under(TEXT("Running")), FString::Printf(TEXT("%u.txt"), FPlatformProcess::GetCurrentProcessId()));
		const FString head = FString::Printf(TEXT("SpaceGod %s\nStarted %s\n"), UTF8_TO_TCHAR(BuildInfo::Describe().c_str()),
			*FDateTime::Now().ToString(TEXT("%Y-%m-%d %H:%M:%S")));
		if (!FFileHelper::SaveStringToFile(head, *marker, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)) marker.Empty();
		FCoreDelegates::OnHandleSystemError.AddStatic(&OnCrash);
		FCoreDelegates::OnShutdownAfterError.AddStatic(&OnCrash);
		FCoreDelegates::OnEnginePreExit.AddStatic(&OnCleanExit);
	}

	void CrashReport::Show()
	{
		if (!folder.IsEmpty()) FPlatformProcess::ExploreFolder(*folder);
	}
}
