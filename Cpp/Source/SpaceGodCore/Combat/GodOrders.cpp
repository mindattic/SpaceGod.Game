// US-T1217: the god's orders to ships (see Combat/GodOrders.h).

#include "Combat/GodOrders.h"

#include "BodyCatalog.h"
#include "Combat/Battle.h"
#include "Combat/CombatState.h"
#include "Combat/Diplomacy.h"
#include "Combat/SquadOrders.h"
#include "Combat/War.h"
#include "Economy/Economy.h"
#include "Economy/Holdings.h"
#include "Economy/Settlement.h"
#include "Embodiment/Influence.h"
#include "Fleet.h"
#include "Infrastructure/Infrastructure.h"
#include "Persistence/ObjectGraph.h"
#include "Settings/GameSetting.h"
#include "Settings/Tuning.h"
#include "Ships.h"
#include "World.h"

namespace SpaceGod::Core
{
	const char* ToString(GodOrderKind v)
	{
		switch (v)
		{
		case GodOrderKind::Move: return "Move";
		case GodOrderKind::Attack: return "Attack";
		case GodOrderKind::Defend: return "Defend";
		case GodOrderKind::Follow: return "Follow";
		case GodOrderKind::Hold: return "Hold";
		case GodOrderKind::Release: return "Release";
		}
		return "?";
	}

	namespace
	{
		/// How long an ordered ship lies before it sets out, and before it looks again once it is where it was sent (days).
		constexpr double SetOutDays = 0.02, WatchDays = 0.25, FollowDays = 0.05;

		bool Flying(const cs::Ref<Ship>& s) { return s != nullptr && !s->Destroyed && !s->GateDeparted && !s->Derelict; }

		bool Fights(const cs::Ref<Ship>& s) { return s->Spec->IsMilitary || s->Faction->IsPirate; }

		/// The body a ship is at, or bound for.
		int BodyOf(const cs::Ref<Ship>& ship)
		{
			auto s = ship->Controller();
			if (s->Ring != nullptr && (s->Phase == ShipPhase::Queued || s->Planetside())) return s->Ring->Body;
			if (s->Phase == ShipPhase::Parked && s->Orbit != nullptr) return s->Orbit->Body;
			return s->DestinationBody;
		}

		/// A port of a power at war with <paramref name="f"/> stands on <paramref name="body"/>.
		bool EnemyPort(const cs::Ref<World>& world, int body, const cs::Ref<Faction>& f)
		{
			for (const auto& st : world->Economy->At(body))
				if (!st->Fallen && world->Diplomacy()->Hostile(f, st->Owner)) return true;
			return false;
		}

		OrderKind WarKind(const cs::Ref<GodOrder>& o)
		{
			switch (o->Kind)
			{
			case GodOrderKind::Attack: return o->Mark != nullptr ? OrderKind::Attack : OrderKind::Siege;
			case GodOrderKind::Defend: return OrderKind::Defend;
			case GodOrderKind::Follow: return OrderKind::Escort;
			default: return OrderKind::Patrol;
			}
		}

		cs::String BodyName(const cs::Ref<World>& world, int body)
		{
			return body >= 0 && body < world->Catalog()->Count() ? (*world->Catalog())[body]->Name : cs::String("open space");
		}

		/// Why the group led by <paramref name="s"/> cannot take this order; empty when it can.
		cs::String Refusal(const cs::Ref<World>& world, const cs::Ref<Ship>& s, GodOrderKind kind, int body, const cs::Ref<Ship>& mark)
		{
			cs::String why;
			if (!GodOrders::May(world, s, why)) return why;
			if (kind == GodOrderKind::Release) return cs::String();
			if ((kind == GodOrderKind::Attack || kind == GodOrderKind::Defend) && !Fights(s)) return cs::Cat("the ", s->Name, " is no warship");
			if (kind == GodOrderKind::Attack && mark != nullptr && !world->Diplomacy()->Hostile(s->Faction, mark->Faction))
				return cs::Cat("the ", s->Name, " has no quarrel with the ", mark->Name);
			if (kind == GodOrderKind::Attack && mark == nullptr && !EnemyPort(world, body, s->Faction)) return cs::Cat("the ", s->Name, " has no enemy port at ", BodyName(world, body));
			return cs::String();
		}
	}

	const cs::Ref<RangeSetting>& GodOrders::GroupsPerLevel()
	{
		static const cs::Ref<RangeSetting> s = Tuning::Knob("orders", "groupsPerLevel", "Groups commanded per Influence level", 2, 0, 20, 1, "",
			TuningScope::Simulation, "How many ships or squadrons that are not your own you may hold under orders at once, for each level of Influence.");
		return s;
	}

	int GodOrders::Limit(const cs::Ref<World>& world)
	{
		auto influence = SpaceGodInfluence::Of(world);
		return static_cast<int>(GroupsPerLevel()->Value * (influence != nullptr ? influence->Level() : 1));
	}

