// US-T1208: a pirate career (see Law/PirateCareer.h).

#include "Law/PirateCareer.h"

#include "BodyCatalog.h"
#include "BodyDefinition.h"
#include "Combat/Battle.h"
#include "Combat/CombatState.h"
#include "Combat/Morale.h"
#include "Economy/CargoHold.h"
#include "Economy/Economy.h"
#include "Economy/Holdings.h"
#include "Economy/Settlement.h"
#include "Economy/Smuggling.h"
#include "Fleet.h"
#include "Law/Law.h"
#include "Persistence/ObjectGraph.h"
#include "Settings/GameSetting.h"
#include "Ships.h"
#include "Systems/Civilization/CivHash.h"
#include "World.h"

namespace SpaceGod::Core
{
	namespace
	{
		cs::String Cr(double v) { return cs::Cat(cs::Fmt(v, "N0"), " cr"); }

		bool LiveHaven(const cs::Ref<Settlement>& s)
		{
			return s != nullptr && s->Kind == SettlementKind::Haven && !s->Fallen && s->Owner != nullptr && s->Owner->IsPirate;
		}

		bool Merchant(const cs::Ref<Ship>& s)
		{
			return s != nullptr && s->Faction != nullptr && s->Spec != nullptr && !s->Faction->IsPirate && !s->Faction->IsHouse && !s->Spec->IsMilitary;
		}

		bool Gone(const cs::Ref<Ship>& s) { return s == nullptr || s->Destroyed || s->Derelict || s->GateDeparted || s->Scrapped; }

		double Worth(Good g, double tonnes) { return GoodInfo::Of(g)->BasePrice * tonnes; }
	}

	const char* ToString(ClanJobKind v)
	{
		switch (v)
		{
			case ClanJobKind::Raid: return "Raid";
			case ClanJobKind::Smuggle: return "Smuggle";
			case ClanJobKind::Ambush: return "Ambush";
			case ClanJobKind::Escort: return "Escort";
		}
		return "";
	}

	const char* ToString(ClanJobState v)
	{
		switch (v)
		{
			case ClanJobState::Open: return "Open";
			case ClanJobState::Taken: return "Taken";
			case ClanJobState::Done: return "Done";
			case ClanJobState::Failed: return "Failed";
			case ClanJobState::CalledOff: return "CalledOff";
		}
		return "";
	}

	// ---------------------------------------------------------------- tunables

	const cs::Ref<RangeSetting>& PirateCareer::Stake()
	{
		static const cs::Ref<RangeSetting> s = cs::New<RangeSetting>("clan.stake", SettingGroups::Gameplay, "Clan stake", 100000, 0, 2000000, 10000,
			"What a pirate clan asks of a captain who wants to join. A notorious one joins free.",
			[](double v) { return Cr(v); }, "pirate clan join haven stake");
		return s;
	}

	const cs::Ref<RangeSetting>& PirateCareer::PayScale()
	{
		static const cs::Ref<RangeSetting> s = cs::New<RangeSetting>("clan.jobPay", SettingGroups::Gameplay, "Clan job pay", 1, 0.1, 5, 0.1,
			"How much the jobs on a haven's board pay.",
			[](double v) { return cs::Cat("x", cs::Fmt(v, "0.0")); }, "pirate clan haven job contract pay");
		return s;
	}

	const cs::Ref<RangeSetting>& PirateCareer::TopShare()
	{
		static const cs::Ref<RangeSetting> s = cs::New<RangeSetting>("clan.topShare", SettingGroups::Gameplay, "Clan plunder share", 0.05, 0, 0.5, 0.01,
			"The part of a clan's plunder paid to a member of the highest rank. Lower ranks get less.",
			[](double v) { return cs::Cat(cs::Fmt(v * 100, "0"), "%"); }, "pirate clan share plunder rank");
		return s;
	}

	const cs::Ref<RangeSetting>& PirateCareer::TraitorPrice()
	{
		static const cs::Ref<RangeSetting> s = cs::New<RangeSetting>("clan.traitorPrice", SettingGroups::Gameplay, "Price on a traitor", 250000, 0, 5000000, 50000,
			"What a clan puts on a member who turns on it. Each rank they held adds as much again.",
			[](double v) { return Cr(v); }, "pirate clan traitor bounty price betray");
		return s;
	}

	// ---------------------------------------------------------------- the bond

	cs::Ref<ClanOath> PirateCareer::Of(const cs::Ref<Ship>& ship)
	{
		auto purse = ship != nullptr ? ship->Purse() : nullptr;
		return purse != nullptr ? purse->Oath : nullptr;
	}

