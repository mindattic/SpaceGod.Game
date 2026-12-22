// US-T1236: the Exclusion's burn line, its upkeep and its breaches (see Combat/Exclusion.h).

#include "Combat/Exclusion.h"

#include "BodyCatalog.h"
#include "BodyDefinition.h"
#include "Combat/BioMass.h"
#include "Economy/Economy.h"
#include "Economy/Settlement.h"
#include "Ephemeris.h"
#include "Fleet.h"
#include "Persistence/ObjectGraph.h"
#include "Settings/GameSetting.h"
#include "Ships.h"
#include "Systems/Civilization/CivHash.h"
#include "Systems/Polities.h"
#include "Systems/StrategicCommand.h"
#include "World.h"

namespace SpaceGod::Core
{
	namespace
	{
		int EarthOf(const cs::Ref<World>& world)
		{
			auto cat = world->Catalog();
			cs::Ref<BodyDefinition> earth;
			return cat != nullptr && cat->TryGet("Earth", earth) ? earth->Index : -1;
		}
	}

	const cs::Ref<ToggleSetting>& Exclusion::Enabled()
	{
		static const cs::Ref<ToggleSetting> s = cs::New<ToggleSetting>("biomass.exclusion", SettingGroups::Civilizations,
			"The Exclusion must be kept", true,
			"The burn line round the Biomass on Earth costs its keepers upkeep every day. Neglected, it weakens, and Biomass breaks out into the sky over Earth.",
			"exclusion earth biomass burn line breach upkeep");
		return s;
	}

	const cs::Ref<RangeSetting>& Exclusion::UpkeepPerDay()
	{
		static const cs::Ref<RangeSetting> s = cs::New<RangeSetting>("biomass.burnLineUpkeep", SettingGroups::Civilizations,
			"Burn line upkeep", 200000, 0, 5000000, 50000, "What the burn line round the Exclusion costs whoever holds Earth, credits a day.",
			[](double v) { return cs::Cat(cs::Fmt(v, "N0"), " cr/day"); }, "exclusion earth biomass burn line upkeep cost");
		return s;
	}

	cs::Ref<Settlement> Exclusion::KeepersPort(const cs::Ref<World>& world)
	{
		cs::Ref<Settlement> best;
		int earth = EarthOf(world);
		if (earth < 0 || world->Economy == nullptr) return best;
		for (const auto& s : world->Economy->Settlements)
			if (s->Body == earth && !s->Fallen && s->Owner != nullptr && (best == nullptr || s->Population > best->Population)) best = s;
		return best;
	}

	void Exclusion::Run(const cs::Ref<World>& world, double jd)
	{
		auto command = world->Polities != nullptr ? world->Polities->Command : nullptr;
		if (command == nullptr || !command->Acts(Enabled()) || EarthOf(world) < 0) return;
		if (world->Exclusion == nullptr) world->Exclusion = cs::New<Exclusion>();
		auto& x = *world->Exclusion;
		if (cs::Double::IsNaN(x.nextDailyJd)) x.nextDailyJd = cs::Math::Floor(jd) + 1;
		while (jd >= x.nextDailyJd)
		{
			x.Daily(world, x.nextDailyJd);
			x.nextDailyJd += 1;
		}
		x.Settle(world, jd);
	}

	void Exclusion::Daily(const cs::Ref<World>& world, double jd)
	{
		auto port = KeepersPort(world);
		double cost = UpkeepPerDay()->Value, was = Line;
		if (port != nullptr && port->Owner->Treasury >= cost)
		{
			port->Owner->Treasury -= cost;
			Line = cs::Math::Min(1.0, Line + MendPerDay);
		}
		else Line = cs::Math::Max(0.0, Line - FailPerDay);
		int earth = EarthOf(world);
		cs::String keepers = port != nullptr ? port->Owner->Name : cs::String("nobody");
		for (double mark : { 0.75, 0.5, 0.25 })
			if (was >= mark && Line < mark)
				world->Log(jd, cs::Cat("The burn line round the Exclusion is down to ", cs::Fmt(mark * 100, "0"), "%: its keepers, the ", keepers, ", have not paid for it"),
					WorldEventKind::Economy, earth);
		if (was < 1 && Line >= 1) world->Log(jd, "The burn line round the Exclusion is whole again", WorldEventKind::Info, earth);

		long long day = static_cast<long long>(cs::Math::Floor(jd));
		if (day % static_cast<long long>(MonthDays) != 0) return;
		if (Civ::Roll(Civ::H(Civ::DayOf(jd), 0xB10Du, static_cast<std::uint32_t>(Breaches)), WholeBreach + DownBreach * (1 - Line))) Breach(world, jd);
	}

	void Exclusion::Breach(const cs::Ref<World>& world, double jd)
	{
		int earth = EarthOf(world);
		if (earth < 0 || world->Ephemeris == nullptr) return;
		auto bio = world->EnsureBioMass(jd);
		double up = (*world->Catalog())[earth]->RadiusKm + 400;
		for (int i = 0; i < Globules; i++)
		{
			// Flung up off the one patch of ground, in three gouts a little apart.
			DVec3 way = DVec3(0.62 + 0.12 * i, 0.55, -0.56 + 0.12 * i).Normalized();
			Loose.Add(bio->Spawn(earth, way * up, DVec3::Zero, GlobuleMass, jd));
			if (i == 0) bio->EruptBlooms(world->Ephemeris->HelioAt(earth, jd) + way * (up + 200), Blooms, jd);
		}
		Breaches++;
		for (const auto& s : world->Economy->Settlements)
			if (s->Body == earth && !s->Fallen) s->Unrest = cs::Math::Min(1.0, s->Unrest + BreachUnrest);
		world->Log(jd, cs::Cat("BREACH at the Exclusion: Biomass has thrown itself over the burn line and off the Earth. ", Globules, " globules are climbing for open space; ",
			cs::Fmt(BreachBounty, "N0"), " cr for each one burned"), WorldEventKind::Battle, earth);
	}

	void Exclusion::Settle(const cs::Ref<World>& world, double jd)
	{
		if (Loose.Count() == 0) return;
		auto port = KeepersPort(world);
		for (int i = Loose.Count() - 1; i >= 0; i--)
		{
			auto g = Loose[i];
			// One through a gate is another system's trouble now, and still alive.
			bool here = world->BioMass != nullptr && world->BioMass->Globules.Contains(g);
			if (g->Alive() && here) continue;
			Loose.RemoveAt(i);
			if (g->Alive() || g->LastShooter != BioShooter::Ship || port == nullptr) continue;
			for (const auto& s : world->Fleet->Ships())
			{
				if (s->Id != g->LastShooterIndex || s->Faction == nullptr || s->Faction == port->Owner) continue;
				double paid = cs::Math::Min(BreachBounty, cs::Math::Max(0.0, port->Owner->Treasury));
				port->Owner->Treasury -= paid;
				s->Faction->Treasury += paid;
				world->Log(jd, cs::Cat("The ", port->Owner->Name, " pays the ", s->Name, " ", cs::Fmt(paid, "N0"), " cr for a globule of the breach burned"), WorldEventKind::Economy, port->Body);
				break;
			}
		}
		if (Loose.Count() == 0) world->Log(jd, "The breach at the Exclusion is over: nothing of it is left in Sol", WorldEventKind::Info, EarthOf(world));
	}

	SG_SERIALIZE(Exclusion, "SpaceGod.Core.Exclusion",
		SG_F(Line), SG_F(Breaches), SG_F(Loose), SG_F(nextDailyJd))
}