	cs::Ref<GodOrder> GodOrders::Of(const cs::Ref<World>& world, const cs::Ref<Ship>& ship)
	{
		if (world == nullptr || world->War == nullptr || world->War->Directives == nullptr || ship == nullptr) return nullptr;
		auto leader = ship->Controller();
		for (const auto& o : world->War->Directives->Orders)
			if (o->Ship == leader) return o;
		return nullptr;
	}

	bool GodOrders::May(const cs::Ref<World>& world, const cs::Ref<Ship>& ship, cs::String& why)
	{
		why = cs::String();
		if (world == nullptr || world->War == nullptr || !Flying(ship)) { why = "there is no crew to order"; return false; }
		auto s = ship->Controller();
		if (s == world->PilotedShip) { why = cs::Cat("the ", s->Name, " is in a pilot's hands"); return false; }
		if (s->Voyage != nullptr || s->GateKm.has_value()) { why = cs::Cat("the ", s->Name, " is bound for another star"); return false; }
		if (s->Role == ShipRole::Colonist) { why = cs::Cat("the ", s->Name, " carries colonists to their new home"); return false; }
		if (s->Role == ShipRole::Tender || s->Role == ShipRole::Tug || s->Role == ShipRole::Hauler)
		{
			if (!world->Holdings->Owns(s)) { why = cs::Cat("the ", s->Name, " belongs to its works"); return false; }
		}
		if (world->Holdings->Owns(s)) return true;
		auto influence = SpaceGodInfluence::Of(world);
		cs::String what;
		int need = SpaceGodInfluence::NeededForShip(world, s, what);
		if (influence == nullptr || influence->Waived || influence->Level() >= need) return true;
		why = cs::Cat("commanding ", what, " takes Influence ", need, " (you have ", influence->Level(), ")");
		return false;
	}

	GodOrderKind GodOrders::Meant(const cs::Ref<World>& world, const cs::Ref<Ship>& ship, int body, const cs::Ref<Ship>& mark)
	{
		auto s = ship->Controller();
		if (mark != nullptr) return Fights(s) && world->Diplomacy()->Hostile(s->Faction, mark->Faction) ? GodOrderKind::Attack : GodOrderKind::Follow;
		return Fights(s) && EnemyPort(world, body, s->Faction) ? GodOrderKind::Attack : GodOrderKind::Move;
	}

	cs::String GodOrders::Give(const cs::Ref<World>& world, const cs::List<cs::Ref<Ship>>& ships, GodOrderKind kind, int body, const cs::Ref<Ship>& mark, double jd)
	{
		if (world == nullptr || world->War == nullptr || world->Fleet == nullptr) return "No ships here to order";
		if ((kind == GodOrderKind::Attack || kind == GodOrderKind::Follow || kind == GodOrderKind::Defend || kind == GodOrderKind::Move) && mark != nullptr && !Flying(mark))
			return "That ship is gone";
		if (world->War->Directives == nullptr) world->War->Directives = cs::New<GodOrders>();
		auto& book = world->War->Directives->Orders;

		// An order is a group's: an escort's goes to the ship it flies on.
		cs::List<cs::Ref<Ship>> groups;
		for (const auto& s : ships)
			if (s != nullptr && !groups.Contains(s->Controller())) groups.Add(s->Controller());

		int others = 0;
		for (const auto& o : book)
			if (!world->Holdings->Owns(o->Ship)) others++;
		const int limit = Limit(world);
		int obeyed = 0;
		cs::Ref<Ship> first;
		cs::String refused;
		for (const auto& s : groups)
		{
			if (mark != nullptr && mark->Controller() == s)
			{
				if (refused.empty()) refused = "a ship cannot be its own mark";
				continue;
			}
			cs::String why = Refusal(world, s, kind, body, mark);
			auto held = Of(world, s);
			if (why.empty() && kind == GodOrderKind::Release && held == nullptr) why = cs::Cat("the ", s->Name, " has no order from you");
			bool own = world->Holdings->Owns(s);
			if (why.empty() && held == nullptr && kind != GodOrderKind::Release && !own && others >= limit)
				why = cs::Cat("your Influence commands ", limit, " group", limit == 1 ? "" : "s", " at once: release one first");
			if (!why.empty())
			{
				if (refused.empty()) refused = why;
				continue;
			}
			if (first == nullptr) first = s;
			obeyed++;
			if (kind == GodOrderKind::Release) book.Remove(held);
			else
			{
				if (held == nullptr)
				{
					held = cs::New<GodOrder>();
					held->Ship = s;
					book.Add(held);
					if (!own) others++;
				}
				held->Kind = kind;
				held->Mark = kind == GodOrderKind::Hold ? nullptr : mark;
				held->Body = kind == GodOrderKind::Hold ? BodyOf(s) : mark != nullptr ? BodyOf(mark) : body;
				held->SinceJd = jd;
			}
			// A raider's watch off a gate or beside a lane is broken off.
			s->StakeoutKm = std::nullopt;
			if (s->Phase != ShipPhase::Lane) s->LurkLane = nullptr;
			if (s->Battle != nullptr) continue; // it goes when its fight is over
			if (s->Phase == ShipPhase::Parked || s->Phase == ShipPhase::Landed) world->Fleet->ScheduleNext(s, jd);
			else if (s->Phase == ShipPhase::Transit && kind != GodOrderKind::Hold && kind != GodOrderKind::Release && held->Body >= 0 && held->Body != s->DestinationBody)
				world->Fleet->Divert(s, held->Body, jd);
		}
		if (obeyed == 0) return cs::Cat("Not ordered: ", refused.empty() ? cs::String("nobody to order") : refused);
		cs::String who = obeyed == 1 ? cs::Cat("The ", first->Name) : cs::Cat(obeyed, " groups");
		cs::String line = kind == GodOrderKind::Release ? cs::Cat(who, obeyed == 1 ? " is" : " are", " released")
			: cs::Cat(who, ": ", Describe(world, Of(world, first)));
		world->Log(jd, cs::Cat("A voice moves the crews. ", line), WorldEventKind::Info, body);
		return refused.empty() ? line : cs::Cat(line, "  (", groups.Count() - obeyed, " refused: ", refused, ")");
	}

