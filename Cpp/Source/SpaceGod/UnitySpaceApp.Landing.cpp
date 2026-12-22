// US-T1230: landing on a world (see UnitySpaceApp.Landing.inl).

#include "UnitySpaceApp.h"

#include "Astro.h"
#include "BodyCatalog.h"
#include "BodyDefinition.h"
#include "Combat/PilotFlight.h"
#include "Economy/Economy.h"
#include "Economy/Settlement.h"
#include "Infrastructure/Infrastructure.h"
#include "Infrastructure/LandingPorts.h"
#include "OrbitalElements.h"
#include "ScaleModel.h"
#include "Settings/GameSetting.h"
#include "Ships.h"
#include "SimClock.h"
#include "World.h"

using namespace SpaceGod::Core;

namespace SpaceGod
{
	cs::Ref<Settlement> UnitySpaceApp::LandedAt() const { return landed && IsPiloting() ? landingPort.Settlement : nullptr; }

	double UnitySpaceApp::RestKm(const cs::Ref<Ship>& ship) { return cs::Math::Max(0.5, ship->LengthKm()); }

	void UnitySpaceApp::DropLanding()
	{
		landingPort = LandingPort();
		landed = false;
		landingSettle = -1;
	}

	void UnitySpaceApp::SetOnPad(DVec3 km, DVec3 up, double level)
	{
		SetpilotOffsetKm(km);
		SetpilotVelKmS(DVec3::Zero);
		auto flat = landingNose - up * DVec3::Dot(landingNose, up);
		// Come down on its tail: its belly's way is the nose's.
		if (flat.LengthSquared() < 1e-4) flat = landingRoof - up * DVec3::Dot(landingRoof, up);
		if (flat.LengthSquared() < 1e-9) return;
		auto nose = DVec3::Lerp(landingNose, flat.Normalized(), level);
		if (nose.LengthSquared() < 1e-9) return;
		nose = nose.Normalized();
		auto roof = DVec3::Lerp(landingRoof, up, level);
		roof = roof - nose * DVec3::Dot(roof, nose);
		if (roof.LengthSquared() < 1e-9) return;
		pilot().Forward = nose;
		pilot().Up = roof.Normalized();
	}

