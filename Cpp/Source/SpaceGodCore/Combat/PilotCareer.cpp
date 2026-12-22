// US-T812: the pilot's career and the missions the war offers them (see Combat/PilotCareer.h).

#include "Combat/PilotCareer.h"

#include "BodyCatalog.h"
#include "BodyDefinition.h"
#include "Combat/Battle.h"
#include "Combat/CombatState.h"
#include "Combat/Diplomacy.h"
#include "Combat/Dogfighting.h"
#include "Combat/TacticalWriteBack.h"
#include "Combat/War.h"
#include "Combat/Wreck.h"
#include "Difficulty.h"
#include "Economy/Economy.h"
#include "Economy/Goods.h"
#include "Economy/Holdings.h"
#include "Economy/Settlement.h"
#include "Ephemeris.h"
#include "Events/EventDirector.h"
#include "Events/Opportunity.h"
#include "Fleet.h"
#include "Law/Law.h"
#include "Persistence/ObjectGraph.h"
#include "ScaleModel.h"
#include "Settings/GameSetting.h"
#include "Ships.h"
#include "World.h"

namespace SpaceGod::Core
{
	namespace
	{
		constexpr const char* CareerOperationWords[] = {
			"Hammerfall", "Lantern", "Iron Veil", "Nightjar", "Cold Harbor", "Sabre", "Long Watch", "Ember",
			"Black Tide", "Kestrel", "Bulwark", "Far Light", "Thunderhead", "Silent Oath", "Gauntlet", "Meridian",
		};

		/// The merit at which each rank is reached (RankCount entries, the first 0).
		constexpr double CareerRankMerit[] = { 0, 20, 50, 100, 180, 300, 500, 800 };

		constexpr const char* CareerRankNames[] = {
			"Ensign", "Lieutenant (j.g.)", "Lieutenant", "Lieutenant Commander", "Commander", "Captain", "Commodore", "Rear Admiral",
		};

		cs::String CareerName(const cs::Ref<Faction>& f, const char* none)
		{
			return f != nullptr && !f->Name.empty() ? f->Name : cs::String(none);
		}

		cs::String CareerShipName(const cs::Ref<Ship>& s)
		{
			return s != nullptr && !s->Name.empty() ? s->Name : cs::String("the target");
		}

		bool CareerAlive(const cs::Ref<BattleUnit>& u)
		{
			return !u->Dead && !u->Captured && (u->Combat == nullptr || !u->Combat->Disabled());
		}

		/// A station's side in a fight under way (its first standing platform, in unit order), or -1.
		int CareerStationSide(const cs::Ref<Battle>& b)
		{
			for (const auto& u : b->Units)
				if (u->Kind == UnitKind::Platform && u->Platform != nullptr && CareerAlive(u) && u->Side >= 0 && u->Side <= 1) return u->Side;
			return -1;
		}

		/// The first standing capital in a fight under way, in unit order, or null.
		cs::Ref<BattleUnit> CareerCapital(const cs::Ref<Battle>& b)
		{
			for (const auto& u : b->Units)
				if (u->Kind == UnitKind::Ship && u->Ship != nullptr && u->Side >= 0 && u->Side <= 1 && CareerAlive(u) && WeakPoints::IsCapital(u)) return u;
			return nullptr;
		}

		/// The side of a fight between ships that would ask for help against a group (US-T1206): a lawful one facing two hulls
		/// or more, the outnumbered of two; -1 for neither.
		int CareerStrikeSide(const cs::Ref<Battle>& b)
		{
			int ships[2] = { 0, 0 };
			for (const auto& u : b->Units)
				if (u->Kind == UnitKind::Ship && u->Ship != nullptr && u->Side >= 0 && u->Side <= 1 && CareerAlive(u)) ships[u->Side]++;
			int side = -1;
			for (int s = 0; s < 2; s++)
			{
				const auto& leader = b->SideLeaders[s];
				if (leader == nullptr || leader->IsPirate || ships[s] == 0 || ships[1 - s] < 2) continue;
				if (side < 0 || ships[s] < ships[side]) side = s;
			}
			return side;
		}

		/// A port that still takes ships in (US-T1206).
		bool CareerPortStands(const cs::Ref<Settlement>& s)
		{
			return s != nullptr && !s->Fallen && s->Owner != nullptr && s->Population > 0;
		}

		/// Whether the port's owner would send the pilot anywhere: lawful, on the charts, and not at war with the flag they fly.
		bool CareerPatronPort(const cs::Ref<World>& world, const cs::Ref<Settlement>& s)
		{
			if (!CareerPortStands(s) || s->Owner->IsPirate || s->Hidden) return false;
			auto diplomacy = world->Diplomacy();
			auto hull = world->PilotedShip;
			return diplomacy == nullptr || hull == nullptr || hull->Faction == nullptr || !diplomacy->Hostile(hull->Faction, s->Owner);
		}

		/// The candidate a mission numbered `id` takes, so one offer after another is not the same one.
		template <typename T>
		const T& CareerPick(const cs::List<T>& from, int id) { return from[id % static_cast<int>(from.Count())]; }
	}

