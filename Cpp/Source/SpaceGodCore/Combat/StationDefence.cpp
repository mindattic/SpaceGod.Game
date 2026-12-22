// US-T1228: a port's stations in war (see Combat/StationDefence.h).

#include "Combat/StationDefence.h"

#include "Combat/Battle.h"
#include "Combat/Boarding.h"
#include "Combat/CombatSpecs.h"
#include "Combat/CombatState.h"
#include "Combat/Diplomacy.h"
#include "Combat/War.h"
#include "Economy/Economy.h"
#include "Economy/Goods.h"
#include "Economy/Industry.h"
#include "Economy/Settlement.h"
#include "Fleet.h"
#include "Infrastructure/Infrastructure.h"
#include "Settings/GameSetting.h"
#include "Ships.h"
#include "Systems/Polities.h"
#include "Systems/StrategicCommand.h"
#include "World.h"

namespace SpaceGod::Core
{
	namespace
	{
		cs::Ref<RangeSetting> Share(const char* key, const char* name, double value, const char* help)
		{
			return cs::New<RangeSetting>(key, SettingGroups::Simulation, name, value, 0, 1, 0.05, help,
				[](double v) { return cs::Cat(cs::Fmt(v * 100, "0"), "%"); }, "station factory habitat depot war damage output");
		}

		cs::Ref<RangeSetting> Days(const char* key, const char* name, double value, const char* help)
		{
			return cs::New<RangeSetting>(key, SettingGroups::Simulation, name, value, 1, 720, 1, help,
				[](double v) { return cs::Cat(cs::Fmt(v, "0"), " days"); }, "station repair rebuild war held");
		}

		cs::Ref<SubsystemDef> Def(SubsystemKind kind, double x, double y, double z) { return cs::New<SubsystemDef>(kind, x, y, z); }

		/// A station's hull: no drives, a generator at each end, point defence at its corners, a few laser turrets.
		cs::Ref<CombatSpec> Make(const char* name, double lengthKm, double hull, double shield, double armour, int turrets, double crew, double marines)
		{
			auto s = cs::New<CombatSpec>();
			s->DesignName = name;
			s->LengthKm = lengthKm;
			s->Hull = hull;
			s->Shield = shield;
			s->ShieldRegen = shield * 0.004;
			s->Armor = armour;
			s->MaxSpeed = 0;
			s->Accel = 0;
			s->Decel = 0;
			s->TurnRateDegS = 0;
			s->Crew = crew;
			s->Marines = marines;
			cs::List<cs::Ref<SubsystemDef>> layout;
			layout.Add(Def(SubsystemKind::PointDefense, 0.12, 0.1, 0.3));
			layout.Add(Def(SubsystemKind::PointDefense, -0.12, 0.1, -0.3));
			layout.Add(Def(SubsystemKind::PointDefense, 0.12, -0.1, -0.3));
			layout.Add(Def(SubsystemKind::PointDefense, -0.12, -0.1, 0.3));
			for (int i = 0; i < turrets; i++) layout.Add(Def(SubsystemKind::LaserTurret, 0, i % 2 == 0 ? 0.14 : -0.14, 0.2 - 0.4 * i / cs::Math::Max(1, turrets - 1)));
			layout.Add(Def(SubsystemKind::ShieldGenerator, 0, 0.12, 0.35));
			layout.Add(Def(SubsystemKind::ShieldGenerator, 0, 0.12, -0.35));
			layout.Add(Def(SubsystemKind::Reactor, 0, 0, 0));
			s->Layout = layout;
			return s;
		}

		double PortShare(const cs::Ref<World>& world, const cs::Ref<Settlement>& port, StructureKind kind, cs::Nullable<IndustryKind> industry = std::nullopt)
		{
			int n = 0;
			double sum = 0;
			for (const auto& st : world->Infrastructure->Structures)
			{
				if (st->Settlement != port || st->Kind != kind || st->Real) continue;
				if (industry.has_value() && st->Industry != *industry) continue;
				n++;
				// One an enemy holds works for the enemy.
				if (st->Holder == nullptr) sum += StationDefence::Condition(st);
			}
			return n == 0 ? 1 : sum / n;
		}
	}

	const cs::Ref<ToggleSetting>& StationDefence::Enabled()
	{
		static const cs::Ref<ToggleSetting> s = cs::New<ToggleSetting>("war.stationsFight", SettingGroups::Simulation, "Stations fight and fall", true,
			"A port's shipyards, factories, habitats and depots stand in the fights over its world: they can be hurt, taken or destroyed, and the port loses their work.",
			"station shipyard factory habitat depot war battle capture");
		return s;
	}

