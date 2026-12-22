// US-T1229: flying a ship into its berth (see UnitySpaceApp.Berth.inl).

#include "UnitySpaceApp.h"

#include "Astro.h"
#include "Combat/PilotFlight.h"
#include "Economy/Economy.h"
#include "Economy/Settlement.h"
#include "Infrastructure/BerthGuide.h"
#include "Infrastructure/Infrastructure.h"
#include "OrbitalElements.h"
#include "ScaleModel.h"
#include "Settings/GameSetting.h"
#include "Ships.h"
#include "SimClock.h"
#include "Views/StructureViews.h"
#include "World.h"

using namespace SpaceGod::Core;

namespace SpaceGod
{
	namespace
	{
		DVec3 SceneAxis(Vector3 v) { return DVec3(v.x, v.y, v.z).SwapYZ().Normalized(); }
	}

	void UnitySpaceApp::DropBerthGuide()
	{
		if (berthHaulShip != nullptr && !DockApproachActive() && World()->Infrastructure != nullptr) World()->Infrastructure->ReleaseBerth(berthHaulShip);
		berthHaulShip = nullptr;
		berthStation = nullptr;
		berthSlot = -1;
		berthHaul = -1;
		berthInLane = false;
		BerthLine = cs::String();
		BerthGates.Clear();
	}

	cs::Ref<OrbitalStructure> UnitySpaceApp::BerthStationNear(const cs::Ref<Ship>& ship, double reachKm)
	{
		cs::Ref<OrbitalStructure> best;
		// US-T1230: coming down to a pad, a station passing further off than it does not take the ship.
		double bestKm = landingPort.Settlement != nullptr ? cs::Math::Min(reachKm, (landingPadKm - pilotOffsetKm()).Length()) : reachKm;
		for (const auto& st : World()->Infrastructure->Structures)
		{
			if (st->Body != pilotFrameBody || st->AtLagrange() || st->Orbit == nullptr || st->Fighting || st->BerthCount() <= 0) continue;
			auto port = st->Settlement;
			if (port == nullptr || port->Fallen || !port->Discovered()) continue;
			double km = (st->OffsetAt(Clock->Jd) - pilotOffsetKm()).Length();
			if (km >= bestKm || !Economy()->CanTrade(ship, port)) continue;
			best = st;
			bestKm = km;
		}
		return best;
	}

	int UnitySpaceApp::NearestBerth(const cs::Ref<Ship>& ship)
	{
		int best = -1;
		double bestD = cs::Double::MaxValue;
		auto here = PilotedScene();
		for (int i = 0; i < berthStation->BerthCount(); i++)
		{
			if (i < berthStation->Berthed.Count() && berthStation->Berthed[i] != nullptr && berthStation->Berthed[i] != ship) continue;
			DVec3 scene;
			Quaternion turn;
			if (!Structures->BerthPose(berthStation, i, DockLength(ship), scene, turn)) continue;
			double d = (scene - here).Length();
			// The one it is lined up on keeps it unless another is plainly nearer.
			if (i == berthSlot) d *= 0.7;
			if (d < bestD) { bestD = d; best = i; }
		}
		return best;
	}

