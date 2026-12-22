// US-T1215: see UI/TripPanel.h.

#include "UI/TripPanel.h"

#include "UnitySpaceApp.h"
#include "UI/UiStyle.h"

#include "Economy/Economy.h"
#include "Economy/Settlement.h"
#include "Ships.h"
#include "Systems/FtlNavigation.h"
#include "Systems/Galaxy.h"
#include "Systems/TripPlan.h"
#include "World.h"

#include <algorithm>

namespace SpaceGod::UI
{
	using namespace Core;

	bool DrawTripRows(UnitySpaceApp& app, float& y, float x, float w, const cs::Ref<StarSystem>& to, const cs::Ref<Settlement>& port,
		const cs::Ref<GUIStyle>& button, const cs::Ref<GUIStyle>& small)
	{
		bool started = false;
		for (auto way : { TripWay::Cruise, TripWay::Lanes, TripWay::Ftl })
		{
			if (way == TripWay::Ftl && to == app.ActiveSystem) continue;
			const auto& cost = app.TripCost(to, port, way);
			cs::String label = cs::Cat("FLY IT BY ", TripPlan::WayName(way));
			if (!cost.Refusal.empty())
			{
				auto old = GUI::contentColor;
				GUI::contentColor = UiStyle::Dim;
				cs::String line = cs::Cat(label, ": ", cost.Refusal);
				float h = small->CalcHeight(GUIContent(line), w);
				GUI::Label(Rect(x, y, w, h), line, small);
				GUI::contentColor = old;
				y += h + 4;
				continue;
			}
			cs::String text = cs::Cat(label, "   ", FtlNavigation::Describe(cost.Days), "  \xC2\xB7  ", cs::Fmt(cost.FuelTonnes, cost.FuelTonnes < 10 ? "0.0" : "N0"), " t  \xC2\xB7  ",
				cost.Toll > 0 ? cs::Cat(cs::Fmt(cost.Toll, "N0"), " cr toll") : cs::String("no toll"));
			if (GUI::Button(Rect(x, y, w, 24), text, button))
			{
				app.StartTrip(way, to, port);
				started = true;
			}
			y += 28;
		}
		return started;
	}

	cs::List<cs::Ref<Settlement>> TripPorts(UnitySpaceApp& app, const cs::Ref<StarSystem>& system)
	{
		cs::List<cs::Ref<Settlement>> ports;
		auto ship = app.Piloted.Ship;
		if (system == nullptr || system->World == nullptr || system->World->Economy == nullptr || ship == nullptr) return ports;
		for (const auto& s : system->World->Economy->Settlements)
			if (!s->Fallen && system->World->Economy->CanTrade(ship, s)) ports.Add(s);
		std::sort(ports.begin(), ports.end(), [](const cs::Ref<Settlement>& a, const cs::Ref<Settlement>& b) { return a->Name < b->Name; });
		return ports;
	}
}
