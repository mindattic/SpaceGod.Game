// US-T1240: the confirmed planets of the catalogue stars (see CataloguePlanets.h).

#include "Systems/CataloguePlanets.h"

#include "Astro.h"
#include "OrbitalElements.h"
#include "Systems/NearbySystems.h"
#include "Systems/StarSystemBuilder.h"
#include "Systems/StarSystemSpec.h"

namespace SpaceGod::Core
{
	namespace
	{
		constexpr double NaN = cs::Double::NaN;

		struct PlanetRow
		{
			const char* Star;
			const char* Letter;
			double PeriodDays;
			/// <summary>NaN where the archive gives none: worked out from the period and the star's mass.</summary>
			double AAu;
			double E, MassEarth;
			bool MassIsMinimum;
			/// <summary>Measured in transit, else the archive's mass-radius estimate; NaN for neither.</summary>
			double RadiusEarth;
			double IDeg, ArgPeriDeg, PeriastronJd;
			int Year;
		};

		// The archive's composite parameters, but for two stars where it mixes sources: HD 40307 b, c and d keep the default set's
		// masses (Tuomi et al. 2013), since the composite takes upper limits read as thousands of Earths; and Mu Arae keeps one
		// self-consistent set (Harada et al. 2025). Gliese 667's planets go round its third star, which is not modelled.
		const PlanetRow Rows[] = {
			{ "YZ Ceti", "b", 2.02087, 0.01634, 0.06, 0.7, true, 0.913, NaN, 197, 2452996.25, 2017 },
			{ "YZ Ceti", "c", 3.05989, 0.02156, 0, 1.14, true, 1.05, NaN, 30, 2452997.62, 2017 },
			{ "YZ Ceti", "d", 4.65626, 0.02851, 0.07, 1.09, true, 1.03, NaN, 200, 2452996.83, 2017 },

			{ "Gliese 674", "b", 4.6938, 0.039, 0.2, 11.09, true, 3.33, NaN, 143, 2453780.085, 2007 },

			{ "Gliese 687", "b", 38.142, 0.163, 0.17, 17.2, true, 4.32, NaN, 117, 2450592.7, 2014 },
			{ "Gliese 687", "c", 727.562, 1.165, 0.4, 16, true, 4.14, NaN, 176, 2450304.1, 2020 },

			{ "Gliese 876", "d", 1.93778, 0.0208066, 0.207, 6.83, false, 2.51, 59, 234, NaN, 2005 },
			{ "Gliese 876", "c", 30.0881, 0.12959, 0.2559, 226.985, false, 14, 59, 48.76, 2450031.4, 2000 },
			{ "Gliese 876", "b", 61.1166, 0.208317, 0.0324, 723.223, false, 13.3, 59, 50.3, 2450301, 1998 },
			{ "Gliese 876", "e", 124.26, 0.3343, 0.055, 14.6, false, 3.92, 59, 239, NaN, 2010 },

			{ "Gliese 832", "b", 3853, 3.7, 0.05, 314.65, false, 13.8, 51, 207, 2456696, 2008 },

			{ "Wolf 1061", "b", 4.8869, 0.0375, 0.15, 1.91, true, 1.21, NaN, NaN, NaN, 2015 },
			{ "Wolf 1061", "c", 17.8719, 0.089, 0.11, 3.41, true, 1.66, NaN, 37, NaN, 2015 },
			{ "Wolf 1061", "d", 217.21, 0.47, 0.55, 7.7, true, 2.69, NaN, 102, NaN, 2015 },

			{ "82 Eridani", "b", 18.314, 0.1257, 0.064, 2.7, true, 1.45, 90, 25, NaN, 2011 },
			{ "82 Eridani", "d", 89.68, 0.3625, 0.077, 4.8, true, 2.04, 90, 54, NaN, 2011 },
			{ "82 Eridani", "f", 647.6, 1.3541, 0.45, 5.82, true, 2.28, NaN, NaN, NaN, 2025 },

			{ "Gliese 581", "e", 3.1481, 0.02799, 0.012, 2.48, false, 1.38, 47, 226, 2454716.8, 2009 },
			{ "Gliese 581", "b", 5.3686, 0.0399, 0.0342, 20.5, false, 4.79, 47, 54, 2454751.76, 2005 },
			{ "Gliese 581", "c", 12.9211, 0.0718, 0.032, 6.81, false, 2.5, 47, 16, 2454759.2, 2007 },

			{ "61 Virginis", "b", 4.215, 0.050201, 0.12, 5.1, true, 2.11, NaN, 105, NaN, 2009 },
			{ "61 Virginis", "c", 38.021, 0.2175, 0.14, 18.2, true, 4.46, NaN, 341, NaN, 2009 },
			{ "61 Virginis", "d", 123.01, 0.476, 0.35, 22.9, true, 5.11, NaN, 314, NaN, 2009 },

			{ "GJ 367", "b", 0.3219226, 0.0071, 0, 0.503, false, 0.736, 78.6, 66, NaN, 2021 },
			{ "GJ 367", "c", 11.5301, NaN, 0.09, 4.13, true, 1.86, NaN, 326, NaN, 2023 },
			{ "GJ 367", "d", 34.369, NaN, 0.14, 6.03, true, 2.33, NaN, 234, NaN, 2023 },

			{ "Gliese 357", "b", 3.9306, 0.036, 0, 1.83, false, 1.2, 89.228, NaN, NaN, 2019 },
			{ "Gliese 357", "c", 9.1247, 0.061, 0, 3.4, true, 1.66, NaN, NaN, NaN, 2019 },
			{ "Gliese 357", "d", 55.661, 0.204, 0, 6.1, true, 2.34, NaN, NaN, NaN, 2019 },

			{ "Gliese 176", "b", 8.7836, 0.066, 0, 8.4, true, 2.83, NaN, 0, 2454399.79, 2008 },

			{ "Wolf 1069", "b", 15.564, 0.0672, 0, 1.26, true, 1.08, NaN, NaN, 2458511.63, 2023 },

			{ "AU Microscopii", "b", 8.463446, 0.07, 0.07, 8.99, false, 4.79, 88.39, 308, 2458322.77, 2020 },
			{ "AU Microscopii", "d", 12.73596, NaN, 0.00305, 1.053, false, 1.02, 89.318, 160.79, NaN, 2023 },
			{ "AU Microscopii", "c", 18.859023, 0.119, 0.18, 14.46, false, 2.79, 89.46, 72.8, 2458324, 2021 },

			{ "Gliese 436", "b", 2.64388312, 0.0291, 0.1383, 22.1, false, 4.17, 86.44, 351, 2455959, 2004 },

			{ "Pollux", "b", 589.64, 1.64, 0.02, 731, true, 13.3, NaN, 354.58, 2447739.02, 2006 },

			{ "Gliese 86", "b", 15.76491, 0.11, 0.04, 1404.81, true, 12.9, NaN, 260, 2451225.1, 1999 },

			{ "54 Piscium", "b", 62.25, 0.295, 0.645, 72.4652, true, 10.1, NaN, 243, 2453932.2, 2003 },

			{ "TRAPPIST-1", "b", 1.510826, 0.01154, 0.00622, 1.374, false, 1.116, 89.728, 336.86, NaN, 2016 },
			{ "TRAPPIST-1", "c", 2.421937, 0.0158, 0.00654, 1.308, false, 1.097, 89.778, 282.45, NaN, 2016 },
			{ "TRAPPIST-1", "d", 4.049219, 0.02227, 0.00837, 0.388, false, 0.788, 89.896, 351.27, NaN, 2016 },
			{ "TRAPPIST-1", "e", 6.101013, 0.02925, 0.0051, 0.692, false, 0.92, 89.793, 108.37, NaN, 2017 },
			{ "TRAPPIST-1", "f", 9.20754, 0.03849, 0.01007, 1.039, false, 1.045, 89.74, 8.81, NaN, 2017 },
			{ "TRAPPIST-1", "g", 12.352446, 0.04683, 0.00208, 1.321, false, 1.129, 89.742, 191.34, NaN, 2017 },
			{ "TRAPPIST-1", "h", 18.772866, 0.06189, 0.00567, 0.326, false, 0.755, 89.805, 338.92, NaN, 2017 },

			{ "55 Cancri", "e", 0.7365474, 0.01544, 0.05, 7.99, false, 1.875, 83.59, 86, 2447578.2159, 2004 },
			{ "55 Cancri", "b", 14.651552, 0.118, 0.0029, 263.978, false, 13.9, 89.73, 23, 2453021.08, 1996 },
			{ "55 Cancri", "c", 44.3936, 0.247, 0.088, 54.4738, false, 8.51, 89.73, 31, 2453028.63, 2004 },
			{ "55 Cancri", "f", 260.58, 0.802, 0.063, 44.812, false, 7.59, 89.73, 100, 2447488, 2007 },
			{ "55 Cancri", "d", 4799, 5.6, 0.0913, 1232.49, false, 13, 89.73, 270, 2452837.69, 2002 },

			{ "HD 40307", "b", 4.3123, 0.0468, 0.2, 4, true, NaN, NaN, 194.8, NaN, 2009 },
			{ "HD 40307", "c", 9.6184, 0.0799, 0.06, 6.6, true, NaN, NaN, 234.9, NaN, 2009 },
			{ "HD 40307", "d", 20.432, 0.1321, 0.07, 9.5, true, NaN, NaN, 17.2, NaN, 2009 },
			{ "HD 40307", "f", 51.76, 0.247, 0.02, 5.2, true, 2.13, NaN, 355.2, NaN, 2013 },

			{ "Upsilon Andromedae", "b", 4.617033, 0.0592217, 0.0215, 218.531, true, 14, NaN, 324.9, 2450005.368, 1996 },
			{ "Upsilon Andromedae", "c", 241.258, 0.827774, 0.2596, 4443.24, false, 12.3, NaN, 241.7, 2450157.78, 1999 },
			{ "Upsilon Andromedae", "d", 1276.46, 2.51329, 0.2987, 3257.74, false, 12.5, NaN, 258.82, 2451347.48, 1999 },

			{ "Errai", "b", 904, 1.978, 0.07, 2987.59, false, 12.5, 90, 295, 2455980, 2003 },

			{ "47 Ursae Majoris", "b", 1078, 2.1, 0.032, 804.08, true, 13.2, NaN, 334, 2451917, 1996 },
			{ "47 Ursae Majoris", "c", 2391, 3.6, 0.098, 171.621, true, 14.2, NaN, 295, 2452441, 2001 },
			{ "47 Ursae Majoris", "d", 14002, 11.6, 0.16, 521.22, true, 13.5, NaN, 110, 2451736, 2009 },

			{ "Gliese 1214", "b", 1.58040453, 0.01505, 0.0062, 8.41, false, 2.733, 88.98, 77, 2459639.725, 2009 },

			{ "51 Pegasi", "b", 4.2307966, 0.052, 0.0063, 193.875, false, 14.1, 49.8, 0, 2452497, 1995 },

			{ "Mu Arae", "d", 9.63923, 0.0952, 0.141, 10.49, true, 3.23, NaN, 197, NaN, 2004 },
			{ "Mu Arae", "e", 308.54, 0.96, 0.075, 156.6, true, NaN, NaN, 193, 2452720, 2006 },
			{ "Mu Arae", "b", 644.93, 1.57, 0.0505, 556, true, NaN, NaN, 39, 2452396, 2000 },
			{ "Mu Arae", "c", 4241, 5.52, 0.039, 719, true, NaN, NaN, 84, 2453264, 2004 },

			{ "Tau Boötis", "b", 3.3124568, 0.049, 0.011, 1891, false, 12.8, 44.5, 113.4, 2456400.94, 1996 },

			{ "Gliese 777", "c", 17.11625, 0.1298, 0.163, 26.2, false, 5.53, 95, 320.5, 2455210.18, 2005 },
			{ "Gliese 777", "d", 88.69, 0.3886, 0.058, 11.9, false, 3.48, 88, 160, 2455234, 2026 },
			{ "Gliese 777", "b", 2887.5, 3.965, 0.3342, 537, false, 13.5, 71, 15, 2456423.6, 2003 },

			{ "HD 10647", "b", 989.2, 2.015, 0.15, 298.75, true, 13.8, NaN, 212, 2453654, 2006 },

			{ "Beta Pictoris", "c", 1202, 2.7, 0.307, 2765.11, false, 12.5, 88.93, 245.1, 2458663.4, 2019 },
			{ "Beta Pictoris", "b", 8682, 10.07, 0.105, 2765.11, false, 18.49, 88.993, 23.7, 2447991, 2008 },
			{ "Beta Pictoris", "d", 33200, 26, 0.44, 762.788, false, 14.12, 89, 191, 2452600, 2026 },

			{ "HD 189733", "b", 2.21857567, 0.03126, 0, 359.148, false, 12.67, 85.71, 20, 2457929.288, 2005 },

			{ "Hamal", "b", 380.8, 1.2, 0.25, 572.07, true, 13.4, NaN, 89.16, 2451213.52, 2010 },
		};
	}

