// US-T1258: sg.Boards, the game's boards seen without playing up to each: the missions, the campaign, a staged battle being
// set up, a haven's clan board, the fleet, the system map with a trip, and Earth's port. Starts a game when none runs, opens
// each in turn and photographs it. It changes nothing but the game it runs in.
//   sg.Boards shot <dir> [quit]   (pictures boards-*.png)

#include "UnitySpaceApp.h"

#include "GameLaunch.h"
#include "SpaceGodLog.h"
#include "Target.h"
#include "UI/Hud.h"
#include "UI/TripPanel.h"
#include "UnitySpaceAppActor.h"

#include "BodyCatalog.h"
#include "BodyDefinition.h"
#include "Economy/Economy.h"
#include "Economy/Settlement.h"
#include "Systems/TripPlan.h"
#include "World.h"

#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMisc.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

#include <functional>
#include <vector>

using namespace SpaceGod;
using namespace SpaceGod::Core;

namespace
{
	UnitySpaceApp* RunningApp()
	{
		for (const FWorldContext& c : GEngine->GetWorldContexts())
		{
			if (c.WorldType != EWorldType::Game && c.WorldType != EWorldType::PIE) continue;
			auto* actor = AUnitySpaceAppActor::Find(c.World());
			if (actor != nullptr && actor->GetApp() != nullptr) return actor->GetApp();
		}
		return nullptr;
	}

	/// The busiest settlement of the kind asked for, or null.
	cs::Ref<Settlement> Busiest(UnitySpaceApp& app, bool haven)
	{
		cs::Ref<Settlement> best;
		for (const auto& s : app.Economy()->Settlements)
			if (!s->Fallen && s->Owner != nullptr && (s->Kind == SettlementKind::Haven) == haven && (best == nullptr || s->Population > best->Population)) best = s;
		return best;
	}

	struct Page
	{
		const TCHAR* Name;
		std::function<void(UnitySpaceApp&)> Open, Shut;
	};

	void Start(const TArray<FString>& args)
	{
		if (args.Num() < 2 || !args[0].Equals(TEXT("shot"), ESearchCase::IgnoreCase))
		{
			UE_LOG(LogSpaceGod, Warning, TEXT("sg.Boards shot <dir> [quit]"));
			return;
		}
		const FString dir = args[1];
		const bool quit = args.Num() > 2 && args[2].Equals(TEXT("quit"), ESearchCase::IgnoreCase);
		auto pages = MakeShared<std::vector<Page>>() /* not a TArray: it moves its items as bytes */;
		pages->push_back({ TEXT("missions"), [](UnitySpaceApp& a) { a.CoopHud()->ShowPages(false, false); a.ShowMissions = true; }, [](UnitySpaceApp& a) { a.ShowMissions = false; } });
		pages->push_back({ TEXT("campaign"), [](UnitySpaceApp& a) { a.CoopHud()->ShowPages(true, false); a.ShowMissions = true; }, [](UnitySpaceApp& a) { a.ShowMissions = false; } });
		pages->push_back({ TEXT("battle"), [](UnitySpaceApp& a) { a.CoopHud()->ShowPages(false, true); a.ShowSpawn = true; }, [](UnitySpaceApp& a) { a.CoopHud()->ShowPages(false, false); a.ShowSpawn = false; } });
		pages->push_back({ TEXT("clan"), [](UnitySpaceApp& a)
			{
				if (auto haven = Busiest(a, true))
				{
					haven->Hidden = false; // found, for the picture
					a.Selected = Target::OfBody(haven->Body);
				}
				a.ShowContracts = true;
			}, [](UnitySpaceApp& a) { a.ShowContracts = false; } });
		pages->push_back({ TEXT("fleet"), [](UnitySpaceApp& a) { a.ShowFleet = true; }, [](UnitySpaceApp& a) { a.ShowFleet = false; } });
		pages->push_back({ TEXT("trip"), [](UnitySpaceApp& a)
			{
				if (!a.IsPiloting()) a.SpawnPracticeFighter();
				if (auto port = Busiest(a, false)) a.Selected = Target::OfBody(port->Body);
				a.ShowSystemMap = true;
			}, [](UnitySpaceApp& a) { a.ShowSystemMap = false; } });
		pages->push_back({ TEXT("port"), [](UnitySpaceApp& a) { if (auto port = Busiest(a, false)) a.Dock(port); }, [](UnitySpaceApp&) {} });
		// Cast off on a trip to another port: the berth, the hold and the helm change hands (US-T1259).
		pages->push_back({ TEXT("underway"), [](UnitySpaceApp& a)
			{
				if (a.DockedAt == nullptr) return;
				for (const auto& to : SpaceGod::UI::TripPorts(a, a.ActiveSystem))
					if (to->Body != a.DockedAt->Body && a.TripCost(a.ActiveSystem, to, TripWay::Cruise).Refusal.empty())
					{
						a.StartTrip(TripWay::Cruise, a.ActiveSystem, to);
						return;
					}
			}, [](UnitySpaceApp&) {} });

		// Two seconds a step of real time: open, picture, shut.
		struct State
		{
			int Page = 0, Step = 0, Waited = 0;
			bool Asked = false;
		};
		auto at = MakeShared<State>();
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([pages, at, dir, quit](float)
		{
			auto* app = RunningApp();
			if (app == nullptr || app->CoopHud() == nullptr || at->Waited < 4)
			{
				if (app == nullptr && !at->Asked && at->Waited > 0)
				{
					at->Asked = true;
					GameLaunch::NewGame();
				}
				return ++at->Waited < 60;
			}
			if (at->Page >= static_cast<int>(pages->size()))
			{
				UE_LOG(LogSpaceGod, Display, TEXT("sg.Boards: done"));
				if (quit) FPlatformMisc::RequestExit(false);
				return false;
			}
			const Page& page = (*pages)[at->Page];
			if (at->Step == 0) page.Open(*app);
			else if (at->Step == 1)
			{
				page.Open(*app); // again: the demo may have looked elsewhere meanwhile
				FScreenshotRequest::RequestScreenshot(FPaths::Combine(dir, FString::Printf(TEXT("boards-%s.png"), page.Name)), true, false);
			}
			else page.Shut(*app);
			if (++at->Step > 2)
			{
				at->Step = 0;
				at->Page++;
			}
			return true;
		}), 2.0f);
	}

	FAutoConsoleCommand GBoardsCommand(TEXT("sg.Boards"),
		TEXT("US-T1258: sg.Boards shot <dir> [quit] opens the missions, the campaign, the battle setup, a clan's board, the fleet, a trip on the system map and a port, and photographs each."),
		FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& args) { Start(args); }));
}
