// US-T1102/US-T1109: relic artefact ledger and cutting (see Systems/Relics.h).

#include "Systems/Relics.h"

#include "Astro.h"
#include "BodyCatalog.h"
#include "Ephemeris.h"
#include "Fleet.h"
#include "Ships.h"
#include "World.h"
#include "Combat/Outfitting.h"
#include "Comms/Pilots.h"
#include "Economy/BlackMarket.h"
#include "Economy/Economy.h"
#include "Economy/Settlement.h"
#include "Law/Law.h"
#include "Lore/RelicChains.h"
#include "Persistence/ObjectGraph.h"
#include "Systems/Exploration.h"
#include "Systems/Frontier.h"
#include "Systems/Galaxy.h"
#include "Systems/ProceduralSystems.h" // SeededRandom
#include "Systems/StarDiscovery.h"
#include "Systems/SystemSources.h"
#include "Systems/Territory.h"

namespace SpaceGod::Core
{
	const char* ToString(ArtefactKind v)
	{
		switch (v)
		{
		case ArtefactKind::RingAlloyPlate: return "RingAlloyPlate";
		case ArtefactKind::LatticeShard: return "LatticeShard";
		case ArtefactKind::ArchiveCore: return "ArchiveCore";
		case ArtefactKind::DriveFragment: return "DriveFragment";
		}
		return "?";
	}

	namespace
	{
		/// The salt of Relics' own stream, so a yield never draws the same as whatever else reads a system's seed.
		constexpr long long YieldSalt = 0x52454C4943LL; // "RELIC"

		/// What the HUD would call a cut artefact, mid-sentence ("a lattice shard").
		const char* ArtefactName(ArtefactKind kind)
		{
			switch (kind)
			{
			case ArtefactKind::RingAlloyPlate: return "a ring-alloy plate";
			case ArtefactKind::LatticeShard: return "a lattice shard";
			case ArtefactKind::ArchiveCore: return "an archive core";
			case ArtefactKind::DriveFragment: return "a drive fragment";
			}
			return "an artefact";
		}
	}

	// ================================================================ Relics

	cs::Ref<Relics> Relics::Of(Galaxy& galaxy)
	{
		auto t = Territory::Of(galaxy);
		if (t->Relics == nullptr) t->Relics = cs::New<Relics>();
		return t->Relics;
	}

	cs::Ref<Relics> Relics::Find(const Galaxy& galaxy)
	{
		return galaxy.Territory != nullptr ? galaxy.Territory->Relics : nullptr;
	}

	cs::List<cs::Ref<Artefact>> Relics::HeldBy(const cs::Ref<Ship>& hull) const
	{
		cs::List<cs::Ref<Artefact>> r;
		if (hull == nullptr || hull->Destroyed) return r;
		for (const auto& h : Held)
			if (h->Hull == hull) r.Add(h);
		return r;
	}

	double Relics::ValueHeldBy(const cs::Ref<Ship>& hull) const
	{
		double v = 0;
		for (const auto& h : HeldBy(hull)) v += h->Value;
		return v;
	}

	double Relics::BaseValue(ArtefactKind kind)
	{
		switch (kind)
		{
		case ArtefactKind::RingAlloyPlate: return 40000;
		case ArtefactKind::LatticeShard: return 70000;
		case ArtefactKind::ArchiveCore: return 150000;
		case ArtefactKind::DriveFragment: return 220000;
		}
		return 40000;
	}

	cs::List<ArtefactKind> Relics::KindsOf(int systemSeed, double depth)
	{
		auto rng = SeededRandom(SeededRandom::Mix(static_cast<long long>(systemSeed), YieldSalt));
		int count = cs::Math::Max(1, cs::Math::Min(MaxYield, cs::ToInt(MinYield) + rng.Poisson(DepthYield * depth)));
		cs::List<ArtefactKind> kinds;
		for (int i = 0; i < count; i++)
		{
			// The ring's own stuff is common everywhere; what the deep archives and the drive held is rarer, and rarer
			// still the shallower the relic lies.
			struct W { ArtefactKind k; double w; };
			const W weights[] =
			{
				{ ArtefactKind::RingAlloyPlate, 40 },
				{ ArtefactKind::LatticeShard, 24 + 10 * depth },
				{ ArtefactKind::ArchiveCore, 10 + 16 * depth },
				{ ArtefactKind::DriveFragment, 3 + 14 * depth },
			};
			double total = 0;
			for (const auto& w : weights) total += w.w;
			double pick = rng.NextDouble() * total;
			ArtefactKind chosen = ArtefactKind::RingAlloyPlate;
			for (const auto& w : weights)
			{
				if (pick < w.w) { chosen = w.k; break; }
				pick -= w.w;
			}
			kinds.Add(chosen);
		}
		return kinds;
	}