	const char* ToString(MissionKind v)
	{
		switch (v)
		{
		case MissionKind::EscortConvoy: return "EscortConvoy";
		case MissionKind::InterceptRaid: return "InterceptRaid";
		case MissionKind::StrikeCapital: return "StrikeCapital";
		case MissionKind::DefendStation: return "DefendStation";
		case MissionKind::Recon: return "Recon";
		case MissionKind::Salvage: return "Salvage";
		case MissionKind::Ferry: return "Ferry";
		case MissionKind::StrikeGroup: return "StrikeGroup";
		}
		return "?";
	}

	const char* PilotCareer::KindName(MissionKind kind)
	{
		switch (kind)
		{
		case MissionKind::EscortConvoy: return "Escort";
		case MissionKind::InterceptRaid: return "Intercept";
		case MissionKind::StrikeCapital: return "Strike capital";
		case MissionKind::DefendStation: return "Defend station";
		case MissionKind::Recon: return "Recon";
		case MissionKind::Salvage: return "Salvage";
		case MissionKind::Ferry: return "Ferry";
		case MissionKind::StrikeGroup: return "Strike group";
		}
		return "?";
	}

	const cs::Ref<RangeSetting>& PilotCareer::MissionPay()
	{
		static const cs::Ref<RangeSetting> s = cs::New<RangeSetting>("missions.pay", SettingGroups::Simulation, "Mission pay", 100, 0, 5000, 10,
			"What an ordinary mission pays, thousands of credits. A strike on a capital pays more, a ferry run less, and the difficulty scales them all.",
			[](double v) { return cs::Cat(cs::Fmt(v, "0"), " k cr"); }, "mission pay credits reward career");
		return s;
	}

	double PilotCareer::PayShare(MissionKind kind)
	{
		switch (kind)
		{
		case MissionKind::EscortConvoy: return 0.6;
		case MissionKind::InterceptRaid: return 0.9;
		case MissionKind::StrikeCapital: return 2.5;
		case MissionKind::DefendStation: return 1.8;
		case MissionKind::Recon: return 0.7;
		case MissionKind::Salvage: return 0.8;
		case MissionKind::Ferry: return 0.5;
		case MissionKind::StrikeGroup: return 1.4;
		}
		return 0;
	}

	double PilotCareer::PayOf(const cs::Ref<Mission>& m) { return m != nullptr && m->Pay > 0 ? Difficulty::PayFor(true, m->Pay) : 0; }

	void PilotCareer::Price(const cs::Ref<Mission>& m)
	{
		m->Pay = MissionPay()->Value * 1000 * PayShare(m->Kind);
		// A patron offers no more than it holds; a mission nobody in particular sends is paid by the lane patrol.
		if (m->Patron != nullptr) m->Pay = cs::Math::Floor(cs::Math::Max(0.0, cs::Math::Min(m->Pay, m->Patron->Treasury)));
	}

	void PilotCareer::PayOut(const cs::Ref<World>& world, const cs::Ref<Mission>& m, cs::String& notes)
	{
		auto hull = world->PilotedShip;
		auto purse = world->Holdings != nullptr ? world->Holdings->House : hull != nullptr ? hull->Purse() : nullptr;
		if (purse == nullptr || m->Pay <= 0) return;
		// As the director pays (EventDirector::Pay): the patron parts with what it offered, the difficulty scales what arrives.
		double owed = m->Pay;
		if (m->Patron != nullptr && m->Patron != purse)
		{
			owed = cs::Math::Max(0.0, cs::Math::Min(owed, m->Patron->Treasury));
			m->Patron->Treasury -= owed;
		}
		m->Paid = Difficulty::PayFor(true, owed);
		purse->Treasury += m->Paid;
		notes += m->Paid > 0 ? cs::Cat("Paid: ", cs::Fmt(m->Paid, "N0"), " cr.\n") : cs::Cat("Not paid: ", CareerName(m->Patron, "the patron"), " has nothing left to pay with.\n");
	}

	int Mission::GoalBody() const
	{
		if (!IsFlight()) return -1;
		auto port = Port();
		return port != nullptr ? port->Body : Leg == 0 && Wreck != nullptr ? Wreck->Body : -1;
	}

	cs::String Mission::NextStep() const
	{
		cs::String to = To != nullptr ? To->Name : cs::String("port");
		cs::String from = From != nullptr ? From->Name : Wreck != nullptr ? Wreck->Name : cs::String("the marker");
		switch (Kind)
		{
		case MissionKind::Recon:
			return Leg == 0 ? cs::Cat("fly within ", cs::Fmt(PilotCareer::ReconKm, "N0"), " km of ", from) : cs::Cat("bring the report to ", to);
		case MissionKind::Salvage:
			return Leg == 0 ? cs::Cat("fly within ", cs::Fmt(PilotCareer::WreckKm, "N0"), " km of ", from) : cs::Cat("bring the flight recorder to ", to);
		case MissionKind::Ferry:
			return Leg == 0 ? cs::Cat("load at ", from) : cs::Cat("deliver the load to ", to);
		default: return cs::Cat("fly to ", Ship != nullptr ? Ship->Name : cs::String("the marker"));
		}
	}

	const char* ToString(MissionState v)
	{
		switch (v)
		{
		case MissionState::Offered: return "Offered";
		case MissionState::Accepted: return "Accepted";
		case MissionState::Succeeded: return "Succeeded";
		case MissionState::Failed: return "Failed";
		}
		return "?";
	}

