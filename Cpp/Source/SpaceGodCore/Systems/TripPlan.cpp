// Not a C# file (US-T1215): see Systems/TripPlan.h.

#include "Systems/TripPlan.h"

#include "Astro.h"
#include "BodyCatalog.h"
#include "BodyDefinition.h"
#include "Combat/CombatState.h"
#include "Combat/PilotFlight.h"
#include "Combat/SystemCruise.h"
#include "Combat/Towing.h"
#include "Economy/Settlement.h"
#include "Ephemeris.h"
#include "Fleet.h"
#include "Hyperlanes.h"
#include "Settings/GameSetting.h"
#include "Settings/Tuning.h"
#include "Ships.h"
#include "Systems/FtlNavigation.h"
#include "Systems/Galaxy.h"
#include "Systems/GateNetwork.h"
#include "Systems/GateTransit.h"
#include "Systems/HelmFtl.h"
#include "Systems/JumpGate.h"
#include "Systems/TravelCourse.h"
#include "World.h"

namespace SpaceGod::Core
{
	namespace
	{
		void AddCruise(TripReckoning& e, const cs::Ref<Ship>& ship, double km)
		{
			if (km <= 0) return;
			SystemCruise drive;
			drive.TopKmS = SystemCruise::TopSpeedFor(ship->MassTonnes() * Towing::LadenFactor(ship) / 1000) * Towing::Pace(ship);
			double seconds = SystemCruise::SpoolSecondsFor(HullDynamics::Of(ship->Combat->Spec).MassKt) + drive.EtaS(km);
			e.Days += seconds / Astro::SecondsPerDay;
			e.FuelTonnes += SystemCruise::PropellantFor(ship, km);
		}

		/// The planetary system on the lanes nearest a point, or -1.
		int LaneSystemNear(const cs::Ref<World>& world, DVec3 km, double jd)
		{
			int best = -1;
			double bestKm = cs::Double::PositiveInfinity;
			for (const auto& lane : world->Fleet->Lanes->Lanes)
			{
				if (lane == nullptr) continue;
				for (int end : { lane->A, lane->B })
				{
					double d = (world->Ephemeris->HelioAt(end, jd) - km).Length();
					if (d < bestKm) { bestKm = d; best = end; }
				}
			}
			return best;
		}

		/// The lanes across a system to a gate, or to a body; false when none run that way.
		bool AddLanes(TripReckoning& e, const cs::Ref<World>& world, const cs::Ref<Ship>& ship, DVec3 fromKm, DVec3 toKm, const cs::Ref<JumpGate>& gate, int body, double jd)
		{
			if (world == nullptr || world->Fleet == nullptr || world->Fleet->Lanes == nullptr) return false;
			auto lanes = world->Fleet->Lanes;
			cs::Ref<Lane> spur;
			if (gate != nullptr)
				for (const auto& s : lanes->GateSpurs)
					if (s != nullptr && s->Gate == gate) spur = s;
			if (gate != nullptr && spur == nullptr) return false;
			int from = LaneSystemNear(world, fromKm, jd), to = spur != nullptr ? spur->A : lanes->SystemOf(body);
			if (from < 0 || to < 0) return false;
			cs::List<LaneHop> route;
			if (from != to)
			{
				auto found = lanes->RouteFor(ship, from, to, jd);
				if (found == nullptr) return false;
				route.AddRange(*found);
			}
			if (spur != nullptr) route.Add(LaneHop(spur, spur->A, spur->B));
			if (route.Count() == 0) return false;
			AddCruise(e, ship, (lanes->RampHelio(route[0].Lane, route[0].From, jd) - fromKm).Length());
			for (const auto& h : route)
			{
				e.Days += lanes->RideDays(ship, h.Lane, lanes->LaneLengthKm(h.Lane, jd));
				e.Toll += world->LaneTollOf(ship);
				e.Lanes++;
			}
			const auto& last = route[route.Count() - 1];
			if (gate == nullptr) AddCruise(e, ship, (toKm - lanes->RampHelio(last.Lane, last.To, jd)).Length());
			return true;
		}

