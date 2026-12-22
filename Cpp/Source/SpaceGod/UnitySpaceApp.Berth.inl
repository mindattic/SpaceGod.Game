// UnitySpaceApp.Berth.inl -- included INSIDE class UnitySpaceApp (see UnitySpaceApp.h). Bodies in UnitySpaceApp.Berth.cpp.
//
// US-T1229: a ship is flown into its berth by hand. Slow and out of a fight inside BerthGuide::GuideKm of a station that will
// have it, the hull moves with the station (a station crosses its own length in a second; no helm could chase it), the way in
// to the nearest free berth is marked on the HUD, and lined up and slow at the slot the tractors bring it to rest and the port
// opens. The flying is the pilot's; the automatic approach is the dock key's (US-T1212).

public:
	/// <summary>The guidance line under the reticle; empty with no guidance.</summary>
	cs::String BerthLine;

	/// <summary>The marks along the way in, nearest the slot first (scene), and how wide the way is (scene units).</summary>
	cs::List<Core::DVec3> BerthGates;
	double BerthGateSize = 0;

	/// <summary>The station whose berths the hull is being guided to, or null.</summary>
	const cs::Ref<Core::OrbitalStructure>& BerthStation() const { return berthStation; }

private:
	cs::Ref<Core::OrbitalStructure> berthStation;
	int berthSlot = -1;
	Core::DVec3 berthStationKm;
	/// <summary>Seconds of the tractors' haul done, or below 0 while the pilot flies; and where it was caught (scene, from the slot).</summary>
	double berthHaul = -1;
	Core::DVec3 berthHaulFrom;
	Core::DVec3 berthHaulNose;
	/// <summary>The hull being hauled: called off before it is docked, its berth is given back.</summary>
	cs::Ref<Core::Ship> berthHaulShip;
	/// <summary>Cast off and not yet clear: not guided straight back in.</summary>
	bool berthLeaving = false;
	/// <summary>On the way in, between the piers: the station's core does not stop it.</summary>
	bool berthInLane = false;
	double berthPickIn = 0;
	/// <summary>US-T1260: the helm's steps so far. Not the engine's frames: a co-op peer waiting for the host's frame draws some
	/// with no step in them, and would let go of a hull the others still hold.</summary>
	int helmSteps = 0;
	/// <summary>The last step it took: a helm left and taken again starts afresh, not where the station has gone.</summary>
	int berthFrame = 0;

	/// <summary>Before the helm flies the hull this frame; true while the hull is held with the station (no gravity then).</summary>
	bool StepBerthGuide(const cs::Ref<Core::Ship>& ship, float dt);
	bool BerthHauling() const { return berthHaul >= 0; }
	void DropBerthGuide();
	cs::Ref<Core::OrbitalStructure> BerthStationNear(const cs::Ref<Core::Ship>& ship, double reachKm);
	/// <summary>The free berth nearest the hull, or -1.</summary>
	int NearestBerth(const cs::Ref<Core::Ship>& ship);
