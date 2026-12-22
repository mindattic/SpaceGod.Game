#pragma once
// US-T1215: the trip planner's rows, drawn by the system map and the galaxy map alike: each way to a port with its time,
// propellant and tolls, a click on one handing it to the trip autopilot.

#include "Cs/Cs.h"
#include "UnityCompat/UnityGui.h"

namespace SpaceGod
{
	class UnitySpaceApp;
}

namespace SpaceGod::Core
{
	class Settlement;
	class StarSystem;
}

namespace SpaceGod::UI
{
	/// <summary>Draws the rows from <paramref name="y"/> (moved on past them); true when a trip was started.</summary>
	bool DrawTripRows(UnitySpaceApp& app, float& y, float x, float w, const cs::Ref<Core::StarSystem>& to, const cs::Ref<Core::Settlement>& port,
		const cs::Ref<GUIStyle>& button, const cs::Ref<GUIStyle>& small);

	/// <summary>The ports of <paramref name="system"/> that will trade with the hull at the helm, by name.</summary>
	cs::List<cs::Ref<Core::Settlement>> TripPorts(UnitySpaceApp& app, const cs::Ref<Core::StarSystem>& system);
}
