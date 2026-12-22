#pragma once
// US-T1240: the confirmed planets of the catalogue stars (CatalogueStars), from the NASA Exoplanet Archive.

#include "Cs/Cs.h"

namespace SpaceGod::Core
{
	class PlanetSpec;
	class StarSpec;

	/// <summary>
	/// The planets known round the real stars of <see cref="CatalogueStars"/>: the archive's composite table (pscomppars) as
	/// read on 22 December 2026, leaving out every planet it flags as controversial. The stars settled at the start and
	/// those a gate can open first keep their own hand-built lists (NearbySystems, FrontierSystems).
	/// </summary>
	class SPACEGODCORE_API CataloguePlanets final
	{
	public:
		/// <summary>The planets of <paramref name="star"/>, the innermost first; none for a star without a confirmed one.</summary>
		static cs::List<cs::Ref<PlanetSpec>> Of(const cs::Ref<StarSpec>& star);
	};
}
