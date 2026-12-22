// US-T1220: the god's acts on a ship (see Embodiment/GodActs.h).

#include "Embodiment/GodActs.h"

#include "Combat/Battle.h"
#include "Combat/Collisions.h"
#include "Combat/CombatSpecs.h"
#include "Combat/CombatState.h"
#include "Combat/War.h"
#include "Economy/Holdings.h"
#include "Embodiment/Influence.h"
#include "Embodiment/ShipHelm.h"
#include "Fleet.h"
#include "Settings/GameSetting.h"
#include "Settings/Tuning.h"
#include "Ships.h"
#include "World.h"

namespace SpaceGod::Core
{
	const char* ToString(GodActKind v)
	{
		switch (v)
		{
		case GodActKind::Mend: return "Mend";
		case GodActKind::Shield: return "Shield";
		case GodActKind::Silence: return "Silence";
		case GodActKind::Strike: return "Strike";
		}
		return "?";
	}

	namespace
	{
		// Where a strike lands: on the hull's back, in ship lengths; and how far off in lengths its bolt is seen to start.
		constexpr double StruckAt = 0.1, BoltFrom = 6;

		cs::Ref<RangeSetting> ActKnob(const char* id, const char* label, double value, double min, double max, double step, const char* unit, const char* about)
		{
			return Tuning::Knob("godActs", id, label, value, min, max, step, unit, TuningScope::Simulation, about);
		}

		cs::Ref<BattleUnit> UnitOf(const cs::Ref<Ship>& ship) { return ship->Battle != nullptr ? ship->Battle->UnitOf(ship) : nullptr; }

		bool Whole(const cs::Ref<ShipCombat>& c)
		{
			if (c->HullFraction() < 0.999) return false;
			for (const auto& s : c->Subsystems)
				if (s->Health() < 0.999) return false;
			return true;
		}

		cs::String Done(GodActKind kind)
		{
			return kind == GodActKind::Mend ? "Mended" : kind == GodActKind::Shield ? "Shielded" : kind == GodActKind::Silence ? "Silenced" : "Struck";
		}
	}

	const cs::Ref<RangeSetting>& GodActs::PowerPerLevel()
	{
		static const cs::Ref<RangeSetting> s = ActKnob("powerPerLevel", "Power per Influence level", 20, 0, 200, 1, "", "The power the god holds for acts on ships, for each level of Influence.");
		return s;
	}
	const cs::Ref<RangeSetting>& GodActs::RecoverDays()
	{
		static const cs::Ref<RangeSetting> s = ActKnob("recoverDays", "Power comes back in", 2, 0.1, 60, 0.1, "days", "How long all of the god's power takes to come back once spent.");
		return s;
	}
	const cs::Ref<RangeSetting>& GodActs::MendCost()
	{
		static const cs::Ref<RangeSetting> s = ActKnob("mendCost", "Mend: power", 8, 0, 100, 1, "", "What mending a ship spends, for each step of its hull's size (1 for a fighter, 7 for a gate breaker).");
		return s;
	}
	const cs::Ref<RangeSetting>& GodActs::ShieldCost()
	{
		static const cs::Ref<RangeSetting> s = ActKnob("shieldCost", "Shield: power", 6, 0, 100, 1, "", "What shielding a ship spends, for each step of its hull's size.");
		return s;
	}
	const cs::Ref<RangeSetting>& GodActs::SilenceCost()
	{
		static const cs::Ref<RangeSetting> s = ActKnob("silenceCost", "Silence: power", 10, 0, 100, 1, "", "What silencing a ship spends, for each step of its hull's size.");
		return s;
	}
	const cs::Ref<RangeSetting>& GodActs::StrikeCost()
	{
		static const cs::Ref<RangeSetting> s = ActKnob("strikeCost", "Strike: power", 15, 0, 100, 1, "", "What striking a ship spends, for each step of its hull's size.");
		return s;
	}
	const cs::Ref<RangeSetting>& GodActs::MendShare()
	{
		static const cs::Ref<RangeSetting> s = ActKnob("mendShare", "Mend: share of the hull", 0.5, 0.05, 1, 0.05, "", "How much of a whole hull one mending puts back.");
		return s;
	}
	const cs::Ref<RangeSetting>& GodActs::ShieldFactor()
	{
		static const cs::Ref<RangeSetting> s = ActKnob("shieldFactor", "Shield: strength", 3, 1, 10, 0.5, "x", "How strong a god's shield starts, against the ship's own at full.");
		return s;
	}
	const cs::Ref<RangeSetting>& GodActs::SilenceSeconds()
	{
		static const cs::Ref<RangeSetting> s = ActKnob("silenceSeconds", "Silence in a fight", 20, 1, 300, 1, "s", "How long a silenced ship's drives and guns are out in a fight.");
		return s;
	}
	const cs::Ref<RangeSetting>& GodActs::SilenceHours()
	{
		static const cs::Ref<RangeSetting> s = ActKnob("silenceHours", "Silence in port", 12, 1, 240, 1, "h", "How long a silenced ship lying in orbit stays there.");
		return s;
	}
	const cs::Ref<RangeSetting>& GodActs::StrikeShare()
	{
		static const cs::Ref<RangeSetting> s = ActKnob("strikeShare", "Strike: share of the hull", 0.4, 0.05, 2, 0.05, "", "How hard a strike hits, against the ship's whole hull. Shields soak what they can of it.");
		return s;
	}