	int Relics::Reach(const cs::Ref<Ship>& hull, const cs::Ref<World>& world)
	{
		if (hull == nullptr || hull->Destroyed || world == nullptr || world->Fleet == nullptr || world->Ephemeris == nullptr) return -1;
		auto cat = world->Catalog();
		if (cat == nullptr || cat->Count() == 0) return -1;
		DVec3 at;
		if (!world->Fleet->HeldPoseOf(hull, world->Jd, at)) return -1;
		for (int i = 0; i < cat->Count(); i++)
		{
			auto b = (*cat)[i];
			if (b == nullptr || !Frontier::IsRelic(*b)) continue;
			if ((world->Ephemeris->HelioAt(i, world->Jd) - at).Length() > SalvageKm + b->RadiusKm) continue;
			// Relative velocity, km/s (HelioVelocityOf and a body's own motion are both km/day, see Fleet::HelioVelocityOf).
			constexpr double h = 1e-4;
			DVec3 bodyVel = (world->Ephemeris->HelioAt(i, world->Jd + h) - world->Ephemeris->HelioAt(i, world->Jd - h)) / (2 * h);
			DVec3 relKmS = (world->Fleet->HelioVelocityOf(hull, world->Jd) - bodyVel) / Astro::SecondsPerDay;
			if (relKmS.Length() > MatchSpeedKmS) continue;
			return i;
		}
		return -1;
	}

	cs::String Relics::Cut(Galaxy& galaxy, const cs::Ref<World>& world, const cs::Ref<StarSystem>& system, const cs::Ref<Ship>& hull,
		double seconds, double jd)
	{
		if (world == nullptr || system == nullptr || hull == nullptr || hull->Destroyed) return cs::String();
		int body = Reach(hull, world);
		if (body < 0) return cs::String();

		const cs::String& key = system->Name;
		double depth = Frontier::Depth(system->PositionLy);
		auto kinds = KindsOf(StarSystem::SeedOf(key), depth);
		if (kinds.Count() == 0) return cs::String();

		auto ledger = Of(galaxy);
		int taken = cs::ToInt(ledger->Taken.GetValueOrDefault(key, 0.0));
		// Already gone before the beam even reached CutSeconds: no point holding on for an empty relic.
		if (taken >= kinds.Count()) return cs::Cat(system->Name, ": stripped bare");
		if (seconds < CutSeconds) return cs::String();

		ArtefactKind kind = kinds[taken];
		auto a = cs::New<Artefact>();
		a->Kind = kind;
		a->RelicKey = key;
		a->Place = system->Name;
		double ly = system->PositionLy.Length();
		a->BeyondLy = cs::Math::Max(0.0, ly - StarDiscovery::KnownToLy);
		a->Value = cs::Math::Round(BaseValue(kind) * Exploration::DistanceFactor(ly) / 100) * 100;
		a->Jd = jd;
		a->Hull = hull;

		// The pilot it is credited to: the one flying the hull, met (and held) if need be (Exploration::Record's own way).
		cs::Ref<NamedPilot> pilot;
		cs::Ref<Characters> chars = Characters::Of(world);
		if (chars != nullptr)
		{
			pilot = chars->Find(hull);
			if (pilot == nullptr && world->PilotedShip == hull) pilot = chars->Embodied(world, hull, jd);
		}
		a->Pilot = pilot != nullptr ? pilot->Name : cs::Cat("the crew of the ", hull->Name);

		ledger->Held.Add(a);
		bool first = taken == 0;
		ledger->Taken[key] = taken + 1;
		bool strippedNow = taken + 1 >= kinds.Count();

		cs::String subject = cs::Cat(ArtefactName(kind), " cut from the ", system->Name);
		if (first)
		{
			cs::String news = cs::Cat("First cut: ", subject, " by ", a->Pilot, pilot != nullptr ? cs::Cat(" of the ", hull->Name) : cs::String(),
				" (worth ", cs::Fmt(a->Value, "N0"), " cr)");
			world->Log(jd, news, WorldEventKind::Info, body);
			if (pilot != nullptr) chars->Act(pilot, LifeEventKind::Discovered, jd, 0.2, { "place", system->Name, "ship", hull->Name });
		}
		cs::String told = strippedNow ? cs::Cat(subject, ": the relic is stripped bare") : subject;
		cs::String reading = ledger->Read(galaxy, world, system, hull, body, jd);
		return reading.empty() ? told : cs::Cat(told, ". ", reading);
	}

