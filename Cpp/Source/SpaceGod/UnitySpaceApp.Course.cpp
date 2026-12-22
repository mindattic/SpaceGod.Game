// Port of Unity.SpaceGod Runtime/UnitySpaceApp.Course.cs (US-T29): a plotted course over the gates, flown by the pilot
// or handed to the crew. Members are declared in UnitySpaceApp.Course.inl. A C# null string is the empty string here.

#include "UnitySpaceApp.h"

#include "Ephemeris.h"
#include "Fleet.h"
#include "Ships.h"
#include "SimClock.h"
#include "World.h"
#include "Systems/Galaxy.h"
#include "Systems/GateNetwork.h"
#include "Systems/InterstellarTraffic.h"
#include "Systems/JumpGate.h"
#include "Systems/TravelCourse.h"
#include "Systems/TripPlan.h"
#include "Astro.h"
#include "BodyCatalog.h"
#include "BodyDefinition.h"
#include "Economy/Economy.h"
#include "Economy/Propulsion.h"
#include "Economy/Settlement.h"
#include "Hyperlanes.h"
#include "Settings/GameSetting.h"
#include "Systems/FtlNavigation.h"
#include "Systems/HelmFtl.h"
#include "UnityCompat/UnityRuntime.h"
#include "Combat/Towing.h"

#include <cmath>

#include "Camera/SpaceCamera.h"
#include "Camera/StarTravel.h"

using namespace SpaceGod::Core;

namespace SpaceGod
{
	void UnitySpaceApp::PlotCourse(const cs::Ref<Core::StarSystem>& to)
	{
		if (to != nullptr && CoopSends("plot", to->Name)) return; // US-T44 (US-T43): the course is the shared helm's: into the frames
		auto ship = Piloted.Ship;
		if (ship == nullptr || to == nullptr) return;
		if (to == ActiveSystem) { Course = nullptr; return; }
		auto course = Core::TravelCourse::Plan(Galaxy->Network, ActiveSystem, to, ship->Faction, Clock->Jd);
		if (course == nullptr)
		{
			ShowToast(cs::Cat("No open way through the gates to ", to->Name));
			return;
		}
		Course = course;
		courseShip = ship;
		CourseByCrew = false;
		courseFollow = false;
		ShowToast(cs::Cat("Course plotted to ", cs::Strings::ToUpperInvariant(to->Name), ": ", course->Legs(), (course->Legs() == 1 ? " gate" : " gates"),
			", first ", cs::Strings::ToUpperInvariant(course->Next()->Name), "  (the autopilot button hands it to the crew)"));
	}

	bool UnitySpaceApp::EngageCourseAutopilot()
	{
		if (CoopSends("autopilot")) return true; // US-T44 (US-T43): into the frames (it hands the shared helm to the crew)
		if (Course == nullptr || Course->Done() || !IsPiloting() || Piloted.Ship != courseShip || CourseByCrew) return false;
		auto ship = courseShip;
		auto to = Course->Destination;
		ExitPiloting();
		if (!StartCrewCourse(ship, to, true))
		{
			ShowToast("The crew cannot take the course just now");
			Course = nullptr;
			return false;
		}
		return true;
	}

	bool UnitySpaceApp::StartCrewCourse(const cs::Ref<Core::Ship>& ship, const cs::Ref<Core::StarSystem>& to, bool followIn)
	{
		if (CoopSends("crew", cs::Cat(ship->Id, " ", followIn ? 1 : 0, " ", to->Name))) return true; // US-T44 (US-T43): into the frames (it sends the ship)
		bool follow = followIn && CoopActing(); // US-T44 (US-T43): another player's crew course: their view follows it, not this one
		auto course = Core::TravelCourse::Plan(Galaxy->Network, ActiveSystem, to, ship->Faction, Clock->Jd);
		if (course == nullptr || Galaxy->Traffic == nullptr || Galaxy->Traffic->SendPlotted(ship, ActiveSystem, to, Clock->Jd) == nullptr) return false;
		Course = course;
		courseShip = ship;
		CourseByCrew = true;
		courseFollow = follow;
		if (follow) FollowCourseShip(ship);
		ShowToast(cs::Cat("The ", ship->Name, " sets out for ", cs::Strings::ToUpperInvariant(to->Name), " by ", course->Legs(), (course->Legs() == 1 ? " gate" : " gates"),
			", first the ", cs::Strings::ToUpperInvariant(course->Next()->Name)));
		return true;
	}

