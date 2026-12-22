// UnitySpaceApp.Landing.inl -- included INSIDE class UnitySpaceApp (see UnitySpaceApp.h). Bodies in UnitySpaceApp.Landing.cpp.
//
// US-T1230: landing on a world at a ship's helm. Within LandingPorts::GuideKm of a port on the ground that will have the ship,
// the ship turns with the ground and the way down to the pad is marked (the berth's marks and line, US-T1229). Low, over the
// pad and slow it settles, the port opens, and it stays down until the stick lifts it off. Gravity pulls all the way.

public:
	/// <summary>The port the helm's ship stands on the pad of, or null.</summary>
	cs::Ref<Core::Settlement> LandedAt() const;

	/// <summary>Where the pad the ship is coming down to (or stands on) is drawn: its deck's middle and zenith (scene), its
	/// width, and how far down the ground is. False with none near.</summary>
	bool PadPose(Core::DVec3& deck, Core::DVec3& up, double& width, double& ground);

private:
	/// <summary>The pad (Settlement null: none) and the point the hull would rest at, km from the body's centre.</summary>
	Core::LandingPort landingPort;
	Core::DVec3 landingPadKm;
	bool landed = false;
	/// <summary>Seconds of settling done, or below 0; and where it began (from the pad), and lay.</summary>
	double landingSettle = -1;
	Core::DVec3 landingFrom;
	Core::DVec3 landingNose;
	Core::DVec3 landingRoof;
	/// <summary>Lifted off and not yet clear: not brought straight back down.</summary>
	bool landingLeaving = false;
	double landingPickIn = 0;
	int landingFrame = 0;

	/// <summary>Before the helm flies the hull this frame; true while the pad has the hull (no gravity then).</summary>
	bool StepLanding(const cs::Ref<Core::Ship>& ship, float dt);
	bool PadHolds() const { return landed || landingSettle >= 0; }
	void DropLanding();
	/// <summary>How high a hull's middle stands over the ground: where <see cref="KeepPilotAboveSurfaces"/> stops it.</summary>
	static double RestKm(const cs::Ref<Core::Ship>& ship);
	/// <summary>Lays the hull level at a point from the body's centre, its nose where it was as near as level allows.</summary>
	void SetOnPad(Core::DVec3 km, Core::DVec3 up, double level);
