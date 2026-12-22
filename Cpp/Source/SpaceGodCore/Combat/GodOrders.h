#pragma once
// US-T1217: the god's word to ships, from the god view: move, attack, defend, follow or hold, until released. An ordered
// ship still flies its own schedule (its port calls, its propellant, its lanes): the order only answers where it goes next
// (World's Fleet.ChooseNext asks here first) and, for a warship, what it fights for when it gets there (its War.Orders).
//
// World state, given only through the session's command stream ("godorder"), so every co-op peer holds the same orders.
// Nothing here runs until an order is given, so the Bench never sees it.

#include "Cs/Cs.h"
#include "Persistence/Serializable.h"

namespace SpaceGod::Core
{
	class RangeSetting;
	class Ship;
	class World;

	enum class GodOrderKind : int
	{
		Move,
		Attack,
		Defend,
		Follow,
		Hold,
		/// <summary>Not an order kept: ends the one a ship has.</summary>
		Release,
	};
	SPACEGODCORE_API const char* ToString(GodOrderKind v);

	/// <summary>One group's order: the ship that leads it, what it is to do, and at which body or about which ship.</summary>
	class SPACEGODCORE_API GodOrder final
	{
	public:
		cs::Ref<SpaceGod::Core::Ship> Ship;
		GodOrderKind Kind = GodOrderKind::Hold;
		int Body = -1;
		cs::Ref<SpaceGod::Core::Ship> Mark;
		double SinceJd = 0;
	};

	/// <summary>The orders in force, on <see cref="War.Directives"/>.</summary>
	class SPACEGODCORE_API GodOrders final
	{
	public:
		cs::List<cs::Ref<GodOrder>> Orders;

		/// <summary>How many groups that are not the player's own a god may command at once, per level of Influence.</summary>
		static const cs::Ref<RangeSetting>& GroupsPerLevel();
		static int Limit(const cs::Ref<World>& world);

		/// <summary>The order <paramref name="ship"/>'s group is under, or null.</summary>
		static cs::Ref<GodOrder> Of(const cs::Ref<World>& world, const cs::Ref<Ship>& ship);

		/// <summary>Whether the god may command <paramref name="ship"/>'s group at all: the player's own always, another's by the
		/// Influence its hull asks for. <paramref name="why"/> says why not.</summary>
		static bool May(const cs::Ref<World>& world, const cs::Ref<Ship>& ship, cs::String& why);

		/// <summary>The order a right click on <paramref name="body"/> or <paramref name="mark"/> means to <paramref name="ship"/>:
		/// attack what it is at war with, follow another ship, go to a world.</summary>
		static GodOrderKind Meant(const cs::Ref<World>& world, const cs::Ref<Ship>& ship, int body, const cs::Ref<Ship>& mark);

		/// <summary>Gives the groups of <paramref name="ships"/> an order; the answer is the line the HUD toasts.</summary>
		static cs::String Give(const cs::Ref<World>& world, const cs::List<cs::Ref<Ship>>& ships, GodOrderKind kind, int body, const cs::Ref<Ship>& mark, double jd);

		/// <summary>Where <paramref name="ship"/>'s order sends it next (its body to stay), or -1 with no order.</summary>
		static int ChooseNext(const cs::Ref<World>& world, const cs::Ref<Ship>& ship, int here, double jd);

		/// <summary>How long it stays put before looking again, days; none with no order.</summary>
		static cs::Nullable<double> Dwell(const cs::Ref<World>& world, const cs::Ref<Ship>& ship);

		/// <summary>Orders done or gone are dropped, and attackers beside their mark fall on it (War.Update).</summary>
		static void Advance(const cs::Ref<World>& world, double jd);

		/// <summary>"Attacking the Ilse", "Holding at Ceres".</summary>
		static cs::String Describe(const cs::Ref<World>& world, const cs::Ref<GodOrder>& order);

		SG_SERIALIZABLE(GodOrders);
	};
}