	bool UnitySpaceApp::TrySendFollowedShip(const cs::Ref<Core::StarSystem>& to)
	{
		if (CoopExecuting()) return false; // US-T44 (US-T43): the asker's camera chose this (its "crew" entry), not this peer's
		if (SpaceCamera->Mode != Cameras::SpaceCamera::CameraMode::Focus || !SpaceCamera->FocusTarget.IsShip()) return false;
		auto ship = SpaceCamera->FocusTarget.Ship;
		// A house ship is the player's own money: sent through the gates by a stray click on the map it could be lost
		// and written off (U.SPC-T553), so the click only moves the view; the ship is sent from its helm or its orders.
		if (ship->Faction != nullptr && ship->Faction->IsHouse)
		{
			ShowToast(cs::Cat("The ", ship->Name, " is yours: give it orders, or take the helm, to send it. The view goes alone"));
			return false;
		}
		return StartCrewCourse(ship, to, true);
	}

	void UnitySpaceApp::FollowCourseShip(const cs::Ref<Core::Ship>& ship)
	{
		auto t = Target::OfShip(ship);
		Select(t);
		SpaceCamera->FocusOn(t, Cameras::SpaceCamera::DefaultFraming(t));
	}

	cs::Ref<Core::StarSystem> UnitySpaceApp::SystemHolding(const cs::Ref<Core::Ship>& ship)
	{
		for (const auto& s : Galaxy->Systems)
		{
			const auto& ships = s->World->Fleet->Ships();
			if (ship->Id >= 0 && ship->Id < ships.Count() && ships[ship->Id] == ship) return s;
		}
		return nullptr;
	}

	void UnitySpaceApp::EndCourse(const cs::String& toastIn)
	{
		cs::String toast = toastIn;
		Course = nullptr;
		courseShip = nullptr;
		CourseByCrew = false;
		courseFollow = false;
		if (!toast.empty()) ShowToast(toast);
	}

	void UnitySpaceApp::UpdateCourseShip()
	{
		if (!CourseByCrew || courseShip == nullptr) return;
		auto ship = courseShip;
		if (ship->Destroyed) { EndCourse(cs::Cat("The ", ship->Name, " was lost on the way to ", Course->Destination->Name)); return; }
		if (IsPiloting() && Piloted.Ship == ship) { EndCourse("Helm taken: the course is yours to fly"); return; }
		auto v = ship->Voyage;
		if (v != nullptr && v->Purpose == Core::VoyagePurpose::Plotted) Course->SyncTo(v->Leg);
		auto where = SystemHolding(ship);
		// Inside a gate: nothing to see until it comes out.
		if (where == nullptr) return;
		if (where != ActiveSystem && courseFollow && !Travel->Active && !CoopIsClient()) // US-T44 (US-T43): the host's view takes the party (its Activate goes out with its frame)
		{
			Activate(where);
			SetSystemVisible(true);
			FollowCourseShip(ship);
			ShowToast(cs::Cat("The ", ship->Name, " comes out in ", cs::Strings::ToUpperInvariant(where->Name),
				(Course->Next() != nullptr ? cs::Cat(", on to the ", cs::Strings::ToUpperInvariant(Course->Next()->Name)) : cs::String())));
		}
		else if (where == ActiveSystem && courseFollow && !Travel->Active &&
			(SpaceCamera->Mode != Cameras::SpaceCamera::CameraMode::Focus || !SpaceCamera->FocusTarget.IsShip() || SpaceCamera->FocusTarget.Ship != ship))
			courseFollow = false;
		if (v == nullptr || v->Purpose != Core::VoyagePurpose::Plotted)
			EndCourse(where == Course->Destination ? cs::Cat("The ", ship->Name, " has arrived at ", cs::Strings::ToUpperInvariant(where->Name)) : cs::String("The course was called off"));
	}

