// Port of Assets/UnitySpace/Core/Systems/InterstellarColonisation.cs (US-T17).

#include "Systems/InterstellarColonisation.h"
#include "Systems/Galaxy.h"
#include "Systems/GateNetwork.h"
#include "Systems/JumpGate.h"
#include "Systems/InterstellarTraffic.h"
#include "Economy/Colonisation.h"
#include "Economy/Economy.h"
#include "Economy/Contracts.h"
#include "Economy/Settlement.h"
#include "Ephemeris.h"
#include "Settings/GameSetting.h"
#include "Ships.h"
#include "Systems/CruiseDrive.h"
#include "Systems/Polities.h"
#include "Systems/StrategicCommand.h"
#include "World.h"

namespace SpaceGod::Core
{
	InterstellarColonisation::InterstellarColonisation(const cs::Ref<Galaxy>& galaxy)
		: galaxy(galaxy)
	{
		for (const auto& s : galaxy->Systems) Wire(s);
		galaxy->SystemAdded += [this](cs::Ref<StarSystem> s, double jd) { (void)jd; Wire(s); };
	}

	void InterstellarColonisation::Wire(const cs::Ref<StarSystem>& home)
	{
		auto c = home->World->Colonisation;
		if (c == nullptr) return;
		c->Abroad = [this, home](cs::Ref<Faction> f, cs::Ref<Settlement> from, double jd) { return SitesFrom(home, f, from, jd); };
		c->SailAbroad = [this, home](cs::Ref<ColonyShip> v, double jd) { return Sail(home, v, jd); };
	}

	const cs::Ref<ToggleSetting>& InterstellarColonisation::BeyondGates()
	{
		static const cs::Ref<ToggleSetting> s = cs::New<ToggleSetting>("strategy.driveColonies", SettingGroups::Civilizations,
			"Colonies beyond the gates", true, "Powers with people to spare send colony ships under their own drives to discovered stars no gate leads to.", "colony ftl frontier settle star gate");
		return s;
	}

	const cs::Ref<RangeSetting>& InterstellarColonisation::DriveReach()
	{
		static const cs::Ref<RangeSetting> s = cs::New<RangeSetting>("strategy.driveColonyReach", SettingGroups::Civilizations,
			"Colony ship reach", 20, 5, 100, 5, "How far from its port a power will send a colony ship where no gate leads.",
			[](double v) { return cs::Cat(cs::Fmt(v, "0"), " ly"); }, "colony ftl range light years");
		return s;
	}

	const cs::Ref<RangeSetting>& InterstellarColonisation::MostBeyond()
	{
		static const cs::Ref<RangeSetting> s = cs::New<RangeSetting>("strategy.driveColoniesMost", SettingGroups::Civilizations,
			"Most systems settled beyond the gates", 8, 0, 60, 1, "How many systems with no gate may be settled at once. Each one runs for good, so more of them cost speed.",
			[](double v) { return cs::Fmt(v, "0"); }, "colony frontier systems most performance");
		return s;
	}

	bool InterstellarColonisation::RoomBeyond() const
	{
		if (galaxy->Polities == nullptr || !galaxy->Polities->Command->Acts(BeyondGates())) return false;
		int beyond = 0;
		for (const auto& s : galaxy->Systems)
			if (!s->IsVoidBase && s->Gates().Count() == 0 && (s->Settled() || (s->World->Colonisation != nullptr && s->World->Colonisation->Awaited()))) beyond++;
		return beyond < MostBeyond()->IntValue();
	}

	void InterstellarColonisation::Update(double jd)
	{
		if (jd < nextScoutJd) return;
		nextScoutJd = jd + ScoutDays;
		if (RoomBeyond()) Scout(jd);
	}

	void InterstellarColonisation::Scout(double jd)
	{
		// The nearest known star to any port with a ship's worth of people to send and the money to send them.
		cs::Nullable<NearbyStar> star;
		double nearest = DriveReach()->Value;
		for (const auto& home : galaxy->Systems)
		{
			bool ready = false;
			auto economy = home->World->Economy;
			if (home->World->Colonisation == nullptr || economy == nullptr) continue;
			for (const auto& s : economy->Settlements)
				if (s->Owner != nullptr && !s->Owner->IsPirate && !s->Fallen && s->Overflow > 0 && s->Owner->Treasury >= Colonisation::FoundingCost + Colonisation::DriveCost &&
					Colonisation::Pressure(economy, s->Owner) >= Colonisation::PartySize) ready = true;
			if (!ready) continue;
			for (const auto& n : galaxy->NearbyStars)
			{
				double ly = (n.PositionLy - home->PositionLy).Length();
				if (ly >= nearest || passedOver.Contains(n.Name) || galaxy->IsUndiscovered(n.Name)) continue;
				nearest = ly;
				star = n;
			}
		}
		if (!star.has_value()) return;
		if (galaxy->RealizeToSettle(*star, jd) == nullptr) passedOver.Add(star->Name);
	}