	bool PirateCareer::Sworn(const cs::Ref<Ship>& ship, const cs::Ref<Faction>& clan)
	{
		auto o = Of(ship);
		return o != nullptr && clan != nullptr && o->Clan == clan;
	}

	bool PirateCareer::Hunted(const cs::Ref<Ship>& ship, const cs::Ref<Faction>& clan)
	{
		auto o = Of(ship);
		return o != nullptr && clan != nullptr && o->Betrayed == clan && o->Price > 0;
	}

	cs::Ref<ClanOath> PirateCareer::Player(const cs::Ref<World>& world)
	{
		return world->Holdings != nullptr && world->Holdings->House != nullptr ? world->Holdings->House->Oath : nullptr;
	}

	int PirateCareer::RankOf(double standing) { return cs::Math::Max(0, cs::Math::Min(TopRank, static_cast<int>(cs::Math::Floor(standing / RankStep)))); }

	const char* PirateCareer::RankName(int rank)
	{
		static const char* const names[] = { "Hand", "Raider", "Mate", "Captain", "Right hand" };
		return names[cs::Math::Max(0, cs::Math::Min(TopRank, rank))];
	}

	double PirateCareer::ShareOf(int rank) { return TopShare()->Value * (rank + 1) / (TopRank + 1); }

	void PirateCareer::Notice(const cs::Ref<World>& world, const cs::String& text)
	{
		if (world->Law != nullptr) world->Law->Notice(text);
	}

	double PirateCareer::StakeFor(const cs::Ref<World>& world)
	{
		auto rec = world->Law != nullptr ? world->Law->PlayerRecord() : nullptr;
		return rec != nullptr && rec->Notoriety >= KnownNotoriety ? 0 : Stake()->Value;
	}

	cs::String PirateCareer::Join(const cs::Ref<World>& world, const cs::Ref<Settlement>& haven, double jd)
	{
		auto ship = world->PilotedShip;
		if (!LiveHaven(haven) || ship == nullptr || world->Holdings == nullptr) return "Nobody here to swear to";
		auto house = world->Holdings->House;
		auto clan = haven->Owner;
		auto oath = house->Oath;
		if (oath != nullptr && oath->Clan != nullptr) return oath->Clan == clan ? cs::Cat("You sail with ", clan->Name, " already") : cs::Cat("You sail with ", oath->Clan->Name, ": leave them first");
		if (oath != nullptr && oath->Betrayed == clan && oath->Price > 0) return cs::Cat(clan->Name, " has a price on you: pay it off first");
		if (ship->Faction != nullptr && ship->Faction->IsPirate && ship->Faction != clan) return cs::Cat("This hull flies the colours of ", ship->Faction->Name);
		double stake = StakeFor(world);
		if (house->Treasury < stake) return cs::Cat(clan->Name, " wants a stake of ", Cr(stake));
		house->Treasury -= stake;
		clan->Treasury += stake;
		if (oath == nullptr) oath = house->Oath = cs::New<ClanOath>();
		oath->Clan = clan;
		oath->Standing = 0;
		oath->JoinedJd = jd;
		oath->JobsDone = 0;
		oath->ShareOwed = 0;
		oath->SharePaid = 0;
		world->Log(jd, cs::Cat("The ", ship->Name, " joins ", clan->Name, " at ", haven->Name), WorldEventKind::Diplomacy, haven->Discovered() ? haven->Body : -1);
		return cs::String();
	}

	cs::String PirateCareer::Leave(const cs::Ref<World>& world, double jd)
	{
		auto oath = Player(world);
		if (oath == nullptr || oath->Clan == nullptr) return "You sail with no clan";
		if (Mine(world).Count() > 0) return "Finish or give up the clan's jobs first";
		if (oath->Standing < 0) return cs::Cat(oath->Clan->Name, " will not let you go while you owe it a good turn");
		world->Log(jd, cs::Cat("A captain leaves ", oath->Clan->Name, " on good terms"), WorldEventKind::Diplomacy, -1);
		oath->Clan = nullptr;
		oath->Standing = 0;
		oath->ShareOwed = 0;
		return cs::String();
	}

	cs::String PirateCareer::BuyPardon(const cs::Ref<World>& world, const cs::Ref<Settlement>& haven, double jd)
	{
		auto oath = Player(world);
		if (oath == nullptr || !LiveHaven(haven) || oath->Betrayed != haven->Owner || oath->Price <= 0) return "They have no price on you";
		auto house = world->Holdings->House;
		if (house->Treasury < oath->Price) return cs::Cat("They want ", Cr(oath->Price));
		house->Treasury -= oath->Price;
		haven->Owner->Treasury += oath->Price;
		if (auto rec = world->Law != nullptr ? world->Law->PlayerRecord() : nullptr) Law::ClearBounty(rec, haven->Owner);
		world->Log(jd, cs::Cat(haven->Owner->Name, " takes its price off a captain who paid it"), WorldEventKind::Law, -1);
		oath->Betrayed = nullptr;
		oath->Price = 0;
		oath->PricedOn = nullptr;
		return cs::String();
	}