	bool UnitySpaceApp::StepLanding(const cs::Ref<Ship>& ship, float dt)
	{
		// A helm left and taken again starts afresh, not where the ground has turned to.
		if (landingFrame != Time::frameCount - 1)
		{
			DropLanding();
			landingPickIn = 0;
		}
		landingFrame = Time::frameCount;
		BerthLine = cs::String();
		BerthGates.Clear();
		double reach = LandingPorts::GuideKm()->Value;
		if (ship == nullptr || ship->Battle != nullptr || SystemCruiseActive() || pilotCruise().Active() || PendingDock != nullptr || DockApproachActive() || Salvage != nullptr
			|| DockedStation != nullptr || (reach <= 0 && !landed))
		{
			DropLanding();
			return false;
		}
		if (landingPort.Settlement != nullptr && (landingPort.Site->Body != pilotFrameBody || landingPort.Settlement->Fallen)) DropLanding();
		double jd = Clock->Jd;
		auto def = (*Catalog())[pilotFrameBody];
		double rest = def->RadiusKm + RestKm(ship);
		if (landingPort.Settlement == nullptr)
		{
			landingPickIn -= dt;
			if (landingPickIn > 0) return false;
			landingPickIn = 0.5;
			// Far out no pad can be in reach: the ports need not be listed.
			if (pilotOffsetKm().Length() > rest + reach) return false;
			double best = reach;
			for (const auto& port : LandingPorts::At(World(), pilotFrameBody))
			{
				auto pad = port.Site->Point(rest)->OffsetAt(jd);
				double km = (pilotOffsetKm() - pad).Length();
				if (km >= best || !Economy()->CanTrade(ship, port.Settlement)) continue;
				best = km;
				landingPort = port;
				landingPadKm = pad;
			}
			if (landingPort.Settlement == nullptr) { landingLeaving = false; return false; }
			// Already keeping up with the ground: from here its speed is its speed against it.
			const double step = 30.0 / 86400.0;
			auto with = (landingPort.Site->Point(rest)->OffsetAt(jd + step) - landingPort.Site->Point(rest)->OffsetAt(jd - step)) / 60.0;
			if ((pilotVelKmS() - with).Length() < pilotVelKmS().Length()) SetpilotVelKmS(pilotVelKmS() - with);
		}
		// Carried round with the ground.
		auto now = landingPort.Site->Point(rest)->OffsetAt(jd);
		auto up = now.Normalized();
		SetpilotOffsetKm(pilotOffsetKm() + (now - landingPadKm));
		landingPadKm = now;
		auto rel = pilotOffsetKm() - now;
		bool hands = Input.Move.sqrMagnitude() > 0.0025f || Input.Boost;

		// US-T1213: loaded docked at this port with no berth in orbit, and lying on its pad: down already.
		if (!landed && landingSettle < 0 && !hands && DockedAt != nullptr && DockedAt == landingPort.Settlement
			&& LandingPorts::Down(LandingPorts::Fix(rel, up, pilotVelKmS())))
		{
			landed = true;
			landingNose = pilot().Forward;
			landingRoof = pilot().Up;
		}

		if (landed)
		{
			if (!hands)
			{
				SetOnPad(now, up, 1);
				// Turning with the ground from here, not held to where it first lay among the stars.
				landingNose = pilot().Forward;
				landingRoof = pilot().Up;
				return true;
			}
			landed = false;
			landingLeaving = true;
			auto name = landingPort.Name;
			if (DockedAt != nullptr && DockedAt == landingPort.Settlement) Undock(cs::String());
			// The pad's lift takes its weight off the ground; the drives do the rest.
			SetpilotVelKmS(up * (LandingPorts::SpeedLimit()->Value * 0.5 / 1000));
			ShowToast(cs::Cat("Lifted off from ", name));
			return false;
		}
		if (landingSettle >= 0)
		{
			landingSettle += dt;
			double s = Astro::SmoothStep(0, 1, landingSettle / LandingPorts::SettleSeconds);
			SetOnPad(now + landingFrom * (1 - s), up, s);
			BerthLine = cs::Cat("Settling on the pad at ", landingPort.Name);
			if (landingSettle < LandingPorts::SettleSeconds) return true;
			// Down, any stick lifts it off: it waits for the hands that flew it in to let go.
			if (hands)
			{
				BerthLine = cs::Cat("Down at ", landingPort.Name, "   let go of the stick to dock");
				return true;
			}
			landingSettle = -1;
			landed = true;
			BerthLine = cs::String();
			Dock(landingPort.Settlement, /*berth:*/ false);
			return true;
		}

		if (rel.Length() > reach * LandingPorts::LetGo)
		{
			DropLanding();
			landingLeaving = false;
			return false;
		}
		if (landingLeaving)
		{
			if (rel.Length() < LandingPorts::ClearKm)
			{
				BerthLine = cs::Cat("Lifting off from ", landingPort.Name);
				return false;
			}
			landingLeaving = false;
		}
		auto fix = LandingPorts::Fix(rel, up, pilotVelKmS());
		BerthLine = LandingPorts::Line(landingPort.Name, fix);
		for (double km : { 0.0, 1.0, 2.0, 5.0, 10.0, 20.0, 40.0 }) BerthGates.Add(BodyScene(pilotFrameBody) + Scale()->LocalOffset(def, now + up * km));
		BerthGateSize = 2 * LandingPorts::PadKm * Scale()->ShipLength(1.0);
		if (LandingPorts::Down(fix))
		{
			landingSettle = 0;
			landingFrom = rel;
			landingNose = pilot().Forward;
			landingRoof = pilot().Up;
			return true;
		}
		return false;
	}

	bool UnitySpaceApp::PadPose(DVec3& deck, DVec3& up, double& width, double& ground)
	{
		auto ship = World()->PilotedShip;
		if (landingPort.Settlement == nullptr || !IsPiloting() || ship == nullptr || landingPort.Site->Body != pilotFrameBody) return false;
		auto def = (*Catalog())[pilotFrameBody];
		auto centre = BodyScene(pilotFrameBody);
		auto from = Scale()->LocalOffset(def, landingPadKm);
		up = from.Normalized();
		double length = ShipDisplayLength(ship);
		// Under the hull, clear of its belly.
		deck = centre + from - up * (length * 0.2);
		width = cs::Math::Max(length * 1.6, Scale()->ShipLength(2 * LandingPorts::PadKm));
		ground = cs::Math::Max(0.0, (deck - centre).Length() - BodyDisplayRadius(pilotFrameBody));
		return true;
	}
}
