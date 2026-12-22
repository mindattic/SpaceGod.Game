#pragma once
// US-T1208: the player's life in a pirate clan: joining at a haven, its board of jobs, standing and ranks, a share of its
// plunder, and the price it puts on a traitor.

#include "Cs/Cs.h"
#include "Economy/Goods.h"
#include "Persistence/Serializable.h"

namespace SpaceGod::Core
{
	class Battle;
	class Faction;
	class RangeSetting;
	class Settlement;
	class Ship;
	class World;

	enum class ClanJobKind : int
	{
		/// <summary>Rob, take or destroy a number of merchants at a world.</summary>
		Raid,

		/// <summary>Carry the haven's stolen goods to a port that will not ask.</summary>
		Smuggle,

		/// <summary>Rob, take or destroy one laden merchant.</summary>
		Ambush,

		/// <summary>Be at the haven when one of the clan's bands comes home.</summary>
		Escort,
	};
	SPACEGODCORE_API const char* ToString(ClanJobKind v);

	enum class ClanJobState : int
	{
		Open,
		Taken,
		Done,
		Failed,
		/// <summary>Never taken, or the need for it went away: nobody's fault.</summary>
		CalledOff,
	};
	SPACEGODCORE_API const char* ToString(ClanJobState v);

	/// <summary>One job on a haven's board.</summary>
	class SPACEGODCORE_API ClanJob final
	{
	public:
		int Id = 0;
		ClanJobKind Kind = ClanJobKind::Raid;
		ClanJobState State = ClanJobState::Open;
		cs::Ref<Faction> Clan;
		cs::Ref<Settlement> Haven;

		/// <summary>Raid: the world whose traffic is to be robbed, how many ships, and those done so far.</summary>
		int Body = -1;
		cs::String BodyLabel;
		int Ships = 0;
		cs::List<cs::Ref<Ship>> Robbed;

		/// <summary>Ambush: the merchant. Escort: the band's leader, and when it got home (NaN until it does).</summary>
		cs::Ref<Ship> Mark;
		double HomeJd = cs::Double::NaN;

		/// <summary>Smuggle: what, how many crates, how many handed over, and where to.</summary>
		::SpaceGod::Core::Good Good = static_cast<::SpaceGod::Core::Good>(0);
		int Crates = 0;
		int Delivered = 0;
		cs::Ref<Settlement> Market;

		double Pay = 0;
		double PostedJd = 0;
		double ExpiresJd = 0;
		double DeadlineDays = 0;
		double DueJd = cs::Double::NaN;

		cs::String Title() const;

		SG_SERIALIZABLE(ClanJob);
	};

	/// <summary>The haven boards of one system: made the first time the player flies up to a haven there, so the Bench has none.</summary>
	class SPACEGODCORE_API ClanBoard final
	{
	public:
		/// <summary>Jobs open here or taken here (a finished one is dropped).</summary>
		cs::List<cs::Ref<ClanJob>> Jobs;
		/// <summary>The last day each haven posted.</summary>
		cs::Dictionary<cs::Ref<Settlement>, int> PostedDay;
		int NextId = 1;

		SG_SERIALIZABLE(ClanBoard);
	};

	/// <summary>The player's bond with a clan. It is kept on their own house (<see cref="Faction.Oath"/>), so it holds whatever
	/// ship they fly, and goes with their account from system to system (<see cref="PirateCareer.Carry"/>). Null until they first join one.</summary>
	class SPACEGODCORE_API ClanOath final
	{
	public:
		/// <summary>The clan they sail with, or null.</summary>
		cs::Ref<Faction> Clan;
		double Standing = 0;
		double JoinedJd = 0;
		int JobsDone = 0;

		/// <summary>Their share of the clan's plunder not yet paid out, and all paid so far.</summary>
		double ShareOwed = 0;
		double SharePaid = 0;

		/// <summary>The clan they betrayed, its price on them, and when it is forgotten.</summary>
		cs::Ref<Faction> Betrayed;
		double Price = 0;
		double PriceUntilJd = 0;

		/// <summary>US-T1261: the captain whose record bears the price: it moves to the next hull the player takes.</summary>
		cs::Ref<Ship> PricedOn;

		/// <summary>US-T1261: the jobs taken, in whatever system.</summary>
		cs::List<cs::Ref<ClanJob>> Jobs;

		SG_SERIALIZABLE(ClanOath);
	};

	/// <summary>The rules of a pirate career (US-T1208).</summary>
	class SPACEGODCORE_API PirateCareer final
	{
	public:
		/// <summary>The ranks above the lowest begin at these standings (<see cref="RankName"/>).</summary>
		static constexpr int TopRank = 4;
		static constexpr double RankStep = 25;
		static constexpr double MostStanding = 120;
		/// <summary>Below this the clan casts its member out, with no price on them.</summary>
		static constexpr double CastOutAt = -20;

		static constexpr double JobStanding = 8;
		static constexpr double RobberyStanding = 0.5;
		static constexpr double FailStanding = 8;
		static constexpr double AbandonStanding = 5;
		static constexpr double LostGoodsStanding = 15;

		/// <summary>A captain this notorious joins without paying the stake.</summary>
		static constexpr double KnownNotoriety = 20;
		static constexpr int MostJobs = 3;
		static constexpr double OfferDays = 6;
		/// <summary>How long after a band is home its escort may still come in, days.</summary>
		static constexpr double EscortWindowDays = 1;
		static constexpr double PriceDays = 180;