	double GodActs::Most(const cs::Ref<World>& world)
	{
		auto influence = SpaceGodInfluence::Find(world);
		return PowerPerLevel()->Value * (influence != nullptr ? influence->Level() : 1);
	}

	double GodActs::Power(const cs::Ref<World>& world, double jd)
	{
		double most = Most(world);
		auto influence = SpaceGodInfluence::Find(world);
		if (influence == nullptr || influence->PowerSpent <= 0) return most;
		// Never more than was spent comes back, and a clock wound back gives nothing.
		double back = most * cs::Math::Max(0.0, jd - influence->PowerSpentJd) / RecoverDays()->Value;
		return cs::Math::Max(0.0, most - cs::Math::Max(0.0, influence->PowerSpent - back));
	}

	double GodActs::Cost(const cs::Ref<World>& world, const cs::Ref<Ship>& ship, GodActKind kind)
	{
		cs::String why;
		double step = kind == GodActKind::Mend ? MendCost()->Value : kind == GodActKind::Shield ? ShieldCost()->Value
			: kind == GodActKind::Silence ? SilenceCost()->Value : StrikeCost()->Value;
		return step * SpaceGodInfluence::NeededForShip(world, ship, why);
	}

	bool GodActs::May(const cs::Ref<World>& world, const cs::Ref<Ship>& ship, GodActKind kind, double jd, cs::String& why)
	{
		why = cs::String();
		if (world == nullptr || world->War == nullptr || ship == nullptr || ship->Destroyed || ship->GateDeparted || ship->Combat == nullptr)
		{
			why = "there is nothing there to touch";
			return false;
		}
		if (ship->Derelict) { why = cs::Cat("the ", ship->Name, " is a hulk"); return false; }
		auto unit = UnitOf(ship);
		if (ship->Battle != nullptr && (unit == nullptr || !unit->Present())) { why = cs::Cat("the ", ship->Name, " is leaving the fight"); return false; }
		auto influence = SpaceGodInfluence::Find(world);
		bool waived = influence != nullptr && influence->Waived;
		if (!waived && !(world->Holdings != nullptr && world->Holdings->Owns(ship)))
		{
			cs::String what;
			int need = SpaceGodInfluence::NeededForShip(world, ship, what);
			if ((influence != nullptr ? influence->Level() : 1) < need) { why = cs::Cat("the ", ship->Name, " asks for Influence ", need); return false; }
		}
		switch (kind)
		{
		case GodActKind::Mend:
			if (Whole(ship->Combat)) { why = cs::Cat("the ", ship->Name, " is whole"); return false; }
			break;
		case GodActKind::Shield:
			if (!ship->Combat->HasShieldGenerator()) { why = cs::Cat("the ", ship->Name, " has no working shield emitter"); return false; }
			break;
		case GodActKind::Silence:
			if (unit != nullptr) break;
			if (ship == world->PilotedShip) { why = cs::Cat("the ", ship->Name, " is in a pilot's hands"); return false; }
			if (ship->Controller()->Phase != ShipPhase::Parked) { why = cs::Cat("the ", ship->Name, " is under way: silence takes it in a fight or in orbit"); return false; }
			break;
		case GodActKind::Strike:
			if (unit != nullptr) break;
			if (ship == world->PilotedShip) { why = cs::Cat("the ", ship->Name, " is in a pilot's hands"); return false; }
			if (ship->Planetside()) { why = cs::Cat("the ", ship->Name, " is down at a port"); return false; }
			break;
		}
		if (!waived && Cost(world, ship, kind) > Power(world, jd) + 1e-9)
		{
			why = cs::Cat("that takes ", cs::Fmt(Cost(world, ship, kind), "0"), " power, and there is ", cs::Fmt(Power(world, jd), "0"));
			return false;
		}
		return true;
	}