	void UnitySpaceApp::AdvanceCourse(const cs::Ref<Core::JumpGate>& gate, const cs::Ref<Core::Ship>& ship)
	{
		if (Course == nullptr || CourseByCrew) return;
		bool more = Course->Passed(gate, Galaxy->Network, ship->Faction, Clock->Jd);
		if (!more)
		{
			Course = nullptr;
			return;
		}
		ShowToast(cs::Cat("Next gate: ", cs::Strings::ToUpperInvariant(Course->Next()->Name), ", leg ", (Course->Taken() + 1), " of ", Course->Legs()));
	}

	cs::String UnitySpaceApp::CourseLine()
	{
		if (TripActive()) return TripLine();
		if (Course == nullptr) return LaneRouteLine(); // US-T258: else the lane route the system map plotted, if any
		if (CourseByCrew) return Course->Done() ? cs::String() : cs::Cat("AUTOPILOT  ", cs::Strings::ToUpperInvariant(courseShip->Name), "  ", cs::Strings::ToUpperInvariant(Course->Describe()));
		// Another hull's helm ends the course; a system the hull came to some other way (FTL) replans from there.
		if (!IsPiloting() || Piloted.Ship != courseShip) { Course = nullptr; return cs::String(); }
		if (Course->Done() || Course->Here() != ActiveSystem)
		{
			auto replanned = Course->Done() ? nullptr : Core::TravelCourse::Plan(Galaxy->Network, ActiveSystem, Course->Destination, courseShip->Faction, Clock->Jd);
			Course = replanned;
			if (Course == nullptr) return cs::String();
		}
		auto next = Course->Next();
		cs::String line = cs::Cat("COURSE  ", cs::Strings::ToUpperInvariant(Course->Describe()));
		if (next->Home == ActiveSystem)
		{
			auto at = Ephemeris()->Helio(pilotFrameBody) + pilotOffsetKm();
			line += cs::Cat("   ·   ", DistanceText((next->PositionKm - at).Length()), " TO GATE");
		}
		return line;
	}

	bool UnitySpaceApp::CourseAutopilotOffered()
	{
		return Course != nullptr && !CourseByCrew && !Course->Done() && IsPiloting() && Piloted.Ship == courseShip && !TripActive();
	}

	// ---------------------------------------------------------------- the whole trip (US-T1215)

	const TripReckoning& UnitySpaceApp::TripCost(const cs::Ref<StarSystem>& to, const cs::Ref<Settlement>& port, TripWay way)
	{
		TripQuote* quote = nullptr;
		for (auto& q : tripQuotes)
			if (q.To == to && q.Port == port && q.Way == way) quote = &q;
		if (quote == nullptr)
		{
			if (tripQuotes.Count() > 12) tripQuotes.Clear();
			TripQuote q;
			q.To = to;
			q.Port = port;
			q.Way = way;
			tripQuotes.Add(q);
			quote = &tripQuotes[tripQuotes.Count() - 1];
		}
		if (quote->Cost == nullptr || Time::unscaledTime - quote->At > 1)
		{
			quote->At = Time::unscaledTime;
			quote->Cost = cs::New<TripReckoning>(TripPlan::Estimate(Galaxy, ActiveSystem, Piloted.Ship, PlayerHelioKm(), to, port, way, Clock->Jd));
		}
		return *quote->Cost;
	}

	bool UnitySpaceApp::TripActive() const { return tripTo != nullptr && (InFtlCruise() || (IsPiloting() && Piloted.Ship == tripShip)); }

