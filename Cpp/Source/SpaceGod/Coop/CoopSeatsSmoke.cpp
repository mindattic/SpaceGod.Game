// US-T1132: the co-op smoke's seats script; see CoopSeatsSmoke.h. The client drives it (its frames counted as CoopSmoke's
// are, a step that follows an ask waiting for it to come back in a host frame); the host answers the client's asks and
// checks each step itself on its own frames, so both logs carry every step's verdict.

#include "Coop/CoopSeatsSmoke.h"

#include "Coop/CoopPeer.h"
#include "Coop/CoopSmoke.h"
#include "Smoke/ScriptedDevice.h"
#include "UnitySpaceApp.h"

#include "Embodiment/Embodiables.h"
#include "Embodiment/Embodiment.h"
#include "Embodiment/Influence.h"
#include "Embodiment/StationSeat.h"
#include "World.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

using namespace SpaceGod::Core;

namespace SpaceGod::Coop::CoopSeatsSmoke
{
	namespace
	{
		constexpr int Steps = 1;
		constexpr int MaxWait = 3600;
		constexpr int ByeAt = 400;

		// Both peers.
		int passed = 0, judged = 0;
		bool summarized = false;
		// The client.
		long long replayed = 0;
		int waited = 0;
		long long waitingAt = -1;
		long long byeFrame = -1;
		bool finished = false;
		cs::Ref<StationSeat> station;
		// The host.
		UnitySpaceApp* hostApp = nullptr;
		long long askedAt = -1;

		/// The contested seat: the first live-Sol station that can be taken and keeps a settlement (the same one on every peer).
		cs::Ref<StationSeat> Contested(UnitySpaceApp& app)
		{
			for (const auto& s : Embodiables::StationsIn(app.World()))
				if (s != nullptr && s->Settlement != nullptr && s->CanEmbody()) return s;
			return nullptr;
		}

		/// Who holds `seat` in the session (SeatAuthority's Held, as every lockstep peer has it), or nobody.
		PlayerId HolderOf(UnitySpaceApp& app, const cs::Ref<IEmbodiable>& seat)
		{
			if (seat == nullptr) return PlayerId::None();
			for (const auto& u : app.EmbodiedNow())
				if (!u.Helm && EmbodiableEquals(u.Seat, seat)) return u.Player;
			return PlayerId::None();
		}

		cs::String Who(CoopPeer& peer, PlayerId p)
		{
			return p.IsNone() ? cs::String("nobody") : cs::Cat(peer.NameOf(p.Seat), " (", p.ToString(), ")");
		}

		/// The embody gate's limits lifted on this peer, every frame before any take (as sg.CoopSeatKeys does; never saved):
		/// the seats' ownership is under test here, not the SpaceGod's reach.
		void Waive(UnitySpaceApp& app)
		{
			if (app.World() != nullptr) SpaceGodInfluence::Of(app.World())->Waived = true;
		}

		void Judge(int step, bool ok, const cs::String& what)
		{
			judged++;
			if (ok) passed++;
			cs::String line = cs::Cat("seats: ", ok ? "PASS " : "FAIL ", step, ": ", what);
			if (ok) CoopPeer::Log(line);
			else CoopPeer::Warn(line);
		}

		void Summary()
		{
			if (summarized) return;
			summarized = true;
			CoopPeer::Log(cs::Cat("seats: summary ", passed, "/", Steps));
		}

		/// True while the client waits at step `at` for `ready` (CoopSmoke's Waits: the script's count stands still).
		bool Waits(long long at, bool ready, const char* what, CoopPeer& peer)
		{
			if (ready || replayed + 1 != at)
			{
				if (waitingAt == at && waited > 0)
					CoopPeer::Log(cs::Cat("seats: step ", at, " waited ", waited, " frames for ", what, " (to frame ", peer.Frame(), ")"));
				if (waitingAt == at) { waitingAt = -1; waited = 0; }
				return false;
			}
			if (waitingAt != at) { waitingAt = at; waited = 0; }
			if (++waited <= MaxWait) return true;
			CoopPeer::Warn(cs::Cat("seats: step ", at, " gave up waiting for ", what, " after ", MaxWait, " frames (frame ", peer.Frame(), ")"));
			waitingAt = -1;
			waited = 0;
			return false;
		}