	cs::List<cs::Ref<PlanetSpec>> CataloguePlanets::Of(const cs::Ref<StarSpec>& star)
	{
		cs::List<cs::Ref<PlanetSpec>> list;
		for (const auto& row : Rows)
		{
			if (star->Name != row.Star) continue;
			auto p = cs::New<PlanetSpec>();
			p->Name = cs::Cat(row.Star, " ", row.Letter); p->Host = star->Name;
			p->PeriodDays = row.PeriodDays;
			// Kepler's third law in solar masses, years and AU.
			p->AAu = !cs::Double::IsNaN(row.AAu) ? row.AAu : cs::Math::Pow(star->MassSolar * cs::Math::Pow(row.PeriodDays / 365.25, 2), 1.0 / 3);
			p->E = row.E; p->MassEarth = row.MassEarth; p->MassIsMinimum = row.MassIsMinimum;
			p->RadiusEarth = !cs::Double::IsNaN(row.RadiusEarth) ? row.RadiusEarth : NearbySystems::RadiusFromMass(row.MassEarth);
			p->IDeg = row.IDeg; p->ArgPeriDeg = row.ArgPeriDeg; p->PeriastronJd = row.PeriastronJd;
			p->Status = BodyStatus::Confirmed; p->DiscoveryYear = row.Year;
			p->Source = "NASA Exoplanet Archive (composite parameters, 22 December 2026)";
			p->Summary = cs::Cat("A real planet, found in ", row.Year, ": ", cs::Fmt(row.MassEarth, "0.##"), row.MassIsMinimum ? " Earth masses at least, " : " Earth masses, ",
				cs::Fmt(p->AAu, "0.###"), " AU out, a year of ", cs::Fmt(row.PeriodDays, "0.#"), " days.");
			list.Add(p);
		}
		return list;
	}
}
