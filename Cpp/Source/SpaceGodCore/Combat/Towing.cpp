// Not a C# file (US-T1214): see Combat/Towing.h.

#include "Combat/Towing.h"

#include "Combat/Boarding.h"
#include "Combat/CargoPods.h"
#include "Combat/CombatSpecs.h"
#include "Combat/CombatState.h"
#include "Combat/Diplomacy.h"
#include "Combat/War.h"
#include "Economy/Economy.h"
#include "Economy/Propulsion.h"
#include "Economy/Settlement.h"
#include "Fleet.h"
#include "Settings/GameSetting.h"
#include "Settings/Tuning.h"
#include "Ships.h"
#include "World.h"

namespace SpaceGod::Core
{
	const cs::Ref<RangeSetting>& Towing::RatingMultiple()
	{
		static const cs::Ref<RangeSetting> s = Tuning::Knob("tow", "rating", "Towing limit", 50, 1, 500, 1, "x",
			TuningScope::Simulation, "The heaviest hull a tractor beam tows, times its rated load of cargo.");
		return s;
	}

	const cs::Ref<RangeSetting>& Towing::GapKm()
	{
		static const cs::Ref<RangeSetting> s = Tuning::Knob("tow", "gap", "Towing gap", 0.3, 0.05, 5, 0.05, " km",
			TuningScope::Simulation, "The space kept between your ship and a hull in tow.");
		return s;
	}

	const cs::Ref<RangeSetting>& Towing::SettleS()
	{
		static const cs::Ref<RangeSetting> s = Tuning::Knob("tow", "settle", "Towing slack", 3, 0.5, 30, 0.5, " s",
			TuningScope::Simulation, "How slowly a hull in tow swings into line behind your ship.");
		return s;
	}

	const cs::Ref<RangeSetting>& Towing::HandoverKm()
	{
		static const cs::Ref<RangeSetting> s = Tuning::Knob("tow", "handover", "Tow handover range", 25, 1, 500, 1, " km",
			TuningScope::Simulation, "How near a shipyard you have to bring a hull in tow for its tugs to take it.");
		return s;
	}

	const cs::Ref<RangeSetting>& Towing::SalvageShare()
	{
		static const cs::Ref<RangeSetting> s = Tuning::Knob("tow", "salvageShare", "Salvage pay for a hull", 0.2, 0, 1, 0.01, "",
			TuningScope::Simulation, "What a yard pays for a derelict towed in, as a share of its price new, by how much of it is left.");
		return s;
	}

	const cs::Ref<RangeSetting>& Towing::RescueShare()
	{
		static const cs::Ref<RangeSetting> s = Tuning::Knob("tow", "rescueShare", "Rescue pay for a hull", 0.05, 0, 1, 0.01, "",
			TuningScope::Simulation, "What its owners pay for a crippled ship towed to a yard, as a share of its price new.");
		return s;
	}

	double Towing::LimitTonnes(ShipClass c) { return TractorSpec::Of(c).RatedTonnes * RatingMultiple()->Value; }

	bool Towing::Needs(const cs::Ref<World>& world, const cs::Ref<Ship>& tug, const cs::Ref<Ship>& hull)
	{
		if (world == nullptr || tug == nullptr || hull == nullptr || hull == tug || hull->Spec == nullptr) return false;
		if (hull->Destroyed || hull->GateDeparted || hull->Battle != nullptr || hull->Phase != ShipPhase::Parked || hull->Orbit == nullptr) return false;
		if (hull->Derelict) return true;
		if (hull->Combat == nullptr || hull->Faction == nullptr || world->Diplomacy()->Hostile(tug->Faction, hull->Faction)) return false;
		return hull->OutOfPropellant || hull->Combat->Disabled();
	}

	bool Towing::CanTow(const cs::Ref<World>& world, const cs::Ref<Ship>& tug, const cs::Ref<Ship>& hull, cs::String& why)
	{
		why = cs::String();
		if (!Needs(world, tug, hull)) why = "it needs no tow";
		else if (tug->Battle != nullptr) why = "not in a fight";
		else if (hull->IsEscort()) why = "its flagship is standing by it";
		else if (hull->Derelict && hull->Combat != nullptr && hull->Combat->Interior->Marines() > 0.5) why = "raiders still hold it: latch on and clear them out first";
		else if (hull->MassTonnes() > LimitTonnes(tug->Spec->Class))
			why = cs::Cat("it masses ", cs::Fmt(hull->MassTonnes(), "N0"), " t, and this beam tows ", cs::Fmt(LimitTonnes(tug->Spec->Class), "N0"), " t");
		return why.empty();
	}