	cs::String GodActs::Do(const cs::Ref<World>& world, const cs::List<cs::Ref<Ship>>& ships, GodActKind kind, double jd)
	{
		cs::List<cs::String> done;
		cs::String refused;
		for (const auto& ship : ships)
		{
			cs::String why;
			if (!May(world, ship, kind, jd, why))
			{
				if (refused.empty()) refused = why;
				continue;
			}
			auto influence = SpaceGodInfluence::Of(world);
			if (influence != nullptr && !influence->Waived)
			{
				influence->PowerSpent = Most(world) - Power(world, jd) + Cost(world, ship, kind);
				influence->PowerSpentJd = jd;
			}
			auto c = ship->Combat;
			auto battle = ship->Battle;
			auto unit = UnitOf(ship);
			done.Add(ship->Name);
			switch (kind)
			{
			case GodActKind::Mend:
				c->Repair(MendShare()->Value);
				break;
			case GodActKind::Shield:
				for (const auto& s : c->Subsystems)
					if (s->Kind() == SubsystemKind::ShieldGenerator && !s->Destroyed()) s->Shield = cs::Math::Max(s->Shield, s->MaxShield * ShieldFactor()->Value);
				if (unit != nullptr) battle->Emit(FxKind::ShieldHit, unit->Pos, unit->Pos, unit->LengthKm, unit->Side, unit, -1);
				break;
			case GodActKind::Silence:
				if (unit != nullptr)
				{
					unit->Stunned = cs::Math::Max(unit->Stunned, SilenceSeconds()->Value);
					battle->Emit(FxKind::EmpBurst, unit->Pos, unit->Pos, unit->LengthKm, unit->Side, nullptr, -1);
				}
				else
				{
					// Its group waits with it: escorts keep their leader's schedule.
					auto lead = ship->Controller();
					lead->PhaseEndJd = cs::Math::Max(lead->PhaseEndJd, jd + SilenceHours()->Value / 24);
				}
				break;
			case GodActKind::Strike:
			{
				double hp = c->Spec->Hull * StrikeShare()->Value;
				if (unit != nullptr)
				{
					auto at = unit->Pos + DVec3::UnitZ * (unit->LengthKm * StruckAt);
					battle->Emit(FxKind::TachyonLance, at + DVec3::UnitZ * (unit->LengthKm * BoltFrom), at, hp, unit->Side, unit, -1);
					battle->ApplyImpact(unit, at, hp);
					break;
				}
				Collisions::ApplyDamage(c, DVec3(0, StruckAt, 0), hp);
				if (c->Hull > 0) break;
				c->Hull = 0;
				auto [body, offsetKm] = ShipHelm::FrameOf(world, ship, jd);
				world->War->LoseOutsideBattle(ship, body, offsetKm, jd, cs::Cat("The ", ship->Name, " is broken by a blow nobody saw coming"));
				break;
			}
			}
		}
		if (done.Count() == 0) return cs::Cat("The god's hand is stayed: ", refused.empty() ? cs::String("nothing is selected") : refused);
		cs::String line = done.Count() == 1 ? cs::Cat(Done(kind), " the ", done[0]) : cs::Cat(Done(kind), " ", done.Count(), " ships");
		if (kind == GodActKind::Strike && done.Count() == 1 && ships.Count() == 1 && ships[0]->Destroyed) line = cs::Cat(line, ": it is gone");
		return refused.empty() ? line : cs::Cat(line, "; the rest not: ", refused);
	}
}
