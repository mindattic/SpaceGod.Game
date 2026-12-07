#pragma once

// US-T1132: the co-op smoke's second script, the seats scenario (tools/play.ps1 -Mode coop-smoke -CoopScript seats):
// -SpaceGodCoopSmoke=host|client plus -CoopSmokeScript=seats. Machine seats only (stations, satellites, mechs, helms).
// Step 1, one holder: the client and the host ask for the same live-Sol station seat in the same host frame (the client's
// take, then its "smokehold", which the host's script answers with its own take); on both peers exactly one player holds
// it (the session's SeatAuthority) and the other's take is refused ("... is held by ..."). Each step logs
// "seats: PASS|FAIL <n>: ..." on host and client, then "seats: summary k/n".

#include "Cs/Cs.h"

namespace SpaceGod { class UnitySpaceApp; }

namespace SpaceGod::Coop
{
	class CoopPeer;
	struct FrameRecord;

	namespace CoopSeatsSmoke
	{
		/// The co-op smoke runs the seats script (-CoopSmokeScript=seats).
		bool Active();

		/// After each host frame (CoopSmoke::HostFrame): the host's side of the steps.
		void HostFrame(CoopPeer& peer, UnitySpaceApp* app, const FrameRecord& rec);
		/// The client's "smokehold" in this script: the host takes (down) or lets go of the contested station. False when the
		/// seats script is not running (the hold rewind's own meaning then).
		bool HostAsked(bool down);
		/// After each replayed host frame on the client: the scripted player. False when the seats script is not running.
		bool ClientFrame(CoopPeer& peer, UnitySpaceApp& app);
	}
}
