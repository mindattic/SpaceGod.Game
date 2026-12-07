// US-T1131: sg.CoopSeatKeys, the co-op seat keys' round trip. In live Sol it stages a fight beside a defence platform with a
// carrier that has launched fighters and sent out its mech, then for every station, every constellation satellite, and every
// fighter, gun, repair robot and mech in the fight checks that CoopSeatKey names it and CoopResolveSeat brings the same
// seat back (EmbodiableEquals). One line a seat ("sg.CoopSeatKeys: PASS|FAIL <kind> <name> <key>"; a constellation's
// satellites past its first three log only when they fail) and a summary "sg.CoopSeatKeys: summary k/n".
//   sg.CoopSeatKeys [quit]

#include "UnitySpaceApp.h"

#include "GameLaunch.h"
#include "SimClock.h"
#include "SpaceGodLog.h"
#include "UnitySpaceAppActor.h"

#include "Combat/Battle.h"
#include "Combat/War.h"
#include "Embodiment/Embodiables.h"
#include "Embodiment/Embodiment.h"
#include "Embodiment/FighterSeat.h"
#include "Embodiment/Influence.h"
#include "Embodiment/MechWalker.h"
#include "Embodiment/MountedTurret.h"
#include "Embodiment/RepairWorker.h"
#include "Embodiment/SatelliteSeat.h"
#include "Embodiment/StationSeat.h"
#include "Fleet.h"
#include "Infrastructure/Infrastructure.h"
#include "Ships.h"
#include "World.h"

#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"

#include <functional>
#include <memory>
#include <stdexcept>
#include <vector>

