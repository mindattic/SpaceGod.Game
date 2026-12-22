#pragma once
// US-T1253: where a hull's hardpoints sit on the hull that is drawn.

#include "UnityCompat/UnityRenderingTypes.h"

#include "Combat/CombatSpecs.h"

namespace SpaceGod::Core
{
	class Subsystem;
}

namespace SpaceGod::Rendering
{
	/// <summary>
	/// Seats a hull's fittings on its skin (US-T1253). A layout places its hardpoints for the plain hull; a kit hull has its
	/// own shape, so a turret at that spot can hang over nothing or lie buried. The section's imported meshes are read once
	/// into a height map from above, from below and from ahead, and each fitting goes to the nearest spot that will hold it.
	/// View only: the fight keeps the layout's own places. A hull with no imported geometry keeps them too.
	/// </summary>
	class MountSeats
	{
	public:
		/// <summary>Reads the hull's meshes under <paramref name="section"/> (its frame) into its maps, cached per hull.</summary>
		explicit MountSeats(const cs::Ref<Transform>& section, const cs::List<cs::Ref<Renderer>>& hull);

		/// <summary>The place for a fitting laid out at <paramref name="at"/>, clear of those already seated here.</summary>
		Vector3 Seat(Core::SubsystemKind kind, Vector3 at);

		/// <summary>How far a mount was moved, in hull lengths in the ship's own frame, for what leaves it (a beam, a bolt).</summary>
		static void SetShift(const Core::Subsystem* mount, Vector3 shift);
		static void Forget(const Core::Subsystem* mount);
		static Vector3 ShiftOf(const Core::Subsystem* mount);

	private:
		struct Maps;
		const Maps* maps = nullptr;
		cs::List<Vector3> seated;
	};
}