	void UnitySpaceApp::StartTrip(TripWay way, const cs::Ref<StarSystem>& to, const cs::Ref<Settlement>& port)
	{
		if (to == nullptr) return;
		if (CoopSends("trip", cs::Cat(static_cast<int>(way), " ", to->Name, "|", port != nullptr ? port->Name : cs::String()))) return;
		auto ship = Piloted.Ship;
		if (!IsPiloting() || ship == nullptr) { ShowToast("No trip: take a helm first"); return; }
		if (ship->Battle != nullptr || RidingLane()) { ShowToast(ship->Battle != nullptr ? "No trip: not in a fight" : "No trip from a lane: come off it first"); return; }
		if (port != nullptr && to == ActiveSystem && !Economy()->CanTrade(ship, port)) { ShowToast(cs::Cat("No trip: ", port->Name, " will not have you")); return; }
		auto cost = TripPlan::Estimate(Galaxy, ActiveSystem, ship, PlayerHelioKm(), to, port, way, Clock->Jd);
		if (!cost.Refusal.empty()) { ShowToast(cs::Cat("No trip: ", cost.Refusal)); return; }
		if (SystemCruiseActive()) DropSystemCruise(cs::String());
		// US-T1259: off the pad, out of the berth or the line for one first: a hull a port still holds is put back every frame.
		bool there = to == ActiveSystem && DockedAt != nullptr && (port == nullptr || port == DockedAt);
		if (!there)
		{
			if (DockedAt != nullptr) Undock(cs::Cat("Cast off from ", DockedAt->Name));
			if (dockApproachPort != port) StopDockApproach("the trip sets out");
			if (PendingDock != port) DropDockLine();
			DropLanding();
			DropBerthGuide();
			landingLeaving = berthLeaving = true;
		}
		ClearLaneRoute();
		tripTo = to;
		tripPort = port != nullptr ? port->Name : cs::String();
		tripWay = way;
		tripShip = ship;
		tripLeg = tripTryKey = cs::String();
		tripTries = 0;
		tripWait = 0;
		tripFtl = tripRode = tripDocking = false;
		tripLanesDone = nullptr;
		if (to != ActiveSystem && way != TripWay::Ftl) PlotCourse(to);
		else Course = nullptr;
		ShowToast(cs::Cat("TRIP: the autopilot takes you to ", port != nullptr ? port->Name : to->Name, ", ", FtlNavigation::Describe(cost.Days), ", ",
			cs::Fmt(cost.FuelTonnes, "N0"), " t of propellant", cost.Toll > 0 ? cs::Cat(", ", cs::Fmt(cost.Toll, "N0"), " cr in tolls") : cs::String(),
			"   (Shift+J or a flight key takes the helm back)"));
	}

	void UnitySpaceApp::TripFromWire(const cs::String& args)
	{
		auto space = args.find(' '), bar = args.find('|');
		if (space == cs::String::npos || bar == cs::String::npos) return;
		auto to = Galaxy->Find(args.substr(space + 1, bar - space - 1));
		if (to == nullptr) return;
		cs::String name = args.substr(bar + 1);
		cs::Ref<Settlement> port;
		if (to->World != nullptr && to->World->Economy != nullptr)
			for (const auto& s : to->World->Economy->Settlements)
				if (s->Name == name) port = s;
		int way = args[0] - '0';
		if (way >= 0 && way <= static_cast<int>(TripWay::Ftl)) StartTrip(static_cast<TripWay>(way), to, port);
	}

	void UnitySpaceApp::CancelTrip()
	{
		if (CoopSends("tripend")) return;
		if (!TripActive()) return;
		if (SystemCruiseActive()) DropSystemCruise(cs::String());
		if (FtlAutopilot->Active()) DisengageFtlAutopilot(cs::String());
		if (DockApproachActive()) StopDockApproach("the trip is called off");
		EndTrip("called off");
	}

	void UnitySpaceApp::EndTrip(const cs::String& why)
	{
		if (tripTo != nullptr && !why.empty()) ShowToast(cs::Cat("TRIP OVER: ", why, ". You have the helm"));
		tripTo = nullptr;
		tripShip = nullptr;
		tripLeg = cs::String();
		LaneRoute = nullptr;
		Course = nullptr;
	}

	cs::Ref<Settlement> UnitySpaceApp::TripPort()
	{
		cs::Ref<Settlement> open;
		double openKm = cs::Double::PositiveInfinity;
		auto me = PlayerHelioKm();
		for (const auto& s : Economy()->Settlements)
		{
			if (s->Fallen || !Economy()->CanTrade(tripShip, s)) continue;
			if (s->Name == tripPort) return s;
			double d = (Ephemeris()->Helio(s->Body) - me).Length();
			if (d < openKm) { openKm = d; open = s; }
		}
		return tripPort.empty() ? open : nullptr;
	}

