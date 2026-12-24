// US-T266: docking at a port and the port screen's tabs (declared in UnitySpaceApp.Main.inl). The screen itself is the
// HUD's (UI/Hud.Port.cpp). Docking moves the hull and takes a berth, so in co-op the key is a session order and the rest runs
// in the helm's shared step (US-T1260); what is bought docked goes through the panels' own entries. A save keeps it (US-T1213).
// US-T435: docking takes one of the port's station's berths (Infrastructure::RequestBerth), the same capacity the traffic
// calling there fills; with every berth taken the hull holds alongside in line and is cleared in as one frees.
// US-T1212: a hull docks close to the station and slow past it (CloseAndSlow); from further off the same key has the port
// bring it in (StartDockApproach, UpdateDockApproach).

#include "UnitySpaceApp.h"
#include "GameLore.h"
#include "Input/InputDevice.h" // US-T335

#include "World.h"
#include "BodyCatalog.h"
#include "BodyDefinition.h"
#include "Camera/StarTravel.h"
#include "Combat/CombatState.h"
#include "Combat/SystemCruise.h"
#include "Embodiment/HelmFlight.h"
#include "Ephemeris.h"
#include "Infrastructure/Berths.h"
#include "Persistence/SaveGame.h"
#include "Settings/GameSetting.h"
#include "Ships.h"
#include "Combat/Outfitting.h"
#include "Infrastructure/Infrastructure.h"
#include "OrbitalElements.h"
#include "ScaleModel.h"
#include "ShipLod.h"
#include "SimClock.h"
#include "Views/StructureViews.h"
#include "Economy/Economy.h"
#include "Economy/Settlement.h"
#include "Law/Law.h"
#include "Lore/LoreBooks.h"
#include "Systems/Galaxy.h" // StarSystem::Name (US-T261)

namespace SpaceGod
{
	using namespace Core;

	cs::Ref<Settlement> UnitySpaceApp::PortAlongside()
	{
		if (!IsPiloting() || World()->PilotedShip == nullptr) return nullptr;
		if (auto down = LandedAt()) return down; // US-T1230: the port it stands at
		cs::Ref<Settlement> port = nullptr;
		for (const auto& s : Economy()->Settlements)
		{
			if (s->Fallen || !s->Discovered() || !NearPort(s)) continue;
			if (Outfitting::IsYard(s)) return s;
			if (port == nullptr) port = s;
		}
		return port;
	}

	void UnitySpaceApp::DockKey()
	{
		if (DockedAt != nullptr)
		{
			ShowPort = !ShowPort;
			if (ShowPort) OpenPortTab(PortTabOpen);
			return;
		}
		if (!IsPiloting())
		{
			ShowToast("Take a helm (P) and bring the hull alongside a port to dock");
			return;
		}
		if (CoopSends("dock")) return;
		DockOrder();
	}

	void UnitySpaceApp::DockOrder()
	{
		if (DockedAt != nullptr || !IsPiloting()) return;
		if (auto down = LandedAt()) // US-T1230: on the ground there is no berth to be flown to
		{
			Dock(down, /*berth:*/ false);
			return;
		}
		if (DockApproachActive())
		{
			StopDockApproach("you have the helm");
			return;
		}
		if (PendingDock != nullptr && PendingDockStation != nullptr && World()->PilotedShip != nullptr)
		{
			ShowToast(cs::Cat("Holding for a berth at ", PendingDockStation->Name, ": ", PendingDockStation->HoldingPlace(World()->PilotedShip) + 1,
				" in line for its ", PendingDockStation->BerthCount(), " berths"));
			return;
		}
		auto port = PortAlongside();
		if (port == nullptr)
		{
			ShowToast("No port alongside: close on a settled world's port to ask for docking clearance");
			return;
		}
		// The port brings it in, from as far off as it can; one with nothing in orbit clears a hull already near and slow.
		cs::String why;
		auto station = World()->Infrastructure != nullptr ? World()->Infrastructure->BerthingStationOf(port) : nullptr;
		if (station == nullptr && CloseAndSlow(port, why)) Dock(port);
		else StartDockApproach(port);
	}

