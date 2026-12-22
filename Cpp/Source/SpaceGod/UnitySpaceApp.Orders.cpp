// US-T1218: several ships selected at once from the god's view: Shift+click adds or takes out a ship, the left button
// dragged across the view boxes them. The selection is this machine's own and touches nothing in the world.
// US-T1217: the orders given to them, which do: through the session command stream (Core's Combat/GodOrders.h).

#include "UnitySpaceApp.h"

#include "BodyCatalog.h"
#include "Combat/GodOrders.h"
#include "Coop/CoopWire.h"
#include "Embodiment/GodActs.h"
#include "Fleet.h"
#include "Sensors/Sensors.h"
#include "Ships.h"
#include "SimClock.h"
#include "World.h"

namespace SpaceGod
{
	using namespace SpaceGod::Core;
	using namespace UnityCompat;

	namespace
	{
		bool Pickable(const cs::Ref<Ship>& s) { return s != nullptr && !s->Destroyed && !s->GateDeparted; }
	}

	cs::List<cs::Ref<Ship>> UnitySpaceApp::SelectedShips() const
	{
		cs::List<cs::Ref<Ship>> list;
		if (!Selected.IsShip()) return list;
		if (GroupPicked.Contains(Selected.Ship))
		{
			for (const auto& s : GroupPicked)
				if (Pickable(s)) list.Add(s);
		}
		else if (Pickable(Selected.Ship)) list.Add(Selected.Ship);
		return list;
	}

	void UnitySpaceApp::ToggleInSelection(const cs::Ref<Ship>& ship)
	{
		if (!Pickable(ship)) return;
		auto ships = SelectedShips();
		if (ships.Contains(ship)) ships.Remove(ship);
		else if (ships.Count() < MaxGroup) ships.Add(ship);
		else ShowToast(cs::Cat("No more than ", MaxGroup, " ships at once"));
		Select(ships.Count() > 0 ? Target::OfShip(ships[ships.Count() - 1]) : Target::None());
		if (ships.Count() > 1) GroupPicked = ships;
	}

	void UnitySpaceApp::SelectInBox(bool add)
	{
		auto a = Input.BoxFrom, b = Input.MousePosition;
		// Screen pixels up from the foot; the GUI's run down from the top.
		Rect box(Mathf::Min(a.x, b.x), Screen::height - Mathf::Max(a.y, b.y), Mathf::Abs(a.x - b.x), Mathf::Abs(a.y - b.y));
		auto ships = add ? SelectedShips() : cs::List<cs::Ref<Ship>>();
		auto picture = PerceivedPicture();
		const auto& all = Fleet()->Ships();
		bool full = false;
		for (int i = 0; i < all.Count() && i < shipScene.Count(); i++)
		{
			const auto& s = all[i];
			if (!Pickable(s) || s->Controller()->Phase == ShipPhase::Landed || ships.Contains(s)) continue;
			Vector2 p;
			float depth;
			if (!ToGui(shipScene[i], p, depth) || !box.Contains(p) || Occluded(shipScene[i])) continue;
			if (picture != nullptr && picture->Of(s) == nullptr) continue; // as Pick: only what a seat perceives
			if (ships.Count() >= MaxGroup)
			{
				full = true;
				break;
			}
			ships.Add(s);
		}
		if (ships.Count() == 0) return;
		Select(Target::OfShip(ships[0]));
		if (ships.Count() > 1) GroupPicked = ships;
		if (full) ShowToast(cs::Cat("The first ", MaxGroup, " ships in the box are selected"));
	}

	void UnitySpaceApp::OrderSelected(int kind, const Target& at)
	{
		ArmedOrder = -1;
		auto ships = SelectedShips();
		if (ships.Count() == 0) return;
		cs::String args = cs::Cat(kind, " ", at.IsShip() ? cs::Cat("s", at.Ship->Id) : at.IsBody() ? cs::Cat("b", at.Body) : cs::String("n"), " ");
		for (int i = 0; i < ships.Count(); i++) args = cs::Cat(args, i > 0 ? "," : "", ships[i]->Id);
		if (!CoopSends("godorder", args)) RunGodOrder(args);
	}

	bool UnitySpaceApp::HandleOrderClicks()
	{
		bool armed = ArmedOrder >= 0;
		if (!Input.RightClicked && !(armed && Input.SelectClicked)) return false;
		auto ships = SelectedShips();
		bool aimed = (Hovered.IsShip() && !(ships.Count() == 1 && ships[0] == Hovered.Ship)) || Hovered.IsBody();
		if (ships.Count() == 0 || !aimed)
		{
			ArmedOrder = -1; // a click on nothing puts the order away
			return armed;
		}
		int kind = armed && Input.SelectClicked ? ArmedOrder
			: static_cast<int>(GodOrders::Meant(World(), ships[0], Hovered.IsBody() ? Hovered.Body : -1, Hovered.IsShip() ? Hovered.Ship : nullptr));
		OrderSelected(kind, Hovered);
		return true;
	}

	void UnitySpaceApp::ActOnSelected(int kind)
	{
		auto ships = SelectedShips();
		if (ships.Count() == 0) return;
		cs::String args = cs::Cat(kind, " ");
		for (int i = 0; i < ships.Count(); i++) args = cs::Cat(args, i > 0 ? "," : "", ships[i]->Id);
		if (!CoopSends("godact", args)) RunGodAct(args);
	}

	void UnitySpaceApp::RunGodAct(const cs::String& args)
	{
		auto a = Coop::Wire::Split(args, ' ');
		if (a.size() < 2 || World() == nullptr || Fleet() == nullptr) return;
		int kind = Coop::Wire::ParseI(a[0]);
		if (kind < 0 || kind >= GodActs::Kinds) return;
		const auto& all = Fleet()->Ships();
		cs::List<cs::Ref<Ship>> ships;
		for (const auto& word : Coop::Wire::Split(a[1], ','))
		{
			int id = Coop::Wire::ParseI(word);
			if (id >= 0 && id < all.Count()) ships.Add(all[id]);
		}
		ShowToast(GodActs::Do(World(), ships, static_cast<GodActKind>(kind), Clock->Jd));
	}

	void UnitySpaceApp::RunGodOrder(const cs::String& args)
	{
		auto a = Coop::Wire::Split(args, ' ');
		if (a.size() < 3 || a[1].empty() || World() == nullptr || Fleet() == nullptr) return;
		const auto& all = Fleet()->Ships();
		auto ship = [&](int id) { return id >= 0 && id < all.Count() ? all[id] : nullptr; };
		int kind = Coop::Wire::ParseI(a[0]);
		if (kind < 0 || kind > static_cast<int>(GodOrderKind::Release)) return;
		cs::Ref<Ship> mark;
		int body = -1;
		if (a[1][0] == 's') mark = ship(Coop::Wire::ParseI(a[1].substr(1)));
		else if (a[1][0] == 'b') body = Coop::Wire::ParseI(a[1].substr(1));
		bool aimless = kind == static_cast<int>(GodOrderKind::Hold) || kind == static_cast<int>(GodOrderKind::Release);
		if (!aimless && mark == nullptr && (body < 0 || body >= Catalog()->Count())) return;
		cs::List<cs::Ref<Ship>> ships;
		for (const auto& id : Coop::Wire::Split(a[2], ','))
			if (auto s = ship(Coop::Wire::ParseI(id))) ships.Add(s);
		ShowToast(GodOrders::Give(World(), ships, static_cast<GodOrderKind>(kind), body, mark, Clock->Jd));
	}
}
