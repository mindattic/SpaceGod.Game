// US-T1186: reads Data/Assets/Assets.json (DevCatalog.h).
#include "DevScene/DevCatalog.h"

#include "SpaceGodLog.h"

#include "Dom/JsonObject.h"
#include "HAL/PlatformMisc.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace SpaceGod::DevScene
{
	namespace
	{
		FString GProblem;

		using FObj = TSharedPtr<FJsonObject>;

		void Read(const FObj& o, const TCHAR* key, FString& into) { o->TryGetStringField(FStringView(key), into); }
		void Read(const FObj& o, const TCHAR* key, double& into) { o->TryGetNumberField(FStringView(key), into); }
		void Read(const FObj& o, const TCHAR* key, bool& into) { o->TryGetBoolField(FStringView(key), into); }
		void Read(const FObj& o, const TCHAR* key, int& into)
		{
			double v = into;
			if (o->TryGetNumberField(FStringView(key), v)) into = FMath::RoundToInt32(v);
		}

		DevCue ReadCue(const FObj& o)
		{
			DevCue c;
			Read(o, TEXT("at"), c.At);
			Read(o, TEXT("do"), c.Do);
			Read(o, TEXT("size"), c.Size);
			Read(o, TEXT("count"), c.Count);
			Read(o, TEXT("every"), c.Every);
			Read(o, TEXT("hit"), c.Hit);
			Read(o, TEXT("after"), c.After);
			Read(o, TEXT("damage"), c.Damage);
			Read(o, TEXT("flight"), c.Flight);
			Read(o, TEXT("kind"), c.Kind);
			Read(o, TEXT("back"), c.Back);
			const TArray<TSharedPtr<FJsonValue>>* place = nullptr;
			if (o->TryGetArrayField(FStringView(TEXT("place")), place) && place->Num() == 3)
			{
				c.HasPlace = true;
				c.X = (*place)[0]->AsNumber();
				c.Y = (*place)[1]->AsNumber();
				c.Z = (*place)[2]->AsNumber();
			}
			c.Count = FMath::Clamp(c.Count, 1, 400);
			c.Every = FMath::Max(c.Every, 0.0);
			c.Flight = FMath::Max(c.Flight, 0.05);
			return c;
		}

		DevStage ReadStage(const FObj& o)
		{
			DevStage s;
			Read(o, TEXT("kind"), s.Kind);
			Read(o, TEXT("subject"), s.Subject);
			Read(o, TEXT("subjectFaction"), s.SubjectFaction);
			Read(o, TEXT("target"), s.Target);
			Read(o, TEXT("targetFaction"), s.TargetFaction);
			Read(o, TEXT("gapKm"), s.GapKm);
			Read(o, TEXT("targetFaces"), s.TargetFaces);
			Read(o, TEXT("frame"), s.Frame);
			Read(o, TEXT("azimuth"), s.Azimuth);
			Read(o, TEXT("elevation"), s.Elevation);
			Read(o, TEXT("distance"), s.Distance);
			Read(o, TEXT("turn"), s.Turn);
			Read(o, TEXT("lit"), s.Lit);
			Read(o, TEXT("tour"), s.Tour);
			Read(o, TEXT("command"), s.Command);
			const TArray<TSharedPtr<FJsonValue>>* cues = nullptr;
			if (o->TryGetArrayField(FStringView(TEXT("cues")), cues))
				for (const auto& v : *cues)
					if (const FObj* cue = nullptr; v->TryGetObject(cue)) s.Cues.push_back(ReadCue(*cue));
			return s;
		}

		std::vector<DevAsset> Load()
		{
			std::vector<DevAsset> out;
			const FString path = DevCatalog::Path();
			FString text;
			if (!FFileHelper::LoadFileToString(text, *path))
			{
				GProblem = FString::Printf(TEXT("no asset catalogue at %s"), *path);
				return out;
			}
			FObj root;
			if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(text), root) || !root)
			{
				GProblem = FString::Printf(TEXT("the asset catalogue at %s is not valid JSON"), *path);
				return out;
			}
			const TArray<TSharedPtr<FJsonValue>>* assets = nullptr;
			if (!root->TryGetArrayField(FStringView(TEXT("assets")), assets))
			{
				GProblem = FString::Printf(TEXT("the asset catalogue at %s has no assets"), *path);
				return out;
			}
			for (const auto& v : *assets)
			{
				const FObj* o = nullptr;
				if (!v->TryGetObject(o)) continue;
				DevAsset a;
				Read(*o, TEXT("id"), a.Id);
				Read(*o, TEXT("name"), a.Name);
				Read(*o, TEXT("category"), a.Category);
				Read(*o, TEXT("look"), a.Look);
				Read(*o, TEXT("seconds"), a.Seconds);
				a.Seconds = FMath::Max(a.Seconds, 0.5);
				const TArray<TSharedPtr<FJsonValue>>* shots = nullptr;
				if ((*o)->TryGetArrayField(FStringView(TEXT("shots")), shots))
					for (const auto& s : *shots) a.Shots.push_back(s->AsNumber());
				const FObj* stage = nullptr;
				if ((*o)->TryGetObjectField(FStringView(TEXT("stage")), stage)) a.Stage = ReadStage(*stage);
				if (!a.Id.IsEmpty()) out.push_back(MoveTemp(a));
			}
			UE_LOG(LogSpaceGod, Display, TEXT("DevScene: %d assets from %s"), static_cast<int>(out.size()), *path);
			return out;
		}
	}

	FString DevCatalog::Path()
	{
		const FString packaged = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::RootDir(), TEXT("Assets"), TEXT("Assets.json")));
		if (FPaths::FileExists(packaged)) return packaged;
		return FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectDir(), TEXT(".."), TEXT("Data"), TEXT("Assets"), TEXT("Assets.json")));
	}

	const std::vector<DevAsset>& DevCatalog::All()
	{
		static const std::vector<DevAsset> all = Load();
		return all;
	}

	int DevCatalog::Find(const FString& id)
	{
		const auto& all = All();
		int starts = -1, matches = 0;
		for (int i = 0; i < static_cast<int>(all.size()); i++)
		{
			if (all[i].Id.Equals(id, ESearchCase::IgnoreCase)) return i;
			if (all[i].Id.StartsWith(id, ESearchCase::IgnoreCase)) { starts = i; matches++; }
		}
		return matches == 1 ? starts : -1;
	}

	const FString& DevCatalog::Problem()
	{
		All();
		return GProblem;
	}
}