	bool UnitySpaceApp::TripTry(const cs::String& key)
	{
		if (key != tripTryKey)
		{
			tripTryKey = key;
			tripTries = 0;
		}
		if (tripTries++ < cs::Math::Round(TripPlan::Tries()->Value))
		{
			tripWait = 2;
			return true;
		}
		EndTrip("the autopilot cannot make this leg");
		return false;
	}

	bool UnitySpaceApp::TripClimb(const cs::Ref<Ship>& ship, DVec3 toKm, float dt)
	{
		double radius = (*Catalog())[pilotFrameBody]->RadiusKm;
		auto at = pilotOffsetKm();
		double r = at.Length();
		if (radius <= 0 || r < 1e-6 || r > radius * 2) return false;
		auto out = at / r;
		auto way = (toKm - Ephemeris()->Helio(pilotFrameBody) - at).Normalized();
		// The world lies across the way when the line passes inside its well ahead of the hull.
		auto beside = at - way * DVec3::Dot(at, way);
		bool behind = DVec3::Dot(at, way) < 0 && beside.Length() < radius * 1.28;
		if (r >= radius * 1.28 && !behind) return false;
		auto goal = out;
		if (behind)
		{
			if (beside.Length() < 1e-3 * radius) beside = DVec3::Cross(way, std::abs(way.Z) < 0.9 ? DVec3::UnitZ : DVec3::UnitX);
			goal = beside.Normalized();
		}
		double share = 1 - std::exp(-dt / TripPlan::ClimbS()->Value);
		auto turned = out + (goal - out) * share;
		auto next = (turned.LengthSquared() > 1e-12 ? turned.Normalized() : goal) * (r + (cs::Math::Max(r, radius * 1.4) - r) * share);
		// What is left of the climb costs its escape speed, a share of it this frame.
		double left = 2 * cs::Math::Max(0.0, (*Catalog())[pilotFrameBody]->Gm) * cs::Math::Max(0.0, 1 / r - 1 / cs::Math::Max(r, radius * 1.4));
		if (left > 0)
			ship->SetPropellant(ship->Propellant() - Propulsion::PropellantFor(ship, std::sqrt(left) * share) * Towing::LadenFactor(ship) * Propulsion::HandBurn()->Value);
		SetpilotOffsetKm(next);
		SetpilotVelKmS(DVec3::Zero);
		tripLeg = cs::Cat("CLIMBING CLEAR OF ", cs::Strings::ToUpperInvariant((*Catalog())[pilotFrameBody]->Name));
		return true;
	}

	void UnitySpaceApp::UpdateTrip(const cs::Ref<Ship>& ship, float dt)
	{
		if (tripTo == nullptr) return;
		if (ship != tripShip) { EndTrip(cs::String()); return; }
		// Every co-op peer steps the trip itself: what it does is not sent.
		CoopShared([&] { StepTrip(ship, dt); });
	}