	cs::Ref<PilotCareer> PilotCareer::Find(const cs::Ref<World>& world)
	{
		return world != nullptr && world->War != nullptr ? world->War->Career : nullptr;
	}

	cs::Ref<PilotCareer> PilotCareer::Of(const cs::Ref<World>& world)
	{
		if (world == nullptr || world->War == nullptr) return nullptr;
		auto& c = world->War->Career;
		if (c == nullptr) c = cs::New<PilotCareer>();
		return c;
	}

	const char* PilotCareer::RankName(int rank)
	{
		return CareerRankNames[cs::Math::Max(0, cs::Math::Min(RankCount - 1, rank))];
	}

	cs::String PilotCareer::CleanCallsign(const cs::String& name)
	{
		cs::String out;
		for (char c : cs::Strings::Trim(name))
			if (static_cast<unsigned char>(c) >= 0x20) out += c;
		size_t n = std::min(out.size(), static_cast<size_t>(MaxCallsign));
		while (n > 0 && n < out.size() && (static_cast<unsigned char>(out[n]) & 0xC0) == 0x80) n--; // never half a letter
		return cs::Strings::Trim(cs::String(out.substr(0, n)));
	}

	int PilotCareer::RankAt(double merit)
	{
		int rank = 0;
		for (int i = 1; i < RankCount; i++)
			if (merit >= CareerRankMerit[i]) rank = i;
		return rank;
	}

	cs::Ref<Mission> PilotCareer::OpenMission(int id) const
	{
		for (const auto& m : Missions)
			if (m->Id == id) return m;
		return nullptr;
	}

	cs::Ref<Mission> PilotCareer::AcceptedMission() const
	{
		for (const auto& m : Missions)
			if (m->State == MissionState::Accepted) return m;
		return nullptr;
	}

	bool PilotCareer::Accept(const cs::Ref<Mission>& m)
	{
		if (m == nullptr || !m->IsOpen() || !Missions.Contains(m)) return false;
		for (const auto& o : Missions)
			if (o->State == MissionState::Accepted) o->State = MissionState::Offered;
		m->State = MissionState::Accepted;
		return true;
	}

	bool PilotCareer::Known(const cs::String& key) const
	{
		for (const auto& m : Missions)
			if (m->SourceKey == key) return true;
		for (const auto& m : History)
			if (m->SourceKey == key) return true;
		return false;
	}

	cs::Ref<Mission> PilotCareer::Add(MissionKind kind, const cs::String& key, double jd, double expiresJd)
	{
		auto m = cs::New<Mission>();
		m->Id = NextId++;
		m->Kind = kind;
		m->SourceKey = key;
		m->OfferedJd = jd;
		m->ExpiresJd = expiresJd;
		constexpr unsigned words = static_cast<unsigned>(sizeof(CareerOperationWords) / sizeof(CareerOperationWords[0]));
		m->Title = cs::Cat("Operation ", CareerOperationWords[static_cast<unsigned>(m->Id * 7 + static_cast<int>(kind)) % words]);
		Missions.Add(m);
		return m;
	}

	void PilotCareer::Update(const cs::Ref<World>& world, double jd, DVec3 playerHelioKm)
	{
		if (world == nullptr || world->War == nullptr) return;
		auto c = Find(world);
		if (c == nullptr)
		{
			c = Of(world);
			c->OpeningPending = true;
			c->OpeningDueJd = jd + c->OpeningWithinSeconds / Astro::SecondsPerDay;
		}
		if (c->OpeningPending && jd >= c->OpeningDueJd)
		{
			c->OpeningPending = false;
			if (c->SeedOpening(world, jd, playerHelioKm)) c->NextScanJd = jd;
		}
		if (auto flown = c->AcceptedMission(); flown != nullptr && flown->IsFlight()) c->Fly(world, flown, jd); // US-T1206: every frame
		if (jd < c->NextScanJd) return;
		c->NextScanJd = jd + ScanIntervalDays;

		// The taken-up mission's ship drawn into a fight: that fight is the one to fly.
		for (int i = c->Missions.Count() - 1; i >= 0; i--)
		{
			auto m = c->Missions[i];
			if (m->IsFlight())
			{
				// US-T1206: one taken up is settled as it is flown (Fly); an offer lapses with its day, its port or its wreck.
				if (m->State == MissionState::Accepted) continue;
				bool there = m->Leg > 0 || (m->Wreck != nullptr ? world->War->Wrecks != nullptr && world->War->Wrecks->Items.Contains(m->Wreck) : CareerPortStands(m->From));
				if (jd >= m->ExpiresJd || !there || !CareerPortStands(m->To)) c->Missions.RemoveAt(i);
				continue;
			}
			if (m->Battle == nullptr && m->Ship != nullptr && m->Ship->Battle != nullptr && !m->Ship->Battle->Over)
			{
				m->Battle = m->Ship->Battle;
				auto u = m->Battle->UnitOf(m->Ship);
				if (u != nullptr) m->Side = m->Kind == MissionKind::EscortConvoy ? u->Side : 1 - u->Side;
			}
			bool fightOver = m->Battle != nullptr && m->Battle->Over;
			bool opportunityOver = m->Opportunity != nullptr && !m->Opportunity->IsActive();
			if (m->State == MissionState::Accepted)
			{
				// Settled by the fight's booking (OnFlown) when flown; a fight over without one was never flown.
				if (fightOver) c->Settle(world, m, false, "The fight ended without you in it.", jd);
				else if (m->Battle == nullptr && m->Ship != nullptr && m->Ship->Destroyed)
					c->Settle(world, m, false, "The ship was lost before a fight was joined.", jd);
				else if (m->Battle == nullptr && opportunityOver)
				{
					bool done = m->Opportunity->State == OpportunityState::Completed;
					c->Settle(world, m, done, done ? cs::String("Seen through.") : cs::Cat("It ended without you: ", m->Opportunity->Outcome), jd);
				}
				continue;
			}
			if (fightOver || (m->Battle == nullptr && opportunityOver) || jd >= m->ExpiresJd || (m->Ship != nullptr && m->Ship->Destroyed))
				c->Missions.RemoveAt(i);
		}
		c->Offer(world, jd);
	}