	bool UnitySpaceApp::StepBerthGuide(const cs::Ref<Ship>& ship, float dt)
	{
		if (berthFrame != helmSteps - 1) DropBerthGuide();
		berthFrame = helmSteps;
		if (DockedAt != nullptr || DockApproachActive()) // US-T1212: the port flies it in
		{
			DropBerthGuide();
			berthLeaving = true;
			return false;
		}
		double reach = BerthGuide::GuideKm()->Value;
		if (reach <= 0 || ship == nullptr || ship->Battle != nullptr || Structures == nullptr || World()->Infrastructure == nullptr || SystemCruiseActive() || pilotCruise().Active()
			|| PendingDock != nullptr || Salvage != nullptr)
		{
			DropBerthGuide();
			return false;
		}
		HelmScale atHelm(*this); // US-T1263
		double jd = Clock->Jd;
		if (berthStation != nullptr && (berthStation->Body != pilotFrameBody || berthStation->Fighting || berthStation->BerthCount() <= 0
			|| (berthStation->OffsetAt(jd) - pilotOffsetKm()).Length() > reach * BerthGuide::LetGo + 200)) DropBerthGuide();
		if (berthStation == nullptr)
		{
			auto st = BerthStationNear(ship, reach);
			if (st == nullptr) { berthLeaving = false; return false; }
			berthStation = st;
			berthStationKm = st->OffsetAt(jd);
			berthPickIn = 0;
			// Already keeping up with it (cast off from a berth): from here its speed is its speed against the station.
			const double step = 30.0 / 86400.0;
			auto with = (st->OffsetAt(jd + step) - st->OffsetAt(jd - step)) / 60.0;
			if ((pilotVelKmS() - with).Length() < pilotVelKmS().Length()) SetpilotVelKmS(pilotVelKmS() - with);
		}
		// Carried along with the station.
		auto now = berthStation->OffsetAt(jd);
		SetpilotOffsetKm(pilotOffsetKm() + (now - berthStationKm));
		berthStationKm = now;
		if ((now - pilotOffsetKm()).Length() > reach * BerthGuide::LetGo)
		{
			DropBerthGuide();
			berthLeaving = false;
			return false;
		}

		berthPickIn -= dt;
		if (!BerthHauling() && (berthSlot < 0 || berthPickIn <= 0))
		{
			berthSlot = NearestBerth(ship);
			berthPickIn = 1;
		}
		BerthGates.Clear();
		DVec3 slot;
		Quaternion turn;
		if (berthSlot < 0 || !Structures->BerthPose(berthStation, berthSlot, DockLength(ship), slot, turn))
		{
			BerthLine = cs::Cat(berthStation->Name, "   every berth is taken: hold here");
			return true;
		}
		// Measured where the hull and the station are drawn, in the ship scale's own km, so it reads true at either scale.
		double unit = cs::Math::Max(Scale()->ShipLength(1.0), 1e-18);
		auto way = turn * Vector3::forward();
		auto in = SceneAxis(way);
		auto rel = ((PilotedScene() - slot) / unit).SwapYZ();

		if (BerthHauling())
		{
			berthHaul += dt;
			double s = Astro::SmoothStep(0, 1, berthHaul / BerthGuide::HaulSeconds);
			DVec3 km;
			if (SceneToFrameKm(berthStation->Body, slot + berthHaulFrom * (1 - s), pilotOffsetKm(), km)) SetpilotOffsetKm(km);
			SetpilotVelKmS(DVec3::Zero);
			auto nose = berthHaulNose * (1 - s) + in * s;
			if (nose.LengthSquared() > 1e-9) pilot().Forward = nose.Normalized();
			auto roof = SceneAxis(turn * Vector3::up());
			auto up = pilot().Up * (1 - s) + roof * s;
			up = up - pilot().Forward * DVec3::Dot(up, pilot().Forward);
			if (up.LengthSquared() > 1e-9) pilot().Up = up.Normalized();
			BerthLine = cs::Cat(berthStation->Name, " berth ", berthSlot + 1, "   the tractors have you");
			if (berthHaul < BerthGuide::HaulSeconds) return true;
			// Docked, any stick casts off: it waits for the hands that flew it in to let go.
			if (Input.Move.sqrMagnitude() > 0.0025f || Input.Boost)
			{
				BerthLine = cs::Cat(berthStation->Name, " berth ", berthSlot + 1, "   let go of the stick to dock");
				return true;
			}
			auto port = berthStation->Settlement;
			berthHaulShip = nullptr; // the berth is its own
			DropBerthGuide();
			berthLeaving = true;
			// Refused at the last (its berth is its own to give): out of the slot again.
			if (!Dock(port)) World()->Infrastructure->ReleaseBerth(ship);
			return false;
		}

		auto fix = BerthGuide::Fix(rel, in, pilotForward(), pilotVelKmS());
		berthInLane = fix.Along > -1 && fix.Off <= 3 * BerthGuide::WidthKm;
		if (berthLeaving)
		{
			if (rel.Length() < BerthGuide::ClearKm)
			{
				BerthLine = cs::Cat("Clearing ", berthStation->Name);
				return true;
			}
			berthLeaving = false;
		}
		BerthLine = BerthGuide::Line(cs::Cat(berthStation->Name, " berth ", berthSlot + 1), fix);
		auto out = DVec3(way.x, way.y, way.z) * -unit;
		for (double km : { 0.0, 0.5, 1.0, 2.0, 4.0, 8.0 }) BerthGates.Add(slot + out * km);
		BerthGateSize = 2 * BerthGuide::WidthKm * unit;
		if (BerthGuide::Caught(fix) && World()->Infrastructure->ReserveBerth(berthStation, ship, berthSlot))
		{
			berthHaul = 0;
			berthHaulShip = ship;
			berthHaulFrom = PilotedScene() - slot;
			berthHaulNose = pilotForward();
			ShowToast(cs::Cat("In the slot: ", berthStation->Name, "'s tractors take the ship into berth ", berthSlot + 1));
		}
		return true;
	}
}