	void PirateCareer::Shift(const cs::Ref<World>& world, double by, double jd)
	{
		auto oath = Player(world);
		if (oath == nullptr || oath->Clan == nullptr) return;
		int was = RankOf(oath->Standing);
		oath->Standing = cs::Math::Min(MostStanding, oath->Standing + by);
		int now = RankOf(oath->Standing);
		if (now > was) Notice(world, cs::Cat(oath->Clan->Name, " names you ", RankName(now), ": your share of its plunder is ", cs::Fmt(ShareOf(now) * 100, "0.#"), "%"));
		if (oath->Standing > CastOutAt) return;
		auto clan = oath->Clan;
		oath->Clan = nullptr;
		oath->Standing = 0;
		oath->ShareOwed = 0;
		EndJobs(world);
		world->Log(jd, cs::Cat(clan->Name, " casts out a captain who let it down"), WorldEventKind::Diplomacy, -1);
		Notice(world, cs::Cat(clan->Name, " has had enough of you: you are cast out"));
	}

	void PirateCareer::Betray(const cs::Ref<World>& world, const cs::String& how, double jd)
	{
		auto oath = Player(world);
		if (oath == nullptr || oath->Clan == nullptr) return;
		auto clan = oath->Clan;
		oath->Price = TraitorPrice()->Value * (1 + RankOf(oath->Standing));
		oath->PriceUntilJd = jd + PriceDays;
		oath->Betrayed = clan;
		oath->Clan = nullptr;
		oath->Standing = 0;
		oath->ShareOwed = 0;
		oath->PricedOn = nullptr;
		EndJobs(world);
		KeepPrice(world, oath, jd);
		world->Log(jd, cs::Cat(clan->Name, " puts ", Cr(oath->Price), " on one of its own, ", how), WorldEventKind::Law, -1);
		Notice(world, cs::Cat("You are cast out of ", clan->Name, " for ", how, ". It puts ", Cr(oath->Price), " on your head, and its raiders will be looking for you"));
	}

	void PirateCareer::KeepPrice(const cs::Ref<World>& world, const cs::Ref<ClanOath>& oath, double jd)
	{
		if (oath->Price <= 0 || world->Law == nullptr) return;
		if (oath->PricedOn != nullptr)
		{
			// Gone from a record that still stands: a hunter or the clan has collected it, or it was paid.
			auto was = world->Law->FindRecord(oath->PricedOn);
			if (was != nullptr && !was->Bounty.ContainsKey(oath->Betrayed))
			{
				Notice(world, cs::Cat("The price ", oath->Betrayed->Name, " put on you is settled"));
				oath->Price = 0;
				oath->Betrayed = nullptr;
				oath->PricedOn = nullptr;
				return;
			}
		}
		auto pilot = world->PilotedShip;
		if (pilot == nullptr || pilot->Destroyed || pilot->Controller() == oath->PricedOn) return;
		// On the hull's own record, so bounty hunters take it up as they do any other.
		if (oath->PricedOn != nullptr)
			if (auto was = world->Law->FindRecord(oath->PricedOn)) Law::ClearBounty(was, oath->Betrayed);
		auto rec = world->Law->RecordOf(pilot);
		rec->Bounty[oath->Betrayed] = oath->Price;
		rec->BountyUntil[oath->Betrayed] = oath->PriceUntilJd;
		oath->PricedOn = pilot->Controller();
	}

	void PirateCareer::Carry(const cs::Ref<World>& from, const cs::Ref<World>& to)
	{
		auto oath = Player(from);
		if (oath == nullptr || to == nullptr || to->Holdings == nullptr) return;
		if (oath->PricedOn != nullptr)
		{
			// A price already collected there stays collected; one still standing goes on to the next hull.
			KeepPrice(from, oath, from->Jd);
			auto was = oath->PricedOn != nullptr && from->Law != nullptr ? from->Law->FindRecord(oath->PricedOn) : nullptr;
			if (was != nullptr) Law::ClearBounty(was, oath->Betrayed);
			oath->PricedOn = nullptr;
		}
		from->Holdings->House->Oath = nullptr;
		to->Holdings->House->Oath = oath;
	}

	// ---------------------------------------------------------------- the board