	void UnitySpaceApp::StepTrip(const cs::Ref<Ship>& ship, float dt)
	{
		if (ship->Battle != nullptr) { EndTrip("you are in a fight"); return; }
		if (Input.ToggleSystemCruise) { EndTrip("called off"); return; }
		if (SystemCruiseActive())
		{
			if (!cruiseAlign) EndTrip("a flight key was pressed");
			return;
		}
		if (DockApproachActive()) { tripLeg = "DOCKING"; return; }
		if (FtlAutopilot->Active() || Ftl->Stage == FtlStage::Spooling) { tripLeg = "TO THE RIM, THEN FTL"; return; }

		bool arrived = ActiveSystem == tripTo;
		auto me = PlayerHelioKm();
		cs::Ref<Settlement> port;
		cs::Ref<JumpGate> gate;
		if (arrived)
		{
			port = TripPort();
			if (port == nullptr) { EndTrip(tripPort.empty() ? cs::String("no port here will have you") : cs::Cat(tripPort, " will not have you")); return; }
			if (DockedAt == port) { EndTrip(cs::String()); return; }
			if (PendingDock == port) { tripLeg = "HOLDING FOR A BERTH"; return; } // US-T1259: UpdateDocking takes it in as one frees
			if (tripDocking) { EndTrip("the docking approach was broken off"); return; }
		}
		if (DockedAt != nullptr) Undock(cs::Cat("Cast off from ", DockedAt->Name));
		if ((tripWait -= dt) > 0) return;

		if (!arrived && tripWay == TripWay::Ftl)
		{
			if (tripFtl) { EndTrip("the FTL autopilot let go"); return; }
			tripFtl = true;
			if (!PlotFtlCourse(FtlTarget::OfStar(tripTo), true) || !EngageFtlAutopilot()) EndTrip("no FTL course can be flown from here");
			return;
		}
		if (!arrived)
		{
			if (Course == nullptr || Course->Done() || Course->Here() != ActiveSystem) Course = TravelCourse::Plan(Galaxy->Network, ActiveSystem, tripTo, ship->Faction, Clock->Jd);
			if (Course == nullptr) { EndTrip("no open way on through the gates"); return; }
			courseShip = ship;
			CourseByCrew = false;
			gate = Course->Next();
			if (ActiveSystem->GateInRange(me) == gate)
			{
				if (!TripTry(cs::Cat("gate ", gate->Name))) return;
				Input.ActivateGate = true;
				return;
			}
		}

		// The lanes across this system, ridden once: thrown out of one, the cruise drive goes the rest of the way.
		if (tripWay == TripWay::Lanes && tripLanesDone != ActiveSystem)
		{
			if (tripRode)
			{
				tripRode = false;
				tripLanesDone = ActiveSystem;
				LaneRoute = nullptr;
				return;
			}
			auto lanes = Fleet()->Lanes;
			auto route = LaneRouteTo(port != nullptr && lanes != nullptr ? lanes->SystemOf(port->Body) : -1, gate);
			if (route == nullptr)
			{
				tripLanesDone = ActiveSystem;
				return;
			}
			LaneRoute = route;
			LaneRouteName = port != nullptr ? port->Name : gate->Name;
			laneRouteShip = ship;
			auto hop = (*route)[0];
			auto ramp = lanes->RampHelio(hop.Lane, hop.From, Clock->Jd);
			if ((ramp - me).Length() <= lanes->RampRadiusKm(hop.From))
			{
				tripRode = true;
				insideRampGate = true;
				Fleet()->JoinLane(ship, hop, me, Clock->Jd);
				BeginRide(ship, true);
				ShowToast(cs::Cat("Into the ", hop.Lane->Name, hop.Lane->IsGateSpur() ? " spur" : " lane", LaneTollText(ship)));
				return;
			}
			if (TripClimb(ship, ramp, dt)) return;
			if (!TripTry(cs::Cat("ramp ", hop.Lane->Name))) return;
			tripLeg = cs::Cat("CRUISE TO THE ", cs::Strings::ToUpperInvariant(hop.Lane->Name), " RAMP");
			CruiseToRamp(hop);
			return;
		}

		if (port != nullptr && NearPort(port))
		{
			tripDocking = StartDockApproach(port);
			if (!tripDocking && DockedAt != port) EndTrip(cs::Cat("no docking approach to ", port->Name));
			return;
		}
		auto goal = port != nullptr ? Ephemeris()->Helio(port->Body) : gate->PositionKm;
		if (TripClimb(ship, goal, dt)) return;
		cs::String name = port != nullptr ? port->Name : gate->Name;
		if (!TripTry(cs::Cat("cruise ", name))) return;
		tripLeg = cs::Cat("CRUISE TO ", cs::Strings::ToUpperInvariant(name));
		if (port != nullptr) CruiseTo(Target::OfBody(port->Body));
		else CruiseToGate(gate);
	}

	cs::String UnitySpaceApp::TripLine()
	{
		cs::String line = cs::Cat("TRIP TO ", cs::Strings::ToUpperInvariant(tripPort.empty() ? tripTo->Name : tripPort), " BY ", TripPlan::WayName(tripWay));
		if (!tripLeg.empty()) line += cs::Cat("   ·   ", tripLeg);
		if (Course != nullptr && !Course->Done()) line += cs::Cat("   ·   ", cs::Strings::ToUpperInvariant(Course->Describe()));
		return line;
	}
}
