#pragma once
// US-T1102/US-T1109: relic artefacts. A frontier relic (FrontierKind::Relic, docs/Frontier.md) can be cut for a handful
// of rare goods -- not a new tradeable Good (that would lengthen every per-good array across the codebase and move the
// Bench's digests), but artefacts, carried aboard the cutting hull like survey data until they are sold, traded away,
// or lost with it. What a relic yields (Relics::KindsOf) comes only from its system's own seed (StarSystem::SeedOf) and
// how deep it lies in the frontier (Frontier::Depth), so every co-op peer works it out the same; the cutting itself
// (Relics::Reach, Relics::Cut) comes only from where the embodied hull's helm reports it, same as Exploration's finds.
//
// Galaxy state, kept on the territory (Territory.Relics) so it saves with the galaxy, and changed only by the
// simulation: an artefact is never made without a piloted hull (the Bench flies none, so its digests never see one),
// and nothing here draws a random number.

#include "Cs/Cs.h"
#include "Persistence/Serializable.h"

namespace SpaceGod::Core
{
	class Galaxy;
	struct RelicChain;
	class Settlement;
	class Ship;
	class StarSystem;
	class World;

	/// <summary>What a relic artefact is (US-T1102).</summary>
	enum class ArtefactKind : int
	{
		/// <summary>A plate of the ring-wall's own alloy, still bright.</summary>
		RingAlloyPlate,
		/// <summary>A shard of the lattice bracing the structure.</summary>
		LatticeShard,
		/// <summary>A core from one of its archives, its data long gone cold.</summary>
		ArchiveCore,
		/// <summary>A fragment of whatever once drove it.</summary>
		DriveFragment,
	};
	SPACEGODCORE_API const char* ToString(ArtefactKind v);

	/// <summary>One artefact cut from a relic, held aboard the hull that cut it until it is sold, traded away, or the
	/// hull is lost.</summary>
	class SPACEGODCORE_API Artefact final
	{
	public:
		ArtefactKind Kind = ArtefactKind::RingAlloyPlate;

		/// <summary>The relic it was cut from (<see cref="Relics.Taken"/>): one relic, cut once.</summary>
		cs::String RelicKey;

		/// <summary>The system it was cut in.</summary>
		cs::String Place;

		/// <summary>How far past the known neighbourhood it lies, light-years (0 inside it).</summary>
		double BeyondLy = 0;

		/// <summary>What it is worth, credits.</summary>
		double Value = 0;

		double Jd = 0;

		/// <summary>The hull that holds it.</summary>
		cs::Ref<SpaceGod::Core::Ship> Hull;

		/// <summary>Who cut it, as the news would credit them.</summary>
		cs::String Pilot;
	};

	/// <summary>
	/// The galaxy's relic ledger (US-T1102): artefacts cut from relics, still held aboard hulls, and what has been
	/// sold or traded away.
	/// </summary>
	class SPACEGODCORE_API Relics final
	{
	public:
		/// <summary>Every relic cut from so far, by key, and how many artefacts have come off it (<see cref="KindsOf"/>'s
		/// yield, once it is reached: stripped bare).</summary>
		cs::Dictionary<cs::String, double> Taken;

		/// <summary>Artefacts aboard hulls, not sold or traded yet, oldest first.</summary>
		cs::List<cs::Ref<Artefact>> Held;

		/// <summary>Artefacts sold, traded away, and what the sales paid, credits.</summary>
		int Sold = 0, Traded = 0;
		double Earned = 0;

		/// <summary>The relics read so far, in the order they were first cut (US-T1242): each is the next reading of the relic
		/// chains (<see cref="RelicChain"/>), <c>RelicChain::Steps</c> to a chain.</summary>
		cs::List<cs::String> Sites;

		/// <summary>The uncut relic the last reading points to, a system's name (empty: none found near).</summary>
		cs::String Lead;

		/// <summary>How far from a relic its reading can point to the next, light-years.</summary>
		static constexpr double LeadLy = 60;

		/// <summary>What the parts add: the share of sensor reach, and of the hull's own weapon damage.</summary>
		static constexpr double SensorShare = 0.5;
		static constexpr double WeaponShare = 0.25;