	cs::String ClanJob::Title() const
	{
		switch (Kind)
		{
			case ClanJobKind::Raid: return cs::Cat("Rob ", Ships, Ships == 1 ? " ship" : " ships", " at ", BodyLabel);
			case ClanJobKind::Smuggle: return cs::Cat("Run ", Crates, " crates of ", cs::Strings::ToLowerInvariant(GoodInfo::Of(Good)->Name), " to ", Market != nullptr ? Market->Name : cs::String());
			case ClanJobKind::Ambush: return cs::Cat("Ambush the ", Mark != nullptr ? Mark->Name : cs::String());
			case ClanJobKind::Escort: return cs::Cat("See the ", Mark != nullptr ? Mark->Name : cs::String(), " home to ", Haven != nullptr ? Haven->Name : cs::String());
		}
		return cs::String();
	}

	cs::String PirateCareer::Describe(const cs::Ref<World>& world, const cs::Ref<ClanJob>& j, double jd)
	{
		static const char* const Dot = "  \xC2\xB7  ";
		cs::String text = cs::Cat(j->Title(), Dot, Cr(j->Pay), Here(world, j) ? cs::String() : cs::Cat(Dot, "in another system"));
		if (j->Kind == ClanJobKind::Ambush && !Gone(j->Mark))
			text += cs::Cat(Dot, j->Mark->Faction->Name, j->BodyLabel.empty() ? cs::String() : cs::Cat(", last seen by ", j->BodyLabel));
		if (j->State == ClanJobState::Open) return text + cs::Cat(Dot, cs::Fmt(j->DeadlineDays, "0"), " d to do it, offer ends in ", cs::Fmt(cs::Math::Max(0.0, j->ExpiresJd - jd), "0"), " d");
		if (j->Kind == ClanJobKind::Raid) text += cs::Cat(Dot, j->Robbed.Count(), " done");
		if (j->Kind == ClanJobKind::Smuggle && j->Delivered > 0) text += cs::Cat(Dot, j->Delivered, " handed over");
		if (j->Kind == ClanJobKind::Escort) text += cs::Cat(Dot, cs::Double::IsNaN(j->HomeJd) ? "on its way: be at the haven" : "home: come in now");
		return text + cs::Cat(Dot, "due in ", cs::Fmt(cs::Math::Max(0.0, j->DueJd - jd), "0.#"), " d");
	}

	cs::List<cs::Ref<ClanJob>> PirateCareer::OpenAt(const cs::Ref<World>& world, const cs::Ref<Settlement>& haven)
	{
		cs::List<cs::Ref<ClanJob>> list;
		if (world->ClanJobs != nullptr)
			for (const auto& j : world->ClanJobs->Jobs)
				if (j->State == ClanJobState::Open && j->Haven == haven) list.Add(j);
		return list;
	}

	cs::List<cs::Ref<ClanJob>> PirateCareer::Mine(const cs::Ref<World>& world)
	{
		auto oath = Player(world);
		return oath != nullptr ? cs::List<cs::Ref<ClanJob>>(oath->Jobs) : cs::List<cs::Ref<ClanJob>>();
	}

