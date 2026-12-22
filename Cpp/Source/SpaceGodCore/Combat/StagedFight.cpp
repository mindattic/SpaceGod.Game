// US-T1219: fights the god sets up (see Combat/StagedFight.h).

#include "Combat/StagedFight.h"

#include "Combat/Battle.h"
#include "Combat/War.h"
#include "Combat/Wreck.h"
#include "Economy/Holdings.h"
#include "Fleet.h"
#include "Settings/GameSetting.h"
#include "Settings/Tuning.h"
#include "World.h"

namespace SpaceGod::Core
{
	namespace
	{
		// The ships are told apart by name, so a saved game still knows them.
		const cs::String Prefix = "Staged ";
		// Room between neighbours in a line, in lengths of the longer.
		constexpr double Spacing = 1.6;
		// Every other hull sits a little above or below the line, in lengths.
		constexpr double Stagger = 0.4;

		/// Where each of one side's hulls stands along its line, km from the middle: the biggest at the centre.
		cs::List<double> Line(const cs::List<cs::Ref<Ship>>& ships)
		{
			cs::List<double> at;
			double left = 0, right = 0;
			for (int i = 0; i < ships.Count(); i++)
			{
				double len = ships[i]->LengthKm() * Spacing;
				if (i == 0)
				{
					at.Add(0);
					left = right = len * 0.5;
				}
				else if (right <= left)
				{
					at.Add(right + len * 0.5);
					right += len;
				}
				else
				{
					at.Add(-(left + len * 0.5));
					left += len;
				}
			}
			return at;
		}
	}

	const cs::Ref<RangeSetting>& StagedFight::MaxHulls()
	{
		static const cs::Ref<RangeSetting> s = Tuning::Knob("staging", "maxHulls", "Hulls a side in a staged fight", 12, 1, 40, 1, "",
			TuningScope::Simulation, "The most hulls each side of a fight you stage may have.");
		return s;
	}

	const cs::Ref<RangeSetting>& StagedFight::OpenKm()
	{
		static const cs::Ref<RangeSetting> s = Tuning::Knob("staging", "openKm", "Staged fight's opening range", 14, 2, 60, 1, "km",
			TuningScope::Simulation, "How far apart the two lines of a fight you stage start.");
		return s;
	}

	bool StagedFight::IsStaged(const cs::Ref<Ship>& ship) { return ship != nullptr && ship->Name.rfind(Prefix, 0) == 0; }

	cs::Ref<Battle> StagedFight::Start(const cs::Ref<World>& world, const StagedSide& a, const StagedSide& b, int body, DVec3 offsetKm, DVec3 forward,
		double jd, cs::String& why)
	{
		const StagedSide* sides[2] = { &a, &b };
		int most = static_cast<int>(MaxHulls()->Value);
		for (const auto* side : sides)
		{
			if (side->Flag == nullptr || side->Hulls.Count() == 0) { why = "each side needs a flag and a hull"; return nullptr; }
			if (side->Hulls.Count() > most) { why = cs::Cat("no more than ", most, " hulls a side"); return nullptr; }
		}
		if (a.Flag == b.Flag) { why = "the two sides fly the same flag"; return nullptr; }
		Clear(world, jd);

		auto war = world->War;
		auto fleet = world->Fleet;
		forward = forward.LengthSquared() > 1e-12 ? forward.Normalized() : DVec3::UnitX;
		auto axis = DVec3::Cross(forward, cs::Math::Abs(forward.Z) < 0.9 ? DVec3::UnitZ : DVec3::UnitX).Normalized();
		double gap = OpenKm()->Value;
		// The whole opening is ahead of the eye, seen from the side.
		auto battle = war->NewBattle(body, jd, cs::List<cs::Ref<Ship>>(), cs::Nullable<DVec3>(offsetKm + forward * gap));
		battle->ApproachAxis = axis;
		battle->SideLeaders[0] = a.Flag;
		battle->SideLeaders[1] = b.Flag;
		auto up = DVec3::Cross(axis, forward).Normalized();
		int number = 0;
		for (int side = 0; side < 2; side++)
		{
			auto facing = axis * (side == 0 ? 1 : -1);
			cs::List<cs::Ref<Ship>> line;
			for (auto cls : sides[side]->Hulls)
			{
				auto ship = fleet->SpawnAt(cs::Cat(Prefix, ShipClassSpec::Of(cls)->DisplayName, " ", ++number), cls, sides[side]->Flag, body, battle->Anchor, facing, jd);
				ship->Ports = world->FreeShipPorts();
				line.Add(ship);
			}
			auto ranked = cs::OrderByDescending(line, [](const cs::Ref<Ship>& s) { return s->LengthKm(); });
			auto along = Line(ranked);
			for (int i = 0; i < ranked.Count(); i++)
			{
				// A line of battle: broad to the enemy, half the gap back from the middle, each clear of its own length.
				double lift = i % 2 == 0 ? 0 : ranked[i]->LengthKm() * Stagger;
				battle->AddShip(ranked[i], side, facing * -(gap * 0.5 + ranked[i]->LengthKm() * 0.5) + forward * along[i] + up * lift, facing);
			}
		}
		war->Battles.Add(battle);
		world->Log(jd, cs::Cat(battle->Name, ": the ", a.Flag->Name, " and the ", b.Flag->Name, " are set against each other, ", a.Hulls.Count(), " hulls to ", b.Hulls.Count()),
			WorldEventKind::Battle, body);
		war->Started(battle);
		return battle;
	}

	void StagedFight::Clear(const cs::Ref<World>& world, double jd)
	{
		auto war = world->War;
		cs::List<cs::Ref<Battle>> going;
		for (const auto& b : war->Battles)
			if (b->Units.Count() > 0 && IsStaged(b->Units[0]->Ship)) going.Add(b);
		for (const auto& b : going)
		{
			if (b->Ending) b->Ending(b); // as the war does before it settles one
			war->Resolve(b, jd);
		}
		for (const auto& ship : world->Fleet->Ships())
		{
			if (!IsStaged(ship) || ship == world->PilotedShip || ship->GateDeparted) continue;
			if (world->Holdings != nullptr && world->Holdings->Owns(ship)) continue;
			if (auto wreck = war->Wrecks->Of(ship)) war->Wrecks->Items.Remove(wreck);
			if (ship->Destroyed) continue;
			if (ship->Battle != nullptr) continue; // in someone else's fight: it stays in it
			war->HandOverCommand(ship);
			// Out of the fleet as a scrapped hull goes: no wreck, and nobody looks for it.
			ship->Scrapped = true;
			ship->Destroyed = true;
			ship->GateDeparted = true;
		}
	}
}
