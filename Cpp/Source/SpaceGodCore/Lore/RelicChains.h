#pragma once
// US-T1242: what the relics add up to. Each new relic a hull cuts gives the next reading of a chain; a chain's last reading
// gives a working part (RelicPart) for that hull. Who built the relics is never said (docs/gdd/08-lore.md).

#include "Cs/Cs.h"

namespace SpaceGod::Core
{
	/// <summary>A working part a finished chain gives (US-T1242), one bit each in <c>Ship.RelicParts</c>.</summary>
	enum class RelicPart : int { Drive = 1, Sensor = 2, Weapon = 4 };

	/// <summary>One relic chain: its readings in order, and the part the last of them teaches.</summary>
	struct SPACEGODCORE_API RelicChain
	{
		static constexpr int Steps = 3;

		const char* Title;
		RelicPart Part;
		const char* PartName;
		/// <summary>What the part does, as the player is told.</summary>
		const char* Effect;
		const char* Readings[Steps];

		/// <summary>The chains in the order they are read.</summary>
		static const cs::List<RelicChain>& All();
	};
}
