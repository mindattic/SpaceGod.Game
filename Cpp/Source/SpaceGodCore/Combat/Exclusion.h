#pragma once
// US-T1236: the Exclusion on Earth (docs/HISTORY.md, 2751) as something that costs and can go wrong: the burn line's
// upkeep, its strength, and the breaches that throw Bio Mass up off the planet to be fought.

#include "Cs/Cs.h"
#include "Persistence/Serializable.h"

namespace SpaceGod::Core
{
	class BioGlobule;
	class Faction;
	class Settlement;
	class RangeSetting;
	class ToggleSetting;
	class World;

	/// <summary>
	/// The burn line round the Exclusion (US-T1236). Whoever holds most of Earth's people pays its upkeep every day; paid, it
	/// mends, unpaid, it fails. The weaker it is the likelier a breach: globules and blooms flung off Earth into the
	/// system's Bio Mass (<see cref="BioMass"/>), fought by Earth's guns, the navy and the pilot alike. Earth's keepers pay for
	/// each one a warship burns. It draws on nothing shared: a breach is a hash of its month. Runs only where the powers act
	/// (<see cref="StrategicCommand.PowersAct"/>), so the Bench has none.
	/// </summary>
	class SPACEGODCORE_API Exclusion final
	{
	public:
		/// <summary>The burn line's strength, 0..1.</summary>
		double Line = 1;

		/// <summary>Breaches so far, and what the last one threw up that is still alive.</summary>
		int Breaches = 0;
		cs::List<cs::Ref<BioGlobule>> Loose;

		static constexpr double MendPerDay = 0.02;
		static constexpr double FailPerDay = 0.01;
		/// <summary>The monthly chance of a breach through a whole line, and what a line wholly down adds.</summary>
		static constexpr double WholeBreach = 0.01;
		static constexpr double DownBreach = 0.6;
		static constexpr double MonthDays = 30;
		/// <summary>What a breach throws up: globules, tonnes each, and blooms.</summary>
		static constexpr int Globules = 3;
		static constexpr int Blooms = 6;
		static constexpr double GlobuleMass = 1.2e6;
		/// <summary>What Earth's keepers pay the owner of a warship that burns a globule of a breach, credits.</summary>
		static constexpr double BreachBounty = 250000;
		/// <summary>What a breach does to the unrest of Earth's people.</summary>
		static constexpr double BreachUnrest = 0.08;

		static const cs::Ref<ToggleSetting>& Enabled();
		/// <summary>What the burn line costs its keepers, credits a day.</summary>
		static const cs::Ref<RangeSetting>& UpkeepPerDay();

		/// <summary>Whoever holds most of Earth's people, or null.</summary>
		static cs::Ref<Settlement> KeepersPort(const cs::Ref<World>& world);

		/// <summary>Runs <paramref name="world"/>'s Exclusion if it is Sol's and the setting is on, making it the first time.</summary>
		static void Run(const cs::Ref<World>& world, double jd);

		/// <summary>The breach itself (the month's roll, and sg.EarthBiomass breach).</summary>
		void Breach(const cs::Ref<World>& world, double jd);

	private:
		double nextDailyJd = cs::Double::NaN;

		void Daily(const cs::Ref<World>& world, double jd);
		/// <summary>Pays for what warships burned of the breach, and says when the last of it is gone.</summary>
		void Settle(const cs::Ref<World>& world, double jd);

		SG_SERIALIZABLE(Exclusion);
	};
}
