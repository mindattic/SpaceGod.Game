// US-T1230: the ports on the ground (see Infrastructure/LandingPorts.h).

#include "Infrastructure/LandingPorts.h"

#include "BodyCatalog.h"
#include "BodyDefinition.h"
#include "Economy/Economy.h"
#include "Economy/Settlement.h"
#include "Ephemeris.h"
#include "Infrastructure/Infrastructure.h"
#include "Settings/GameSetting.h"
#include "Systems/Civilization/CivHash.h"
#include "World.h"

namespace SpaceGod::Core
{
	const cs::Ref<RangeSetting>& LandingPorts::GuideKm()
	{
		static const cs::Ref<RangeSetting> s = cs::New<RangeSetting>("pilot.landingGuideKm", SettingGroups::Controls, "Landing guidance range", 400, 0, 2000, 25,
			"How far from a port on the ground guidance down to its pad starts at a ship's helm. 0 turns it off.",
			[](double v) { return v <= 0 ? cs::String("off") : cs::Cat(cs::Fmt(v, "0"), " km"); }, "land landing planet pad surface guidance helm");
		return s;
	}

	const cs::Ref<RangeSetting>& LandingPorts::SpeedLimit()
	{
		static const cs::Ref<RangeSetting> s = cs::New<RangeSetting>("pilot.landingSpeed", SettingGroups::Controls, "Touchdown speed limit", 80, 10, 300, 5,
			"The fastest a ship may come down on a pad and still land.",
			[](double v) { return cs::Cat(cs::Fmt(v, "0"), " m/s"); }, "land landing planet pad surface speed helm");
		return s;
	}

	cs::List<LandingPort> LandingPorts::At(const cs::Ref<World>& world, int body)
	{
		cs::List<LandingPort> ports;
		auto def = (*world->Catalog())[body];
		if (def->GasGiant || (def->Kind != BodyKind::Planet && def->Kind != BodyKind::DwarfPlanet && def->Kind != BodyKind::Moon)) return ports;
		auto onGround = [](const cs::Ref<Settlement>& s)
		{
			return s != nullptr && s->Kind != SettlementKind::Station && !s->Fallen && s->Discovered();
		};
		auto rings = world->Infrastructure != nullptr ? world->Infrastructure->RingsAt(body) : cs::List<cs::Ref<DockingRing>>();
		for (const auto& ring : rings)
			if (onGround(ring->Settlement)) ports.Add(LandingPort{ ring->City, ring->Settlement, ring });
		for (const auto& s : world->Economy->Settlements)
		{
			if (s->Body != body || !onGround(s)) continue;
			bool ringed = false;
			for (const auto& ring : rings) ringed |= ring->Settlement == s;
			if (ringed) continue;
			// Off its name, not a draw: the same pad every time it is asked for, and nothing to save.
			auto h = Civ::HashText(s->Name);
			auto site = cs::New<DockingRing>(def);
			site->Ephemeris = world->Ephemeris;
			site->City = s->Name;
			site->LatDeg = (Civ::Unit(Civ::Mix(h)) * 2 - 1) * MaxLatDeg;
			site->LonDeg = Civ::Unit(Civ::Mix(h + 1)) * 360 - 180;
			ports.Add(LandingPort{ s->Name, s, site });
		}
		return ports;
	}

	LandingFix LandingPorts::Fix(DVec3 rel, DVec3 up, DVec3 vel)
	{
		LandingFix f;
		f.Up = DVec3::Dot(rel, up);
		f.Off = (rel - up * f.Up).Length();
		f.Speed = vel.Length();
		return f;
	}

	bool LandingPorts::Down(const LandingFix& f)
	{
		return f.Up <= CatchKm && f.Off <= PadKm && f.Speed * 1000 <= SpeedLimit()->Value;
	}

	cs::String LandingPorts::Line(const cs::String& place, const LandingFix& f)
	{
		double limit = SpeedLimit()->Value;
		bool fast = f.Speed * 1000 > limit && cs::Math::Max(f.Up, f.Off) < 4;
		cs::String todo = fast ? cs::Cat("slow to ", cs::Fmt(limit, "0"), " m/s")
			: f.Off > cs::Math::Max(PadKm, f.Up * 0.5) ? cs::String("get over the pad")
			: cs::String("over the pad: down");
		return cs::Cat(place, " pad   ", cs::Fmt(cs::Math::Max(0.0, f.Up), "0.0"), " km up   ", cs::Fmt(f.Off, "0.0"), " km off   ",
			cs::Fmt(f.Speed * 1000, "0"), " m/s   ", todo);
	}
}