	bool PilotCareer::SeedOpening(const cs::Ref<World>& world, double jd, DVec3 playerHelioKm)
	{
		// Only when the pilot has nothing to fly yet: no fight under way, no mission on the board.
		for (const auto& b : world->War->Battles)
			if (!b->Over) return false;
		for (const auto& m : Missions)
			if (m->State == MissionState::Offered && !m->IsFlight()) return false; // US-T1206: a ferry run is no fight
		auto pirates = world->Pirates;
		if (pirates == nullptr || world->Sol == nullptr || world->Fleet == nullptr) return false;
		// The world (not a star) nearest the pilot.
		int body = -1;
		double bestKm = cs::Double::MaxValue;
		for (const auto& b : world->Catalog()->Bodies())
		{
			if (!b->IsVisible() || b->IsStar()) continue;
			double d = (world->Ephemeris->HelioAt(b->Index, jd) - playerHelioKm).Length();
			if (d < bestKm)
			{
				bestKm = d;
				body = b->Index;
			}
		}
		if (body < 0) return false;

		// Raiders between the world and the pilot, a Sol frigate between them and the pilot, all facing off.
		DVec3 at = playerHelioKm - world->Ephemeris->HelioAt(body, jd);
		DVec3 out = at.LengthSquared() > 0 ? at.Normalized() : DVec3(1, 0, 0);
		const auto& names = world->RaiderNames.Count() > 0 ? world->RaiderNames : cs::List<cs::String>{ "Gallows Bird", "Red Meridian" };
		for (int i = 0; i < 2; i++)
			world->Fleet->SpawnAt(names[i % names.Count()], ShipClass::Destroyer, pirates, body, at - out * (300.0 + 200.0 * i), out, jd);
		world->Fleet->SpawnAt("SFS Vigilant", ShipClass::Frigate, world->Sol, body, at - out * 50.0, out * -1.0, jd);
		return world->War->TryStartBattle(body, pirates, jd) != nullptr;
	}