		static constexpr double RaidPay = 90000;
		static constexpr double EscortPay = 120000;
		static constexpr double SmugglePay = 40000;
		static constexpr double AmbushPay = 100000;
		/// <summary>The part of the goods' worth paid on top, for smuggling and for an ambush.</summary>
		static constexpr double SmuggleShare = 0.4;
		static constexpr double AmbushShare = 0.05;

		static const cs::Ref<RangeSetting>& Stake();
		static const cs::Ref<RangeSetting>& PayScale();
		static const cs::Ref<RangeSetting>& TopShare();
		static const cs::Ref<RangeSetting>& TraitorPrice();

		/// <summary>The bond of whoever pays for this ship: the player's, for one they fly or own. Null for everyone else.</summary>
		static cs::Ref<ClanOath> Of(const cs::Ref<Ship>& ship);
		/// <summary>Whether the ship's captain sails with this clan.</summary>
		static bool Sworn(const cs::Ref<Ship>& ship, const cs::Ref<Faction>& clan);
		/// <summary>Whether this clan has a price on the ship's captain.</summary>
		static bool Hunted(const cs::Ref<Ship>& ship, const cs::Ref<Faction>& clan);

		static int RankOf(double standing);
		static const char* RankName(int rank);
		/// <summary>The part of the clan's plunder a rank is paid.</summary>
		static double ShareOf(int rank);

		// Each answers why not, or an empty string when it is done.
		static cs::String Join(const cs::Ref<World>& world, const cs::Ref<Settlement>& haven, double jd);
		static cs::String Leave(const cs::Ref<World>& world, double jd);
		static cs::String BuyPardon(const cs::Ref<World>& world, const cs::Ref<Settlement>& haven, double jd);
		static cs::String Take(const cs::Ref<World>& world, const cs::Ref<ClanJob>& job, double jd);
		static cs::String Abandon(const cs::Ref<World>& world, const cs::Ref<ClanJob>& job, double jd);

		/// <summary>What joining costs this captain: nothing to one already notorious.</summary>
		static double StakeFor(const cs::Ref<World>& world);

		/// <summary>The jobs open at a haven, and those the player has taken in any system.</summary>
		static cs::List<cs::Ref<ClanJob>> OpenAt(const cs::Ref<World>& world, const cs::Ref<Settlement>& haven);
		static cs::List<cs::Ref<ClanJob>> Mine(const cs::Ref<World>& world);
		static cs::String Describe(const cs::Ref<World>& world, const cs::Ref<ClanJob>& job, double jd);

		/// <summary>The player's account goes to another system, and their bond with it (<see cref="Holdings.HandAccount"/>).</summary>
		static void Carry(const cs::Ref<World>& from, const cs::Ref<World>& to);

		/// <summary>The player's ship is near a world (<see cref="Contracts.UpdatePilot"/>): boards post, goods are handed over,
		/// bands are met and the share is paid.</summary>
		static void UpdatePilot(const cs::Ref<World>& world, const cs::Ref<Ship>& ship, int body, double jd);
		/// <summary>Each step of a system that has a board: offers lapse and jobs run out.</summary>
		static void Update(const cs::Ref<World>& world, double jd);
		/// <summary>A clan's takings, anywhere in this system.</summary>
		static void OnPlundered(const cs::Ref<World>& world, const cs::Ref<Faction>& clan, double value);
		/// <summary>The player robbed, took or destroyed a ship at a world.</summary>
		static void OnRobbed(const cs::Ref<World>& world, const cs::Ref<Ship>& robber, const cs::Ref<Ship>& victim, int body, double jd);
		static void OnBattleEnded(const cs::Ref<World>& world, const cs::Ref<Battle>& b, double jd);

		/// <summary>The world a band is called home to for an escort the player has taken, or -1.</summary>
		static int CalledHome(const cs::Ref<World>& world, const cs::Ref<Ship>& leader);

	private:
		static void Post(const cs::Ref<World>& world, const cs::Ref<Settlement>& haven, double jd);
		static void Finish(const cs::Ref<World>& world, const cs::Ref<ClanJob>& job, double jd);
		static void Fail(const cs::Ref<World>& world, const cs::Ref<ClanJob>& job, double cost, const cs::String& why, double jd);
		static void CallOff(const cs::Ref<World>& world, const cs::Ref<ClanJob>& job, const cs::String& why);
		/// <summary>Whether a job belongs to this system.</summary>
		static bool Here(const cs::Ref<World>& world, const cs::Ref<ClanJob>& job);
		/// <summary>Keeps the price on the record of whatever hull the player flies, until it is paid.</summary>
		static void KeepPrice(const cs::Ref<World>& world, const cs::Ref<ClanOath>& oath, double jd);
		static void Drop(const cs::Ref<World>& world, const cs::Ref<ClanJob>& job);
		/// <summary>Moves the standing; says so on a new rank, and casts out below <see cref="CastOutAt"/>.</summary>
		static void Shift(const cs::Ref<World>& world, double by, double jd);
		static void Betray(const cs::Ref<World>& world, const cs::String& how, double jd);
		static void EndJobs(const cs::Ref<World>& world);
		static void Notice(const cs::Ref<World>& world, const cs::String& text);
		static cs::Ref<ClanOath> Player(const cs::Ref<World>& world);
	};
}
