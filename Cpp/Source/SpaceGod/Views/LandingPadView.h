#pragma once
// US-T1230: the pad a helm's ship comes down to: a deck on its tower, with the port's buildings beside it.

#include "UnityCompat/UnityRenderingTypes.h"

namespace SpaceGod
{
	class UnitySpaceApp;
}

namespace SpaceGod::Views
{
	class LandingPadView final
	{
	public:
		LandingPadView(UnitySpaceApp* app, const cs::Ref<Transform>& parent);

		void Update();

	private:
		UnitySpaceApp* app;
		cs::Ref<GameObject> root;
		cs::Ref<Transform> tower;

		cs::Ref<Transform> Block(const cs::String& name, Vector3 at, Vector3 size);
	};
}