	bool UnitySpaceApp::Dock(const cs::Ref<Settlement>& port, bool berth)
	{
		auto ship = World()->PilotedShip;
		if (port == nullptr || ship == nullptr) return false;
		auto law = World()->Law;
		auto record = law != nullptr ? law->PlayerRecord() : nullptr;
		cs::String standing = record != nullptr && port->Owner != nullptr && !port->Owner->IsPirate
			? cs::Cat(" (your standing ", record->StandingWith(port->Owner) > 0 ? "+" : "", cs::Fmt(record->StandingWith(port->Owner), "0"), ")")
			: cs::String();
		if (!Economy()->CanTrade(ship, port))
		{
			ShowToast(Economy()->LawRefuses(ship, port)
				? cs::Cat("DOCKING REFUSED: ", port->Owner->Name, " will not clear you into ", port->Name, standing)
				: cs::Cat("DOCKING REFUSED: ", port->Name, " is closed to ", ship->Faction->Name));
			return false;
		}
		// US-T435: a berth at the port's station (its habitat, gateway, yard, depot or works), if it has one in orbit.
		auto infra = World()->Infrastructure;
		auto station = infra != nullptr && berth ? infra->BerthingStationOf(port) : nullptr;
		int held = -1;
		if (auto at = infra != nullptr && berth ? infra->BerthedAt(ship, held) : nullptr)
			if (at->Settlement == port) station = at; // the one it was brought in to
		cs::String berthNote;
		if (station != nullptr)
		{
			int number = infra->RequestBerth(station, ship);
			if (number < 0)
			{
				PendingDock = port;
				PendingDockStation = station;
				ShowToast(cs::Cat("DOCKING HELD: all ", station->BerthCount(), " berths at ", station->Name, " are taken; you are ",
					station->HoldingPlace(ship) + 1, " in line. Hold alongside and you will be cleared in as one frees"));
				return false;
			}
			DockedStation = station;
			DockedBerth = number;
			DockedShip = ship;
			berthNote = cs::Cat(", berth ", number + 1, " of ", station->BerthCount(), " at ", station->Name);
		}
		PendingDock = nullptr;
		PendingDockStation = nullptr;
		dockApproachPort = nullptr;
		dockApproachShip = nullptr;
		DockedAt = port;
		if (CoopHelmMine()) // US-T1260: the port screen comes up for whoever flew it in; the party opens it on the key
		{
			ShowPort = true;
			OpenPortTab(PortTabOpen);
		}
		MoorAtBerth(true);
		ShowToast(cs::Cat("DOCKED at ", port->Name, berthNote, ": cleared by ", port->Owner->Name, standing, "   (Shift+M closes the port screen)"));
		// US-T261: cleared in, the port's records are open to read (when Prose wrote them).
		if (ActiveSystem != nullptr) RecoverLog(LoreBooks::PortRecords(GameLore(), ActiveSystem->Name, port->Name));
		return true;
	}

	void UnitySpaceApp::Undock(const cs::String& why)
	{
		if (DockedAt == nullptr) return;
		if (bool* panel = PortTabPanel(PortTabOpen)) *panel = false;
		DockedAt = nullptr;
		ShowPort = false;
		// US-T435: the berth is free for the next ship in line.
		if (DockedShip != nullptr && World()->Infrastructure != nullptr) World()->Infrastructure->ReleaseBerth(DockedShip);
		DockedStation = nullptr;
		DockedBerth = -1;
		DockedShip = nullptr;
		if (!why.empty()) ShowToast(why);
	}

	bool* UnitySpaceApp::PortTabPanel(PortTab tab)
	{
		switch (tab)
		{
			case PortTab::Market: return &ShowMarket;
			case PortTab::Outfitting: return &ShowOutfit;
			case PortTab::Contracts: return &ShowContracts;
			case PortTab::Bounties: return &ShowBounties;
			case PortTab::Fleet: return &ShowFleet;
			case PortTab::Trade: return &ShowTrade;
			case PortTab::News: return &ShowNews;
			default: return nullptr;
		}
	}

	void UnitySpaceApp::OpenPortTab(PortTab tab)
	{
		if (tab != PortTabOpen)
			if (bool* was = PortTabPanel(PortTabOpen)) *was = false;
		PortTabOpen = tab;
		// The boards and the market show the port in view: the docked port's world, selected.
		if (DockedAt != nullptr && (tab == PortTab::Market || tab == PortTab::Contracts || tab == PortTab::Bounties || tab == PortTab::Fleet))
			Select(Target::OfBody(DockedAt->Body));
		if (bool* panel = PortTabPanel(tab)) *panel = true;
	}