	void PirateCareer::Post(const cs::Ref<World>& world, const cs::Ref<Settlement>& haven, double jd)
	{
		if (world->ClanJobs == nullptr) world->ClanJobs = cs::New<ClanBoard>();
		auto board = world->ClanJobs;
		int day = static_cast<int>(cs::Math::Floor(jd));
		int last = 0;
		if (board->PostedDay.TryGetValue(haven, last) && last == day) return;
		board->PostedDay[haven] = day;
		auto clan = haven->Owner;
		auto held = [&](ClanJobKind kind)
		{
			for (const auto& j : board->Jobs)
				if (j->Kind == kind && j->Haven == haven) return true;
			return false;
		};
		// Off the haven's name and the day, never a random stream the simulation shares.
		auto h = [&](std::uint32_t salt) { return Civ::H(Civ::HashText(haven->Name), static_cast<std::uint32_t>(day), salt); };
		auto add = [&](ClanJobKind kind, double pay, double days)
		{
			auto j = cs::New<ClanJob>();
			j->Id = board->NextId++;
			j->Kind = kind;
			j->Clan = clan;
			j->Haven = haven;
			j->Pay = cs::Math::Floor(pay * PayScale()->Value / 1000) * 1000;
			j->PostedJd = jd;
			j->ExpiresJd = jd + OfferDays;
			j->DeadlineDays = days;
			board->Jobs.Add(j);
			return j;
		};
		auto label = [&](int body) { return (*world->Catalog())[body]->Name; };

		if (!held(ClanJobKind::Raid))
		{
			cs::List<cs::Ref<Settlement>> ports;
			for (const auto& s : world->Economy->Settlements)
				if (!s->Fallen && s->Owner != nullptr && !s->Owner->IsPirate && s->Discovered() && s->Body != haven->Body) ports.Add(s);
			if (ports.Count() > 0)
			{
				int ships = 1 + static_cast<int>(h(2) % 3);
				auto j = add(ClanJobKind::Raid, RaidPay * ships, 15);
				j->Body = Civ::Pick(ports, h(1))->Body;
				j->BodyLabel = label(j->Body);
				j->Ships = ships;
			}
		}
		if (!held(ClanJobKind::Smuggle))
		{
			cs::List<cs::Ref<Settlement>> lawless, others;
			for (const auto& s : world->Economy->Settlements)
			{
				if (s->Fallen || s->Owner == nullptr || s->Owner->IsPirate || !s->Discovered()) continue;
				if (s->Lawless) lawless.Add(s);
				else if (Smuggling::HasBackDoor(s)) others.Add(s);
			}
			int best = -1;
			double bestWorth = 0;
			for (int g = 0; g < GoodInfo::Count; g++)
			{
				double crate = CargoFootprint::Of(static_cast<Good>(g)).Tonnes;
				double worth = Worth(static_cast<Good>(g), crate);
				if (haven->Available(static_cast<Good>(g)) >= crate * 6 && worth > bestWorth) { best = g; bestWorth = worth; }
			}
			const auto& markets = lawless.Count() > 0 ? lawless : others;
			if (best >= 0 && markets.Count() > 0)
			{
				int crates = 1 + static_cast<int>(h(4) % 4);
				auto j = add(ClanJobKind::Smuggle, SmugglePay + bestWorth * crates * SmuggleShare, 20);
				j->Good = static_cast<Good>(best);
				j->Crates = crates;
				j->Market = Civ::Pick(markets, h(3));
			}
		}
		if (!held(ClanJobKind::Ambush))
		{
			cs::Ref<Ship> mark;
			double bestWorth = 0;
			for (const auto& s : world->Fleet->Ships())
			{
				if (Gone(s) || s == world->PilotedShip || s->IsEscort() || s->Battle != nullptr || !Merchant(s) || !s->HasCargo) continue;
				double worth = Worth(s->CargoGood, s->CargoTonnes);
				if (worth > bestWorth) { mark = s; bestWorth = worth; }
			}
			if (mark != nullptr)
			{
				auto j = add(ClanJobKind::Ambush, AmbushPay + bestWorth * AmbushShare, 12);
				j->Mark = mark;
				if (mark->Orbit != nullptr) j->BodyLabel = label(mark->Orbit->Body);
			}
		}
		if (!held(ClanJobKind::Escort))
		{
			cs::Ref<Ship> band;
			for (const auto& s : world->Fleet->Ships())
			{
				if (Gone(s) || s == world->PilotedShip || s->IsEscort() || s->Runner || s->Faction != clan || s->Battle != nullptr || Fleet::IsAt(s, haven->Body)) continue;
				if (s->Voyage != nullptr || s->Combat == nullptr || !s->Combat->Armed()) continue;
				if (band == nullptr || s->PlunderTonnes() > band->PlunderTonnes()) band = s;
			}
			if (band != nullptr) add(ClanJobKind::Escort, EscortPay, 25)->Mark = band;
		}
	}

	cs::String PirateCareer::Take(const cs::Ref<World>& world, const cs::Ref<ClanJob>& j, double jd)
	{
		auto ship = world->PilotedShip;
		if (j == nullptr || j->State != ClanJobState::Open || ship == nullptr) return "No longer on offer";
		if (!Sworn(ship, j->Clan)) return cs::Cat("Only for those who sail with ", j->Clan->Name);
		if (Mine(world).Count() >= MostJobs) return "You have enough of the clan's jobs in hand";
		if (j->Kind != ClanJobKind::Smuggle && (ship->Combat == nullptr || !ship->Combat->Armed())) return "That job wants an armed ship";
		if (j->Kind == ClanJobKind::Smuggle)
		{
			double tonnes = CargoFootprint::Of(j->Good).Tonnes;
			auto hold = ship->PersonalHold();
			if (hold == nullptr || hold->CrateRoom(j->Good) < j->Crates) return cs::Cat("No room aboard for ", j->Crates, " crates");
			if (j->Haven->Available(j->Good) < tonnes * j->Crates) return "The goods are gone";
			for (int i = 0; i < j->Crates; i++)
			{
				auto crate = hold->AddFirstFit(j->Good);
				if (crate == nullptr) break;
				crate->Stolen = true;
				j->Haven->Stock[static_cast<int>(j->Good)] -= tonnes;
			}
		}
		j->State = ClanJobState::Taken;
		Player(world)->Jobs.Add(j);
		j->DueJd = jd + j->DeadlineDays;
		return cs::String();
	}