	void PilotCareer::Offer(const cs::Ref<World>& world, double jd)
	{
		// Fights under way, in the war's order: a station to hold, else a capital to break.
		for (const auto& b : world->War->Battles)
		{
			if (Missions.Count() >= MaxOpen) return;
			if (b->Over) continue;
			auto key = cs::Cat("battle:", b->Id);
			if (Known(key)) continue;
			int station = CareerStationSide(b);
			if (station >= 0)
			{
				auto patron = b->SideLeaders[station];
				if (patron == nullptr) continue;
				auto m = Add(MissionKind::DefendStation, key, jd, jd + OfferDays);
				m->Patron = patron;
				m->Enemy = b->SideLeaders[1 - station];
				m->Battle = b;
				Price(m);
				m->Side = station;
				m->Briefing = cs::Cat(m->Title, ": DEFEND STATION\n",
					"Command: ", CareerName(patron, "Station command"), "\n",
					"Situation: ", b->Name, " is under attack by ", CareerName(m->Enemy, "hostile forces"), ". The station's guns cannot hold alone.\n",
					"Objectives:\n  1. Launch into ", b->Name, " and engage the attackers.\n  2. Keep the station standing until its side holds the field.\n",
					"Debrief: success if ", CareerName(patron, "the defenders"), " hold the field.");
				continue;
			}
			auto capital = CareerCapital(b);
			if (capital == nullptr)
			{
				int strike = Offers(MissionKind::StrikeGroup) ? -1 : CareerStrikeSide(b);
				if (strike < 0) continue;
				auto m = Add(MissionKind::StrikeGroup, key, jd, jd + OfferDays);
				m->Patron = b->SideLeaders[strike];
				m->Enemy = b->SideLeaders[1 - strike];
				m->Battle = b;
				m->Side = strike;
				Price(m);
				m->Briefing = cs::Cat(m->Title, ": STRIKE GROUP\n",
					"Command: ", CareerName(m->Patron, "Fleet command"), "\n",
					"Situation: a ", CareerName(m->Enemy, "hostile"), " group is pressing our ships in ", b->Name, ".\n",
					"Objectives:\n  1. Launch into ", b->Name, " and engage the group.\n  2. Break it: win the field, or destroy ", StrikeKills, " of its hulls.\n",
					"Debrief: success if the field is won or ", StrikeKills, " hulls are destroyed.");
				continue;
			}
			int side = 1 - capital->Side;
			auto patron = b->SideLeaders[side];
			if (patron == nullptr) continue;
			auto m = Add(MissionKind::StrikeCapital, key, jd, jd + OfferDays);
			m->Patron = patron;
			m->Enemy = b->SideLeaders[capital->Side];
			m->Ship = capital->Ship;
			m->Battle = b;
			m->Side = side;
			Price(m);
			m->Briefing = cs::Cat(m->Title, ": STRIKE CAPITAL\n",
				"Command: ", CareerName(patron, "Fleet command"), "\n",
				"Situation: the ", CareerName(m->Enemy, "enemy"), " capital ", CareerShipName(m->Ship), " anchors their line in ", b->Name, ".\n",
				"Objectives:\n  1. Launch into ", b->Name, " and close on ", CareerShipName(m->Ship), ".\n  2. Destroy, take or disable an enemy capital.\n",
				"Debrief: success if at least one enemy capital is crippled.");
		}

		OfferFlights(world, jd);

		// The director's open opportunities, in its order: escorts and intercepts.
		auto director = world->Adventures;
		if (director == nullptr) return;
		for (const auto& op : director->Active)
		{
			if (Missions.Count() >= MaxOpen) return;
			bool escort = op->Kind == OpportunityKind::ConvoyEscort;
			if (!escort && op->Kind != OpportunityKind::PirateAmbush) continue;
			if (op->Ship == nullptr || op->Ship->Destroyed) continue;
			auto key = cs::Cat("opportunity:", op->Id);
			if (Known(key)) continue;
			auto m = Add(escort ? MissionKind::EscortConvoy : MissionKind::InterceptRaid, key, jd, op->ExpiresJd);
			m->Patron = op->Patron;
			m->Ship = op->Ship;
			m->Opportunity = op;
			Price(m);
			if (escort)
			{
				m->Enemy = nullptr;
				m->Briefing = cs::Cat(m->Title, ": ESCORT CONVOY\n",
					"Command: ", CareerName(op->Patron, "The convoy's owners"), "\n",
					"Situation: ", CareerShipName(op->Ship), " is riding a lane with a record of raids. ", op->Title, ".\n",
					"Objectives:\n  1. Join ", CareerShipName(op->Ship), " and ride with it to the far ramp.\n  2. If it is set upon, bring it through the fight.\n",
					"Debrief: success if ", CareerShipName(op->Ship), " arrives, or comes through its fight.");
			}
			else
			{
				m->Enemy = op->Ship->Faction;
				m->Briefing = cs::Cat(m->Title, ": INTERCEPT RAID\n",
					"Command: ", CareerName(op->Patron, "The lane patrol"), "\n",
					"Situation: raiders led by ", CareerShipName(op->Ship), " are lying in wait off the lane. ", op->Title, ".\n",
					"Objectives:\n  1. Find the band before it strikes.\n  2. Break it: hold the field when the shooting stops.\n",
					"Debrief: success if the raiders are driven off or destroyed.");
			}
		}
	}

	bool PilotCareer::Offers(MissionKind kind) const
	{
		for (const auto& m : Missions)
			if (m->Kind == kind) return true;
		return false;
	}

	void PilotCareer::OfferFlights(const cs::Ref<World>& world, double jd)
	{
		// One of each at a time, so the board always keeps room for the fights.
		if (world->Economy == nullptr) return;
		if (Missions.Count() < MaxOpen && !Offers(MissionKind::Recon)) OfferRecon(world, jd);
		if (Missions.Count() < MaxOpen && !Offers(MissionKind::Salvage)) OfferSalvage(world, jd);
		if (Missions.Count() < MaxOpen && !Offers(MissionKind::Ferry)) OfferFerry(world, jd);
	}

	void PilotCareer::OfferRecon(const cs::Ref<World>& world, double jd)
	{
		// Every port on the charts whose owner a lawful power is at war with, and that power's first port on another world.
		struct Look { cs::Ref<Settlement> At, Home; };
		cs::List<Look> looks;
		auto diplomacy = world->Diplomacy();
		if (diplomacy == nullptr) return;
		for (const auto& at : world->Economy->Settlements)
		{
			if (!CareerPortStands(at) || !at->Discovered()) continue;
			for (const auto& home : world->Economy->Settlements)
			{
				if (home->Body == at->Body || home->Owner == at->Owner || !CareerPatronPort(world, home) || !diplomacy->Hostile(home->Owner, at->Owner)) continue;
				if (!Known(cs::Cat("recon:", at->Id, ":", home->Id))) looks.Add(Look{ at, home });
				break;
			}
		}
		if (looks.Count() == 0) return;
		auto look = CareerPick(looks, NextId);
		auto m = Add(MissionKind::Recon, cs::Cat("recon:", look.At->Id, ":", look.Home->Id), jd, jd + FlightOfferDays);
		m->Patron = look.Home->Owner;
		m->Enemy = look.At->Owner;
		m->From = look.At;
		m->To = look.Home;
		Price(m);
		m->Briefing = cs::Cat(m->Title, ": RECON\n",
			"Command: ", CareerName(m->Patron, "Fleet command"), "\n",
			"Situation: ", CareerName(m->Enemy, "the enemy"), " holds ", m->From->Name, ", and nobody has had a close look at what is there. Its guns will fire on ships they are at war with.\n",
			"Objectives:\n  1. Fly within ", cs::Fmt(ReconKm, "N0"), " km of its world.\n  2. Bring the report to ", m->To->Name, " in the same ship.\n",
			"Debrief: success when the report is handed in. It is lost with the ship.");
	}

