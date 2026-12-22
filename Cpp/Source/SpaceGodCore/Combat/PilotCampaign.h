#pragma once
// US-T1207: the pilot's campaign: one chain of objectives with an end, over the war, the frontier and the relics.
//
// Nothing here is scripted into the world. Each objective reads what the player has already done, off the ledgers the game
// keeps anyway (the pilot's career in every system, the survey ledger, the relic ledger, the hull at the helm), so any war,
// any star and any relic counts, and a galaxy played before this existed takes up the chain where it stands. Only the
// objective in hand counts at any moment; the last one ends the campaign, pays its reward and leaves the game running on.
//
// Run by Galaxy::AdvanceTo after the relic ledger. It is made once a system has a pilot's career, which only a present
// player makes (PilotCareer::Update), so the Bench's galaxies never have one. It draws no random numbers.

#include "Cs/Cs.h"
#include "Persistence/Serializable.h"

namespace SpaceGod::Core
{
	class Galaxy;
	class RangeSetting;

	/// <summary>What an objective of the campaign counts (US-T1207).</summary>
	enum class CampaignGoal : int
	{
		/// <summary>Fights won, over the whole career.</summary>
		Victories,
		/// <summary>Missions flown to success.</summary>
		Missions,
		/// <summary>Enemy capitals crippled.</summary>
		Capitals,
		/// <summary>How far from Sol a hull has been flown, light-years.</summary>
		DistanceLy,
		/// <summary>First discoveries credited.</summary>
		Discoveries,
		/// <summary>Relics read.</summary>
		Relics,
		/// <summary>Fights won since the objective was set.</summary>
		NewVictories,
		/// <summary>A hull carrying a relic part flown in the Sol system.</summary>
		PartInSol,
	};

	/// <summary>One objective of the campaign: which chapter it is in, what to do, and how much of it.</summary>
	struct SPACEGODCORE_API CampaignStep
	{
		const char* Chapter;
		const char* Title;
		/// <summary>How to go about it, a sentence or two.</summary>
		const char* Hint;
		CampaignGoal Goal;
		double Need;
		/// <summary>What it pays, as a share of <see cref="PilotCareer.MissionPay"/>.</summary>
		double PayShare;
	};

	/// <summary>The player's campaign (US-T1207), one for the galaxy, kept on its <see cref="Territory"/>.</summary>
	class SPACEGODCORE_API PilotCampaign final
	{
	public:
		/// <summary>The objective in hand, an index into <see cref="Steps"/>; their count once it is finished.</summary>
		int Step = 0;

		/// <summary>How much of the objective in hand is done, in its own units; it never goes back.</summary>
		double Progress = 0;

		/// <summary>The tally a <see cref="CampaignGoal::NewVictories"/> objective counts from.</summary>
		double From = 0;

		double StartedJd = 0, FinishedJd = 0;

		/// <summary>What it has paid so far, credits.</summary>
		double Earned = 0;

		/// <summary>When each finished objective was done.</summary>
		cs::List<double> DoneJd;

		/// <summary>The end not shown yet: the HUD opens the Missions board on it and clears this. Not saved.</summary>
		bool FinishPending = false;

		/// <summary>Influence XP for an objective, and for the last.</summary>
		static constexpr double StepXp = 25;
		static constexpr double FinishXp = 300;

		/// <summary>The medal the end pins on the pilot.</summary>
		static constexpr const char* Medal = "Campaign Star";

		/// <summary>How near Sol a system lies to be its own, light-years.</summary>
		static constexpr double SolLy = 0.5;

		/// <summary>What finishing the campaign pays, millions of credits.</summary>
		static const cs::Ref<RangeSetting>& Reward();

		/// <summary>The objectives, in order.</summary>
		static const cs::List<CampaignStep>& Steps();

		/// <summary>What objective <paramref name="step"/> pays, credits, at the difficulty played.</summary>
		static double PayOf(int step);

		/// <summary>The galaxy's campaign if it has one yet, never making it.</summary>
		static cs::Ref<PilotCampaign> Find(const Galaxy& galaxy);

		/// <summary>Runs with the galaxy: makes the campaign once a player has a career, reads the objective in hand and settles it.</summary>
		static void Run(Galaxy& galaxy, double jd);

		bool Finished() const;

	private:
		void Settle(Galaxy& galaxy, double jd);
	};
}