	const cs::Ref<RangeSetting>& StationDefence::FactoryShare()
	{
		static const cs::Ref<RangeSetting> s = Share("war.stationFactoryShare", "Industry in factory stations", 0.6, "How much of its kind of industry a port loses with its factory station.");
		return s;
	}

	const cs::Ref<RangeSetting>& StationDefence::HabitatShare()
	{
		static const cs::Ref<RangeSetting> s = Share("war.stationHabitatShare", "Industry staffed from habitats", 0.2, "How much of its industry a port loses with its habitat.");
		return s;
	}

	const cs::Ref<RangeSetting>& StationDefence::DepotShare()
	{
		static const cs::Ref<RangeSetting> s = Share("war.stationDepotShare", "Propellant stored in depots", 0.7, "How much of its propellant storage a port loses with its depot.");
		return s;
	}

	const cs::Ref<RangeSetting>& StationDefence::RepairDays()
	{
		static const cs::Ref<RangeSetting> s = Days("war.stationRepairDays", "Station repair", 40, "Days a port takes to mend a station shot nearly dead.");
		return s;
	}

	const cs::Ref<RangeSetting>& StationDefence::RebuildDays()
	{
		static const cs::Ref<RangeSetting> s = Days("war.stationRebuildDays", "Station rebuilding", 120, "Days a port takes to rebuild a destroyed station.");
		return s;
	}

	const cs::Ref<RangeSetting>& StationDefence::RetakeDays()
	{
		static const cs::Ref<RangeSetting> s = Days("war.stationRetakeDays", "Held stations go home after", 20, "Days without a warship of its holder's over it before a port takes its station back.");
		return s;
	}

	const cs::Ref<RangeSetting>& StationDefence::Price()
	{
		static const cs::Ref<RangeSetting> s = cs::New<RangeSetting>("war.stationPrice", SettingGroups::Simulation, "Station rebuilding cost", 40, 0, 500, 5,
			"What rebuilding a destroyed station costs its owner, millions of credits. A repair costs its share of this.",
			[](double v) { return cs::Cat(cs::Fmt(v, "0"), " M cr"); }, "station repair rebuild cost war");
		return s;
	}

	const cs::Ref<RangeSetting>& StationDefence::HeldPay()
	{
		static const cs::Ref<RangeSetting> s = cs::New<RangeSetting>("war.stationHeldPay", SettingGroups::Simulation, "Pay of a held station", 150, 0, 5000, 25,
			"What a station held by an enemy earns its holder, thousands of credits a day.",
			[](double v) { return cs::Cat(cs::Fmt(v, "0"), " k cr/day"); }, "station captured held war income");
		return s;
	}

	bool StationDefence::On(const cs::Ref<World>& world)
	{
		return world != nullptr && world->Infrastructure != nullptr && world->Polities != nullptr && world->Polities->Command != nullptr
			&& world->Polities->Command->Acts(Enabled());
	}

	bool StationDefence::Fights(const cs::Ref<OrbitalStructure>& st)
	{
		return st != nullptr && !st->Real && !st->Wrecked && !st->Fighting && !st->AtLagrange() && st->Orbit != nullptr
			&& st->Settlement != nullptr && !st->Settlement->Fallen && !st->Settlement->Hidden && st->Owner() != nullptr
			&& (st->Kind == StructureKind::Shipyard || st->Kind == StructureKind::Factory || st->Kind == StructureKind::Habitat || st->Kind == StructureKind::Depot);
	}

	const cs::Ref<CombatSpec>& StationDefence::Yard()
	{
		static const cs::Ref<CombatSpec> s = Make("Orbital shipyard", 3.5, 16000, 5000, 6, 3, 300, 60);
		return s;
	}

	const cs::Ref<CombatSpec>& StationDefence::Factory()
	{
		static const cs::Ref<CombatSpec> s = Make("Factory station", 1.6, 11000, 3500, 5, 2, 200, 40);
		return s;
	}

	const cs::Ref<CombatSpec>& StationDefence::Habitat()
	{
		static const cs::Ref<CombatSpec> s = Make("Orbital habitat", 2.2, 14000, 6000, 4, 2, 400, 80);
		return s;
	}

	const cs::Ref<CombatSpec>& StationDefence::Depot()
	{
		static const cs::Ref<CombatSpec> s = Make("Propellant depot", 1.4, 7000, 2500, 3, 1, 80, 25);
		return s;
	}