	double Towing::Pace(const cs::Ref<Ship>& tug)
	{
		if (tug == nullptr || tug->HullInTow == nullptr || tug->Spec == nullptr) return 1;
		return 1 / (1 + tug->HullInTow->MassTonnes() / cs::Math::Max(1.0, LimitTonnes(tug->Spec->Class)));
	}

	double Towing::LadenFactor(const cs::Ref<Ship>& tug)
	{
		if (tug == nullptr || tug->HullInTow == nullptr) return 1;
		return 1 + tug->HullInTow->MassTonnes() / cs::Math::Max(1.0, tug->MassTonnes());
	}

	void Towing::Hitch(const cs::Ref<World>& world, const cs::Ref<Ship>& tug, const cs::Ref<Ship>& hull)
	{
		// A flagship's wing goes on under its next: it does not follow the tow.
		if (!hull->Derelict && world->War != nullptr) world->War->HandOverCommand(hull);
		tug->HullInTow = hull;
	}

	DVec3 Towing::Trail(const cs::Ref<Ship>& tug, DVec3 relKm, DVec3 forward, double dt)
	{
		auto hull = tug->HullInTow;
		if (hull == nullptr || forward.LengthSquared() < 1e-12) return relKm;
		auto goal = forward.Normalized() * -(0.5 * (tug->LengthKm() + hull->LengthKm()) + GapKm()->Value);
		return goal + (relKm - goal) * std::exp(-cs::Math::Max(0.0, dt) / SettleS()->Value);
	}

	void Towing::LetGo(const cs::Ref<World>& world, const cs::Ref<Ship>& tug, double jd)
	{
		if (tug == nullptr || tug->HullInTow == nullptr) return;
		auto hull = tug->HullInTow;
		tug->HullInTow = nullptr;
		if (world == nullptr || hull->Destroyed || hull->Derelict || hull->Battle != nullptr) return;
		if (hull->OutOfPropellant)
		{
			// The tanker it called is still on its way.
			hull->PhaseEndJd = cs::Math::Max(jd, hull->OutOfPropellantSinceJd) + Propulsion::TankerDays;
			return;
		}
		if (world->War == nullptr || !world->War->RejoinBand(hull, jd)) world->Fleet->ScheduleNext(hull, jd);
	}

	double Towing::PayFor(const cs::Ref<World>& world, const cs::Ref<Ship>& tug, const cs::Ref<Settlement>& yard)
	{
		auto hull = tug != nullptr ? tug->HullInTow : nullptr;
		if (hull == nullptr || yard == nullptr) return 0;
		auto payer = hull->Derelict ? yard->Owner : hull->Faction;
		// Your own hull brought home is worth the hull, not a fee to yourself.
		if (payer == nullptr || payer == world->PlayerPurse(tug)) return 0;
		double price = Economy::HullPrice(hull->Spec->Class);
		double pay = hull->Derelict
			? price * SalvageShare()->Value * (hull->Combat != nullptr ? hull->Combat->HullFraction() : 1)
			: price * RescueShare()->Value;
		return cs::Math::Min(pay, cs::Math::Max(0.0, payer->Treasury));
	}

	TowDelivery Towing::Deliver(const cs::Ref<World>& world, const cs::Ref<Ship>& tug, const cs::Ref<Settlement>& yard, double jd)
	{
		TowDelivery r;
		auto hull = tug != nullptr ? tug->HullInTow : nullptr;
		if (hull == nullptr || yard == nullptr) return r;
		r.Paid = PayFor(world, tug, yard);
		r.Salvaged = hull->Derelict;
		if (r.Paid > 0)
		{
			(r.Salvaged ? yard->Owner : hull->Faction)->Treasury -= r.Paid;
			world->PayPlayer(tug, r.Paid);
		}
		if (r.Salvaged)
		{
			// As a company's hull goes to the breakers (Companies::Scrap): no wreck.
			tug->HullInTow = nullptr;
			hull->Scrapped = true;
			hull->Destroyed = true;
			hull->GateDeparted = true;
		}
		else
		{
			hull->Combat->Repair(1);
			hull->SetPropellant(hull->PropellantCapacity());
			hull->OutOfPropellant = false;
			LetGo(world, tug, jd);
		}
		world->Log(jd, cs::Cat("The ", tug->Name, " tows the ", hull->Name, " in to ", yard->Name, r.Salvaged ? " for the breakers" : " for repairs"),
			WorldEventKind::Economy, yard->Body);
		return r;
	}
}
