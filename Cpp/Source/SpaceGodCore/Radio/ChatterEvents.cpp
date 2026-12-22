#include "Radio/ChatterEvents.h"

#include "Astro.h"
#include "BodyCatalog.h"
#include "Comms/Comms.h"
#include "Comms/Pilots.h"
#include "Infrastructure/Infrastructure.h"
#include "Sensors/Sensors.h"
#include "Economy/Economy.h"
#include "Economy/Settlement.h"
#include "Ephemeris.h"
#include "Fleet.h"
#include "Radio/ChatterLines.h"
#include "Ships.h"
#include "Systems/Galaxy.h"
#include "World.h"

namespace SpaceGod::Core
{
	namespace
	{
		/// <summary>The settlement on the event's body that is on the map, or null.</summary>
		const Settlement* SettlementAt(const World& world, int body)
		{
			if (body < 0 || world.Economy == nullptr) return nullptr;
			for (const auto& st : world.Economy->Settlements)
				if (st != nullptr && !st->Hidden && st->Body == body) return st.get();
			return nullptr;
		}

		/// <summary>The index in the fleet's factions of the first one the event names, or -1.</summary>
		int FactionNamed(const World& world, const cs::String& text)
		{
			if (world.Fleet == nullptr) return -1;
			const auto& factions = world.Fleet->Factions();
			for (int i = 0; i < factions.Count(); i++)
				if (factions[i] != nullptr && !cs::Strings::IsNullOrEmpty(factions[i]->Name) && cs::Strings::Contains(text, factions[i]->Name)) return i;
			return -1;
		}
	}

	void ChatterEvents::Pump(const cs::Ref<StarSystem>& at, int systemId, double jd, std::vector<Chatter>& out)
	{
		if (at == nullptr || at->World == nullptr || systemId < 0) return;
		const World& w = *at->World;
		const auto& events = w.Events;
		if (world != &w || jd < cursorJd)
		{
			world = &w;
			cursorJd = events.Count() > 0 ? cs::Math::Max(events[events.Count() - 1].Jd, jd) : jd;
			readAtCursor = 0;
			for (int i = events.Count() - 1; i >= 0 && events[i].Jd == cursorJd; i--) readAtCursor++;
			watched.clear();
			watchedJd = jd;
			return;
		}
		Traffic(*at, channels.For(at, systemId), systemId, jd, out);

		int first = events.Count();
		while (first > 0 && events.Count() - first < MaxBacklog && events[first - 1].Jd > cursorJd) first--;
		int atCursor = 0;
		while (first > 0 && events.Count() - first < MaxBacklog && events[first - 1].Jd == cursorJd)
		{
			first--;
			atCursor++;
		}
		first += cs::Math::Min(readAtCursor, atCursor);
		int last = cs::Math::Min(events.Count(), first + MaxPerPump);
		if (first >= last) return;

		const RadioChannelSet& set = channels.For(at, systemId);
		for (int i = first; i < last; i++)
		{
			Translate(*at, set, systemId, i, out);
			double e = events[i].Jd;
			if (e > cursorJd)
			{
				cursorJd = e;
				readAtCursor = 1;
			}
			else if (e == cursorJd) readAtCursor++;
		}
	}

	void ChatterEvents::Traffic(const StarSystem& at, const RadioChannelSet& set, int systemId, double jd, std::vector<Chatter>& out)
	{
		const World& w = *at.World;
		if (w.Fleet == nullptr || w.Economy == nullptr || w.Sensors == nullptr) return;
		const bool heard = (jd - watchedJd) * Astro::SecondsPerDay <= MaxTrafficStepS;
		watchedJd = jd;
		const auto& ships = w.Fleet->Ships();
		const int total = ships.Count();
		if (static_cast<int>(watched.size()) != total) watched.resize(static_cast<size_t>(total));
		if (total == 0) return;
		int calls = 0;
		for (int n = cs::Math::Min(total, ShipsPerPump); n > 0; n--)
		{
			if (watchCursor >= total) watchCursor = 0;
			const auto& s = ships[watchCursor];
			Watched& last = watched[static_cast<size_t>(watchCursor++)];
			if (s == nullptr) continue;
			const Watched was = last;
			last.Id = s->Id;
			last.Phase = static_cast<int>(s->Phase);
			last.Body = s->Ring != nullptr && (s->Phase == ShipPhase::Queued || s->Planetside()) ? s->Ring->Body
				: s->Phase == ShipPhase::Parked && s->Orbit != nullptr && !s->Orbit->Fixed ? s->Orbit->Body : -1;
			if (was.Id != s->Id || was.Phase == last.Phase || !heard || calls >= MaxTrafficPerPump) continue;
			// A follower goes where its leader's call has taken it; a raider asks nobody.
			if (s->Destroyed || s->GateDeparted || s->Scrapped || s->Derelict || s->IsEscort() || s->StrandedInFlight || s->Battle != nullptr
				|| s == w.PilotedShip || (s->Faction != nullptr && s->Faction->IsPirate)) continue;

			const auto from = static_cast<ShipPhase>(was.Phase);
			const bool underWay = from == ShipPhase::Transit || from == ShipPhase::Lane;
			const bool toOrbit = underWay && s->Phase == ShipPhase::Parked, toQueue = underWay && s->Phase == ShipPhase::Queued;
			const bool cleared = from == ShipPhase::Queued && s->Phase == ShipPhase::Descent;
			const bool leaves = (from == ShipPhase::Landed && s->Phase == ShipPhase::Ascent) || (from == ShipPhase::Parked && s->Phase == ShipPhase::Transit);
			if (!toOrbit && !toQueue && !cleared && !leaves) continue;
			const Settlement* settlement = SettlementAt(w, leaves ? was.Body : last.Body);
			if (settlement == nullptr || settlement->Fallen) continue;
			cs::Ref<Settlement> port;
			for (const auto& st : w.Economy->Settlements)
				if (st.get() == settlement) port = st;
			const RadioChannel* traffic = set.TrafficOf(port);
			if (traffic == nullptr) continue;

			RadioMessage m;
			m.SystemId = systemId;
			m.ChannelId = traffic->Id;
			m.Args[0] = port->Id;
			m.Args[1] = s->CargoTonnes > 0 ? static_cast<int>(s->CargoGood) : -1;
			m.Id = Characters::Mix(static_cast<uint32_t>(s->Id) ^ Characters::Mix(static_cast<uint32_t>(static_cast<int64_t>(jd * Astro::SecondsPerDay))));
			const uint64_t ship = ChatterLines::EmitterKey(CommsParty::OfShip(s)), station = ChatterLines::EmitterKey(CommsParty::OfStation(port));
			auto say = [&](bool byShip, ChatterSituation situation, double afterS)
			{
				RadioMessage call = m;
				call.SentJd = jd + afterS / Astro::SecondsPerDay;
				call.EmitterKey = byShip ? ship : station;
				call.AddresseeKey = byShip ? station : ship;
				call.Power = byShip ? RadioPower::Ship : RadioPower::Station;
				call.FactionId = byShip && s->Faction != nullptr ? w.Fleet->Factions().IndexOf(s->Faction) : -1;
				call.OriginKm = byShip ? w.Sensors->HelioOf(s, jd) : at.Ephemeris->HelioAt(port->Body, jd);
				call.Situation = static_cast<uint16_t>(situation);
				out.push_back({ call, {} });
				m.Id = Characters::Mix(m.Id);
			};
			if (toOrbit || toQueue) say(true, ChatterSituation::DockingRequest, 0);
			if (toOrbit) say(false, ChatterSituation::Clearance, ClearanceReplyS);
			if (cleared) say(false, ChatterSituation::Clearance, 0);
			if (leaves) say(true, ChatterSituation::Departure, 0);
			calls++;
		}
	}