	int GodOrders::ChooseNext(const cs::Ref<World>& world, const cs::Ref<Ship>& ship, int here, double jd)
	{
		auto o = Of(world, ship);
		if (o == nullptr) return -1;
		int to = o->Mark != nullptr ? BodyOf(o->Mark) : o->Body;
		if (to < 0) to = here;
		if (Fights(ship))
		{
			auto w = cs::New<GroupOrder>();
			w->Kind = WarKind(o);
			w->Body = to;
			w->SinceJd = jd;
			world->War->Orders[ship] = w;
		}
		return to;
	}

	cs::Nullable<double> GodOrders::Dwell(const cs::Ref<World>& world, const cs::Ref<Ship>& ship)
	{
		auto o = Of(world, ship);
		if (o == nullptr) return std::nullopt;
		if (o->Mark != nullptr) return FollowDays;
		return ship->Orbit != nullptr && ship->Orbit->Body == o->Body ? WatchDays : SetOutDays;
	}

	void GodOrders::Advance(const cs::Ref<World>& world, double jd)
	{
		auto book = world->War->Directives;
		if (book == nullptr) return;
		for (int i = book->Orders.Count() - 1; i >= 0; i--)
		{
			auto o = book->Orders[i];
			auto s = o->Ship;
			bool attack = o->Kind == GodOrderKind::Attack;
			bool gone = !Flying(s) || s->IsEscort() || (o->Mark != nullptr && !Flying(o->Mark));
			// An attack is over when its mark is, or its port has fallen or changed sides.
			if (!gone && attack && s->Battle == nullptr)
				gone = o->Mark != nullptr ? !world->Diplomacy()->Hostile(s->Faction, o->Mark->Faction) : !EnemyPort(world, o->Body, s->Faction);
			if (gone)
			{
				book->Orders.RemoveAt(i);
				if (Flying(s) && !s->IsEscort()) world->Log(jd, cs::Cat("The ", s->Name, " has done what it was told"), WorldEventKind::Info, o->Body);
				continue;
			}
			if (!attack || o->Mark == nullptr || s->Battle != nullptr || s->Phase != ShipPhase::Parked || s == world->PilotedShip) continue;
			auto mark = o->Mark->Controller();
			if (mark->Battle != nullptr || (mark->Phase != ShipPhase::Parked && mark->Phase != ShipPhase::Queued) || BodyOf(mark) != BodyOf(s)) continue;
			auto band = SquadOrders::SquadOf(world, s);
			for (int k = band.Count() - 1; k >= 0; k--)
				if (band[k]->Leader != s) band.RemoveAt(k);
			band.Insert(0, s);
			world->War->StrikeAt(band, o->Mark, jd);
		}
	}

	cs::String GodOrders::Describe(const cs::Ref<World>& world, const cs::Ref<GodOrder>& o)
	{
		if (o == nullptr) return cs::String();
		cs::String at = o->Mark != nullptr ? cs::Cat("the ", o->Mark->Name) : BodyName(world, o->Body);
		switch (o->Kind)
		{
		case GodOrderKind::Move: return cs::Cat("going to ", at);
		case GodOrderKind::Attack: return cs::Cat("attacking ", at);
		case GodOrderKind::Defend: return cs::Cat("defending ", at);
		case GodOrderKind::Follow: return cs::Cat("following ", at);
		default: return cs::Cat("holding at ", at);
		}
	}

	// ================================================================ ObjectGraph registrations (docs/PERSISTENCE.md)

	SG_SERIALIZE(GodOrder, "SpaceGod.Core.GodOrder",
		SG_F(Ship), SG_F(Kind), SG_F(Body), SG_F(Mark), SG_F(SinceJd))

	SG_SERIALIZE(GodOrders, "SpaceGod.Core.GodOrders",
		SG_F(Orders))
}
