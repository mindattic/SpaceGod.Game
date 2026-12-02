#pragma once
// US-T1102: relic artefacts. A frontier relic (FrontierKind::Relic, docs/Frontier.md) can be cut for a handful of rare
// goods -- not a new tradeable Good (that would lengthen every per-good array across the codebase and move the
// Bench's digests), but artefacts, carried aboard the cutting hull like survey data until they are sold, traded away,
// or lost with it. The cutting itself (what a relic yields, and when) is later work (US-T1109); this is only the
// ledger it will keep its artefacts on.
//
// Galaxy state, kept on the territory (Territory.Relics) so it saves with the galaxy, and changed only by the
// simulation: an artefact is never made without a piloted hull (the Bench flies none, so its digests never see one),
// and nothing here draws a random number.

#include "Cs/Cs.h"
#include "Persistence/Serializable.h"

namespace SpaceGod::Core
{
	class Galaxy;
	class Ship;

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
		/// <summary>Every relic cut so far, by key, and when (a relic is cut once, by whoever cuts it first).</summary>
		cs::Dictionary<cs::String, double> Taken;

		/// <summary>Artefacts aboard hulls, not sold or traded yet, oldest first.</summary>
		cs::List<cs::Ref<Artefact>> Held;

		/// <summary>Artefacts sold, traded away, and what the sales paid, credits.</summary>
		int Sold = 0, Traded = 0;
		double Earned = 0;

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

		/// <summary>Runs with the galaxy: drops the artefacts aboard hulls it has lost.</summary>
		void Update(Galaxy& galaxy, double jd);

		SG_SERIALIZABLE(Relics);
	};
}
