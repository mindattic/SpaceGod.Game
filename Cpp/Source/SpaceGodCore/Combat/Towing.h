#pragma once
// Not a C# file (US-T1214): the tractor beam on a hull. A derelict or a crippled friendly is taken in tow and hauled to a
// yard, for salvage or for rescue pay.

#include "Cs/Cs.h"
#include "DVec3.h"

namespace SpaceGod::Core
{
	class RangeSetting;
	class Settlement;
	class Ship;
	class World;
	enum class ShipClass : int;

	/// <summary>What a yard made of a hull handed over to it.</summary>
	struct SPACEGODCORE_API TowDelivery
	{
		/// <summary>Credits paid to the pilot who brought it in.</summary>
		double Paid = 0;

		/// <summary>It was a derelict and went to the breakers; else a crippled hull, repaired, refuelled and back at work.</summary>
		bool Salvaged = false;
	};

	/// <summary>
	/// Hulls in tow (US-T1214). Only the hull at the helm tows one (<see cref="Ship.HullInTow"/>): its load slows the tug
	/// (<see cref="Pace"/>) and makes every burn dearer (<see cref="LadenFactor"/>), and the hull is held off its own schedule
	/// until it is let go. All in real km; the views draw the pair at the ships' own scale.
	/// </summary>
	class SPACEGODCORE_API Towing final
	{
	public:
		/// <summary>The heaviest hull a beam tows, times its rated load of cargo.</summary>
		static const cs::Ref<RangeSetting>& RatingMultiple();
		/// <summary>The gap kept between the two hulls, km, and how quickly the towed one settles into line, s.</summary>
		static const cs::Ref<RangeSetting>& GapKm();
		static const cs::Ref<RangeSetting>& SettleS();
		/// <summary>How near a yard its tugs take the hull over, km.</summary>
		static const cs::Ref<RangeSetting>& HandoverKm();
		/// <summary>What is paid, as a share of the hull's price new: a derelict's (by how much of it is left), a rescue's.</summary>
		static const cs::Ref<RangeSetting>& SalvageShare();
		static const cs::Ref<RangeSetting>& RescueShare();

		/// <summary>The heaviest hull a <paramref name="c"/> can tow, tonnes.</summary>
		static double LimitTonnes(ShipClass c);

		/// <summary>Whether <paramref name="hull"/> is worth a tow at all to <paramref name="tug"/>: a derelict, or a friendly
		/// hull out of propellant or too badly hit to fly.</summary>
		static bool Needs(const cs::Ref<World>& world, const cs::Ref<Ship>& tug, const cs::Ref<Ship>& hull);

		/// <summary>Whether <paramref name="tug"/> can take <paramref name="hull"/> in tow now, and if not, why.</summary>
		static bool CanTow(const cs::Ref<World>& world, const cs::Ref<Ship>& tug, const cs::Ref<Ship>& hull, cs::String& why);

		/// <summary>The share of its usual speed and thrust a hull has with what it tows: 1 with nothing, half at its limit.</summary>
		static double Pace(const cs::Ref<Ship>& tug);

		/// <summary>The mass a burn has to move, over the tug's own.</summary>
		static double LadenFactor(const cs::Ref<Ship>& tug);

		static void Hitch(const cs::Ref<World>& world, const cs::Ref<Ship>& tug, const cs::Ref<Ship>& hull);

		/// <summary>Where the towed hull lies <paramref name="dt"/> seconds on, km from the tug: settling in astern of it.</summary>
		static DVec3 Trail(const cs::Ref<Ship>& tug, DVec3 relKm, DVec3 forward, double dt);

		/// <summary>Lets the hull go where it is. A derelict drifts; a crew takes up its own schedule, or waits for its tanker.</summary>
		static void LetGo(const cs::Ref<World>& world, const cs::Ref<Ship>& tug, double jd);

		/// <summary>What <paramref name="yard"/> would pay for the hull in tow: its owner's money for a derelict, the hull's own
		/// flag's for a rescue, and never more than either has.</summary>
		static double PayFor(const cs::Ref<World>& world, const cs::Ref<Ship>& tug, const cs::Ref<Settlement>& yard);

		/// <summary>Hands the hull in tow over to <paramref name="yard"/> and pays the pilot.</summary>
		static TowDelivery Deliver(const cs::Ref<World>& world, const cs::Ref<Ship>& tug, const cs::Ref<Settlement>& yard, double jd);
	};
}
