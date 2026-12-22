#pragma once
// US-T643: event-driven radio chatter (US-T577). The world's notable events (World::Events) go out on the air in the
// listener's system: a battle as callouts on the factions' nets plus an alert on Guard, a capture on the captor's net, a
// loss as distress on Guard, a launch on the port's Traffic channel, the law on a faction's net (else Civil), the economy
// and the markets on Civil. Info, Opportunity, Diplomacy and Society events are not chatter.
// The events are read from a cursor by Jd, never by index, so the log trimming its oldest entries cannot break it: each
// pump walks back from the newest event only as far as the cursor, so it costs O(new events), and it takes at most
// MaxPerPump of them, the rest waiting for the next pump; a backlog past MaxBacklog (a time warp) is skipped.
// Docking and undocking (US-T1225): the fleet logs no event for either, so each pump looks over some of the system's ships
// and reads it from the turn of a ship's schedule since it was last looked at: in to a port's orbit or its ring's queue, the
// ship asks for a berth on the port's Traffic channel and is cleared a moment later (off a ring, when its turn comes); out
// of the orbit or up from the pads, it calls its departure.
// Read-only and view-local: it never changes the world, nothing here enters the simulation, the lockstep frames, saves
// or the bench digests, and nothing draws from the simulation's random stream.

#include "Cs/Cs.h"
#include "Radio/RadioChannels.h"
#include "Radio/RadioMessage.h"

#include <vector>

namespace SpaceGod::Core
{
	class StarSystem;
	class World;

	class SPACEGODCORE_API ChatterEvents final
	{
	public:
		/// <summary>The most events one pump turns into chatter; the rest wait for the next pump.</summary>
		static constexpr int MaxPerPump = 8;
		/// <summary>The most unread events kept: an older backlog (a time warp, a burst) is skipped, not replayed.</summary>
		static constexpr int MaxBacklog = 64;

		/// <summary>US-T1225: ships looked over a pump, and the most calls it raises; calls past that go unheard.</summary>
		static constexpr int ShipsPerPump = 1024;
		static constexpr int MaxTrafficPerPump = 3;
		/// <summary>US-T1225: pumps further apart than this (high time warp, seconds of simulated time) raise no calls.</summary>
		static constexpr double MaxTrafficStepS = 15;
		/// <summary>US-T1225: how long after the call the port answers one bound for its orbit, seconds.</summary>
		static constexpr double ClearanceReplyS = 7;

		/// <summary>One message: realised from its Situation when heard when Text is empty, else Text as is.</summary>
		struct Chatter
		{
			RadioMessage Message;
			cs::String Text;
		};

		/// <summary>
		/// The chatter for the events <paramref name="at"/> (galaxy index <paramref name="systemId"/>) logged since the last
		/// pump, oldest first, appended to <paramref name="out"/>. The first pump on a world, or after the clock went back
		/// before the cursor, starts from now: old events are not news. O(new events), at most MaxPerPump of them.
		/// </summary>
		void Pump(const cs::Ref<StarSystem>& at, int systemId, double jd, std::vector<Chatter>& out);

		/// <summary>Forgets the cursor (a load, a new listener).</summary>
		void Clear()
		{
			world = nullptr;
			channels.Clear();
			watched.clear();
		}

	private:
		/// <summary>US-T1225: the docking and departure calls of the ships whose schedules turned since they were last seen.</summary>
		void Traffic(const StarSystem& at, const RadioChannelSet& set, int systemId, double jd, std::vector<Chatter>& out);

		/// <summary>US-T1225: a ship as last looked at: its id, its schedule's phase and the body it was at.</summary>
		struct Watched
		{
			int Id = -1, Phase = 0, Body = -1;
		};
		std::vector<Watched> watched;
		int watchCursor = 0;
		double watchedJd = 0;

		void Translate(const StarSystem& at, const RadioChannelSet& set, int systemId, int eventIndex, std::vector<Chatter>& out) const;

		RadioChannels channels;
		/// <summary>The world the cursor reads (compared only, never dereferenced).</summary>
		const World* world = nullptr;
		/// <summary>The newest event read, and how many events at exactly that Jd were read.</summary>
		double cursorJd = 0;
		int readAtCursor = 0;
	};
}
