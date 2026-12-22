#pragma once
// US-T1228: a port's works in orbit (its yards, factories, habitats and depots) fight, are hurt, taken and rebuilt.

#include "Cs/Cs.h"
#include "Persistence/Serializable.h"

namespace SpaceGod::Core
{
	class BattleUnit;
	class CombatSpec;
	class Faction;
	class OrbitalStructure;
	class RangeSetting;
	class Settlement;
	class ShipCombat;
	class ToggleSetting;
	class World;
	enum class StructureKind : int;

	/// <summary>
	/// What war does to a port's stations (US-T1228). In reach of a fight over its world a shipyard, factory, habitat or depot
	/// stands in it with a hull, shields, light guns and a garrison. Hurt, it makes less; shot dead it can be boarded and
	/// held by its captor, who draws on its work; destroyed it is a wreck until its port rebuilds it. Its port loses the
	/// work it did: a yard's hulls, a factory's industry, a habitat's hands, a depot's propellant. Only where the powers act
	/// (<see cref="StrategicCommand.PowersAct"/>), so the Bench's fights are as they were.
	/// </summary>
	class SPACEGODCORE_API StationDefence final
	{
	public:
		/// <summary>A fight reaches a station within this share of the battle space.</summary>
		static constexpr double ReachShare = 0.8;
		/// <summary>The hull left at which a station stops working (a hull is disabled there).</summary>
		static constexpr double DeadShare = 0.12;
		/// <summary>What a captor's garrison is, of the station's own.</summary>
		static constexpr double CaptorGarrison = 0.5;
		/// <summary>How many days' work a pirate band strips out of a station it takes.</summary>
		static constexpr double LootDays = 10;

		static const cs::Ref<ToggleSetting>& Enabled();
		/// <summary>The share of its kind of industry a port's factory stations do, 0..1 (the rest is on the ground).</summary>
		static const cs::Ref<RangeSetting>& FactoryShare();
		/// <summary>The share of a port's industry its habitats' people staff.</summary>
		static const cs::Ref<RangeSetting>& HabitatShare();
		/// <summary>The share of a port's propellant its depots store.</summary>
		static const cs::Ref<RangeSetting>& DepotShare();
		static const cs::Ref<RangeSetting>& RepairDays();
		static const cs::Ref<RangeSetting>& RebuildDays();
		/// <summary>What a station costs to rebuild from nothing (a repair costs its share).</summary>
		static const cs::Ref<RangeSetting>& Price();
		/// <summary>What a station held by an enemy pays its holder, credits a day.</summary>
		static const cs::Ref<RangeSetting>& HeldPay();
		/// <summary>Days with no warship of its holder's over it before the port takes a station back.</summary>
		static const cs::Ref<RangeSetting>& RetakeDays();

		/// <summary>Stations fight in <paramref name="world"/>.</summary>
		static bool On(const cs::Ref<World>& world);

		/// <summary>A station that can be in a fight: a port's working yard, factory, habitat or depot, in orbit.</summary>
		static bool Fights(const cs::Ref<OrbitalStructure>& st);

		static const cs::Ref<CombatSpec>& Yard();
		static const cs::Ref<CombatSpec>& Factory();
		static const cs::Ref<CombatSpec>& Habitat();
		static const cs::Ref<CombatSpec>& Depot();
		static const cs::Ref<CombatSpec>& Of(StructureKind kind);

		/// <summary>Its hull and guns, made the first time it is in a fight.</summary>
		static const cs::Ref<ShipCombat>& Arm(const cs::Ref<OrbitalStructure>& st);

		/// <summary>What a fight calls it: "shipyard", "factory", "habitat", "depot".</summary>
		static cs::String Word(const cs::Ref<OrbitalStructure>& st);

		/// <summary>How much of its work it does, 0..1, whoever has it.</summary>
		static double Condition(const cs::Ref<OrbitalStructure>& st);

		/// <summary>A wreck, or shot to pieces in a fight still going on.</summary>
		static bool Broken(const cs::Ref<OrbitalStructure>& st);

		/// <summary>Its state in a few words for the HUD; empty for one that is whole.</summary>
		static cs::String State(const cs::Ref<OrbitalStructure>& st);

		/// <summary>The fight is over for <paramref name="u"/>, a station: back in its orbit, or a wreck.</summary>
		static void AfterFight(const cs::Ref<World>& world, const cs::Ref<BattleUnit>& u, double jd);

		/// <summary><paramref name="captor"/>'s marines hold it: theirs until they are driven off (its own port's, home again;
		/// pirates strip it and go).</summary>
		static void Take(const cs::Ref<World>& world, const cs::Ref<OrbitalStructure>& st, const cs::Ref<Faction>& captor, double jd);

		/// <summary>The day's repairs and rebuilding, what held stations pay, and holders gone too long.</summary>
		static void Daily(const cs::Ref<World>& world, double jd);

	private:
		static void Wreck(const cs::Ref<World>& world, const cs::Ref<OrbitalStructure>& st, double jd);
		/// <summary>Sets what the port's industry and stores lose to its stations' state.</summary>
		static void Apply(const cs::Ref<World>& world, const cs::Ref<Settlement>& port);
	};
}
