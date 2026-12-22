// US-T1218: the selection when it is several ships: their card, and the brackets and the dragged box over the view.

#include "UI/Hud.h"

#include "UnitySpaceApp.h"
#include "Combat/Battle.h"
#include "Combat/GodOrders.h"
#include "Embodiment/GodActs.h"
#include "SimClock.h"
#include "Ships.h"
#include "World.h"

namespace SpaceGod::UI
{
	void Hud::DrawGroup(const cs::List<cs::Ref<Core::Ship>>& ships)
	{
		constexpr float w = 410, rowH = 21;
		float listH = ships.Count() * rowH;
		float ordersH = app->AtControls() ? 0.0f : OrdersH; // US-T1217
		float shownH = Mathf::Min(listH, Mathf::Max(rowH * 2, PlaceRoom() - 100 - ordersH));
		auto r = Place(w, 60 + shownH + 38 + ordersH);
		auto old = GUI::contentColor;
		GUI::contentColor = Accent;
		GUI::Label(Rect(r.x + 14, r.y + 8, w - 28, 24), cs::Cat(ships.Count(), " ships selected"), title);
		GUI::contentColor = Dim;
		GUI::Label(Rect(r.x + 14, r.y + 30, w - 28, 18), "Shift+click adds or takes out one; drag boxes them", small);
		GUI::contentColor = old;

		groupScroll = GUI::BeginScrollView(Rect(r.x, r.y + 54, w - 4, shownH), groupScroll, Rect(0, 0, w - 20, listH));
		cs::Ref<Core::Ship> only;
		for (int i = 0; i < ships.Count(); i++)
		{
			const auto& s = ships[i];
			Rect line(10, i * rowH, w - 34, rowH - 1);
			if (GUI::Button(line, GUIContent::none(), s == app->Selected.Ship ? rowSelected : row)) only = s;
			GUI::contentColor = s->Faction != nullptr ? Color(s->Faction->Color.R, s->Faction->Color.G, s->Faction->Color.B) : Color::white();
			GUI::Label(Rect(line.x + 6, line.y, 200, rowH), s->Name, text);
			GUI::contentColor = Dim;
			GUI::Label(Rect(line.x + 210, line.y + 2, line.width - 214, rowH),
				cs::Cat(s->Spec->DisplayName, s->Battle != nullptr ? "  ·  fighting" : s->IsEscort() ? "  ·  escort" : ""), small);
			GUI::contentColor = old;
		}
		GUI::EndScrollView();
		if (ordersH > 0) DrawOrders(Rect(r.x + 14, r.yMax() - 36 - ordersH, w - 28, ordersH), ships);

		if (GUI::Button(Rect(r.x + 14, r.yMax() - 32, 150, 24), "Focus  [F]", buttonActive)) app->FocusSelected();
		if (GUI::Button(Rect(r.x + 172, r.yMax() - 32, 150, 24), "Deselect  [Esc]", button)) app->Select(Target::None());
		if (only != nullptr) app->Select(Target::OfShip(only));
	}

	void Hud::DrawOrders(Rect r, const cs::List<cs::Ref<Core::Ship>>& ships)
	{
		using Core::GodOrderKind;
		if (ships.Count() == 0) return;
		DrawActs(Rect(r.x, r.y + 48, r.width, r.height - 48), ships);
		auto world = app->World();
		cs::String why;
		bool may = false;
		cs::Ref<Core::GodOrder> held;
		for (const auto& s : ships)
		{
			cs::String w;
			if (Core::GodOrders::May(world, s, w)) may = true;
			else if (why.empty()) why = w;
			if (held == nullptr) held = Core::GodOrders::Of(world, s);
		}
		auto old = GUI::contentColor;
		GUI::contentColor = Dim;
		cs::String line = !may ? cs::Cat("No orders: ", why)
			: app->ArmedOrder >= 0 ? cs::Cat(Core::ToString(static_cast<GodOrderKind>(app->ArmedOrder)), ": click a ship or a world")
			: held != nullptr ? cs::Cat("Your order: ", Core::GodOrders::Describe(world, held))
			: cs::String("Orders  ·  right-click a ship or a world to send them there");
		GUI::Label(Rect(r.x, r.y, r.width, 18), line, small);
		GUI::contentColor = old;
		if (!may) return;
		constexpr int n = 6;
		float bw = r.width / n;
		for (int i = 0; i < n; i++)
		{
			auto kind = static_cast<GodOrderKind>(i);
			bool now = kind == GodOrderKind::Hold || kind == GodOrderKind::Release;
			if (kind == GodOrderKind::Release && held == nullptr) continue;
			if (!GUI::Button(Rect(r.x + i * bw, r.y + 20, bw - 3, 22), Core::ToString(kind), app->ArmedOrder == i ? buttonActive : button)) continue;
			if (now) app->OrderSelected(i, Target::None());
			else app->ArmedOrder = app->ArmedOrder == i ? -1 : i;
		}
	}