	void PilotCareer::OfferSalvage(const cs::Ref<World>& world, double jd)
	{
		// The newest wreck by a world, of a power with a port still standing to bring it to.
		if (world->War->Wrecks == nullptr) return;
		const auto& wrecks = world->War->Wrecks->Items;
		for (int i = wrecks.Count() - 1; i >= 0; i--)
		{
			const auto& w = wrecks[i];
			if (w->Site != nullptr || w->Ship == nullptr || w->Faction == nullptr || w->Faction->IsPirate || w->CreatedJd + w->LifetimeDays < jd + FlightOfferDays) continue;
			auto key = cs::Cat("wreck:", w->Id);
			if (Known(key)) continue;
			cs::Ref<Settlement> port;
			for (const auto& s : world->Economy->Settlements)
				if (s->Owner == w->Faction && CareerPatronPort(world, s))
				{
					port = s;
					break;
				}
			if (port == nullptr) continue;
			auto m = Add(MissionKind::Salvage, key, jd, jd + FlightOfferDays);
			m->Patron = w->Faction;
			m->Wreck = w;
			m->To = port;
			Price(m);
			m->Briefing = cs::Cat(m->Title, ": SALVAGE\n",
				"Command: ", CareerName(m->Patron, "The ship's owners"), "\n",
				"Situation: ", w->Name, " is adrift, and its flight recorder is still aboard. Its owners want to know how the ship was lost.\n",
				"Objectives:\n  1. Fly within ", cs::Fmt(WreckKm, "N0"), " km of the wreck to take the recorder off. Mind the debris.\n  2. Bring it to ", port->Name, " in the same ship.\n",
				"Debrief: success when the recorder is handed in. It is lost with the ship.");
			return;
		}
	}

	void PilotCareer::OfferFerry(const cs::Ref<World>& world, double jd)
	{
		// Every port running short of something its owner has more of on another world: the good it is shortest of.
		struct Run { cs::Ref<Settlement> From, To; Good What; };
		cs::List<Run> runs;
		for (const auto& to : world->Economy->Settlements)
		{
			if (!CareerPatronPort(world, to)) continue;
			int what = -1;
			double least = ShortStock;
			for (int g = 0; g < GoodInfo::Count; g++)
			{
				double wants = to->Target(static_cast<Good>(g));
				if (wants <= 0 || to->Stock[g] / wants >= least) continue;
				least = to->Stock[g] / wants;
				what = g;
			}
			if (what < 0) continue;
			cs::Ref<Settlement> from;
			for (const auto& s : world->Economy->Settlements)
				if (s->Owner == to->Owner && s->Body != to->Body && CareerPatronPort(world, s) && s->Stock[what] > s->Target(static_cast<Good>(what))
					&& (from == nullptr || s->Stock[what] > from->Stock[what])) from = s;
			if (from != nullptr && !Known(cs::Cat("ferry:", from->Id, ":", to->Id, ":", what))) runs.Add(Run{ from, to, static_cast<Good>(what) });
		}
		if (runs.Count() == 0) return;
		auto run = CareerPick(runs, NextId);
		auto m = Add(MissionKind::Ferry, cs::Cat("ferry:", run.From->Id, ":", run.To->Id, ":", static_cast<int>(run.What)), jd, jd + FlightOfferDays);
		m->Patron = run.To->Owner;
		m->From = run.From;
		m->To = run.To;
		Price(m);
		m->Briefing = cs::Cat(m->Title, ": FERRY\n",
			"Command: ", CareerName(m->Patron, "The port"), "\n",
			"Situation: ", run.To->Name, " is running short: ", GoodInfo::Of(run.What)->Name, ". ", run.From->Name, " has a priority case of it packed, and no ship leaving in time. It takes no hold space.\n",
			"Objectives:\n  1. Fly to ", run.From->Name, " and load.\n  2. Deliver to ", run.To->Name, " in the same ship.\n",
			"Debrief: success when the load is handed over. It is lost with the ship.");
	}

