#pragma once
// US-T1244: the canon of docs/HISTORY.md as the game reads it: who the powers are, when they were founded and where they
// sit. HISTORY.md is the authority; this file repeats it for the Encyclopedia and the universe export, and the two change
// together. Text only: no simulation code reads it.

#include "Cs/Cs.h"

namespace SpaceGod::Core
{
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

	/// <summary>The canon tables (docs/HISTORY.md).</summary>
	class SPACEGODCORE_API Canon final
	{
	public:
		static const cs::List<CanonPower>& Powers();
		/// <summary>The power with this faction name, or null (one founded in play has no canon).</summary>
		static const CanonPower* Power(const cs::String& factionName);
	};
}