	cs::String PirateCareer::Abandon(const cs::Ref<World>& world, const cs::Ref<ClanJob>& j, double jd)
	{
		if (j == nullptr || j->State != ClanJobState::Taken) return "Not one of yours";
		Fail(world, j, AbandonStanding, "given up", jd);
		return cs::String();
	}

	bool PirateCareer::Here(const cs::Ref<World>& world, const cs::Ref<ClanJob>& j) { return world->ClanJobs != nullptr && world->ClanJobs->Jobs.Contains(j); }

	void PirateCareer::Drop(const cs::Ref<World>& world, const cs::Ref<ClanJob>& j)
	{
		// (One from another system leaves that system's board at its own next step, see Update.)
		if (world->ClanJobs != nullptr) world->ClanJobs->Jobs.Remove(j);
		if (auto oath = Player(world)) oath->Jobs.Remove(j);
	}

	void PirateCareer::EndJobs(const cs::Ref<World>& world)
	{
		for (const auto& j : Mine(world))
		{
			j->State = ClanJobState::CalledOff;
			Drop(world, j);
		}
	}

	void PirateCareer::Finish(const cs::Ref<World>& world, const cs::Ref<ClanJob>& j, double jd)
	{
		j->State = ClanJobState::Done;
		Drop(world, j);
		auto oath = Player(world);
		if (oath == nullptr || oath->Clan != j->Clan) return;
		oath->JobsDone++;
		// No more than the clan has (US-T1261).
		double paid = cs::Math::Min(j->Pay, cs::Math::Max(0.0, j->Clan->Treasury));
		j->Clan->Treasury -= paid;
		world->Holdings->House->Treasury += paid;
		world->Log(jd, cs::Cat(j->Clan->Name, " pays ", Cr(paid), " for a job done: ", j->Title()), WorldEventKind::Info, -1);
		Notice(world, cs::Cat("Job done: ", j->Title(), ". ", j->Clan->Name, " pays ", Cr(paid),
			paid < j->Pay ? cs::Cat(", all it has of the ", Cr(j->Pay), " promised") : cs::String()));
		Shift(world, JobStanding, jd);
	}

	void PirateCareer::Fail(const cs::Ref<World>& world, const cs::Ref<ClanJob>& j, double cost, const cs::String& why, double jd)
	{
		j->State = ClanJobState::Failed;
		Drop(world, j);
		cs::String text = cs::Cat("Job lost: ", j->Title(), " (", why, "). ", j->Clan->Name, " thinks less of you");
		if (j->Kind == ClanJobKind::Smuggle)
		{
			// The goods were the clan's: they are paid for, down to an empty account.
			auto house = world->Holdings->House;
			double owed = Worth(j->Good, CargoFootprint::Of(j->Good).Tonnes * (j->Crates - j->Delivered));
			double paid = cs::Math::Min(owed, cs::Math::Max(0.0, house->Treasury));
			house->Treasury -= paid;
			j->Clan->Treasury += paid;
			cost = LostGoodsStanding;
			text += cs::Cat(" and takes ", Cr(paid), " for its goods");
		}
		Notice(world, text);
		Shift(world, -cost, jd);
	}

	void PirateCareer::CallOff(const cs::Ref<World>& world, const cs::Ref<ClanJob>& j, const cs::String& why)
	{
		bool mine = j->State == ClanJobState::Taken;
		j->State = ClanJobState::CalledOff;
		Drop(world, j);
		if (mine) Notice(world, cs::Cat("Job called off: ", j->Title(), " (", why, ")"));
	}

	// ---------------------------------------------------------------- the clock and the helm

