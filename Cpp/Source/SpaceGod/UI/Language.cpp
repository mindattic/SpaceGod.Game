// US-T1248: loads a language's table and answers for it (Language.h).
//   sg.Language <code>|english   shows the interface in it, for this run only
//   sg.Language <code> shot <folder>   the main menu and then its settings, photographed in it, and the game closed
//   sg.Language missing          writes the texts drawn since that no entry answers to Saved/Languages/<code>-missing.json

#include "UI/Language.h"

#include "Localisation/LanguageTable.h"
#include "PlayerOptions.h"
#include "SpaceGodLog.h"
#include "UI/MainMenu.h"

#include "Containers/Ticker.h"
#include "Dom/JsonObject.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMisc.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "UnrealClient.h"

namespace SpaceGod::UI
{
	namespace
	{
		struct Shipped
		{
			const char* Name;
			const TCHAR* Code;
		};
		// The setting keeps the place in this list, so a new language goes at its end.
		constexpr Shipped Languages[] = {
			{ "English", TEXT("") },
			{ "Espa\xC3\xB1ol", TEXT("es") },
			{ "Fran\xC3\xA7" "ais", TEXT("fr") },
			{ "Deutsch", TEXT("de") },
		};
		constexpr int MostMissing = 4000;

		Core::LanguageTable GTable;
		FString GCode;
		TArray<FString> GMissing;

		FString FileOf(const FString& code)
		{
			const FString name = code + TEXT(".json");
			const FString packaged = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::RootDir(), TEXT("Languages"), name));
			if (FPaths::FileExists(packaged)) return packaged;
			return FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectDir(), TEXT(".."), TEXT("Data"), TEXT("Languages"), name));
		}

		void Load(const FString& code)
		{
			if (code == GCode) return;
			GTable.Clear();
			GMissing.Reset();
			GCode = code;
			if (code.IsEmpty()) return;
			const FString file = FileOf(code);
			FString text;
			TSharedPtr<FJsonObject> root;
			const TSharedPtr<FJsonObject>* strings = nullptr;
			if (!FFileHelper::LoadFileToString(text, *file) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(text), root) || !root.IsValid()
				|| !root->TryGetObjectField(FStringView(TEXT("strings")), strings))
			{
				UE_LOG(LogSpaceGod, Warning, TEXT("Language: %s could not be read, so the interface stays in English"), *file);
				return;
			}
			for (const auto& pair : (*strings)->Values)
			{
				FString said;
				if (pair.Value.IsValid() && pair.Value->TryGetString(said)) GTable.Add(TCHAR_TO_UTF8(*FString(pair.Key)), TCHAR_TO_UTF8(*said));
			}
			GTable.Missed = [](const std::string& s)
			{
				if (GMissing.Num() < MostMissing) GMissing.AddUnique(UTF8_TO_TCHAR(s.c_str()));
			};
			UE_LOG(LogSpaceGod, Display, TEXT("Language: %s, %d texts"), *code, static_cast<int32>(GTable.Count()));
		}

		void WriteMissing()
		{
			auto strings = MakeShared<FJsonObject>();
			for (const FString& s : GMissing) strings->SetStringField(s, TEXT(""));
			auto root = MakeShared<FJsonObject>();
			root->SetObjectField(TEXT("strings"), strings);
			FString text;
			FJsonSerializer::Serialize(root, TJsonWriterFactory<>::Create(&text));
			const FString file = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Languages"), GCode + TEXT("-missing.json")));
			const bool ok = FFileHelper::SaveStringToFile(text, *file, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
			UE_LOG(LogSpaceGod, Display, TEXT("sg.Language: %d texts %s %s"), GMissing.Num(), ok ? TEXT("written to") : TEXT("could not be written to"), *file);
		}

		void Photograph(const FString& folder)
		{
			// Real seconds from now: the menu up, its picture, the settings open, theirs, and away.
			auto step = MakeShared<int>(0);
			FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([folder, step](float)
			{
				const int now = (*step)++;
				if (now == 3 || now == 6)
					FScreenshotRequest::RequestScreenshot(FPaths::Combine(folder, FString::Printf(TEXT("%s-%s.png"), *GCode, now == 3 ? TEXT("menu") : TEXT("settings"))), true, false);
				if (now == 4) MainMenu::ShowSettings();
				if (now == 8) FPlatformMisc::RequestExit(false);
				return now < 8;
			}), 2.0f);
		}

		FAutoConsoleCommand GLanguageCommand(
			TEXT("sg.Language"),
			TEXT("US-T1248: sg.Language es|fr|de|english shows the interface in that language for this run; sg.Language missing writes the texts drawn without a translation."),
			FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& args)
			{
				if (args.Num() == 0) return;
				if (args[0].Equals(TEXT("missing"), ESearchCase::IgnoreCase)) { WriteMissing(); return; }
				Load(args[0].Equals(TEXT("english"), ESearchCase::IgnoreCase) ? FString() : args[0].ToLower());
				if (args.Num() > 2 && args[1].Equals(TEXT("shot"), ESearchCase::IgnoreCase)) Photograph(args[2]);
			}));
	}

	cs::List<cs::String> Language::Names()
	{
		cs::List<cs::String> names;
		for (const auto& l : Languages) names.Add(l.Name);
		return names;
	}

	void Language::Use(int index)
	{
		const bool shipped = index >= 0 && index < static_cast<int>(UE_ARRAY_COUNT(Languages));
		Load(shipped && !PlayerOptions::ScriptedRun() ? FString(Languages[index].Code) : FString());
	}

	const cs::String& Language::Of(const cs::String& english) { return GTable.Of(english); }
}