	bool UnitySpaceApp::UpdatePortKeys(bool keysFree)
	{
		if (!keysFree || !ShowPort || DockedAt == nullptr) return false;
		// A full screen over the port has the keys (its search fields take digits).
		if (ShowSociety || ShowEncyclopedia || ShowHelp || ShowSaves || ShowGalaxyMap) return false;
		using Key = ::SpaceGod::Input::Key;
		const ::SpaceGod::Input::InputDevice& kb = ::SpaceGod::Input::InputDevice::current();
		auto held = [&](Key a, Key b) { return kb[a].isPressed || kb[b].isPressed; };
		// Shift+digit is a helm ability (US-T332), Ctrl and Alt digits are the player's own bindings.
		if (held(Key::LeftShift, Key::RightShift) || held(Key::LeftCtrl, Key::RightCtrl) || held(Key::LeftAlt, Key::RightAlt))
			return false;
		static constexpr Key digits[] = { Key::Digit1, Key::Digit2, Key::Digit3, Key::Digit4, Key::Digit5,
			Key::Digit6, Key::Digit7, Key::Digit8, Key::Digit9, Key::Digit0 };
		// The tabs as the strip shows them (Outfitting only at a yard), numbered from the left.
		bool yard = Outfitting::IsYard(DockedAt);
		int n = 0;
		for (int t = 0; t <= static_cast<int>(PortTab::News); t++)
		{
			auto tab = static_cast<PortTab>(t);
			if (tab == PortTab::Outfitting && !yard) continue;
			if (n < 10 && kb[digits[n]].wasPressedThisFrame)
			{
				OpenPortTab(tab);
				return true;
			}
			n++;
		}
		return false;
	}

	void UnitySpaceApp::UpdateDocking()
	{
		if (Travel->Active || InFtlCruise()) return;
		if (PendingDock != nullptr)
		{
			// US-T435: holding in line for a berth: cleared in as one frees, or out of the line on flying off.
			auto ship = World()->PilotedShip;
			auto infra = World()->Infrastructure;
			int berth = -1;
			if (!IsPiloting() || ship == nullptr || infra == nullptr || PendingDock->Fallen || !NearPort(PendingDock))
			{
				if (ship != nullptr && infra != nullptr) infra->ReleaseBerth(ship);
				ShowToast(cs::Cat("Left the line for a berth at ", PendingDockStation != nullptr ? PendingDockStation->Name : PendingDock->Name));
				PendingDock = nullptr;
				PendingDockStation = nullptr;
			}
			else if (infra->BerthedAt(ship, berth) != nullptr)
			{
				auto port = PendingDock;
				PendingDock = nullptr;
				PendingDockStation = nullptr;
				// Cleared in: brought from where it holds into the berth (US-T1212), or already on its way.
				if (DockApproachActive()) ShowToast(cs::Cat("Cleared into berth ", berth + 1, " at ", dockApproachStation->Name));
				else StartDockApproach(port);
			}
			return;
		}
		if (DockedAt == nullptr) return;
		auto ship = World()->PilotedShip;
		if (!IsPiloting() || ship == nullptr) Undock(cs::Cat("Left the helm: undocked from ", DockedAt->Name));
		else if (DockedAt->Fallen || !NearPort(DockedAt)) Undock(cs::Cat("Undocked from ", DockedAt->Name));
		else if (!Economy()->CanTrade(ship, DockedAt)) Undock(cs::Cat(DockedAt->Name, " has revoked your docking clearance"));
		else MoorAtBerth(false);
	}