		/// <summary>How near a yard's surface a hull must be for the parts to be copied onto it, km.</summary>
		static constexpr double YardKm = 20000;

		/// <summary>The parts the finished chains have given, <see cref="RelicPart"/> bits.</summary>
		int PartsKnown() const;

		/// <summary>Whether <paramref name="hull"/> carries <paramref name="part"/> (a <see cref="RelicPart"/> bit).</summary>
		static bool Carries(const cs::Ref<Ship>& hull, int part);

		/// <summary>The galaxy's ledger, made the first time it is asked for (older saves have none).</summary>
		static cs::Ref<Relics> Of(Galaxy& galaxy);

		/// <summary>The galaxy's ledger if it has one yet, never making it.</summary>
		static cs::Ref<Relics> Find(const Galaxy& galaxy);

		/// <summary>Whether <paramref name="key"/> has been cut by anyone.</summary>
		bool IsTaken(const cs::String& key) const { return Taken.ContainsKey(key); }

		/// <summary>The artefacts aboard <paramref name="hull"/> (none once it is destroyed).</summary>
		cs::List<cs::Ref<Artefact>> HeldBy(const cs::Ref<Ship>& hull) const;

		/// <summary>What <paramref name="hull"/>'s artefacts are worth all together, credits.</summary>
		double ValueHeldBy(const cs::Ref<Ship>& hull) const;

		/// <summary>The base worth of a kind of artefact, credits.</summary>
		static double BaseValue(ArtefactKind kind);

		/// <summary>How near a relic's own radius the embodied hull must come to cut it, km (on top of the body's radius,
		/// the salvage clamps' own convention).</summary>
		static constexpr double SalvageKm = 5000;

		/// <summary>The fastest the hull may still be closing with or drawing off the relic for the cut to hold, km/s.</summary>
		static constexpr double MatchSpeedKmS = 0.05;

		/// <summary>Seconds the beam must hold on a relic for one artefact to come free.</summary>
		static constexpr double CutSeconds = 20;

		/// <summary>The fewest artefacts a relic yields, at the frontier's edge (<see cref="Frontier::Depth"/> 0).</summary>
		static constexpr double MinYield = 2;

		/// <summary>How many more a relic yields at its deepest (<see cref="Frontier::Depth"/> 1), spread by a Poisson
		/// draw on top of <see cref="MinYield"/>.</summary>
		static constexpr double DepthYield = 4;

		/// <summary>The most artefacts a relic ever yields, however deep it lies.</summary>
		static constexpr int MaxYield = 8;

		/// <summary>
		/// What a relic yields: the kind cut each time (<see cref="Taken"/> counts how many of this list are already
		/// gone), from <paramref name="systemSeed"/> (<see cref="StarSystem::SeedOf"/>) and how deep in the frontier it
		/// lies, <paramref name="depth"/> (<see cref="Frontier::Depth"/>) alone -- rarer kinds more likely the deeper it
		/// is. A pure function of the two: every co-op peer working it out from the same galaxy agrees, and nothing here
		/// draws from the shared stream.
		/// </summary>
		static cs::List<ArtefactKind> KindsOf(int systemSeed, double depth);

		/// <summary>
		/// The relic within reach of <paramref name="hull"/> in <paramref name="world"/>: close enough to its surface
		/// (<see cref="SalvageKm"/>) and moving slowly enough alongside it (<see cref="MatchSpeedKmS"/>) to cut. The
		/// catalogue body, or -1 for none in reach.
		/// </summary>
		static int Reach(const cs::Ref<Ship>& hull, const cs::Ref<World>& world);

		/// <summary>
		/// Cuts one artefact from the relic <paramref name="hull"/> has reached (<see cref="Reach"/>) in
		/// <paramref name="system"/>, once <paramref name="seconds"/> of cutting reaches <see cref="CutSeconds"/>: aboard
		/// the hull at the kind's base value raised by how far past charted space the relic lies
		/// (<see cref="Exploration::DistanceFactor"/>). The first cut from it, like <see cref="Exploration::Record"/>, is
		/// credited in the news and the pilot's story. What happened, for the HUD -- empty while the hull is not reaching
		/// it or has not held on long enough, else what was cut, ending "stripped bare" once the yield is gone.
		/// </summary>
		static cs::String Cut(Galaxy& galaxy, const cs::Ref<World>& world, const cs::Ref<StarSystem>& system, const cs::Ref<Ship>& hull,
			double seconds, double jd);

