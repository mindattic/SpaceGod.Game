#pragma once
// US-T1220: what the god can do to a thing itself, from the god view: mend a ship, shield it, silence it or strike it.
//
// The Influence level says whose hull is in reach (as taking it does, <see cref="SpaceGodInfluence.NeededForShip"/>) and how
// much power there is to spend. An act spends power by the size of the hull, and it comes back with time. The level itself is
// never spent.
//
// Given only through the session's command stream ("godact"), and nothing here runs by itself, so the Bench never sees it.

#include "Cs/Cs.h"

namespace SpaceGod::Core
{
	class RangeSetting;
	class Ship;
	class World;

	enum class GodActKind : int
	{
		/// <summary>Hull and hardpoints put right.</summary>
		Mend,
		/// <summary>Every field up at once, and well over what its emitters hold: the rest bleeds away in a fight.</summary>
		Shield,
		/// <summary>In a fight the drives and guns stop, as under an EMP. In port the ship stays where it is.</summary>
		Silence,
		/// <summary>A blow out of nowhere.</summary>
		Strike,
	};
	SPACEGODCORE_API const char* ToString(GodActKind v);

	class SPACEGODCORE_API GodActs final
	{
	public:
		static constexpr int Kinds = 4;

		// ---- settings
		static const cs::Ref<RangeSetting>& PowerPerLevel();
		static const cs::Ref<RangeSetting>& RecoverDays();
		static const cs::Ref<RangeSetting>& MendCost();
		static const cs::Ref<RangeSetting>& ShieldCost();
		static const cs::Ref<RangeSetting>& SilenceCost();
		static const cs::Ref<RangeSetting>& StrikeCost();
		static const cs::Ref<RangeSetting>& MendShare();
		static const cs::Ref<RangeSetting>& ShieldFactor();
		static const cs::Ref<RangeSetting>& SilenceSeconds();
		static const cs::Ref<RangeSetting>& SilenceHours();
		static const cs::Ref<RangeSetting>& StrikeShare();

		/// <summary>The most power the god can hold, and what is there now. Reads only.</summary>
		static double Most(const cs::Ref<World>& world);
		static double Power(const cs::Ref<World>& world, double jd);

		/// <summary>The power <paramref name="kind"/> on <paramref name="ship"/> spends.</summary>
		static double Cost(const cs::Ref<World>& world, const cs::Ref<Ship>& ship, GodActKind kind);

		/// <summary>Whether it can be done to <paramref name="ship"/> now; <paramref name="why"/> says why not.</summary>
		static bool May(const cs::Ref<World>& world, const cs::Ref<Ship>& ship, GodActKind kind, double jd, cs::String& why);

		/// <summary>Does it to each of <paramref name="ships"/> the power reaches; the answer is the line the HUD toasts.</summary>
		static cs::String Do(const cs::Ref<World>& world, const cs::List<cs::Ref<Ship>>& ships, GodActKind kind, double jd);
	};
}