	void UnitySpaceApp::MoorAtBerth(bool seed)
	{
		auto ship = World()->PilotedShip;
		auto station = DockedStation;
		if (station == nullptr || DockedBerth < 0 || ship == nullptr || ship != DockedShip || Structures == nullptr) return;
		// Any stick input casts off (the berth's clamps let go and the hull flies on from where it lay).
		if (!seed && (Input.Move.sqrMagnitude() > 0.0025f || Input.Boost))
		{
			Undock(cs::Cat("Cast off from berth ", DockedBerth + 1, " at ", station->Name));
			return;
		}
		if (station->AtLagrange() || station->Orbit == nullptr || station->Body != pilotFrameBody) return;
		Core::DVec3 scene;
		Quaternion rotation;
		HelmScale atHelm(*this); // US-T1263
		if (!Structures->BerthPose(station, DockedBerth, DockLength(ship), scene, rotation)) return;
		double jd = Clock->Jd;
		Core::DVec3 km;
		if (!SceneToFrameKm(station->Body, scene, station->Orbit->OffsetAt(jd), km)) return;
		auto velocity = StationVelocityKmS(station, jd);
		if (seed)
		{
			auto nose = rotation * Vector3::forward();
			SeedPilot(km, velocity, Core::DVec3(nose.x, nose.y, nose.z).SwapYZ().Normalized());
		}
		else
		{
			SetpilotOffsetKm(km);
			SetpilotVelKmS(velocity);
		}
	}

	// ---------------------------------------------------------------- the approach (US-T1212)

	Core::DVec3 UnitySpaceApp::StationVelocityKmS(const cs::Ref<OrbitalStructure>& station, double jd)
	{
		// Its orbital velocity, from its orbit a minute either side.
		const double dt = 60.0 / 86400.0;
		return (station->Orbit->OffsetAt(jd + dt) - station->Orbit->OffsetAt(jd - dt)) / (2 * 60.0);
	}

	double UnitySpaceApp::DockLength(const cs::Ref<Ship>& ship)
	{
		bool real = helmScaled > 0 ? coopHelmView.TrueHulls : ScaleModel::TrueScale()->Value;
		return Scale()->ShipLength(ScaleModel::DrawnLengthKm(ship, real)) * ShipLod::ExtentFactor(ship);
	}

	double UnitySpaceApp::DrawnKm(int body, Core::DVec3 a, Core::DVec3 b)
	{
		auto def = (*Catalog())[body];
		return (Scale()->LocalOffset(def, a) - Scale()->LocalOffset(def, b)).Length() / cs::Math::Max(1e-30, Scale()->ShipLength(1));
	}

	void UnitySpaceApp::DockPoint(const cs::Ref<Settlement>& port, const cs::Ref<OrbitalStructure>& station, Core::DVec3& km, Core::DVec3& velocity, double& offKm)
	{
		auto at = pilotOffsetKm();
		double jd = Clock->Jd;
		if (station != nullptr && !station->AtLagrange() && station->Orbit != nullptr)
		{
			km = station->Orbit->OffsetAt(jd);
			velocity = StationVelocityKmS(station, jd);
			offKm = cs::Math::Max(0.0, DrawnKm(port->Body, at, km) - 0.5 * station->LengthKm);
			return;
		}
		if (station != nullptr)
		{
			// At a Lagrange point, far out from the world: alongside it in true km, still in its frame.
			auto centre = station->HelioAt(Ephemeris(), jd) - Ephemeris()->Helio(port->Body);
			auto away = at - centre;
			double clear = station->LengthKm * 2;
			km = centre + (away.LengthSquared() > 1e-9 ? away.Normalized() : Core::DVec3::UnitX) * clear;
			velocity = Core::DVec3::Zero;
			offKm = cs::Math::Max(0.0, away.Length() - clear);
			return;
		}
		// Nothing in orbit: off the world itself, no faster than an orbit there.
		auto def = (*Catalog())[port->Body];
		Core::DVec3 outward;
		double standoff = BodyStandoffKm(port->Body, outward);
		double r = cs::Math::Max(at.Length(), def->RadiusKm);
		km = (at.LengthSquared() > 1e-9 ? at.Normalized() : outward) * cs::Math::Min(r, standoff);
		auto v = pilotVelKmS();
		double speed = v.Length(), orbit = std::sqrt(cs::Math::Max(0.0, def->Gm) / cs::Math::Max(1.0, r));
		velocity = speed > orbit ? v * (orbit / speed) : v;
		offKm = cs::Math::Max(0.0, r - standoff);
	}