	int Relics::PartsKnown() const
	{
		int parts = 0;
		const auto& chains = RelicChain::All();
		for (int i = 0; i < chains.Count() && (i + 1) * RelicChain::Steps <= Sites.Count(); i++) parts |= static_cast<int>(chains[i].Part);
		return parts;
	}

	bool Relics::Carries(const cs::Ref<Ship>& hull, int part) { return hull != nullptr && (hull->RelicParts & part) != 0; }

	cs::String Relics::FindLead(Galaxy& galaxy, const cs::Ref<StarSystem>& from) const
	{
		cs::Ref<StarEntry> best;
		double bestLy = LeadLy;
		for (const auto& e : SystemSources::StarsNear(from->PositionLy, LeadLy, galaxy.Seed))
		{
			if (e->Source != ProceduralSystems::SourceName || Taken.ContainsKey(e->Name)) continue;
			double ly = (e->PositionLy - from->PositionLy).Length();
			if (ly < 0.01 || ly >= bestLy || Frontier::Classify(e->Seed, e->PositionLy) != FrontierKind::Relic) continue;
			best = e;
			bestLy = ly;
		}
		if (best == nullptr) return cs::String();
		if (galaxy.SimulatedAs(best) == nullptr && !galaxy.NearbyStars.Exists([&](const NearbyStar& n) { return cs::Strings::EqualsOrdinalIgnoreCase(n.Name, best->Name); }))
		{
			galaxy.NearbyStars.Add(best->ToNearbyStar());
			galaxy.ChartVersion++;
		}
		return best->Name;
	}

	cs::String Relics::Read(Galaxy& galaxy, const cs::Ref<World>& world, const cs::Ref<StarSystem>& system, const cs::Ref<Ship>& hull, int body, double jd)
	{
		const auto& chains = RelicChain::All();
		int at = Sites.Count();
		if (Sites.Contains(system->Name) || at >= chains.Count() * RelicChain::Steps) return cs::String();
		Sites.Add(system->Name);
		const auto& chain = chains[at / RelicChain::Steps];
		int step = at % RelicChain::Steps + 1;
		cs::String told = cs::Cat(chain.Title, ", reading ", step, " of ", RelicChain::Steps);
		if (step == RelicChain::Steps)
		{
			hull->RelicParts |= static_cast<int>(chain.Part);
			told = cs::Cat(told, ": the ", hull->Name, " takes on a ", chain.PartName, ". ", chain.Effect);
		}
		Lead = Sites.Count() < chains.Count() * RelicChain::Steps ? FindLead(galaxy, system) : cs::String();
		if (!Lead.empty()) told = cs::Cat(told, step == RelicChain::Steps ? " Another relic is marked at " : ". It points to another relic at ", Lead, ".");
		world->Log(jd, cs::Cat(told, " The reading is in the Encyclopedia, under Lore."), WorldEventKind::Info, body);
		return told;
	}

	bool Relics::IsCollector(const cs::Ref<Settlement>& port)
	{
		return port != nullptr && port->Owner != nullptr && !port->Owner->IsPirate && port->Kind != SettlementKind::Haven
			&& port->Kind != SettlementKind::MiningOutpost && port->Population >= CollectorPopulation;
	}

	double Relics::OfferAt(const cs::Ref<Settlement>& port, const cs::Ref<Artefact>& artefact) const
	{
		if (!IsCollector(port) || artefact == nullptr || !Held.Contains(artefact)) return 0;
		return artefact->Value;
	}

	double Relics::SellAt(const cs::Ref<World>& world, const cs::Ref<Settlement>& port, const cs::Ref<Artefact>& artefact, double jd)
	{
		if (!IsCollector(port) || artefact == nullptr) return 0;
		int i = Held.IndexOf(artefact);
		if (i < 0) return 0;
		double paid = cs::Math::Round(artefact->Value);
		if (artefact->Hull != nullptr && artefact->Hull->Purse() != nullptr) artefact->Hull->Purse()->Treasury += paid;
		Held.RemoveAt(i);
		Sold++;
		Earned += paid;
		if (world != nullptr)
			world->Log(jd, cs::Cat(port->Name, "'s collectors buy ", ArtefactName(artefact->Kind), " cut from the ", artefact->Place,
				" for ", cs::Fmt(paid, "N0"), " cr"), WorldEventKind::Info, port->Body);
		return paid;
	}

