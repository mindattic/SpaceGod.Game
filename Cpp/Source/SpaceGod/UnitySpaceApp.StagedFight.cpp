// US-T1219: staging a battle from the spawn screen: the plan made there goes out as the session command "stagefight", so
// every co-op peer and a replayed rewind stage the same one. The fight itself is Core's Combat/StagedFight.h.

#include "UnitySpaceApp.h"

#include "Astro.h"
#include "BodyCatalog.h"
#include "Camera/SpaceCamera.h"
#include "Combat/Battle.h"
#include "Combat/StagedFight.h"
#include "Coop/CoopPeer.h"
#include "Coop/CoopWire.h"
#include "Ephemeris.h"
#include "Fleet.h"
#include "ScaleModel.h"
#include "Ships.h"
#include "SimClock.h"
#include "Systems/JumpGate.h"
#include "Systems/Galaxy.h"
#include "World.h"

namespace SpaceGod
{
	using namespace SpaceGod::Core;
	using namespace UnityCompat;

	namespace
	{
		// How far off a gate its staged fight opens, km: off the traffic going through, near enough to have it in view.
		constexpr double GateClearKm = 40;

		// Order words may not be split by a space, so a side is "flag:class,class,...", the flag its place in the fleet's list.
		cs::String SideText(const cs::List<cs::Ref<Faction>>& flags, const StagedSide& side)
		{
			cs::String text = cs::Cat(flags.IndexOf(side.Flag), ":");
			for (int i = 0; i < side.Hulls.Count(); i++) text = cs::Cat(text, i > 0 ? "," : "", static_cast<int>(side.Hulls[i]));
			return text;
		}

		StagedSide SideOf(const cs::List<cs::Ref<Faction>>& flags, const cs::String& text)
		{
			StagedSide side;
			auto parts = Coop::Wire::Split(text, ':');
			if (parts.size() < 2) return side;
			int flag = Coop::Wire::ParseI(parts[0]);
			if (flag >= 0 && flag < flags.Count()) side.Flag = flags[flag];
			if (!parts[1].empty())
				for (const auto& c : Coop::Wire::Split(parts[1], ',')) side.Hulls.Add(static_cast<ShipClass>(Coop::Wire::ParseI(c)));
			return side;
		}
	}

	bool UnitySpaceApp::StagePlaceOpen(StagePlace place) const
	{
		switch (place)
		{
		case StagePlace::Here: return true;
		case StagePlace::World: return Selected.IsBody() && Selected.Body >= 0 && Selected.Body < Catalog()->Count();
		case StagePlace::Gate: return World() != nullptr && World()->Gates.Count() > 0;
		}
		return false;
	}

	void UnitySpaceApp::StageFight(const StagedSide& a, const StagedSide& b, StagePlace place)
	{
		if (!StagePlaceOpen(place)) place = StagePlace::Here;
		namespace Wire = Coop::Wire;
		int frame;
		DVec3 offsetKm, forward;
		if (place == StagePlace::World)
		{
			frame = Selected.Body;
			DVec3 outward;
			double km = BodyStandoffKm(frame, outward);
			offsetKm = outward * km;
			forward = outward;
		}
		else if (place == StagePlace::Gate)
		{
			// The gate nearest the player.
			auto here = PlayerHelioKm();
			cs::Ref<JumpGate> gate;
			for (const auto& g : World()->Gates)
				if (gate == nullptr || (g->PositionKm - here).Length() < (gate->PositionKm - here).Length()) gate = g;
			frame = Catalog()->Root()->Index;
			// On the system's side of it, as arrivals come out.
			forward = -gate->PositionKm.Normalized();
			offsetKm = gate->PositionKm + forward * GateClearKm;
		}
		else
		{
			frame = SpaceCamera->FrameAt(SpaceCamera->ScenePosition);
			offsetKm = Scale()->InverseLocalOffset((*Catalog())[frame], SpaceCamera->ScenePosition - BodyScene(frame));
			auto ahead = SpaceCamera->Rotation * Vector3::forward();
			forward = DVec3(ahead.x, ahead.y, ahead.z).SwapYZ();
		}
		const auto& flags = Fleet()->Factions();
		stagedLast = cs::Cat(SideText(flags, a), " ", SideText(flags, b), " ", Wire::I(frame), " ", Wire::D(offsetKm.X), " ", Wire::D(offsetKm.Y), " ", Wire::D(offsetKm.Z),
			" ", Wire::D(forward.X), " ", Wire::D(forward.Y), " ", Wire::D(forward.Z));
		stagedIn = ActiveSystem->Name;
		StageAgain();
	}

	bool UnitySpaceApp::CanStageAgain() const { return !stagedLast.empty() && ActiveSystem != nullptr && ActiveSystem->Name == stagedIn; }

	void UnitySpaceApp::StageAgain()
	{
		if (!CanStageAgain()) return;
		if (!CoopSends("stagefight", stagedLast)) RunStagedFight(stagedLast, true);
	}

	void UnitySpaceApp::ClearStage()
	{
		if (!CoopSends("stagefight", "clear")) RunStagedFight("clear", true);
	}

	void UnitySpaceApp::RunStagedFight(const cs::String& args, bool watch)
	{
		namespace Wire = Coop::Wire;
		if (World() == nullptr || World()->War == nullptr || Fleet() == nullptr) return;
		if (args == "clear")
		{
			StagedFight::Clear(World(), Clock->Jd);
			return;
		}
		auto p = Wire::Split(args, ' ');
		if (p.size() < 9) return;
		int frame = Wire::ParseI(p[2]);
		if (frame < 0 || frame >= Catalog()->Count()) return;
		const auto& flags = Fleet()->Factions();
		cs::String why;
		auto battle = StagedFight::Start(World(), SideOf(flags, p[0]), SideOf(flags, p[1]), frame, DVec3(Wire::ParseD(p[3]), Wire::ParseD(p[4]), Wire::ParseD(p[5])),
			DVec3(Wire::ParseD(p[6]), Wire::ParseD(p[7]), Wire::ParseD(p[8])), Clock->Jd, why);
		if (battle == nullptr)
		{
			ShowToast(cs::Cat("No fight staged: ", why));
			return;
		}
		// The clock is everyone's in co-op, and a player at the controls keeps their view: B goes to it from there.
		if (watch && !AtControls() && Coop::CoopPeer::Current() == nullptr) WatchBattle(battle);
		else ShowToast(cs::Cat(battle->Name, " begins"));
	}
}
