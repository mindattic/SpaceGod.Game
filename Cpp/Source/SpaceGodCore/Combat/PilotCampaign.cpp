// US-T1207: the pilot's campaign (see Combat/PilotCampaign.h).

#include "Combat/PilotCampaign.h"

#include "Combat/PilotCareer.h"
#include "Combat/War.h"
#include "Difficulty.h"
#include "Economy/Holdings.h"
#include "Embodiment/Influence.h"
#include "Fleet.h"
#include "Law/Law.h"
#include "Lore/RelicChains.h"
#include "Persistence/ObjectGraph.h"
#include "Settings/GameSetting.h"
#include "Ships.h"
#include "Systems/Exploration.h"
#include "Systems/Frontier.h"
#include "Systems/Galaxy.h"
#include "Systems/Relics.h"
#include "Systems/Territory.h"
#include "World.h"

namespace SpaceGod::Core
{
	namespace
	{
		/// The pilot's tally over every system they have a career in.
		struct CampaignTally
		{
			int Victories = 0, Missions = 0, Capitals = 0;
			bool Any = false;
		};

		CampaignTally CampaignTallyOf(const Galaxy& galaxy)
		{
			CampaignTally t;
			for (const auto& s : galaxy.Systems)
			{
				auto career = PilotCareer::Find(s->World);
				if (career == nullptr) continue;
				t.Any = true;
				t.Victories += career->Victories;
				t.Missions += career->MissionsWon;
				t.Capitals += career->CapitalsCrippled;
			}
			return t;
		}
	}

	const cs::Ref<RangeSetting>& PilotCampaign::Reward()
	{
		static const cs::Ref<RangeSetting> s = cs::New<RangeSetting>("missions.campaignReward", SettingGroups::Simulation, "Campaign reward", 5, 0, 100, 1,
			"What finishing the campaign pays, millions of credits, scaled by the difficulty.",
			[](double v) { return cs::Cat(cs::Fmt(v, "0"), " M cr"); }, "campaign reward pay credits career");
		return s;
	}

	const cs::List<CampaignStep>& PilotCampaign::Steps()
	{
		static const cs::List<CampaignStep> all =
		{
			{ "The war", "Win a fight", "Take a seat in any fight with Fly this and be there when your side holds the field.", CampaignGoal::Victories, 1, 0.5 },
			{ "The war", "Fly three missions to success", "The Missions page lists what is on offer. A fight, a recon, a recorder off a wreck or a ferry run all count.", CampaignGoal::Missions, 3, 1.5 },
			{ "The war", "Cripple an enemy capital", "Destroy, take or disable one in a fight you fly in. A strike capital mission names one.", CampaignGoal::Capitals, 1, 2.5 },
			{ "The frontier", "Fly to a star 50 light-years from Sol", "The charts thin out past there. Go by the gates as far as they run, then on your own drive.", CampaignGoal::DistanceLy, Frontier::StartLy, 2 },
			{ "The frontier", "Make ten first discoveries", "Pass close to bodies, wreck fields and anomalies nobody has surveyed. A cartographer buys the data.", CampaignGoal::Discoveries, 10, 2 },
			{ "The relics", "Cut into a relic", "Relics lie past the settled stars. Come alongside one, match its speed and hold the salvage beam on it.", CampaignGoal::Relics, 1, 3 },
			{ "The relics", "Read a whole relic chain", "Each reading points to the next relic. The last one fits a working part to the ship that reads it.", CampaignGoal::Relics, RelicChain::Steps, 5 },
			{ "The way home", "Win three more fights", "The war has gone on without you. Any side and any system will do.", CampaignGoal::NewVictories, 3, 4 },
			{ "The way home", "Bring a relic part home to Sol", "Fly a ship that carries one into the Sol system. If you lost yours, any yard that will serve you copies it onto another.", CampaignGoal::PartInSol, 1, 5 },
		};
		return all;
	}

	double PilotCampaign::PayOf(int step)
	{
		if (step < 0 || step >= Steps().Count()) return 0;
		double pay = PilotCareer::MissionPay()->Value * 1000 * Steps()[step].PayShare;
		if (step == Steps().Count() - 1) pay += Reward()->Value * 1e6;
		return Difficulty::PayFor(true, pay);
	}

