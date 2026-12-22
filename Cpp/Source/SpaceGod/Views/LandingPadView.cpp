// US-T1230: the landing pad (see LandingPadView.h).
#include "Views/LandingPadView.h"
#include "Rendering/MeshFactory.h"
#include "Rendering/ShipModels.h"
#include "Rendering/SscKit.h"
#include "UnitySpaceApp.h"

using namespace SpaceGod::Core;

namespace SpaceGod::Views
{
	using Rendering::MeshFactory;
	using Rendering::ShipModels;
	using Rendering::SscKit;

	cs::Ref<Transform> LandingPadView::Block(const cs::String& name, Vector3 at, Vector3 size)
	{
		auto go = NewGameObject(name);
		go->transform->SetParent(root->transform, false);
		go->transform->localPosition = at;
		go->transform->localScale = size;
		AddComponent<MeshFilter>(go)->sharedMesh = MeshFactory::BuiltinCube();
		AddComponent<MeshRenderer>(go)->SetSharedMaterial(ShipModels::ProceduralMaterial());
		return go->transform;
	}

	LandingPadView::LandingPadView(UnitySpaceApp* app_, const cs::Ref<Transform>& parent)
		: app(app_)
	{
		// One pad wide: +Y is up, the deck's top at the middle.
		root = NewGameObject("Landing pad");
		root->transform->SetParent(parent, false);
		Block("Deck", Vector3(0, -0.02f, 0), Vector3(1, 0.04f, 1));
		for (int i = 0; i < 4; i++)
		{
			float x = i % 2 == 0 ? 0.48f : -0.48f, z = i < 2 ? 0.48f : -0.48f;
			Block("Corner mast", Vector3(x, 0.03f, z), Vector3(0.02f, 0.1f, 0.02f));
		}
		tower = Block("Tower", Vector3(0, -0.5f, 0), Vector3(0.3f, 1, 0.3f));
		auto port = NewGameObject("Port");
		port->transform->SetParent(root->transform, false);
		port->transform->localPosition = Vector3(1.1f, -0.1f, 0);
		cs::List<cs::Ref<Renderer>> parts;
		if (!SscKit::Station(port->transform, SscKit::ForPlatform(), 1.0f, nullptr, parts))
		{
			Block("Hall", Vector3(1.0f, 0.0f, 0), Vector3(0.6f, 0.2f, 0.8f));
			Block("Control tower", Vector3(0.8f, 0.2f, 0.3f), Vector3(0.08f, 0.5f, 0.08f));
		}
		root->SetActive(false);
	}

	void LandingPadView::Update()
	{
		DVec3 deck, up;
		double width = 0, ground = 0;
		bool shown = app->PadPose(deck, up, width, ground);
		if (root->activeSelf != shown) root->SetActive(shown);
		if (!shown) return;
		auto roof = ToVector3(up);
		auto side = Vector3::Cross(roof, Mathf::Abs(roof.y) > 0.9f ? Vector3::right() : Vector3::up()).normalized();
		root->transform->localPosition = app->Relative(deck);
		root->transform->localRotation = Quaternion::LookRotation(side, roof);
		root->transform->localScale = Vector3::one() * static_cast<float>(width);
		// Down into the ground, whatever stands between it and the deck.
		float legs = static_cast<float>(ground / width) + 0.2f;
		tower->localPosition = Vector3(0, -0.5f * legs, 0);
		tower->localScale = Vector3(0.3f, legs, 0.3f);
	}
}