	double Relics::FenceAt(const cs::Ref<World>& world, const cs::Ref<Settlement>& port, const cs::Ref<Artefact>& artefact, double jd)
	{
		if (!BlackMarket::Takes(port) || artefact == nullptr) return 0;
		int i = Held.IndexOf(artefact);
		if (i < 0) return 0;
		double share = port->Kind == SettlementKind::Haven ? BlackMarket::HavenShare : BlackMarket::StationShare;
		double paid = cs::Math::Round(artefact->Value * share);
		if (port->Owner != nullptr) port->Owner->Treasury -= paid;
		if (artefact->Hull != nullptr && artefact->Hull->Purse() != nullptr) artefact->Hull->Purse()->Treasury += paid;
		Held.RemoveAt(i);
		Sold++;
		Earned += paid;
		if (world != nullptr)
			world->Log(jd, cs::Cat(port->Name, "'s fences take ", ArtefactName(artefact->Kind), " cut from the ", artefact->Place,
				" off the ", artefact->Hull != nullptr ? artefact->Hull->Name : cs::String(), " for ", cs::Fmt(paid, "N0"), " cr, no questions asked"),
				WorldEventKind::Info, port->Body);
		return paid;
	}

	double Relics::TradeAt(const cs::Ref<World>& world, const cs::Ref<Settlement>& port, const cs::Ref<Artefact>& artefact, double jd)
	{
		if (port == nullptr || port->Owner == nullptr || port->Owner->IsPirate || port->Fallen || artefact == nullptr) return 0;
		int i = Held.IndexOf(artefact);
		if (i < 0) return 0;
		if (world == nullptr || world->Law == nullptr || artefact->Hull == nullptr) return 0;
		world->Law->Credit(artefact->Hull, port->Owner, TradeStanding);
		Held.RemoveAt(i);
		Traded++;
		world->Log(jd, cs::Cat(ArtefactName(artefact->Kind), " cut from the ", artefact->Place, " traded to ", port->Name,
			" for standing with ", port->Owner->Name), WorldEventKind::Info, port->Body);
		return TradeStanding;
	}

	void Relics::Update(Galaxy& galaxy, double jd)
	{
		// An artefact dies with the hull that carried it, same as survey data (Exploration::Update).
		Held.RemoveAll([](const cs::Ref<Artefact>& h) { return h == nullptr || h->Hull == nullptr || h->Hull->Destroyed; });

		// A part goes down with its hull, but what was read stays known (US-T1242): any yard copies it onto the next hull flown there.
		int known = PartsKnown();
		if (known == 0) return;
		cs::Ref<World> world;
		cs::Ref<StarSystem> system;
		auto hull = Exploration::EmbodiedHull(galaxy, world, system);
		if (hull == nullptr || system == nullptr || (hull->RelicParts & known) == known || world->Economy == nullptr || world->Fleet == nullptr
			|| world->Ephemeris == nullptr) return;
		DVec3 at;
		if (!world->Fleet->HeldPoseOf(hull, jd, at)) return;
		for (const auto& port : world->Economy->Settlements)
		{
			if (!Outfitting::IsYard(port) || !world->Economy->CanTrade(hull, port)) continue;
			if ((world->Ephemeris->HelioAt(port->Body, jd) - at).Length() > (*world->Catalog())[port->Body]->RadiusKm + YardKm) continue;
			hull->RelicParts |= known;
			world->Log(jd, cs::Cat("The yard at ", port->Name, " copies the relic parts onto the ", hull->Name), WorldEventKind::Info, port->Body);
			return;
		}
	}

	void Relics::Run(Galaxy& galaxy, double jd)
	{
		auto ledger = Find(galaxy);
		if (ledger == nullptr)
		{
			cs::Ref<World> world;
			cs::Ref<StarSystem> system;
			if (Exploration::EmbodiedHull(galaxy, world, system) == nullptr) return;
			ledger = Of(galaxy);
		}
		ledger->Update(galaxy, jd);
	}

	// ================================================================ ObjectGraph registrations (docs/PERSISTENCE.md)

	SG_ENUM(ArtefactKind, "SpaceGod.Core.ArtefactKind")

	SG_SERIALIZE(Artefact, "SpaceGod.Core.Artefact",
		SG_F(Kind), SG_F(RelicKey), SG_F(Place), SG_F(BeyondLy), SG_F(Value), SG_F(Jd), SG_F(Hull), SG_F(Pilot))

	SG_SERIALIZE(Relics, "SpaceGod.Core.Relics",
		SG_F(Taken), SG_F(Held), SG_F(Sold), SG_F(Traded), SG_F(Earned),
		SG_OPT(Sites), SG_OPT(Lead)) // US-T1242, absent from older saves
}