	void PirateCareer::Update(const cs::Ref<World>& world, double jd)
	{
		auto oath = Player(world);
		if (oath != nullptr && oath->Price > 0 && jd >= oath->PriceUntilJd)
		{
			oath->Price = 0;
			oath->Betrayed = nullptr;
			oath->PricedOn = nullptr;
		}
		if (oath != nullptr) KeepPrice(world, oath, jd);
		// This system's offers, and the player's own jobs wherever they were taken (US-T1261).
		cs::List<cs::Ref<ClanJob>> jobs;
		if (world->ClanJobs != nullptr)
		{
			world->ClanJobs->Jobs.RemoveAll([](const cs::Ref<ClanJob>& j) { return j->State != ClanJobState::Open && j->State != ClanJobState::Taken; });
			for (const auto& j : world->ClanJobs->Jobs)
			{
				if (j->State == ClanJobState::Open) jobs.Add(j);
				// Taken before the oath kept its jobs (a save from US-T1208).
				else if (oath != nullptr && oath->Clan == j->Clan && !oath->Jobs.Contains(j)) oath->Jobs.Add(j);
			}
		}
		for (const auto& j : Mine(world)) jobs.Add(j);
		for (const auto& j : jobs)
		{
			if (j->State != ClanJobState::Open && j->State != ClanJobState::Taken) continue; // ended with an earlier one this step
			bool taken = j->State == ClanJobState::Taken;
			if (!LiveHaven(j->Haven) || j->Haven->Owner != j->Clan) { CallOff(world, j, "the haven has fallen"); continue; }
			if (!taken && jd >= j->ExpiresJd) { CallOff(world, j, "lapsed"); continue; }
			if (j->Kind == ClanJobKind::Smuggle && (j->Market == nullptr || j->Market->Fallen)) { CallOff(world, j, "nobody left to sell to"); continue; }
			// In a fight still going the ending says whose doing it was (OnBattleEnded).
			bool fighting = j->Mark != nullptr && j->Mark->Battle != nullptr;
			if (j->Kind == ClanJobKind::Ambush && !fighting && (Gone(j->Mark) || (!taken && !j->Mark->HasCargo))) { CallOff(world, j, "somebody else had it"); continue; }
			if (j->Kind == ClanJobKind::Escort)
			{
				if (Gone(j->Mark) || j->Mark->Faction != j->Clan) { CallOff(world, j, "the band is lost"); continue; }
				if (cs::Double::IsNaN(j->HomeJd) && Fleet::IsAt(j->Mark, j->Haven->Body))
				{
					if (!taken) { CallOff(world, j, "home already"); continue; }
					j->HomeJd = jd;
					Notice(world, cs::Cat("The ", j->Mark->Name, " is home at ", j->Haven->Name, ": be there within the day"));
				}
				if (taken && !cs::Double::IsNaN(j->HomeJd) && jd > j->HomeJd + EscortWindowDays) { Fail(world, j, FailStanding, "it came in alone", jd); continue; }
				// Kept out by a fight or a dry tank: not the escort's doing.
				if (taken && cs::Double::IsNaN(j->HomeJd) && jd >= j->DueJd) { CallOff(world, j, "the band never came in"); continue; }
				continue;
			}
			if (taken && jd >= j->DueJd) Fail(world, j, FailStanding, "too late", jd);
		}
	}

	void PirateCareer::UpdatePilot(const cs::Ref<World>& world, const cs::Ref<Ship>& ship, int body, double jd)
	{
		for (const auto& s : world->Economy->At(body))
		{
			if (!LiveHaven(s) || !s->Discovered()) continue;
			Post(world, s, jd);
			auto oath = Of(ship);
			if (oath == nullptr || oath->Clan != s->Owner || oath->ShareOwed < 1000) continue;
			double paid = cs::Math::Min(oath->ShareOwed, cs::Math::Max(0.0, s->Owner->Treasury));
			if (paid < 1000) continue;
			s->Owner->Treasury -= paid;
			world->Holdings->House->Treasury += paid;
			oath->ShareOwed -= paid;
			oath->SharePaid += paid;
			Notice(world, cs::Cat("Your share of ", s->Owner->Name, "'s plunder: ", Cr(paid)));
		}
		for (const auto& j : Mine(world))
		{
			if (!Here(world, j)) continue;
			if (j->Kind == ClanJobKind::Escort && j->Haven->Body == body && !cs::Double::IsNaN(j->HomeJd)) Finish(world, j, jd);
			else if (j->Kind == ClanJobKind::Smuggle && j->Market != nullptr && j->Market->Body == body && !j->Market->Fallen)
			{
				auto hold = ship->PersonalHold();
				if (hold == nullptr) continue;
				auto items = cs::List<cs::Ref<CargoItem>>(hold->Items());
				for (const auto& item : items)
				{
					if (j->Delivered >= j->Crates) break;
					if (item->Good != j->Good || !item->Stolen) continue;
					double tonnes = item->Tonnes();
					if (!hold->Remove(item)) continue;
					if (j->Market->Lawless) j->Market->BlackStock[static_cast<int>(j->Good)] += tonnes;
					else j->Market->Stock[static_cast<int>(j->Good)] += tonnes;
					j->Delivered++;
				}
				if (j->Delivered >= j->Crates) Finish(world, j, jd);
			}
		}
	}

	void PirateCareer::OnPlundered(const cs::Ref<World>& world, const cs::Ref<Faction>& clan, double value)
	{
		auto oath = Player(world);
		if (oath == nullptr || oath->Clan != clan || clan == nullptr || !(value > 0)) return;
		oath->ShareOwed += value * ShareOf(RankOf(oath->Standing));
	}