	cs::Ref<PilotCampaign> PilotCampaign::Find(const Galaxy& galaxy)
	{
		return galaxy.Territory != nullptr ? galaxy.Territory->Campaign : nullptr;
	}

	bool PilotCampaign::Finished() const { return Step >= Steps().Count(); }

	void PilotCampaign::Run(Galaxy& galaxy, double jd)
	{
		auto c = Find(galaxy);
		if (c != nullptr && c->Finished()) return;
		auto tally = CampaignTallyOf(galaxy);
		if (c == nullptr)
		{
			if (!tally.Any) return;
			c = Territory::Of(galaxy)->Campaign = cs::New<PilotCampaign>();
			c->StartedJd = jd;
		}
		const auto& step = Steps()[c->Step];
		double done = 0;
		switch (step.Goal)
		{
		case CampaignGoal::Victories: done = tally.Victories; break;
		case CampaignGoal::Missions: done = tally.Missions; break;
		case CampaignGoal::Capitals: done = tally.Capitals; break;
		case CampaignGoal::NewVictories: done = tally.Victories - c->From; break;
		case CampaignGoal::Discoveries:
			if (auto finds = Exploration::Find(galaxy)) done = finds->Firsts;
			break;
		case CampaignGoal::Relics:
			if (auto relics = Relics::Find(galaxy)) done = relics->Sites.Count();
			break;
		case CampaignGoal::DistanceLy:
		case CampaignGoal::PartInSol:
		{
			cs::Ref<World> world;
			cs::Ref<StarSystem> system;
			auto hull = Exploration::EmbodiedHull(galaxy, world, system);
			if (hull == nullptr || system == nullptr) break;
			double ly = system->PositionLy.Length();
			if (step.Goal == CampaignGoal::DistanceLy) done = ly;
			else done = hull->RelicParts != 0 && ly <= SolLy ? 1 : 0;
			break;
		}
		}
		c->Progress = cs::Math::Max(c->Progress, done);
		if (c->Progress >= step.Need) c->Settle(galaxy, jd);
	}

	void PilotCampaign::Settle(Galaxy& galaxy, double jd)
	{
		int done = Step++;
		DoneJd.Add(jd);
		Progress = 0;
		From = CampaignTallyOf(galaxy).Victories;

		// Told and paid where the player is: the hull at the helm, else the system they watch.
		cs::Ref<World> world;
		cs::Ref<StarSystem> system;
		auto hull = Exploration::EmbodiedHull(galaxy, world, system);
		if (world == nullptr && galaxy.Focus != nullptr) world = galaxy.Focus->World;
		if (Finished())
		{
			FinishedJd = jd;
			FinishPending = true;
		}
		if (world == nullptr) return;

		auto purse = world->Holdings != nullptr ? world->Holdings->House : hull != nullptr ? hull->Purse() : nullptr;
		double pay = PayOf(done);
		if (purse != nullptr && pay > 0)
		{
			purse->Treasury += pay;
			Earned += pay;
		}
		else pay = 0;
		cs::String said = cs::Cat(Finished() ? "Campaign complete: " : "Campaign: ", Steps()[done].Title, " is done");
		if (pay > 0) said += cs::Cat(", ", cs::Fmt(pay, "N0"), " cr");
		said += Finished() ? cs::String(".") : cs::Cat(". Next: ", Steps()[Step].Title, ".");
		world->Log(jd, said, WorldEventKind::Info, -1);
		if (world->Law != nullptr) world->Law->Notice(said);
		SpaceGodInfluence::Grant(world, InfluenceSource::Mission, Finished() ? FinishXp : StepXp, cs::Cat("campaign: ", Steps()[done].Title));

		if (!Finished()) return;
		if (auto career = PilotCareer::Of(world))
		{
			auto medal = cs::New<PilotMedal>();
			medal->Name = Medal;
			medal->Citation = "the campaign carried through, from the war to the relics and home";
			medal->Jd = jd;
			career->Medals.Add(medal);
		}
	}

	// ================================================================ ObjectGraph registrations (docs/PERSISTENCE.md)

	SG_SERIALIZE(PilotCampaign, "SpaceGod.Core.PilotCampaign",
		SG_F(Step), SG_F(Progress), SG_F(From), SG_F(StartedJd), SG_F(FinishedJd), SG_F(Earned), SG_F(DoneJd))
}