using namespace SpaceGod::Core;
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
			if (stepStart < 0) stepStart = now;
			if (steps[at].second(*app, now - stepStart))
			{
				UE_LOG(LogSpaceGod, Display, TEXT("sg.CoopSeatKeys: %s"), *steps[at].first);
				at++;
				stepStart = -1;
			}
			else if (now - stepStart > 90.0) return Finish(*FString::Printf(TEXT("timed out at '%s'"), *steps[at].first));
			return true;
		}

		bool Finish(const TCHAR* failure)
		{
			if (failure) { UE_LOG(LogSpaceGod, Warning, TEXT("sg.CoopSeatKeys: FAIL %s"), failure); }
			else { UE_LOG(LogSpaceGod, Display, TEXT("sg.CoopSeatKeys: done")); }
			if (quit) FPlatformMisc::RequestExit(false);
			return false;
		}
	};

	struct Scene
	{
		cs::Ref<StationSeat> station;
		cs::Ref<Ship> carrier;
		cs::Ref<Battle> fight;
		cs::Ref<BattleUnit> carrierUnit;
	};

	struct Tally
	{
		int passed = 0, total = 0;

		void Check(UnitySpaceApp& app, const char* kind, const cs::Ref<IEmbodiable>& seat, bool log = true)
		{
			if (seat == nullptr) return;
			cs::String key = app.CoopSeatKey(seat);
			bool ok = !key.empty() && EmbodiableEquals(app.CoopResolveSeat(key), seat);
			total++;
			if (ok) passed++;
			if (ok && !log) return;
			UE_LOG(LogSpaceGod, Display, TEXT("sg.CoopSeatKeys: %s %s %s %s"), ok ? TEXT("PASS") : TEXT("FAIL"), UTF8_TO_TCHAR(kind),
				UTF8_TO_TCHAR(seat->Name().c_str()), key.empty() ? TEXT("(no key)") : UTF8_TO_TCHAR(key.c_str()));
		}
	};

	void CheckAll(UnitySpaceApp& app, const cs::Ref<Scene>& scene)
	{
		Tally tally;
		const auto& world = app.World();
		for (const auto& s : Embodiables::StationsIn(world)) tally.Check(app, "station", s);
		if (world->Infrastructure != nullptr)
			for (const auto& c : world->Infrastructure->Constellations)
				for (int i = 0; i < c->Count(); i++) tally.Check(app, "satellite", SatelliteSeat::Of(world, c, i), i < 3);
		const auto& b = scene->fight;
		for (const auto& u : b->Units)
		{
			if (!u->Present()) continue;
			if (u->Kind == UnitKind::Fighter) tally.Check(app, "fighter", Embodiables::FighterOf(b, u));
			for (const auto& gun : Embodiables::TurretsOn(world, b, u)) tally.Check(app, "gun", gun);
			for (const auto& robot : Embodiables::WorkersOn(world, b, u)) tally.Check(app, "repair-robot", robot);
		}
		for (const auto& m : MechWalker::DeployedIn(b)) tally.Check(app, "mech", m);
		UE_LOG(LogSpaceGod, Display, TEXT("sg.CoopSeatKeys: summary %d/%d"), tally.passed, tally.total);
	}

	void Start(const TArray<FString>& args)
	{
		auto run = std::make_shared<Run>();
		for (const auto& a : args)
			if (a.Equals(TEXT("quit"), ESearchCase::IgnoreCase)) run->quit = true;
		auto scene = cs::New<Scene>();
		auto push = [&run](FString name, Run::Step step) { run->steps.push_back({ name, std::move(step) }); };

		push(TEXT("game up"), [](UnitySpaceApp&, double t) { return t >= 5.0; });
		push(TEXT("a carrier and raiders by a defence platform"), [scene](UnitySpaceApp& app, double)
		{
			app.SkyLeaveHelm();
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
			auto out = pose.OffsetKm.Normalized();
			auto side = DVec3::Cross(out, DVec3::UnitZ);
			if (side.LengthSquared() < 1e-9) side = DVec3::Cross(out, DVec3::UnitX);
			side = side.Normalized();
			scene->carrier = app.Fleet()->SpawnAt("Seat Keys Carrier", ShipClass::Carrier, app.World()->Sol, pose.FrameBody, pose.OffsetKm - side * 120.0, side, jd);
			if (scene->carrier == nullptr) throw std::runtime_error("the carrier would not spawn");
			for (int i = 0; i < 2; i++)
				app.Fleet()->SpawnAt(cs::Cat("Seat Keys raider ", i + 1), ShipClass::Destroyer, app.World()->Reach, pose.FrameBody,
					pose.OffsetKm + side * (300.0 + 200.0 * i), side * -1.0, jd);
			app.World()->War->TryStartBattle(pose.FrameBody, app.World()->Sol, jd);
			app.Clock->SetWarp(0);
			return true;
		});
		push(TEXT("the carrier's fighters out"), [scene](UnitySpaceApp& app, double)
		{
			for (const auto& b : app.World()->War->Battles)
			{
				if (b->Over) continue;
				for (const auto& u : b->Units)
					if (u->Ship == scene->carrier)
					{
						scene->fight = b;
						scene->carrierUnit = u;
					}
			}
			if (scene->fight == nullptr) return false;
			for (const auto& u : scene->fight->Units)
				if (u->Kind == UnitKind::Fighter && u->Present()) return true;
			return false;
		});
		push(TEXT("the carrier's mech out"), [scene](UnitySpaceApp&, double)
		{
			cs::String why;
			if (MechWalker::Deploy(scene->fight, scene->carrierUnit, why) == nullptr)
				throw std::runtime_error(cs::Cat("no mech: ", why).c_str());
			return true;
		});
		push(TEXT("checked"), [scene](UnitySpaceApp& app, double)
		{
			CheckAll(app, scene);
			return true;
		});

		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([run](float)
		{
			try { return run->Tick(); }
			catch (const std::exception& e) { return run->Finish(*FString(UTF8_TO_TCHAR(e.what()))); }
		}));
	}

	FAutoConsoleCommand GCoopSeatKeysCommand(
		TEXT("sg.CoopSeatKeys"),
		TEXT("US-T1131: sg.CoopSeatKeys [quit] stages a fight with a carrier's fighters and mech out, then checks that every station, "
			"constellation satellite, fighter, gun, repair robot and mech has a co-op seat key that resolves back to the same seat "
			"(PASS/FAIL lines, summary k/n)."),
		FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& args) { Start(args); }));
}