		/// <summary>Runs with the galaxy: drops the artefacts aboard hulls it has lost.</summary>
		void Update(Galaxy& galaxy, double jd);

		/// <summary>Runs <see cref="Update"/> on the galaxy's ledger, making it only once a hull is embodied somewhere (so a
		/// galaxy nobody flies in, the Bench's, never gains one).</summary>
		static void Run(Galaxy& galaxy, double jd);

		/// <summary>The next reading of the chains (US-T1242), from a relic never read before: into the news, with where it
		/// points next; the last of a chain fits its part to <paramref name="hull"/>. What to tell the player, empty once every chain is read.</summary>
		cs::String Read(Galaxy& galaxy, const cs::Ref<World>& world, const cs::Ref<StarSystem>& system, const cs::Ref<Ship>& hull, int body, double jd);

		/// <summary>The nearest relic nobody has cut within <see cref="LeadLy"/> of <paramref name="from"/>, put on the charts; empty for none.</summary>
		cs::String FindLead(Galaxy& galaxy, const cs::Ref<StarSystem>& from) const;

		/// <summary>A collector's port: lawful, a colony or station, and at least this many people (mirrors
		/// <see cref="Exploration::CartographerPopulation"/>).</summary>
		static constexpr double CollectorPopulation = 20000;

		/// <summary>Standing a traded artefact earns with the port's faction, through <see cref="Law::Credit"/> (as
		/// <see cref="Contracts::CompleteStanding"/> credits a completed job).</summary>
		static constexpr double TradeStanding = 2;

		/// <summary>Whether <paramref name="port"/> keeps a collector of relics (see <see cref="CollectorPopulation"/>),
		/// mirroring <see cref="Exploration::IsCartographer"/>.</summary>
		static bool IsCollector(const cs::Ref<Settlement>& port);

		/// <summary>What <paramref name="port"/>'s collector would pay for <paramref name="artefact"/>: its full value,
		/// or zero while it is not held or <paramref name="port"/> keeps no collector.</summary>
		double OfferAt(const cs::Ref<Settlement>& port, const cs::Ref<Artefact>& artefact) const;

		/// <summary>
		/// Sells <paramref name="artefact"/> to <paramref name="port"/>'s collector at full value, paid into the hull's
		/// owners' treasury; removed from <see cref="Held"/>. Returns the pay (0: not sold).
		/// </summary>
		double SellAt(const cs::Ref<World>& world, const cs::Ref<Settlement>& port, const cs::Ref<Artefact>& artefact, double jd);

		/// <summary>
		/// Fences <paramref name="artefact"/> at a pirate haven or black-market station (<see cref="BlackMarket::Takes"/>):
		/// its fences pay their own share (<see cref="BlackMarket::HavenShare"/> or <see cref="BlackMarket::StationShare"/>)
		/// and ask no questions, none of <see cref="SellAt"/>'s lawful checks. Paid into the hull's owners' treasury;
		/// removed from <see cref="Held"/>. Returns the pay (0: not fenced).
		/// </summary>
		double FenceAt(const cs::Ref<World>& world, const cs::Ref<Settlement>& port, const cs::Ref<Artefact>& artefact, double jd);

		/// <summary>
		/// Trades <paramref name="artefact"/> to <paramref name="port"/>'s faction for standing (<see cref="TradeStanding"/>,
		/// through <see cref="Law::Credit"/>) instead of credits; removed from <see cref="Held"/>. Returns the standing
		/// paid (0: not traded).
		/// </summary>
		double TradeAt(const cs::Ref<World>& world, const cs::Ref<Settlement>& port, const cs::Ref<Artefact>& artefact, double jd);

		SG_SERIALIZABLE(Relics);
	};
}