	bool InterstellarColonisation::Sail(const cs::Ref<StarSystem>& home, const cs::Ref<ColonyShip>& v, double jd)
	{
		if (v == nullptr || v->Hull == nullptr || v->Into == nullptr || galaxy->Traffic == nullptr) return false;
		cs::Ref<StarSystem> to = nullptr;
		for (const auto& t : galaxy->Systems)
			if (t->World->Colonisation == v->Into) to = t;
		if (to == nullptr) return false;
		auto voyage = galaxy->Traffic->Send(v->Hull, home, to, VoyagePurpose::Colonise, jd);
		if (voyage == nullptr) return false;
		voyage->StayUntilJd = cs::Double::PositiveInfinity;
		voyage->TargetBody = v->Site->Body;
		voyage->SiteName = v->Site->Name;
		return true;
	}

	cs::List<cs::Ref<ForeignSite>> InterstellarColonisation::SitesFrom(const cs::Ref<StarSystem>& home, const cs::Ref<Faction>& f, const cs::Ref<Settlement>& from, double jd)
	{
		cs::List<cs::Ref<ForeignSite>> list;
		if (galaxy->Network == nullptr || from == nullptr) return list;
		const bool beyond = RoomBeyond();
		for (const auto& t : galaxy->Systems)
		{
			if (t == home) continue;
			// US-T1241: no gate at all, but a drive would take them there.
			const bool byDrive = beyond && !t->IsVoidBase && !t->Settled() && t->Gates().Count() == 0;
			if (!byDrive && !t->OpenToSettlement()) continue;
			auto c = t->World->Colonisation;
			if (c == nullptr || c->Awaited()) continue;
			if (byDrive)
			{
				double ly = t->Origin.DistanceLy(home->Origin);
				if (ly > DriveReach()->Value) continue;
				double flight = CruiseProfile::For(CruiseDrives::Capital(), ly).TotalDays();
				double out = Contracts::TravelDays(cs::Math::Max(0.0, CruiseDrives::WellLimitKm(home) - home->Ephemeris->HelioAt(from->Body, jd).Length()));
				for (const auto& site : c->Sites)
				{
					if (site->Score() <= 0 || Colonisation::Occupied(t->World->Economy, site->Body, jd) || c->Bound(site->Body)) continue;
					auto fs = cs::New<ForeignSite>();
					fs->Site = site; fs->Into = c; fs->Economy = t->World->Economy; fs->Where = t->Name;
					fs->Days = out + flight + Contracts::TravelDays(cs::Math::Max(0.0, CruiseDrives::WellLimitKm(t) - t->Ephemeris->HelioAt(site->Body, jd).Length()));
					fs->ByDrive = true;
					list.Add(fs);
				}
				continue;
			}
			auto route = galaxy->Network->Route(home, t, f, jd);
			if (route == nullptr || route->Count() == 0) continue;
			auto depart = (*route)[0];
			auto arrive = (*route)[route->Count() - 1]->Partner;
			double outward = Contracts::TravelDays((home->Ephemeris->HelioAt(from->Body, jd) - depart->PositionKm).Length());
			double through = GateNetwork::RouteDays(route);
			for (const auto& site : c->Sites)
			{
				if (site->Score() <= 0 || Colonisation::Occupied(t->World->Economy, site->Body, jd) || c->Bound(site->Body)) continue;
				double inward = Contracts::TravelDays((t->Ephemeris->HelioAt(site->Body, jd) - arrive->PositionKm).Length());
				auto fs = cs::New<ForeignSite>();
				fs->Site = site; fs->Into = c; fs->Economy = t->World->Economy; fs->Where = t->Name;
				fs->Days = outward + through + inward;
				list.Add(fs);
			}
		}
		return list;
	}
}
