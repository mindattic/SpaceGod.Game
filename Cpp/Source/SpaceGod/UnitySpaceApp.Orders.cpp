// US-T1218: several ships selected at once from the god's view: Shift+click adds or takes out a ship, the left button
// dragged across the view boxes them. The selection is this machine's own; nothing here touches the world.

#include "UnitySpaceApp.h"

#include "Fleet.h"
#include "Sensors/Sensors.h"
#include "Ships.h"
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
}