	bool UnitySpaceApp::CloseAndSlow(const cs::Ref<Settlement>& port, cs::String& why)
	{
		why = cs::String();
		if (port != nullptr && port == LandedAt()) return true; // US-T1230: down on its pad, whatever it has in orbit
		if (port == nullptr || !NearPort(port)) { why = "out of range"; return false; }
		HelmScale atHelm(*this); // US-T1263
		auto infra = World()->Infrastructure;
		Core::DVec3 km, velocity;
		double off = 0;
		DockPoint(port, infra != nullptr ? infra->BerthingStationOf(port) : nullptr, km, velocity, off);
		// US-T1229: held with a station by its guidance, the hull's speed is its speed against that station.
		if (berthStation != nullptr) velocity = velocity - StationVelocityKmS(berthStation, Clock->Jd);
		double speed = (pilotVelKmS() - velocity).Length();
		if (off > Berths::DockRange()->Value) why = cs::Cat(cs::Fmt(off, off < 10 ? "0.0" : "N0"), " km off");
		else if (speed > Berths::DockSpeed()->Value) why = cs::Cat(cs::Fmt(speed, "0.00"), " km/s past it, too fast to dock");
		return why.empty();
	}

	bool UnitySpaceApp::StartDockApproach(const cs::Ref<Settlement>& port, bool quiet)
	{
		auto ship = World()->PilotedShip;
		if (port == nullptr || ship == nullptr || !IsPiloting()) return false;
		if (!Economy()->CanTrade(ship, port)) return Dock(port); // it says why not
		cs::String off;
		if (!CloseAndSlow(port, off))
		{
			auto why = SystemCruiseBlocker();
			if (!why.empty())
			{
				ShowToast(cs::Cat("No docking approach: ", why, ". Come within ", cs::Fmt(Berths::DockRange()->Value, "0.#"), " km of the station and slow down"));
				return false;
			}
		}
		if (SystemCruiseActive()) DropSystemCruise(cs::String());
		if (PendingDock != port) DropDockLine(); // US-T1259: bound elsewhere, it is out of the other port's line
		auto infra = World()->Infrastructure;
		auto station = infra != nullptr ? infra->BerthingStationOf(port) : nullptr;
		int held = -1;
		if (auto at = infra != nullptr ? infra->BerthedAt(ship, held) : nullptr)
			if (at->Settlement == port) station = at; // the berth it was cleared into
		cs::String line;
		if (station != nullptr && infra->RequestBerth(station, ship) < 0)
		{
			PendingDock = port;
			PendingDockStation = station;
			line = cs::Cat("all ", station->BerthCount(), " berths are taken, you are ", station->HoldingPlace(ship) + 1, " in line");
		}
		dockApproachPort = port;
		dockApproachStation = station;
		dockApproachShip = ship;
		dockApproachFinal = dockApproachMoving = false;
		dockApproachLeftKm = 0;
		if (!quiet) ShowToast(cs::Cat("DOCKING APPROACH: ", station != nullptr ? station->Name : port->Name, " brings you in",
			line.empty() ? cs::String() : cs::Cat("; ", line), "   (Shift+M or the stick calls it off)"));
		return true;
	}

	void UnitySpaceApp::DropDockLine()
	{
		if (PendingDock == nullptr) return;
		if (World()->Infrastructure != nullptr) World()->Infrastructure->ReleaseBerth(World()->PilotedShip);
		PendingDock = nullptr;
		PendingDockStation = nullptr;
	}

	void UnitySpaceApp::StopDockApproach(const cs::String& why)
	{
		if (dockApproachPort == nullptr) return;
		auto name = dockApproachPort->Name;
		if (dockApproachShip != nullptr && World()->Infrastructure != nullptr) World()->Infrastructure->ReleaseBerth(dockApproachShip);
		dockApproachPort = nullptr;
		dockApproachStation = nullptr;
		dockApproachShip = nullptr;
		PendingDock = nullptr;
		PendingDockStation = nullptr;
		ShowToast(cs::Cat("Docking approach to ", name, " called off: ", why));
	}