	void PirateCareer::OnRobbed(const cs::Ref<World>& world, const cs::Ref<Ship>& robber, const cs::Ref<Ship>& victim, int body, double jd)
	{
		auto oath = Of(robber);
		if (oath == nullptr || oath->Clan == nullptr || victim == nullptr || robber != world->PilotedShip) return;
		if (victim->Faction == oath->Clan)
		{
			Betray(world, cs::Cat("robbing the ", victim->Name), jd);
			return;
		}
		if (!Merchant(victim)) return;
		Shift(world, RobberyStanding, jd);
		for (const auto& j : Mine(world))
		{
			if (j->Kind == ClanJobKind::Ambush && j->Mark == victim) Finish(world, j, jd);
			else if (j->Kind == ClanJobKind::Raid && Here(world, j) && j->Body == body && !j->Robbed.Contains(victim))
			{
				j->Robbed.Add(victim);
				if (j->Robbed.Count() >= j->Ships) Finish(world, j, jd);
				else Notice(world, cs::Cat(j->Title(), ": ", j->Robbed.Count(), " done"));
			}
		}
	}

	void PirateCareer::OnBattleEnded(const cs::Ref<World>& world, const cs::Ref<Battle>& b, double jd)
	{
		auto pilot = world->PilotedShip;
		auto oath = Of(pilot);
		if (b == nullptr || oath == nullptr || oath->Clan == nullptr) return;
		int side = -1;
		for (const auto& u : b->Units)
			if (u->PlayerFlown && u->Ship == pilot) side = u->FoughtOn();
		if (side < 0) return;
		for (const auto& u : b->Units)
		{
			// (A captured ship's flag is its captor's by now; the unit keeps what it fought under.)
			if (u->FoughtOn() != 1 - side || u->Kind == UnitKind::Fighter || u->Faction != oath->Clan) continue;
			if (side != b->AggressorSide && !u->Dead && !u->Captured) continue;
			Betray(world, cs::Cat("fighting it at ", b->Name), jd);
			return;
		}
		for (const auto& u : b->Units)
		{
			if (u->FoughtOn() != 1 - side || u->Kind != UnitKind::Ship || u->Ship == nullptr || u->Faction == nullptr || u->Faction->IsPirate) continue;
			bool robbed = u->Dead || u->Captured || (u->SurrenderOutcome.has_value() && *u->SurrenderOutcome != SurrenderTerms::LetGo);
			if (robbed && u->Ship->Spec != nullptr && !u->Ship->Spec->IsMilitary) OnRobbed(world, pilot, u->Ship, b->Body, jd);
		}
	}

	int PirateCareer::CalledHome(const cs::Ref<World>& world, const cs::Ref<Ship>& leader)
	{
		if (world->ClanJobs == nullptr) return -1;
		for (const auto& j : world->ClanJobs->Jobs)
			if (j->State == ClanJobState::Taken && j->Kind == ClanJobKind::Escort && j->Mark == leader && LiveHaven(j->Haven)) return j->Haven->Body;
		return -1;
	}

	// ================================================================ ObjectGraph registrations (docs/PERSISTENCE.md)

	SG_ENUM(ClanJobKind, "SpaceGod.Core.ClanJobKind")

	SG_ENUM(ClanJobState, "SpaceGod.Core.ClanJobState")

	SG_SERIALIZE(ClanJob, "SpaceGod.Core.ClanJob",
		SG_F(Id), SG_F(Kind), SG_F(State), SG_F(Clan), SG_F(Haven), SG_F(Body), SG_F(BodyLabel), SG_F(Ships), SG_F(Robbed),
		SG_F(Mark), SG_F(HomeJd), SG_F(Good), SG_F(Crates), SG_F(Delivered), SG_F(Market), SG_F(Pay), SG_F(PostedJd),
		SG_F(ExpiresJd), SG_F(DeadlineDays), SG_F(DueJd))

	SG_SERIALIZE(ClanBoard, "SpaceGod.Core.ClanBoard",
		SG_F(Jobs), SG_F(PostedDay), SG_F(NextId))

	SG_SERIALIZE(ClanOath, "SpaceGod.Core.ClanOath",
		SG_F(Clan), SG_F(Standing), SG_F(JoinedJd), SG_F(JobsDone), SG_F(ShareOwed), SG_F(SharePaid), SG_F(Betrayed),
		SG_F(Price), SG_F(PriceUntilJd), SG_OPT(PricedOn), SG_OPT(Jobs)) // US-T1261, absent from older saves
}
