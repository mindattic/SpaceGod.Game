// UnitySpaceApp.Course.inl: included INSIDE the UnitySpaceApp class body (UnitySpaceApp.h). Port of Runtime/UnitySpaceApp.Course.cs.
//
/// A plotted course over the gates (U.SPC-T516): a trip to a system several gates away is a list of real legs
/// (<see cref="TravelCourse"/>), each flown across the system the hull is in to that system's gate for the next link
/// (by the hyperlanes where they run to it) and gone through. At the helm the pilot flies it by hand (the HUD names the
/// next gate and how far it is) or hands it to the crew (the autopilot, <see cref="EngageCourseAutopilot"/>); the god view's
/// followed ship is given the course the same way and the view goes with it, system to system. Nothing jumps a hull to the
/// far system.
//
// A C# null string is the empty string here (EndCourse's toast, CourseLine's result).

public:
	/// <summary>The course being flown, or null.</summary>
	cs::Ref<Core::TravelCourse> Course;

private:
	/// <summary>The hull the course was plotted for: another hull's helm, or a hull lost, ends it.</summary>
	cs::Ref<Core::Ship> courseShip;

public:
	/// <summary>Whether the crew flies the course (the autopilot, or a followed ship sent on it) rather than the pilot.</summary>
	bool CourseByCrew = false;

private:
	/// <summary>Whether the view goes with the crew's hull from system to system.</summary>
	bool courseFollow = false;

public:
	/// <summary>Plots the quickest open way over the gates to <paramref name="to"/> for the piloted hull.</summary>
	void PlotCourse(const cs::Ref<Core::StarSystem>& to);

	/// <summary>
	/// The autopilot: hands the helm to the crew, who fly the plotted course gate by gate (by lane across each system where
	/// one runs to the gate) and take every gate; the view follows the hull. False, with a toast, if the crew cannot take it.
	/// </summary>
	bool EngageCourseAutopilot();

private:
	/// <summary>Sends <paramref name="ship"/> (standing in the active system) on a course to <paramref name="to"/> under its crew.</summary>
	bool StartCrewCourse(const cs::Ref<Core::Ship>& ship, const cs::Ref<Core::StarSystem>& to, bool follow);

	/// <summary>The god view's trip to <paramref name="to"/> when a ship is followed: the ship is sent, and the view goes with it.</summary>
	bool TrySendFollowedShip(const cs::Ref<Core::StarSystem>& to);

	void FollowCourseShip(const cs::Ref<Core::Ship>& ship);

	/// <summary>The system whose fleet holds <paramref name="ship"/> now, or null (inside a gate).</summary>
	cs::Ref<Core::StarSystem> SystemHolding(const cs::Ref<Core::Ship>& ship);

	void EndCourse(const cs::String& toast);

	/// <summary>Each frame the crew flies a course: keeps it level with the hull's voyage, takes the view into each system the hull comes out in, and ends it on arrival.</summary>
	void UpdateCourseShip();

	/// <summary>The hull has gone through <paramref name="gate"/>: on to the next leg, replotted if it was some other gate, ended on arrival.</summary>
	void AdvanceCourse(const cs::Ref<Core::JumpGate>& gate, const cs::Ref<Core::Ship>& ship);

public:
	/// <summary>The HUD's line for the course being flown, or null: the way by its systems, the next gate and how far off it is.</summary>
	cs::String CourseLine();

	/// <summary>Whether the HUD offers the autopilot: a course plotted at the helm, not yet handed to the crew.</summary>
	bool CourseAutopilotOffered();

	// ---------------------------------------------------------------- the whole trip (US-T1215)

	/// <summary>What the trip from here to <paramref name="port"/> in <paramref name="to"/> takes by <paramref name="way"/>, brought up to date every second.</summary>
	const Core::TripReckoning& TripCost(const cs::Ref<Core::StarSystem>& to, const cs::Ref<Core::Settlement>& port, Core::TripWay way);

	/// <summary>
	/// The trip autopilot: flies the hull at the helm to <paramref name="port"/> (null: the first port there that will trade)
	/// by <paramref name="way"/>, leg by leg with the drives and rides the pilot has, and docks it.
	/// </summary>
	void StartTrip(Core::TripWay way, const cs::Ref<Core::StarSystem>& to, const cs::Ref<Core::Settlement>& port);

	/// <summary>Calls the trip off and gives the helm back where the hull is.</summary>
	void CancelTrip();

	bool TripActive() const;

private:
	cs::Ref<Core::StarSystem> tripTo;
	cs::String tripPort, tripLeg;
	Core::TripWay tripWay{};
	cs::Ref<Core::Ship> tripShip;
	/// <summary>The leg being flown and how many times it has been taken up; seconds to wait before the next try.</summary>
	cs::String tripTryKey;
	int tripTries = 0;
	float tripWait = 0;
	/// <summary>Set once the FTL autopilot has the helm, and once the lanes across the system the hull is in are ridden.</summary>
	bool tripFtl = false, tripRode = false, tripDocking = false;
	cs::Ref<Core::StarSystem> tripLanesDone;

	struct TripQuote
	{
		cs::Ref<Core::StarSystem> To;
		cs::Ref<Core::Settlement> Port;
		Core::TripWay Way{};
		float At = 0;
		cs::Ref<Core::TripReckoning> Cost;
	};
	cs::List<TripQuote> tripQuotes;

	/// <summary>StartTrip as it comes over the wire: "way system|port".</summary>
	void TripFromWire(const cs::String& args);
	void EndTrip(const cs::String& why);
	cs::Ref<Core::Settlement> TripPort();
	/// <summary>Each frame at the helm: the next thing the trip needs.</summary>
	void UpdateTrip(const cs::Ref<Core::Ship>& ship, float dt);
	void StepTrip(const cs::Ref<Core::Ship>& ship, float dt);
	/// <summary>Takes up the leg called <paramref name="key"/>; false, and the trip is over, when it has been tried too often.</summary>
	bool TripTry(const cs::String& key);
	/// <summary>Up out of the well of the world the hull is at, and round it if it is in the way of <paramref name="toKm"/>; true while it climbs.</summary>
	bool TripClimb(const cs::Ref<Core::Ship>& ship, Core::DVec3 toKm, float dt);
	cs::String TripLine();