	const cs::Ref<CombatSpec>& StationDefence::Of(StructureKind kind)
	{
		switch (kind)
		{
		case StructureKind::Shipyard: return Yard();
		case StructureKind::Habitat: return Habitat();
		case StructureKind::Depot: return Depot();
		default: return Factory();
		}
	}

	const cs::Ref<ShipCombat>& StationDefence::Arm(const cs::Ref<OrbitalStructure>& st)
	{
		if (st->Combat == nullptr) st->Combat = cs::New<ShipCombat>(Of(st->Kind));
		return st->Combat;
	}

	cs::String StationDefence::Word(const cs::Ref<OrbitalStructure>& st)
	{
		return st->Kind == StructureKind::Shipyard ? "shipyard" : st->Kind == StructureKind::Habitat ? "habitat" : st->Kind == StructureKind::Depot ? "depot" : "factory";
	}

	double StationDefence::Condition(const cs::Ref<OrbitalStructure>& st)
	{
		if (st->Wrecked) return 0;
		if (st->Combat == nullptr) return 1;
		return cs::Math::Max(0.0, cs::Math::Min(1.0, (st->Combat->HullFraction() - DeadShare) / (1 - DeadShare)));
	}

	bool StationDefence::Broken(const cs::Ref<OrbitalStructure>& st) { return st->Wrecked || (st->Combat != nullptr && !st->Combat->Alive()); }

	cs::String StationDefence::State(const cs::Ref<OrbitalStructure>& st)
	{
		if (st->Wrecked) return st->Rebuilt > 0 ? cs::Cat("wrecked, ", cs::Fmt(st->Rebuilt * 100, "0"), "% rebuilt") : cs::String("wrecked");
		if (st->Combat != nullptr && !st->Combat->Alive()) return "destroyed";
		double c = Condition(st);
		cs::String text;
		if (st->Holder != nullptr) text = cs::Cat("held by the ", st->Holder->Name);
		if (c <= 0) text = text.empty() ? cs::String("out of action") : cs::Cat(text, ", out of action");
		else if (c < 0.995) text = cs::Cat(text.empty() ? cs::String() : cs::Cat(text, ", "), "damaged, working at ", cs::Fmt(c * 100, "0"), "%");
		if (st->Fighting) text = text.empty() ? cs::String("under attack") : cs::Cat("under attack, ", text);
		return text;
	}

	void StationDefence::Apply(const cs::Ref<World>& world, const cs::Ref<Settlement>& port)
	{
		if (port == nullptr) return;
		double yards = PortShare(world, port, StructureKind::Shipyard);
		double hands = 1 - HabitatShare()->Value * (1 - PortShare(world, port, StructureKind::Habitat));
		for (const auto& f : port->Facilities)
		{
			if (f->Recipe->Kind == IndustryKind::Shipyard) { f->OrbitShare = yards; continue; }
			double works = 1 - FactoryShare()->Value * (1 - PortShare(world, port, StructureKind::Factory, f->Recipe->Kind));
			f->OrbitShare = works * (f->LifeSupport() ? 1 : hands);
		}
		port->DepotShare = 1 - DepotShare()->Value * (1 - PortShare(world, port, StructureKind::Depot));
	}

	void StationDefence::AfterFight(const cs::Ref<World>& world, const cs::Ref<BattleUnit>& u, double jd)
	{
		auto st = u->Structure;
		if (st == nullptr) return;
		st->Fighting = false;
		if (u->Dead) Wreck(world, st, jd);
		else Apply(world, st->Settlement);
	}

	void StationDefence::Wreck(const cs::Ref<World>& world, const cs::Ref<OrbitalStructure>& st, double jd)
	{
		auto port = st->Settlement;
		st->Wrecked = true;
		st->Combat = nullptr;
		st->Rebuilt = 0;
		st->Holder = nullptr;
		st->Unguarded = 0;
		if (port == nullptr) return;
		double was = port->DepotShare;
		Apply(world, port);
		if (st->Kind == StructureKind::Shipyard && PortShare(world, port, StructureKind::Shipyard) <= 0) port->BuildPoints = 0; // the hull on its last slip goes with it
		// A depot burns with what was in its tanks.
		if (st->Kind == StructureKind::Depot && was > 0)
			for (Good g : { Good::HeliumThree, Good::Hydrocarbons }) port->Stock[static_cast<int>(g)] *= cs::Math::Min(1.0, port->DepotShare / was);
		world->Log(jd, cs::Cat(st->Name, " is destroyed: ", port->Name, " loses its ", Word(st)), WorldEventKind::Loss, st->Body);
	}