	void UnitySpaceApp::UpdateDockApproach(const cs::Ref<Ship>& ship, float dt)
	{
		if (dockApproachPort == nullptr) return;
		auto port = dockApproachPort;
		auto station = dockApproachStation;
		if (ship != dockApproachShip) { StopDockApproach("another hull has the helm"); return; }
		if (port->Fallen || !NearPort(port)) { StopDockApproach("the port is out of reach"); return; }
		if (ship->Battle != nullptr) { StopDockApproach("you are in a fight"); return; }
		if (!Economy()->CanTrade(ship, port)) { StopDockApproach("your clearance is revoked"); return; }
		if (SystemCruiseActive()) { StopDockApproach("the cruise drive is on"); return; }
		if (PilotStunSeconds() > 0) { StopDockApproach("the drives are knocked out"); return; }
		if (Input.Move.sqrMagnitude() > 0.0025f || Input.Boost) { StopDockApproach("you have the helm"); return; }
		if (dt <= 0) return;
		HelmScale atHelm(*this); // US-T1263

		// Where it is bound this frame, and which way it is to lie there: off the end of the berth first, then into it.
		int body = port->Body;
		Core::DVec3 goal, velocity;
		double off = 0;
		DockPoint(port, station, goal, velocity, off);
		Core::DVec3 facing = Core::DVec3::Zero;
		bool orbiting = station != nullptr && !station->AtLagrange() && station->Orbit != nullptr;
		bool posed = false, holding = PendingDock == port && station != nullptr;
		if (orbiting && Structures != nullptr)
		{
			int berth = -1;
			double length = DockLength(ship);
			Core::DVec3 scene;
			Quaternion rotation;
			auto infra = World()->Infrastructure;
			posed = infra->BerthedAt(ship, berth) == station ? Structures->BerthPose(station, berth, length, scene, rotation)
				: Structures->HoldPose(station, cs::Math::Max(0, station->HoldingPlace(ship)), length, scene, rotation);
			if (posed)
			{
				auto nose = rotation * Vector3::forward();
				Core::DVec3 in(nose.x, nose.y, nose.z);
				Core::DVec3 km;
				if (SceneToFrameKm(body, dockApproachFinal ? scene : scene - in * (1.5 * length + Scale()->ShipLength(1)), goal, km)) goal = km;
				else posed = false;
				facing = in.SwapYZ().Normalized();
			}
		}
		if (!posed) dockApproachFinal = false;
		// Not in view yet (it is drawn as the hull nears it): make for a spot a little above it.
		if (orbiting && !posed) goal = goal * (1 + 2 * station->LengthKm / cs::Math::Max(1.0, goal.Length()));

		auto at = dockApproachMoving ? dockApproachAt + (goal - dockApproachGoal) : pilotOffsetKm();
		double left = DrawnKm(body, at, goal);
		double creep = Berths::BerthingSpeed()->Value * dt / cs::Math::Max(1e-9, left);
		double share = cs::Math::Min(1.0, dockApproachFinal ? creep : cs::Math::Max(1 - std::exp(-dt / Berths::ApproachPace()->Value), creep));
		// Round the world, not through it: the direction from its centre turns as the height changes.
		auto next = at + (goal - at) * share;
		double ra = at.Length(), rg = goal.Length();
		if (ra > 1 && rg > 1)
		{
			auto u = at / ra, w = goal / rg;
			double angle = std::acos(cs::Math::Max(-1.0, cs::Math::Min(1.0, Core::DVec3::Dot(u, w))));
			if (angle > 0.01)
			{
				auto side = w - u * Core::DVec3::Dot(u, w);
				if (side.LengthSquared() < 1e-12) side = Core::DVec3::Cross(u, std::abs(u.Z) < 0.9 ? Core::DVec3::UnitZ : Core::DVec3::UnitX);
				next = (u * std::cos(angle * share) + side.Normalized() * std::sin(angle * share)) * (ra + (rg - ra) * share);
			}
		}
		// The long way in is flown under the cruise drive, on the hull's own tanks.
		if (off > Berths::DockRange()->Value)
		{
			double burn = SystemCruise::PropellantFor(ship, (next - at).Length());
			if (burn >= ship->Propellant() && burn > 0) { StopDockApproach("the tanks are dry"); return; }
			ship->SetPropellant(ship->Propellant() - burn);
		}
		// The nose along the way in, then square to the berth.
		auto way = goal - at;
		if (!dockApproachFinal && left > 2 && way.LengthSquared() > 1e-12) facing = way.Normalized();
		if (facing.LengthSquared() > 0.5)
		{
			constexpr double TurnRadS = 1.0;
			auto nose = pilot().Forward;
			double angle = std::acos(cs::Math::Max(-1.0, cs::Math::Min(1.0, Core::DVec3::Dot(nose, facing))));
			if (angle > 1e-4)
			{
				auto side = facing - nose * Core::DVec3::Dot(nose, facing);
				if (side.LengthSquared() < 1e-12) side = pilot().Up;
				double turn = cs::Math::Min(angle, TurnRadS * dt);
				pilot().Forward = (nose * std::cos(turn) + side.Normalized() * std::sin(turn)).Normalized();
				auto up = pilot().Up - pilot().Forward * Core::DVec3::Dot(pilot().Up, pilot().Forward);
				if (up.LengthSquared() > 1e-6) pilot().Up = up.Normalized();
				ResetPilotAim();
			}
		}
		SetpilotOffsetKm(next);
		SetpilotVelKmS(velocity);
		dockApproachAt = next;
		dockApproachGoal = goal;
		dockApproachMoving = true;
		dockApproachLeftKm = DrawnKm(body, next, goal) + (posed && !dockApproachFinal && !holding ? 1 : 0);
		if (share < 1 && DrawnKm(body, next, goal) > 0.05) return;

		if (posed && !dockApproachFinal)
		{
			dockApproachFinal = true;
			dockApproachMoving = false;
			return;
		}
		// (A station not drawn at all, its view off, clears the hull in from here, or keeps it here while it waits.)
		if (orbiting && !posed && holding) return;
		if (holding)
		{
			// In its place in the line: it lies there until a berth frees (UpdateDocking).
			auto name = station->Name;
			dockApproachPort = nullptr;
			dockApproachStation = nullptr;
			dockApproachShip = nullptr;
			ShowToast(cs::Cat("Holding off ", name, " until a berth frees"));
			return;
		}
		Dock(port);
	}

