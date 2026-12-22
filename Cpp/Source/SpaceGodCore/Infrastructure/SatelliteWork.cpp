// US-T1221: a held satellite's sweep, relay and jamming (see Infrastructure/SatelliteWork.h).

#include "Infrastructure/SatelliteWork.h"

#include "BodyDefinition.h"
#include "Combat/Battle.h"
#include "Combat/War.h"
#include "Economy/Economy.h"
#include "Economy/Settlement.h"
#include "Ephemeris.h"
#include "Fleet.h"
#include "Infrastructure/Infrastructure.h"
#include "Infrastructure/Satellite.h"
#include "Settings/GameSetting.h"
#include "Settings/Tuning.h"
#include "Ships.h"
#include "World.h"

namespace SpaceGod::Core
{
	namespace
	{
		// How long a hull stays jammed after the beam was last on it, battle seconds: over the gap between two updates.
		constexpr double JamHoldS = 5;

		int Relay(const cs::Ref<World>& world, const cs::Ref<Satellite>& s, double jd)
		{
			auto listener = SatelliteWork::Listener(world, s);
			if (listener == nullptr || world->Sensors == nullptr) return 0;
			auto book = world->Sensors->PictureOf(listener);
			if (book == nullptr) return 0;
			auto centre = world->Ephemeris->HelioAt(s->Body->Index, jd);
			auto at = centre + s->OffsetKm;
			auto suite = SatelliteWork::Suite();
			int told = 0;
			for (const auto& ship : world->Fleet->Ships())
			{
				if (ship->Destroyed || ship->GateDeparted || ship->Faction == listener || ship->Planetside() || !world->Fleet->IsPresent(ship)) continue;
				auto state = world->Fleet->StateOf(ship, jd);
				if (!s->Covers(state.HelioKm - centre)) continue;
				double signature = Signatures::Of(ship, state.Burning);
				auto level = Sensors::Resolve(suite, signature, (state.HelioKm - at).Length(), Signatures::Transponder(ship));
				if (level == ContactLevel::None) continue;
				told++;
				// Never over a better look of the listener's own.
				auto held = book->Of(ship);
				if (held == nullptr || held->Now < level) book->Observe(ship, level, state.HelioKm, signature, jd);
			}
			return told;
		}

		int Jam(const cs::Ref<World>& world, const cs::Ref<Satellite>& s)
		{
			int jammed = 0;
			double reach = SatelliteWork::JamRangeKm()->Value;
			for (const auto& b : world->War->Battles)
			{
				if (b->Body != s->Body->Index) continue;
				for (const auto& u : b->Units)
				{
					auto at = b->Anchor + u->Pos;
					if (!u->Present() || (at - s->OffsetKm).Length() > reach || !s->Covers(at)) continue;
					u->JammedUntilS = b->Seconds + JamHoldS;
					jammed++;
				}
			}
			return jammed;
		}
	}

	const cs::Ref<RangeSetting>& SatelliteWork::SweepRange()
	{
		static const cs::Ref<RangeSetting> s = Tuning::Knob("satellites", "sweepRange", "Satellite sweep: reach", 5, 1, 20, 0.5, "x",
			TuningScope::Simulation, "How many times as far a satellite you hold sees down its beam while it sweeps.");
		return s;
	}

	const cs::Ref<RangeSetting>& SatelliteWork::SweepResolution()
	{
		static const cs::Ref<RangeSetting> s = Tuning::Knob("satellites", "sweepResolution", "Satellite sweep: detail", 3, 1, 10, 0.5, "x",
			TuningScope::Simulation, "How many times as finely a satellite you hold sees down its beam while it sweeps.");
		return s;
	}

	const cs::Ref<RangeSetting>& SatelliteWork::JamRangeKm()
	{
		static const cs::Ref<RangeSetting> s = Tuning::Knob("satellites", "jamRangeKm", "Satellite jamming: reach", 50000, 1000, 1000000, 1000, "km",
			TuningScope::Simulation, "How far off a satellite you hold can jam a fight in its beam.");
		return s;
	}

	const cs::Ref<RangeSetting>& SatelliteWork::JamAccuracy()
	{
		static const cs::Ref<RangeSetting> s = Tuning::Knob("satellites", "jamAccuracy", "Satellite jamming: strength", 0.4, 0, 0.95, 0.05, "",
			TuningScope::Simulation, "How much of their accuracy ships in a jamming satellite's beam lose.");
		return s;
	}

	SensorSuite SatelliteWork::SweepSuite() { return SensorSuite(RangeKm * SweepRange()->Value, Resolution * SweepResolution()->Value); }

	cs::Ref<Faction> SatelliteWork::Listener(const cs::Ref<World>& world, const cs::Ref<Satellite>& s)
	{
		if (world == nullptr || world->Economy == nullptr || s == nullptr || s->Body == nullptr) return nullptr;
		cs::Ref<Settlement> biggest;
		for (const auto& st : world->Economy->At(s->Body->Index))
			if (st->Owner != nullptr && (biggest == nullptr || st->Population > biggest->Population)) biggest = st;
		return biggest != nullptr ? biggest->Owner : nullptr;
	}

	void SatelliteWork::Advance(const cs::Ref<World>& world, double jd)
	{
		for (const auto& c : world->Infrastructure->Constellations)
			for (const auto& [index, s] : c->Flying)
			{
				(void)index;
				if (s == nullptr || !s->Held()) continue;
				s->Reached = s->Command.Job == SatelliteJob::Relay ? Relay(world, s, jd) : s->Command.Job == SatelliteJob::Jam ? Jam(world, s) : 0;
			}
	}
}
