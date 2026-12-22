#pragma once
// US-T1244: the canon of docs/HISTORY.md as the game reads it: who the powers are, when they were founded and where they
// sit, and (US-T1245, US-T1246) the eras, the events, the people and the ships, each with the places that tell of it. HISTORY.md is the authority; this file repeats it for the Encyclopedia and the universe export, and the two change
// together. Text only: no simulation code reads it.

#include "Cs/Cs.h"

#include <tuple>

namespace SpaceGod::Core
{
	enum class ShipClass : int;

	/// <summary>A power, company, trading house or clan of 3026 and how it began (US-T1244).</summary>
	struct CanonPower
	{
		/// <summary>Its <see cref="Faction.Name"/>.</summary>
		const char* Name;
		/// <summary>The year it was founded (the first of the decade when only that is known).</summary>
		int Founded;
		/// <summary>The settlement it is run from as the game begins; "" for none.</summary>
		const char* Seat;
		/// <summary>How it began, a sentence or two.</summary>
		const char* Origin;
	};

	/// <summary>What a piece of canon is about (US-T1245).</summary>
	enum class CanonKind : int
	{
		Person,
		Ship,
		/// <summary>US-T1246: an era of the history, and a thing that happened in one.</summary>
		Era,
		Event,
	};

	/// <summary>An era, event, person or ship of history with an Encyclopedia article of its own (US-T1245).</summary>
	struct CanonArticle
	{
		CanonKind Kind;
		/// <summary>The era it belongs to (<see cref="Canon.Eras"/>).</summary>
		int Era;
		const char* Title;
		/// <summary>What it was and when.</summary>
		const char* Line;
		const char* Text;
		/// <summary>The discovery log ids (<see cref="DiscoveryEntry.Id"/>) that open it, any one of them; a star must have been visited.</summary>
		cs::List<const char*> Places;

		/// <summary>Its Prose key: history-&lt;title&gt;.</summary>
		SPACEGODCORE_API cs::String Key() const;
	};

	/// <summary>A field where famous ships lie (US-T1245), laid as a graveyard of its star system (Graveyards).</summary>
	struct CanonField
	{
		/// <summary>The system's root body.</summary>
		const char* Root;
		const char* Name;
		/// <summary>What the log says when a helm first comes in.</summary>
		const char* Note;
		/// <summary>Where it lies: au from the root, and which way.</summary>
		double Au, X, Y, Z;
		cs::List<std::tuple<const char*, ShipClass>> Hulks;
	};

	/// <summary>The canon tables (docs/HISTORY.md).</summary>
	class SPACEGODCORE_API Canon final
	{
	public:
		static const cs::List<CanonPower>& Powers();
		/// <summary>The power with this faction name, or null (one founded in play has no canon).</summary>
		static const CanonPower* Power(const cs::String& factionName);

		/// <summary>The eras' names, the first at 2100 ("The Long Recovery").</summary>
		static const cs::List<const char*>& Eras();
		static const cs::List<CanonArticle>& Articles();
		static const cs::List<CanonField>& Fields();
	};
}
