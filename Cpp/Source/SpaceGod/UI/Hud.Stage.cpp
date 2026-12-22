// US-T1219: the spawn screen's other page: two sides picked hull by hull, a place, and the fight started, or run again.

#include "UI/Hud.h"

#include "BodyCatalog.h"
#include "BodyDefinition.h"
#include "Fleet.h"
#include "Settings/GameSetting.h"
#include "Ships.h"
#include "UnitySpaceApp.h"
#include "World.h"

using namespace SpaceGod::Core;

namespace SpaceGod::UI
{
	void Hud::CheckStageSides()
	{
		// The flags are this system's: another one's, from before a trip, are given up for the first that fits.
		const auto& flags = app->Fleet()->Factions();
		for (int i = 0; i < 2; i++)
		{
			if (stageSides[i].Flag != nullptr && flags.Contains(stageSides[i].Flag) && stageSides[i].Flag != stageSides[1 - i].Flag) continue;
			stageSides[i].Flag = i == 0 ? app->World()->Sol : app->World()->Pirates;
			if (stageSides[i].Flag == nullptr || stageSides[i].Flag == stageSides[1 - i].Flag) NextStageFlag(i);
		}
	}

	void Hud::NextStageFlag(int side)
	{
		const auto& flags = app->Fleet()->Factions();
		if (flags.Count() < 2) return;
		int at = flags.IndexOf(stageSides[side].Flag);
		do at = (at + 1) % flags.Count();
		while (flags[at] == stageSides[1 - side].Flag);
		stageSides[side].Flag = flags[at];
	}

	void Hud::AddToStage(ShipClass cls)
	{
		int most = static_cast<int>(StagedFight::MaxHulls()->Value);
		if (stageSides[stageSide].Hulls.Count() < most) stageSides[stageSide].Hulls.Add(cls);
		else app->ShowToast(cs::Cat("No more than ", most, " hulls a side"));
	}

	void Hud::DrawStage(Rect r)
	{
		CheckStageSides();
		constexpr float rowH = 21, foot = 128;
		float sideH = (r.height - foot) * 0.5f;
		auto old = GUI::contentColor;
		for (int i = 0; i < 2; i++)
		{
			auto& side = stageSides[i];
			Rect box(r.x, r.y + i * sideH, r.width, sideH - 8);
			GUI::Box(box, GUIContent::none(), i == stageSide ? rowSelected : row);
			if (GUI::Button(Rect(box.x + 6, box.y + 6, 78, 24), i == stageSide ? "ADDING" : "ADD HERE", i == stageSide ? buttonActive : button)) stageSide = i;
			GUI::contentColor = Color(side.Flag->Color.R, side.Flag->Color.G, side.Flag->Color.B);
			if (GUI::Button(Rect(box.x + 88, box.y + 6, box.width - 94, 24), FitText(side.Flag->Name, button, box.width - 104), button)) NextStageFlag(i);
			GUI::contentColor = old;

			// One line a class, in the order they were first picked.
			cs::List<ShipClass> kinds;
			for (auto cls : side.Hulls)
				if (!kinds.Contains(cls)) kinds.Add(cls);
			Rect view(box.x + 4, box.y + 36, box.width - 8, box.height - 42);
			stageScroll[i] = GUI::BeginScrollView(view, stageScroll[i], Rect(0, 0, view.width - 18, kinds.Count() * rowH));
			for (int k = 0; k < kinds.Count(); k++)
			{
				int n = 0;
				for (auto cls : side.Hulls)
					if (cls == kinds[k]) n++;
				GUI::Label(Rect(4, k * rowH, view.width - 90, rowH), cs::Cat(n, " x ", ShipClassSpec::Of(kinds[k])->DisplayName), text);
				if (GUI::Button(Rect(view.width - 72, k * rowH, 24, rowH - 2), "-", button)) side.Hulls.Remove(kinds[k]);
				if (GUI::Button(Rect(view.width - 44, k * rowH, 24, rowH - 2), "+", button))
				{
					stageSide = i;
					AddToStage(kinds[k]);
				}
			}
			GUI::EndScrollView();
			if (kinds.Count() == 0)
			{
				GUI::contentColor = Dim;
				GUI::Label(Rect(view.x + 6, view.y, view.width - 12, 20), i == stageSide ? "Click hulls to add them" : "Empty", small);
				GUI::contentColor = old;
			}
		}

		using Spot = UnitySpaceApp::StagePlace;
		float y = r.yMax() - foot + 4;
		bool atWorld = app->StagePlaceOpen(Spot::World);
		if ((stagePlace == static_cast<int>(Spot::World) && !atWorld) || !app->StagePlaceOpen(static_cast<Spot>(stagePlace))) stagePlace = 0;
		cs::String where = stagePlace == static_cast<int>(Spot::World) ? cs::Cat("AT ", (*app->Catalog())[app->Selected.Body]->Name)
			: stagePlace == static_cast<int>(Spot::Gate) ? cs::String("AT THE NEAREST GATE") : cs::String("AHEAD OF THE CAMERA");
		if (GUI::Button(Rect(r.x, y, r.width, 26), FitText(cs::Cat("PLACE: ", where), button, r.width - 12), button))
			do stagePlace = (stagePlace + 1) % 3;
			while (!app->StagePlaceOpen(static_cast<Spot>(stagePlace)));
		bool ready = stageSides[0].Hulls.Count() > 0 && stageSides[1].Hulls.Count() > 0;
		bool enabled = GUI::enabled;
		GUI::enabled = enabled && ready;
		if (GUI::Button(Rect(r.x, y + 32, r.width, 30), "START THE FIGHT", ready ? buttonActive : button))
		{
			app->ShowSpawn = false;
			app->StageFight(stageSides[0], stageSides[1], static_cast<Spot>(stagePlace));
		}
		GUI::enabled = enabled && app->CanStageAgain();
		float half = (r.width - 6) * 0.5f;
		if (GUI::Button(Rect(r.x, y + 68, half, 26), "RUN IT AGAIN", button))
		{
			app->ShowSpawn = false;
			app->StageAgain();
		}
		if (GUI::Button(Rect(r.x + half + 6, y + 68, half, 26), "CLEAR IT AWAY", button)) app->ClearStage();
		GUI::enabled = enabled;
		GUI::contentColor = Dim;
		GUI::Label(Rect(r.x, y + 98, r.width, 20), "Again: the same hulls, whole, at the same spot", small);
		GUI::contentColor = old;
	}
}
