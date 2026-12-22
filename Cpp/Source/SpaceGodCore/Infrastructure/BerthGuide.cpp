// US-T1229: the approach to a berth (see Infrastructure/BerthGuide.h).

#include "Infrastructure/BerthGuide.h"

#include "Astro.h"
#include "Settings/GameSetting.h"

namespace SpaceGod::Core
{
	const cs::Ref<RangeSetting>& BerthGuide::GuideKm()
	{
		static const cs::Ref<RangeSetting> s = cs::New<RangeSetting>("pilot.berthGuideKm", SettingGroups::Controls, "Berth guidance range", 90, 0, 300, 5,
			"How far from a station guidance into its berths starts at a ship's helm. 0 turns it off.",
			[](double v) { return v <= 0 ? cs::String("off") : cs::Cat(cs::Fmt(v, "0"), " km"); }, "dock berth station guidance approach helm");
		return s;
	}

	const cs::Ref<RangeSetting>& BerthGuide::SpeedLimit()
	{
		static const cs::Ref<RangeSetting> s = cs::New<RangeSetting>("pilot.berthSpeed", SettingGroups::Controls, "Berthing speed limit", 60, 10, 300, 5,
			"The fastest a ship may fly into a berth and still be taken in.",
			[](double v) { return cs::Cat(cs::Fmt(v, "0"), " m/s"); }, "dock berth station speed approach helm");
		return s;
	}

	BerthFix BerthGuide::Fix(DVec3 rel, DVec3 in, DVec3 nose, DVec3 vel)
	{
		BerthFix f;
		f.Along = -DVec3::Dot(rel, in);
		f.Off = (rel + in * f.Along).Length();
		f.NoseDeg = cs::Math::Acos(cs::Math::Max(-1.0, cs::Math::Min(1.0, DVec3::Dot(nose, in)))) * Astro::Rad2Deg;
		f.Speed = vel.Length();
		f.Closing = DVec3::Dot(vel, in);
		return f;
	}

	bool BerthGuide::Caught(const BerthFix& f)
	{
		return f.Along <= CatchKm && f.Along >= -CatchKm && f.Off <= WidthKm && f.NoseDeg <= BerthGuide::NoseDeg && f.Speed * 1000 <= SpeedLimit()->Value;
	}

	cs::String BerthGuide::Line(const cs::String& place, const BerthFix& f)
	{
		double limit = SpeedLimit()->Value;
		// Fast is only wrong near the slot: brake over the last few km.
		bool fast = f.Speed * 1000 > limit && f.Along < 3;
		cs::String todo = f.Along < -CatchKm ? "past it: come round"
			: fast ? cs::Cat("slow to ", cs::Fmt(limit, "0"), " m/s")
			: f.Off > cs::Math::Max(WidthKm, f.Along * 0.25) ? cs::String("get on the line")
			: f.NoseDeg > BerthGuide::NoseDeg ? cs::String("nose to the berth")
			: cs::String("on the line");
		return cs::Cat(place, "   ", cs::Fmt(cs::Math::Max(0.0, f.Along), "0.0"), " km   ", cs::Fmt(f.Off * 1000, "0"), " m off   ",
			cs::Fmt(f.Speed * 1000, "0"), " m/s   ", todo);
	}
}
