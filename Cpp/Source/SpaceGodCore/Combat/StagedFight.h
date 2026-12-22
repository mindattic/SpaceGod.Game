#pragma once
// US-T1219: a fight the god sets up: the hulls of two sides, how far apart, and where. It is a real battle of the war's own
// (NewBattle), between real ships spawned for it, so everything that works on a battle works on this one.
//
// Given only through the session's command stream ("stagefight"); nothing here runs by itself, so the Bench never sees it.

#include "Cs/Cs.h"
#include "Ships.h"

namespace SpaceGod::Core
{
	class Battle;
	class RangeSetting;
	class World;

	/// <summary>One side of a staged fight.</summary>
	struct StagedSide
	{
		cs::Ref<Faction> Flag;
		/// <summary>Every hull of it, one entry each.</summary>
		cs::List<ShipClass> Hulls;
	};

	class SPACEGODCORE_API StagedFight final
	{
	public:
		/// <summary>How many hulls one side may have.</summary>
		static const cs::Ref<RangeSetting>& MaxHulls();
		/// <summary>The gap between the lines the fight opens at, km.</summary>
		static const cs::Ref<RangeSetting>& OpenKm();

		/// <summary>Whether <paramref name="ship"/> was put out for a staged fight.</summary>
		static bool IsStaged(const cs::Ref<Ship>& ship);

		/// <summary>Spawns both sides at <paramref name="body"/>, clear of <paramref name="offsetKm"/> along
		/// <paramref name="forward"/>, facing each other across it, and starts the fight. The last staged one is cleared away
		/// first. Null, and <paramref name="why"/>, when the plan cannot be fought.</summary>
		static cs::Ref<Battle> Start(const cs::Ref<World>& world, const StagedSide& a, const StagedSide& b, int body, DVec3 offsetKm, DVec3 forward,
			double jd, cs::String& why);

		/// <summary>Ends a staged fight still going and takes its ships and their wrecks out of the world: never the hull at
		/// the player's helm, nor one the player has come to own.</summary>
		static void Clear(const cs::Ref<World>& world, double jd);
	};
}
