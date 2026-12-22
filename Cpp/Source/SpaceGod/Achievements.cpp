// US-T1227: the achievements (see Achievements.h).

#include "Achievements.h"

#include "ActiveProfile.h"
#include "Combat/PilotCareer.h"
#include "Economy/Holdings.h"
#include "Embodiment/Influence.h"
#include "Persistence/Profiles.h"
#include "PlayerOptions.h"
#include "UnityCompat/UnityRuntime.h"
#include "UnitySpaceApp.h"
#include "World.h"

#include "Misc/DateTime.h"

namespace SpaceGod
{
	using namespace SpaceGod::Core;
	using UnityCompat::Time;

	namespace
	{
		/// In the profile's settings.json: "id=day,id=day".
		constexpr const char* Key = "achievements";
		constexpr float PollSeconds = 3.0f;

		float nextPoll = 0;

		int CareerOf(UnitySpaceApp& app, int (*of)(const PilotCareer& c))
		{
			auto c = PilotCareer::Find(app.World());
			return c != nullptr ? of(*c) : 0;
		}

		int InfluenceOf(UnitySpaceApp& app, int (*of)(const SpaceGodInfluence& i))
		{
			auto i = SpaceGodInfluence::Find(app.World());
			return i != nullptr ? of(*i) : 0;
		}

		int KillsOf(UnitySpaceApp& app) { return CareerOf(app, [](const PilotCareer& c) { return c.Kills + c.CraftKills; }); }
		int VictoriesOf(UnitySpaceApp& app) { return CareerOf(app, [](const PilotCareer& c) { return c.Victories; }); }
		int CapitalsOf(UnitySpaceApp& app) { return CareerOf(app, [](const PilotCareer& c) { return c.CapitalsCrippled; }); }
		int CarriersOf(UnitySpaceApp& app) { return CareerOf(app, [](const PilotCareer& c) { return c.CarriersSaved; }); }
		int MedalsOf(UnitySpaceApp& app) { return CareerOf(app, [](const PilotCareer& c) { return static_cast<int>(c.Medals.Count()); }); }
		int RankOf(UnitySpaceApp& app) { return CareerOf(app, [](const PilotCareer& c) { return c.Rank; }); }
		int MissionsOf(UnitySpaceApp& app) { return CareerOf(app, [](const PilotCareer& c) { return c.MissionsWon; }); }
		int ContractsOf(UnitySpaceApp& app) { return InfluenceOf(app, [](const SpaceGodInfluence& i) { return i.Missions; }); }
		int DiscoveriesOf(UnitySpaceApp& app) { return InfluenceOf(app, [](const SpaceGodInfluence& i) { return i.Discoveries; }); }
		int InterventionsOf(UnitySpaceApp& app) { return InfluenceOf(app, [](const SpaceGodInfluence& i) { return i.Interventions; }); }
		int LevelOf(UnitySpaceApp& app) { return InfluenceOf(app, [](const SpaceGodInfluence& i) { return i.Level(); }); }

		int OwnedOf(UnitySpaceApp& app)
		{
			int n = 0;
			if (app.World() != nullptr && app.World()->Holdings != nullptr)
				for (const auto& o : app.World()->Holdings->Ships)
					if (!o->Lost) n++;
			return n;
		}

		cs::String Kept()
		{
			auto profile = ActiveProfile::Current();
			return profile != nullptr ? GameSettings::Setting(profile, Key) : cs::String();
		}

		cs::String DayIn(const cs::String& kept, const cs::String& id)
		{
			for (const auto& part : cs::Strings::Split(kept, ','))
			{
				auto at = part.find('=');
				if (at != std::string::npos && part.substr(0, at) == id) return part.substr(at + 1);
			}
			return cs::String();
		}
	}

	const cs::List<Achievements::Entry>& Achievements::All()
	{
		static const cs::List<Entry> all =
		{
			{ "firstBlood", "First blood", "Destroy an enemy ship or craft", 1, KillsOf },
			{ "ace", "Ace", "Destroy 5 enemy ships or craft", 5, KillsOf },
			{ "aceOfAces", "Ace of aces", "Destroy 50 enemy ships or craft", 50, KillsOf },
			{ "victor", "Victor", "Win 10 fights", 10, VictoriesOf },
			{ "giantKiller", "Giant killer", "Cripple a capital ship", 1, CapitalsOf },
			{ "homeSafe", "Home safe", "Bring your carrier through a fight", 1, CarriersOf },
			{ "decorated", "Decorated", "Earn a medal", 1, MedalsOf },
			{ "chestful", "A chestful", "Earn 5 medals", 5, MedalsOf },
			{ "missionFlown", "Mission flown", "Fly a mission to success", 1, MissionsOf },
			{ "oldHand", "Old hand", "Fly 20 missions to success", 20, MissionsOf },
			{ "flagRank", "Flag rank", "Reach the highest rank", PilotCareer::RankCount - 1, RankOf },
			{ "delivered", "Delivered", "Carry a contract through at the helm", 1, ContractsOf },
			{ "hauler", "Reliable", "Carry 10 contracts through at the helm", 10, ContractsOf },
			{ "explorer", "Explorer", "Make a first discovery", 1, DiscoveriesOf },
			{ "surveyor", "Surveyor", "Make 25 first discoveries", 25, DiscoveriesOf },
			{ "owner", "Owner", "Own a ship", 1, OwnedOf },
			{ "admiral", "House fleet", "Own 5 ships at once", 5, OwnedOf },
			{ "hand", "The unseen hand", "Step in 10 times through another's body", 10, InterventionsOf },
			{ "presence", "Presence", "Reach Influence level 4", 4, LevelOf },
			{ "godhead", "Godhead", "Reach Influence level 10", SpaceGodInfluence::MaxLevel, LevelOf },
		};
		return all;
	}

	cs::String Achievements::EarnedOn(const cs::String& id) { return DayIn(Kept(), id); }

	int Achievements::EarnedCount()
	{
		cs::String kept = Kept();
		int n = 0;
		for (const auto& e : All())
			if (!DayIn(kept, e.Id).empty()) n++;
		return n;
	}

	void Achievements::Poll(UnitySpaceApp* app)
	{
		if (app == nullptr || Time::unscaledTime < nextPoll) return;
		nextPoll = Time::unscaledTime + PollSeconds;
		auto profile = ActiveProfile::Current();
		if (PlayerOptions::ScriptedRun() || profile == nullptr || app->World() == nullptr) return;
		cs::String kept = Kept();
		cs::List<cs::String> earned;
		for (const auto& e : All())
		{
			if (!DayIn(kept, e.Id).empty() || e.Have(*app) < e.Goal) continue;
			cs::String day(TCHAR_TO_UTF8(*FDateTime::Now().ToString(TEXT("%Y-%m-%d"))));
			kept = cs::Cat(kept, kept.empty() ? "" : ",", e.Id, "=", day);
			earned.Add(e.Name);
		}
		if (earned.Count() == 0) return;
		try { GameSettings::SetSetting(profile, Key, kept); }
		catch (const std::exception&)
		{
			nextPoll = Time::unscaledTime + 60; // the disk refused: tried again in a while
			return;
		}
		app->ShowToast(earned.Count() == 1 ? cs::Cat("Achievement: ", earned[0]) : cs::Cat(earned.Count(), " achievements earned (see Extras on the main menu)"));
	}
}