	void Hud::DrawActs(Rect r, const cs::List<cs::Ref<Core::Ship>>& ships)
	{
		using Core::GodActKind;
		auto world = app->World();
		double jd = app->Clock->Jd;
		bool can[Core::GodActs::Kinds] = {};
		double cost[Core::GodActs::Kinds] = {};
		// The reason shown is a strike's: the one act every hull can suffer, so what stays it is the god's own reach or power.
		cs::String why;
		for (int i = 0; i < Core::GodActs::Kinds; i++)
			for (const auto& s : ships)
			{
				cs::String no;
				if (Core::GodActs::May(world, s, static_cast<GodActKind>(i), jd, no))
				{
					can[i] = true;
					cost[i] += Core::GodActs::Cost(world, s, static_cast<GodActKind>(i));
				}
				else if (why.empty() && static_cast<GodActKind>(i) == GodActKind::Strike) why = no;
			}
		bool any = can[0] || can[1] || can[2] || can[3];
		auto old = GUI::contentColor;
		GUI::contentColor = Dim;
		GUI::Label(Rect(r.x, r.y, r.width, 18), any ? cs::Cat("Your hand  ·  power ", cs::Fmt(Core::GodActs::Power(world, jd), "0"), " of ", cs::Fmt(Core::GodActs::Most(world), "0"))
			: cs::Cat("Out of your hand: ", why), small);
		GUI::contentColor = old;
		if (!any) return;
		bool enabled = GUI::enabled;
		float bw = r.width / Core::GodActs::Kinds;
		for (int i = 0; i < Core::GodActs::Kinds; i++)
		{
			GUI::enabled = enabled && can[i];
			cs::String act = Core::ToString(static_cast<GodActKind>(i));
			if (GUI::Button(Rect(r.x + i * bw, r.y + 20, bw - 3, 22), can[i] ? cs::Cat(act, "  ", cs::Fmt(cost[i], "0")) : act, button)) app->ActOnSelected(i);
		}
		GUI::enabled = enabled;
	}

	void Hud::DrawGroupMarkers()
	{
		auto group = app->SelectedShips();
		if (group.Count() > 1)
			for (const auto& s : group)
				if (s != app->Selected.Ship)
				{
					Vector2 p;
					float depth = 0;
					auto t = Target::OfShip(s);
					if (!app->ToGui(app->TargetScene(t), p, depth)) continue;
					float half = Mathf::Max(static_cast<float>(app->TargetRadius(t) / depth * app->PixelsPerUnitAtUnitDistance()) * 1.18f, 11.0f);
					DrawBrackets(Rect(p.x - half, p.y - half, half * 2, half * 2), Color(Accent.r, Accent.g, Accent.b, 0.7f), 1.0f);
				}
		if (!app->Input.BoxSelecting || app->AtControls()) return;
		float k = GUI::passScale > 0 ? GUI::passScale : 1.0f; // the pointer is in screen pixels, up from the foot
		auto a = app->Input.BoxFrom / k, b = app->Input.MousePosition / k;
		DrawBrackets(Rect(Mathf::Min(a.x, b.x), Screen::height - Mathf::Max(a.y, b.y), Mathf::Abs(a.x - b.x), Mathf::Abs(a.y - b.y)), Accent, 1.5f);
	}
}