	void UnitySpaceApp::RestoreDocking(const cs::Ref<SaveSession>& saved, const cs::Ref<Ship>& ship)
	{
		auto infra = World()->Infrastructure;
		auto port = saved->DockedAt;
		if (port == nullptr || port->Fallen || !NearPort(port))
		{
			if (infra != nullptr && saved->DockingAt == nullptr) infra->ReleaseBerth(ship);
			if (saved->DockingAt != nullptr && NearPort(saved->DockingAt)) StartDockApproach(saved->DockingAt, /*quiet:*/ true);
			return;
		}
		DockedAt = port;
		wasDocked = true; // no autosave for a docking that was made before the save
		int berth = -1;
		auto station = infra != nullptr ? infra->BerthedAt(ship, berth) : nullptr;
		if (station == nullptr || station->Settlement != port) return;
		DockedStation = station;
		DockedBerth = infra->RequestBerth(station, ship);
		DockedShip = ship;
	}

	bool UnitySpaceApp::SceneToFrameKm(int body, Core::DVec3 scene, Core::DVec3 guessKm, Core::DVec3& km)
	{
		auto def = (*Catalog())[body];
		auto target = scene - BodyScene(body);
		auto at = [&](Core::DVec3 x) { return Scale()->LocalOffset(def, x) - target; };
		Core::DVec3 x = guessKm;
		for (int it = 0; it < 8; it++)
		{
			auto f = at(x);
			if (f.Length() <= 1e-9 * cs::Math::Max(1.0, target.Length())) break;
			double h = cs::Math::Max(1e-3, x.Length() * 1e-7);
			auto cx = (at(x + Core::DVec3(h, 0, 0)) - f) / h;
			auto cy = (at(x + Core::DVec3(0, h, 0)) - f) / h;
			auto cz = (at(x + Core::DVec3(0, 0, h)) - f) / h;
			// Solve [cx cy cz] d = f by Cramer's rule.
			double det = Core::DVec3::Dot(cx, Core::DVec3::Cross(cy, cz));
			if (cs::Math::Abs(det) < 1e-30) return false;
			Core::DVec3 d(Core::DVec3::Dot(f, Core::DVec3::Cross(cy, cz)) / det,
				Core::DVec3::Dot(cx, Core::DVec3::Cross(f, cz)) / det,
				Core::DVec3::Dot(cx, Core::DVec3::Cross(cy, f)) / det);
			x = x - d;
		}
		if (cs::Double::IsNaN(x.X) || cs::Double::IsNaN(x.Y) || cs::Double::IsNaN(x.Z)) return false;
		km = x;
		return true;
	}
}