	void PilotCareer::Fly(const cs::Ref<World>& world, const cs::Ref<Mission>& m, double jd)
	{
		if (!CareerPortStands(m->To))
		{
			Settle(world, m, false, "The port it was bound for is gone.", jd);
			return;
		}
		if (m->Leg == 0)
		{
			bool there = m->Wreck != nullptr ? world->War->Wrecks != nullptr && world->War->Wrecks->Items.Contains(m->Wreck) : CareerPortStands(m->From);
			if (!there)
			{
				Settle(world, m, false, m->Wreck != nullptr ? "The wreck broke up before you reached it." : "The port you were sent to is gone.", jd);
				return;
			}
		}
		else if (m->Carrier == nullptr || m->Carrier->Destroyed)
		{
			Settle(world, m, false, "The ship carrying it was lost, or left the system.", jd);
			return;
		}
		// Only the hull at the helm, where the helm last reported it, and on the way back only the one that has it aboard.
		auto hull = world->PilotedShip;
		DVec3 at;
		if (hull == nullptr || hull->Destroyed || (m->Leg > 0 && hull != m->Carrier) || !world->Fleet->HeldPoseOf(hull, jd, at)) return;
		int body = m->GoalBody();
		if (body < 0) return;
		const auto& def = (*world->Catalog())[body];
		bool wreck = m->Leg == 0 && m->Wreck != nullptr;
		DVec3 goal = wreck ? world->WreckHelio(m->Wreck, jd) : world->Ephemeris->HelioAt(body, jd);
		double reach = wreck ? WreckKm : m->Leg == 0 && m->Kind == MissionKind::Recon ? def->RadiusKm + ReconKm : ScaleModel::NeighbourhoodKm(def);
		if ((goal - at).Length() > reach) return;
		if (m->Leg > 0)
		{
			Settle(world, m, true, m->Kind == MissionKind::Recon ? cs::Cat("The report is with ", m->To->Name, ".")
				: m->Kind == MissionKind::Salvage ? cs::Cat("The flight recorder is with ", m->To->Name, ".") : cs::Cat("The load is with ", m->To->Name, "."), jd);
			return;
		}
		m->Leg = 1;
		m->Carrier = hull;
		if (world->Law != nullptr) world->Law->Notice(cs::Cat(m->Title, ": ", m->NextStep()));
	}

	void PilotCareer::Award(const cs::String& name, const cs::String& citation, double jd, int battleId, cs::String& notes)
	{
		for (const auto& m : Medals)
			if (m->Name == name) return;
		auto medal = cs::New<PilotMedal>();
		medal->Name = name;
		medal->Citation = citation;
		medal->Jd = jd;
		medal->BattleId = battleId;
		Medals.Add(medal);
		notes += cs::Cat("Medal awarded: ", name, " - ", citation, "\n");
	}

	void PilotCareer::Settle(const cs::Ref<World>& world, const cs::Ref<Mission>& m, bool success, const cs::String& why, double jd, cs::String notes)
	{
		m->State = success ? MissionState::Succeeded : MissionState::Failed;
		m->ResolvedJd = jd;
		if (success)
		{
			MissionsWon++;
			Merit += MissionMerit;
			if (world->Law != nullptr && m->Patron != nullptr) world->Law->Credit(world->PilotedShip, m->Patron, MissionStanding);
			PayOut(world, m, notes); // US-T1206
			if (MissionsWon >= 5) Award("Distinguished Service Medal", "five missions flown to success", jd, m->Battle != nullptr ? m->Battle->Id : 0, notes);
		}
		else MissionsFailed++;
		int rank = RankAt(Merit);
		if (rank > Rank)
		{
			Rank = rank;
			notes += cs::Cat("Promoted to ", RankName(Rank), ".\n");
		}

		auto r = m->Contribution;
		m->Debriefing = cs::Cat("DEBRIEFING: ", m->Title, "\n", "Pilot: ", RankName(Rank), " \"", Callsign, "\"\n",
			"Result: ", success ? "MISSION ACCOMPLISHED" : "MISSION FAILED", ". ", why, "\n");
		if (r != nullptr)
			m->Debriefing += cs::Cat("Engagement: ", r->Name, r->Won ? " (field held)" : r->Lost ? " (field lost)" : " (no victor)", "\n",
				"Kills: ", r->Kills, " hulls, ", r->CraftKills, " craft. Capitals crippled: ", r->CapitalsCrippled, ". Carriers brought through: ",
				r->CarriersSaved, "\n", "Losses: ", r->Losses, " hulls, ", r->CraftLost, " craft\n");
		m->Debriefing += notes;

		m->Wreck = nullptr; // US-T1206: a settled mission keeps no wreck alive
		m->Carrier = nullptr;
		Missions.Remove(m);
		History.Add(m);
		if (History.Count() > HistoryCap) History.RemoveAt(0);
		DebriefPending = true;
	}