		void Quit(CoopPeer& peer)
		{
			if (finished) return;
			finished = true;
			CoopPeer::Log(cs::Cat("smoke (client) done: said bye (seats); frame ", peer.Frame(), ", ", peer.ClockCorrections, " clock corrections; quitting"));
			if (GEngine)
				for (const FWorldContext& c : GEngine->GetWorldContexts())
					if (c.World() && c.World()->IsGameWorld())
					{
						GEngine->Exec(c.World(), TEXT("quit"));
						return;
					}
		}

		/// Step 1 on either peer: exactly one player holds the station, and it is not the other's.
		void JudgeOneHolder(CoopPeer& peer, UnitySpaceApp& app)
		{
			auto holder = HolderOf(app, station);
			int holders = 0;
			for (const auto& u : app.EmbodiedNow())
				if (!u.Helm && EmbodiableEquals(u.Seat, station)) holders++;
			bool ok = station != nullptr && !holder.IsNone() && holders == 1;
			Judge(1, ok, cs::Cat(station != nullptr ? station->Name() : cs::String("no station"), " held by ", Who(peer, holder), " (", holders,
				" holder(s)), the other's take refused, at frame ", peer.Frame()));
		}
	}

	bool Active()
	{
		static const bool seats = []
		{
			FString v;
			return CoopSmoke::Active() && FParse::Value(FCommandLine::Get(), TEXT("-CoopSmokeScript="), v) && v.Equals(TEXT("seats"), ESearchCase::IgnoreCase);
		}();
		return seats;
	}

	void HostFrame(CoopPeer& peer, UnitySpaceApp* app, const FrameRecord& rec)
	{
		if (!Active() || app == nullptr) return;
		hostApp = app;
		Waive(*app);
		if (askedAt >= 0 && judged == 0 && peer.Frame() >= askedAt + 30)
		{
			JudgeOneHolder(peer, *app);
			Summary();
		}
	}

	bool HostAsked(bool down)
	{
		if (!Active()) return false;
		CoopPeer* peer = CoopPeer::Current();
		if (hostApp == nullptr || peer == nullptr) return true;
		if (down && askedAt < 0)
		{
			station = Contested(*hostApp);
			if (station == nullptr)
			{
				CoopPeer::Warn("seats: the host finds no station to contest");
				return true;
			}
			CoopPeer::Log(cs::Cat("seats: step 1: host asks for ", station->Name(), " (key ", hostApp->CoopSeatKey(station), ") in the frame the client's take is in, at frame ",
				peer->Frame()));
			hostApp->PickSeat(station);
			askedAt = peer->Frame();
		}
		return true;
	}

	bool ClientFrame(CoopPeer& peer, UnitySpaceApp& app)
	{
		if (!Active()) return false;
		auto* script = CoopSmoke::Script();
		if (finished || script == nullptr) return true;
		Waive(app);
		if (Waits(240, station != nullptr && !HolderOf(app, station).IsNone(), "the station's holder", peer)) return true;
		long long n = ++replayed;
		switch (n)
		{
			// Step 1: the take and the host's ask go out together, so the host's frame carries both.
			case 120:
				station = Contested(app);
				if (station == nullptr)
				{
					CoopPeer::Warn("seats: the client finds no station to contest");
					break;
				}
				CoopPeer::Log(cs::Cat("seats: step 1: client asks for ", station->Name(), " (key ", app.CoopSeatKey(station), ") and asks the host for it too at frame ",
					peer.Frame()));
				app.PickSeat(station);
				peer.SmokeHostHold(true);
				break;
			case 240:
				JudgeOneHolder(peer, app);
				break;
			case ByeAt:
				Summary();
				CoopPeer::Log(cs::Cat("seats: client says bye at frame ", peer.Frame()));
				peer.SayBye();
				byeFrame = n;
				break;
			default:
				break;
		}
		if (byeFrame >= 0 && n >= byeFrame + 30) Quit(peer);
		return true;
	}
}