		void Cross(TripReckoning& e, TripWay way, const cs::Ref<World>& world, const cs::Ref<Ship>& ship, DVec3 fromKm, DVec3 toKm, const cs::Ref<JumpGate>& gate, int body, double jd)
		{
			if (way != TripWay::Lanes || !AddLanes(e, world, ship, fromKm, toKm, gate, body, jd)) AddCruise(e, ship, (toKm - fromKm).Length());
		}
	}

	const cs::Ref<RangeSetting>& TripPlan::ClimbS()
	{
		static const cs::Ref<RangeSetting> s = Tuning::Knob("trip", "climb", "Trip autopilot climb", 4, 0.5, 60, 0.5, " s",
			TuningScope::Simulation, "How quickly the trip autopilot takes your ship up clear of a world before the cruise drive can start.");
		return s;
	}

	const cs::Ref<RangeSetting>& TripPlan::Tries()
	{
		static const cs::Ref<RangeSetting> s = Tuning::Knob("trip", "tries", "Trip autopilot tries", 4, 1, 20, 1, "",
			TuningScope::Simulation, "How many times the trip autopilot takes up a leg that was broken off before it gives you the helm.");
		return s;
	}

	cs::String TripPlan::WayName(TripWay way)
	{
		switch (way)
		{
			case TripWay::Lanes: return "LANES";
			case TripWay::Ftl: return "FTL";
			default: return "CRUISE";
		}
	}

	TripReckoning TripPlan::Estimate(const cs::Ref<Galaxy>& galaxy, const cs::Ref<StarSystem>& here, const cs::Ref<Ship>& ship, DVec3 fromKm,
		const cs::Ref<StarSystem>& to, const cs::Ref<Settlement>& port, TripWay way, double jd)
	{
		TripReckoning e;
		if (galaxy == nullptr || here == nullptr || here->World == nullptr || to == nullptr || ship == nullptr || ship->Combat == nullptr)
		{
			e.Refusal = "nowhere to go";
			return e;
		}
		auto portKm = [&](DVec3 otherwise) { return port != nullptr && to->World != nullptr ? to->World->Ephemeris->HelioAt(port->Body, jd) : otherwise; };
		int body = port != nullptr ? port->Body : -1;
		if (to == here)
		{
			if (port == nullptr) { e.Refusal = "pick a port"; return e; }
			if (way == TripWay::Ftl) { e.Refusal = "it is in this system"; return e; }
			Cross(e, way, here->World, ship, fromKm, portKm(fromKm), nullptr, body, jd);
		}
		else if (way == TripWay::Ftl)
		{
			e.Refusal = HelmFtl::Refusal(ship);
			if (!e.Refusal.empty()) return e;
			auto root = here->World->Ephemeris->HelioAt(here->World->Catalog()->Root()->Index, jd);
			auto course = FtlCourse::Plot(galaxy, here, ship, fromKm - root, FtlTarget::OfStar(to), jd);
			if (!course->Flyable()) { e.Refusal = course->Refusal; return e; }
			e.Days += course->TotalDays();
			e.FuelTonnes += course->FuelTonnes();
			AddCruise(e, ship, HelmFtl::RimKm(to));
		}
		else
		{
			auto course = TravelCourse::Plan(galaxy->Network, here, to, ship->Faction, jd);
			if (course == nullptr) { e.Refusal = "no open way through the gates"; return e; }
			auto at = fromKm;
			for (const auto& gate : course->Gates())
			{
				Cross(e, way, gate->Home->World, ship, at, gate->PositionKm, gate, -1, jd);
				e.Days += gate->Link->TransitDays();
				e.Toll += GateTransit::Toll(gate, ship);
				e.Gates++;
				at = gate->ArrivalOffsetKm();
			}
			Cross(e, way, to->World, ship, at, portKm(DVec3::Zero), nullptr, body, jd);
		}
		if (way == TripWay::Lanes && e.Lanes == 0) e.Refusal = "no lane runs that way";
		else if (e.FuelTonnes > ship->Propellant())
			e.Refusal = cs::Cat("it takes ", cs::Fmt(e.FuelTonnes, "N0"), " t of propellant, and you have ", cs::Fmt(ship->Propellant(), "N0"), " t");
		return e;
	}
}