	void PilotCareer::OnFlown(const cs::Ref<World>& world, const cs::Ref<Battle>& b, const cs::Ref<BattleContribution>& r, double jd)
	{
		if (world == nullptr || b == nullptr || r == nullptr) return;
		auto c = Of(world);
		if (c == nullptr) return;
		c->Sorties++;
		if (r->Won) c->Victories++;
		if (r->Lost) c->Defeats++;
		c->Kills += r->Kills;
		c->CraftKills += r->CraftKills;
		c->CapitalsCrippled += r->CapitalsCrippled;
		c->CarriersSaved += r->CarriersSaved;
		c->CraftLost += r->CraftLost;
		c->Merit += cs::Math::Max(0.0, r->StandingFor);

		cs::String notes;
		c->Award("Combat Wings", "first sortie flown", jd, b->Id, notes);
		if (c->Kills + c->CraftKills >= 5) c->Award("Ace's Star", "five kills", jd, b->Id, notes);
		if (r->CapitalsCrippled > 0) c->Award("Capital Strike Cross", cs::Cat("an enemy capital crippled in ", r->Name), jd, b->Id, notes);
		if (r->CarriersSaved > 0 && r->Won) c->Award("Carrier Shield", cs::Cat("carriers brought through ", r->Name), jd, b->Id, notes);
		if (r->Won && r->Kills >= 3) c->Award("Medal of Valor", cs::Cat(r->Kills, " hulls destroyed in ", r->Name), jd, b->Id, notes);

		// The mission this fight settles: the one taken up whose fight it was (or whose ship fought in it).
		cs::Ref<Mission> m;
		for (const auto& o : c->Missions)
			if (o->State == MissionState::Accepted && !o->IsFlight() && (o->Battle == b || (o->Ship != nullptr && b->UnitOf(o->Ship) != nullptr)))
			{
				m = o;
				break;
			}
		if (m == nullptr)
		{
			int rank = RankAt(c->Merit);
			if (rank > c->Rank)
			{
				c->Rank = rank;
				notes += cs::Cat("Promoted to ", RankName(c->Rank), ".\n");
			}
			if (!notes.empty())
			{
				// A fight flown off the books still has its debriefing when it earned something.
				auto sortie = cs::New<Mission>();
				sortie->Id = c->NextId++;
				sortie->State = r->Lost ? MissionState::Failed : MissionState::Succeeded;
				sortie->SourceKey = cs::Cat("battle:", b->Id);
				sortie->Title = cs::Cat("Sortie: ", r->Name);
				sortie->Battle = b;
				sortie->Side = r->Side;
				sortie->Contribution = r;
				sortie->OfferedJd = sortie->ResolvedJd = jd;
				sortie->Debriefing = cs::Cat("DEBRIEFING: ", sortie->Title, "\n", "Pilot: ", RankName(c->Rank), " \"", c->Callsign, "\"\n",
					"Kills: ", r->Kills, " hulls, ", r->CraftKills, " craft. Capitals crippled: ", r->CapitalsCrippled, "\n", notes);
				c->History.Add(sortie);
				if (c->History.Count() > HistoryCap) c->History.RemoveAt(0);
				c->DebriefPending = true;
			}
			return;
		}

		m->Battle = b;
		m->Contribution = r;
		bool shipSafe = m->Ship == nullptr || (!m->Ship->Destroyed && b->UnitOf(m->Ship) != nullptr && !b->UnitOf(m->Ship)->Captured);
		bool success = false;
		cs::String why;
		switch (m->Kind)
		{
		case MissionKind::EscortConvoy:
			success = shipSafe && !r->Lost;
			why = success ? cs::Cat(CareerShipName(m->Ship), " came through.") : cs::Cat(CareerShipName(m->Ship), " was lost.");
			break;
		case MissionKind::InterceptRaid:
			success = r->Won;
			why = success ? cs::String("The raiders were broken.") : cs::String("The raiders held.");
			break;
		case MissionKind::StrikeCapital:
			success = r->CapitalsCrippled > 0;
			why = success ? cs::String("An enemy capital was crippled.") : cs::String("No enemy capital was crippled.");
			break;
		case MissionKind::DefendStation:
			success = r->Won;
			why = success ? cs::String("The station's side held the field.") : cs::String("The station's side did not hold the field.");
			break;
		case MissionKind::StrikeGroup:
			success = r->Won || r->Kills >= StrikeKills;
			why = success ? cs::String("The group was broken.") : cs::String("The group was not broken.");
			break;
		default: break; // the flights are settled by Fly
		}
		// Medals earned in the fight are read in the mission's debriefing, before its own.
		c->Settle(world, m, success, why, jd, notes);
	}

	// ================================================================ ObjectGraph registrations (docs/PERSISTENCE.md)

	SG_ENUM(MissionKind, "SpaceGod.Core.MissionKind")
	SG_ENUM(MissionState, "SpaceGod.Core.MissionState")

	SG_SERIALIZE(Mission, "SpaceGod.Core.Mission",
		SG_F(Id), SG_F(Kind), SG_F(State), SG_F(SourceKey), SG_F(Title), SG_F(Briefing), SG_F(Debriefing),
		SG_F(OfferedJd), SG_F(ExpiresJd), SG_F(ResolvedJd), SG_F(Patron), SG_F(Enemy), SG_F(Ship), SG_F(Battle), SG_F(Side),
		SG_F(Opportunity), SG_F(Contribution),
		SG_OPT(Pay), SG_OPT(Paid), SG_OPT(Leg), SG_OPT(From), SG_OPT(To), SG_OPT(Wreck), SG_OPT(Carrier)) // US-T1206, absent from older saves

	SG_SERIALIZE(PilotMedal, "SpaceGod.Core.PilotMedal",
		SG_F(Name), SG_F(Citation), SG_F(Jd), SG_F(BattleId))

	SG_SERIALIZE(PilotCareer, "SpaceGod.Core.PilotCareer",
		SG_F(Callsign), SG_F(Rank), SG_F(Merit), SG_F(Sorties), SG_F(Victories), SG_F(Defeats), SG_F(Kills), SG_F(CraftKills),
		SG_F(CapitalsCrippled), SG_F(CarriersSaved), SG_F(CraftLost), SG_F(MissionsWon), SG_F(MissionsFailed), SG_F(Medals),
		SG_F(Missions), SG_F(History), SG_F(NextId), SG_F(NextScanJd),
		SG_OPT(OpeningPending), SG_OPT(OpeningDueJd)) // US-T919: the opening skirmish, absent from older saves
}
