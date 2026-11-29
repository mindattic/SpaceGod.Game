// US-T833: the subsystems a pilot can pick on the hull locked (see Combat/SubsystemTargets.h).

#include "Combat/SubsystemTargets.h"

#include "Combat/Battle.h"
#include "Combat/BroadcastArrays.h"
#include "Combat/CombatSpecs.h"
#include "Combat/CombatState.h"
#include "Combat/Dogfighting.h"

namespace SpaceGod::Core
{
	namespace
	{
		bool PickableHardpoints(const cs::Ref<BattleUnit>& target)
		{
			return target != nullptr && target->Kind != UnitKind::Fighter && target->Combat != nullptr;
		}

		void AddPickableKind(cs::List<cs::Ref<Subsystem>>& list, const cs::Ref<BattleUnit>& target, SubsystemKind kind)
		{
			for (const auto& s : target->Combat->Subsystems)
				if (!s->Destroyed() && s->Kind() == kind && !list.Contains(s)) list.Add(s);
		}
	}

	cs::List<cs::Ref<Subsystem>> SubsystemTargets::Hardpoints(const cs::Ref<BattleUnit>& target)
	{
		if (target == nullptr) return cs::List<cs::Ref<Subsystem>>();
		auto list = WeakPoints::On(target);
		if (PickableHardpoints(target))
		{
			for (auto kind : { SubsystemKind::Bridge, SubsystemKind::Hangar, SubsystemKind::Reactor, SubsystemKind::ShieldGenerator, SubsystemKind::Engine })
				AddPickableKind(list, target, kind); // US-T996: the reactor, shield generators and engines too
			for (const auto& s : target->Combat->Subsystems)
				if (!s->Destroyed() && s->Def->IsWeapon() && !list.Contains(s)) list.Add(s);
		}
		return list;
	}

	bool SubsystemTargets::ArrayPickable(const cs::Ref<BattleUnit>& target)
	{
		return target != nullptr && BroadcastArrays::Carries(target) && !BroadcastArrays::Silenced(target);
	}

	cs::List<cs::Ref<Subsystem>> SubsystemTargets::On(const cs::Ref<BattleUnit>& target)
	{
		auto list = Hardpoints(target);
		if (target == nullptr) return list;
		auto array = BroadcastArrays::Of(target);
		if (array != nullptr && !array->Destroyed()) list.Add(array);
		return list;
	}

	cs::Ref<Subsystem> SubsystemTargets::Pick(const cs::Ref<BattleUnit>& target, int index)
	{
		if (target == nullptr || index < 0) return nullptr;
		auto list = Hardpoints(target);
		if (index < list.Count()) return list[index];
		if (index == list.Count() && ArrayPickable(target)) return BroadcastArrays::Of(target);
		return nullptr;
	}

	bool SubsystemTargets::Any(const cs::Ref<BattleUnit>& target)
	{
		if (target == nullptr) return false;
		if (ArrayPickable(target)) return true;
		return Hardpoints(target).Count() > 0;
	}

	cs::Ref<Subsystem> SubsystemTargets::Cycle(const cs::Ref<BattleUnit>& target, const cs::Ref<Subsystem>& current, int step)
	{
		auto list = On(target);
		if (list.Count() == 0) return nullptr;
		int i = current == nullptr ? -1 : list.IndexOf(current);
		if (i < 0) return step >= 0 ? list[0] : list[list.Count() - 1];
		return list[((i + step) % list.Count() + list.Count()) % list.Count()];
	}

	cs::Ref<Subsystem> SubsystemTargets::Struck(const cs::Ref<BattleUnit>& shooter, const cs::Ref<BattleUnit>& hit, DVec3 at, const cs::Ref<Subsystem>& nearest)
	{
		if (shooter == nullptr || hit == nullptr || !shooter->PlayerControlled() || hit != shooter->PlayerLockTarget) return nearest;
		auto pick = shooter->PlayerSubTarget;
		if (pick == nullptr || pick == nearest || pick->Destroyed()) return nearest;
		if (BroadcastArrays::Is(hit, pick)) return BroadcastArrays::Struck(shooter, hit, at, nearest);
		if (!PickableHardpoints(hit) || !hit->Combat->Subsystems.Contains(pick)) return nearest;
		double d = (hit->PointOf(pick->Def) - at).Length();
		if (d > hit->LengthKm * ReachShare) return nearest;
		if (nearest != nullptr && d > NearestFactor * (hit->PointOf(nearest->Def) - at).Length()) return nearest;
		return pick;
	}
}