	void ChatterEvents::Translate(const StarSystem& at, const RadioChannelSet& set, int systemId, int eventIndex, std::vector<Chatter>& out) const
	{
		const World& w = *at.World;
		const WorldEvent& e = w.Events[eventIndex];

		RadioMessage m;
		m.SystemId = systemId;
		m.SentJd = e.Jd;
		if (at.Ephemeris != nullptr && at.Ephemeris->Catalog != nullptr && e.Body >= 0 && e.Body < at.Ephemeris->Catalog->Count())
			m.OriginKm = at.Ephemeris->Helio(e.Body);
		const Settlement* port = SettlementAt(w, e.Body);
		if (port != nullptr) m.Args[0] = port->Id;

		auto add = [&out](RadioMessage message, uint32_t channelId, RadioPower power, uint8_t priority, ChatterSituation situation, const cs::String& text)
		{
			message.ChannelId = channelId;
			message.Power = power;
			message.Priority = priority;
			message.Situation = static_cast<uint16_t>(situation);
			out.push_back({ message, text });
		};
		auto net = [&](int faction) -> const RadioChannel*
		{
			if (faction < 0) return nullptr;
			return set.FleetOf(w.Fleet->Factions()[faction]);
		};

		switch (e.Kind)
		{
		case WorldEventKind::Battle:
		{
			int faction = FactionNamed(w, e.Text);
			if (const RadioChannel* fleet = net(faction))
			{
				RadioMessage callout = m;
				callout.FactionId = faction;
				add(callout, fleet->Id, RadioPower::Ship, 2, ChatterSituation::BattleCallout, {});
			}
			add(m, set.Guard().Id, RadioPower::Station, 2, ChatterSituation::ContactReport, e.Text);
			break;
		}
		case WorldEventKind::Capture:
		{
			int faction = FactionNamed(w, e.Text);
			if (const RadioChannel* fleet = net(faction))
			{
				m.FactionId = faction;
				add(m, fleet->Id, RadioPower::Ship, 1, ChatterSituation::BattleOver, e.Text);
			}
			break;
		}
		case WorldEventKind::Loss:
			add(m, set.Guard().Id, RadioPower::Ship, 3, ChatterSituation::Distress, {});
			break;
		case WorldEventKind::Launch:
		{
			const RadioChannel* traffic = nullptr;
			if (port != nullptr)
				for (const auto& st : w.Economy->Settlements)
					if (st.get() == port)
					{
						traffic = set.TrafficOf(st);
						break;
					}
			add(m, traffic != nullptr ? traffic->Id : set.Civil().Id, RadioPower::Station, 0, ChatterSituation::Departure, {});
			break;
		}
		case WorldEventKind::Law:
		{
			int faction = FactionNamed(w, e.Text);
			const RadioChannel* fleet = net(faction);
			if (fleet != nullptr) m.FactionId = faction;
			add(m, fleet != nullptr ? fleet->Id : set.Civil().Id, RadioPower::Station, 1, ChatterSituation::BountyNotice, e.Text);
			break;
		}
		case WorldEventKind::Economy:
		case WorldEventKind::Market:
			add(m, set.Civil().Id, RadioPower::Station, 0, ChatterSituation::TradeQuote, e.Text);
			break;
		default:
			break;
		}
	}
}