	void StationDefence::Take(const cs::Ref<World>& world, const cs::Ref<OrbitalStructure>& st, const cs::Ref<Faction>& captor, double jd)
	{
		auto port = st->Settlement;
		if (port == nullptr || captor == nullptr || st->Combat == nullptr || st->Wrecked) return;
		// A new garrison aboard the hull as it is: the boarding is over, whoever won it.
		auto spec = Of(st->Kind);
		st->Combat = st->Combat->Refitted(spec, std::nullopt, -1, Interior::ForPlatform(spec->Crew, spec->Marines * CaptorGarrison));
		st->Unguarded = 0;
		cs::String what;
		if (captor->IsPirate)
		{
			captor->Treasury += HeldPay()->Value * 1000 * LootDays;
			st->Combat->Hull = cs::Math::Min(st->Combat->Hull, st->Combat->Spec->Hull * DeadShare * 0.5);
			what = cs::Cat(captor->Name, " strip ", st->Name, " and leave it dead in orbit");
		}
		else if (captor == port->Owner)
		{
			st->Holder = nullptr;
			what = cs::Cat("The ", captor->Name, " take back ", st->Name);
		}
		else
		{
			st->Holder = captor;
			what = cs::Cat("The ", captor->Name, " hold ", st->Name, ": its work is theirs, not ", port->Name, "'s");
		}
		Apply(world, port);
		world->Log(jd, what, WorldEventKind::Capture, st->Body);
	}

	void StationDefence::Daily(const cs::Ref<World>& world, double jd)
	{
		if (!On(world)) return;
		auto war = world->War;
		for (const auto& st : world->Infrastructure->Structures)
		{
			if (!st->Wrecked && st->Combat == nullptr && st->Holder == nullptr) continue;
			auto port = st->Settlement;
			if (port == nullptr) continue;
			if (war->BattleAt(st->Body) != nullptr) continue;
			st->Fighting = false; // a fight that was undone never brought it home
			auto keeper = st->Owner();
			if (st->Holder != nullptr)
			{
				st->Holder->Treasury += HeldPay()->Value * 1000 * Condition(st);
				bool guarded = false;
				for (const auto& s : world->Fleet->Ships())
				{
					if (s->Destroyed || s->Faction != st->Holder || !s->Spec->IsMilitary) continue;
					auto c = s->Controller();
					if (c->Orbit != nullptr && Fleet::IsAt(c, st->Body)) { guarded = true; break; }
				}
				st->Unguarded = guarded ? 0 : st->Unguarded + 1;
				bool taken = port->Owner == st->Holder, peace = !world->Diplomacy()->Hostile(port->Owner, st->Holder);
				if (taken || peace || st->Unguarded >= RetakeDays()->Value)
				{
					if (!taken) world->Log(jd, cs::Cat(st->Name, " is ", port->Name, "'s again: the ", st->Holder->Name, peace ? " hand it back" : " left it unguarded"), WorldEventKind::Capture, st->Body);
					st->Holder = nullptr;
					st->Unguarded = 0;
					keeper = st->Owner();
				}
			}
			// Nobody mends anything under an enemy's guns, nor for a port that is gone.
			if (keeper != nullptr && !port->Fallen && !war->EnemyNavyAt(st->Body, keeper))
			{
				double price = Price()->Value * 1e6;
				if (st->Wrecked)
				{
					double step = 1 / RebuildDays()->Value;
					if (keeper->Treasury >= price * step)
					{
						keeper->Treasury -= price * step;
						st->Rebuilt += step;
						if (st->Rebuilt >= 1 - 1e-9)
						{
							st->Wrecked = false;
							st->Rebuilt = 0;
							world->Log(jd, cs::Cat(port->Name, " has rebuilt ", st->Name), WorldEventKind::Economy, st->Body);
						}
					}
				}
				else if (st->Combat != nullptr)
				{
					double step = 1 / RepairDays()->Value;
					if (keeper->Treasury >= price * step * st->Combat->Damage())
					{
						keeper->Treasury -= price * step * st->Combat->Damage();
						st->Combat->Repair(step);
						st->Combat->FreeResupply();
					}
					// Whole again, and home: nothing to remember of the fight.
					if (st->Combat->Damage() <= 1e-6 && st->Holder == nullptr) st->Combat = nullptr;
				}
			}
			Apply(world, port);
		}
	}
}
