// US-T1132: the co-op smoke's seats script; see CoopSeatsSmoke.h. The client drives it (its frames counted as CoopSmoke's
// are, a step that follows an ask waiting for it to come back in a host frame); the host answers the client's asks and
// checks each step itself on its own frames, so both logs carry every step's verdict.
// US-T1133, the let-go steps. 2: the holder presses P (the host's P is the client's "smokehold 0"); the station's holder is
// nobody and its AI runs it again on both peers, then the other player takes it. 3: the host holds a live-Sol ship's helm out
// of a fight while the client inhabits a mech in a fight (the smoke's "hrfight" off Uranus, its capital ship's bay), then a
// satellite; the helm stays with the host throughout. 4: the client says bye holding the satellite; once it has gone the
// host's SeatAuthority hands the seat back (HostLogout) and its AI runs it again.
// US-T1134: -CoopSmokeScale=gameplay|realistic (play.ps1 -CoopScale) puts each peer in that scale before step 1, the host on
// its first frame and the client before its first take; the scale is each machine's view (a client may fly the same fight in
// another scale), so both are given the same switch and both log the scale they run in.

#include "Coop/CoopSeatsSmoke.h"

#include "Coop/CoopPeer.h"
#include "Coop/CoopSmoke.h"
#include "Smoke/ScriptedDevice.h"
#include "UnitySpaceApp.h"

#include "Combat/Battle.h"
#include "Combat/War.h"
#include "Embodiment/Embodiables.h"
#include "Embodiment/Embodiment.h"
#include "Embodiment/Influence.h"
#include "Embodiment/MechWalker.h"
#include "Embodiment/SatelliteSeat.h"
#include "Embodiment/ShipHelm.h"
#include "Embodiment/StationSeat.h"
#include "Fleet.h"
#include "Infrastructure/Infrastructure.h"
#include "Ships.h"
#include "World.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

using namespace SpaceGod::Core;

namespace SpaceGod::Coop::CoopSeatsSmoke
{
	namespace
	{
		constexpr int Steps = 4;
		constexpr int MaxWait = 3600;
		constexpr int ByeAt = 800;
		/// How long the host waits after the bye for the client's seat to come back to its AI (its own Finish waits 5 s).
		constexpr double HandBackSeconds = 4.5;

		// Both peers.
		int passed = 0, judged = 0;
		bool summarized = false;
		cs::Ref<StationSeat> station;
		PlayerId first = PlayerId::None(); // step 1's holder
		bool aiBack = false;
		cs::Ref<Ship> helmShip;
		bool mechSeen = false, helmKept = true;
		// The client.
		long long replayed = 0;
		int waited = 0;
		long long waitingAt = -1;
		long long byeFrame = -1;
		bool finished = false;
		// The host.
		UnitySpaceApp* hostApp = nullptr;
		long long askedAt = -1, judged2At = -1;
		bool wentFree = false, helmGranted = false;
		cs::Ref<IEmbodiable> byeSeat;
		double byeSeconds = -1;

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

		/// What `player` holds at a non-helm seat (the session's Held), or null.
		cs::Ref<IEmbodiable> SeatOf(UnitySpaceApp& app, PlayerId player)
		{
			for (const auto& u : app.EmbodiedNow())
				if (!u.Helm && u.Player == player) return u.Seat;
			return nullptr;
		}

		cs::String Who(CoopPeer& peer, PlayerId p)
		{
			return p.IsNone() ? cs::String("nobody") : cs::Cat(peer.NameOf(p.Seat), " (", p.ToString(), ")");
		}

		/// The other of the two players: the host (seat 0) or the client.
		PlayerId Other(CoopPeer& peer, PlayerId holder)
		{
			if (holder.Seat != 0) return PlayerId(0);
			for (const auto& p : peer.Players)
				if (p != nullptr && p->Seat != 0) return PlayerId(p->Seat);
			return PlayerId::None();
		}

		/// A live-Sol ship out of any fight whose helm can be taken (the same on every peer).
		cs::Ref<ShipHelm> FreeHelm(UnitySpaceApp& app)
		{
			for (const auto& ship : app.Fleet()->Ships())
			{
				if (ship == nullptr || ship->Destroyed || ship->Battle != nullptr || ship->Faction != app.World()->Sol) continue;
				auto helm = Embodiables::HelmOf(app.World(), ship);
				if (helm != nullptr && helm->CanEmbody()) return helm;
			}
			return nullptr;
		}

		/// The first constellation satellite in the active system that can be taken.
		cs::Ref<SatelliteSeat> FreeSatellite(UnitySpaceApp& app)
		{
			const auto& world = app.World();
			if (world->Infrastructure == nullptr) return nullptr;
			for (const auto& c : world->Infrastructure->Constellations)
				for (int i = 0; i < c->Count(); i++)
					if (auto s = SatelliteSeat::Of(world, c, i); s != nullptr && s->CanEmbody()) return s;
			return nullptr;
		}

		/// The first present unit with a mech bay in a fight the war holds, as "<battle> <unit>" (the "mech" action's
		/// indexes), or empty.
		cs::String MechBay(UnitySpaceApp& app)
		{
			const auto& battles = app.World()->War->Battles;
			for (int b = 0; b < battles.Count(); b++)
			{
				if (battles[b] == nullptr || battles[b]->Over) continue;
				const auto& units = battles[b]->Units;
				for (int u = 0; u < units.Count(); u++)
					if (units[u]->Present() && MechWalker::CarriesMech(units[u])) return cs::Cat(Wire::I(b), " ", Wire::I(u));
			}
			return cs::String();
		}

		bool AtHelm(UnitySpaceApp& app) { return helmShip != nullptr && app.CoopHelmSeat() == 0 && app.Piloted.Ship == helmShip; }

		/// US-T1134: the scale this run asks for (ScaleGoal: 1 gameplay, 0 realistic), or -1 (as the game starts).
		double ScaleWanted()
		{
			static const double goal = []
			{
				FString v;
				if (!FParse::Value(FCommandLine::Get(), TEXT("-CoopSmokeScale="), v)) return -1.0;
				if (v.Equals(TEXT("realistic"), ESearchCase::IgnoreCase)) return 0.0;
				return v.Equals(TEXT("gameplay"), ESearchCase::IgnoreCase) ? 1.0 : -1.0;
			}();
			return goal;
		}

		bool scaled = false;

		/// Puts this peer in the asked-for scale, once, and logs it.
		void Scale(CoopPeer& peer, UnitySpaceApp& app)
		{
			if (scaled) return;
			scaled = true;
			double goal = ScaleWanted();
			if (goal >= 0 && app.ScaleGoal != goal) app.ToggleScale();
			CoopPeer::Log(cs::Cat("seats: scale ", app.ScaleGoal > 0.5 ? "gameplay" : "realistic", " on the ", peer.IsHost() ? "host" : "client", " at frame ", peer.Frame()));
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
			first = holder;
			Judge(1, ok, cs::Cat(station != nullptr ? station->Name() : cs::String("no station"), " held by ", Who(peer, holder), " (", holders,
				" holder(s)), the other's take refused, at frame ", peer.Frame()));
		}

		/// The host's steps 2 and 3, watched on its own frames.
		void HostSteps(CoopPeer& peer, UnitySpaceApp& app)
		{
			if (judged == 1)
			{
				auto other = Other(peer, first);
				auto holder = HolderOf(app, station);
				if (!wentFree && holder.IsNone())
				{
					wentFree = true;
					aiBack = !station->Embodied();
					CoopPeer::Log(cs::Cat("seats: step 2: ", station->Name(), " let go by ", Who(peer, first), "; its AI runs it again: ", aiBack ? "True" : "False",
						" at frame ", peer.Frame()));
				}
				else if (wentFree && holder == other)
				{
					Judge(2, aiBack, cs::Cat(station->Name(), " went back to its AI and on to ", Who(peer, other), " at frame ", peer.Frame()));
					judged2At = peer.Frame();
				}
				return;
			}
			if (judged != 2) return;
			if (helmShip == nullptr)
			{
				if (peer.Frame() < judged2At + 60) return;
				auto helm = FreeHelm(app);
				if (helm == nullptr)
				{
					Judge(3, false, "no live-Sol ship out of a fight to take the helm of");
					return;
				}
				helmShip = helm->Ship;
				CoopPeer::Log(cs::Cat("seats: step 3: host takes the helm of ", helmShip->Name, " at frame ", peer.Frame()));
				app.PickSeat(helm);
				return;
			}
			auto client = Other(peer, PlayerId(0));
			auto held = SeatOf(app, client);
			if (AtHelm(app)) helmGranted = true;
			else if (helmGranted) helmKept = false;
			if (cs::Is<MechWalker>(held) && !mechSeen)
			{
				mechSeen = true;
				CoopPeer::Log(cs::Cat("seats: step 3: ", Who(peer, client), " inhabits ", held->Name(), "; the host holds the helm of ", helmShip->Name, ": ",
					AtHelm(app) ? "True" : "False", " at frame ", peer.Frame()));
			}
			else if (cs::Is<SatelliteSeat>(held) && mechSeen)
			{
				bool kept = helmKept && AtHelm(app);
				Judge(3, kept, cs::Cat(Who(peer, client), " went from the mech to ", held->Name(), "; the helm of ", helmShip->Name, " the host's throughout: ",
					kept ? "True" : "False", " at frame ", peer.Frame()));
			}
		}

		/// The host's step 4: the client's seat at its bye, handed back once it has gone.
		void HostBye(CoopPeer& peer, UnitySpaceApp& app)
		{
			if (byeSeconds < 0)
			{
				if (!peer.AnyBye()) return;
				byeSeconds = FPlatformTime::Seconds();
				byeSeat = SeatOf(app, Other(peer, PlayerId(0)));
				CoopPeer::Log(cs::Cat("seats: step 4: the client says bye holding ", byeSeat != nullptr ? byeSeat->Name() : cs::String("nothing"), " at frame ", peer.Frame()));
				return;
			}
			if (byeSeat != nullptr && HolderOf(app, byeSeat).IsNone())
			{
				bool ai = !byeSeat->Embodied();
				Judge(4, ai, cs::Cat(byeSeat->Name(), " handed back by the host's SeatAuthority (the client left); its AI runs it again: ", ai ? "True" : "False",
					" at frame ", peer.Frame()));
				Summary();
			}
			else if (byeSeat == nullptr || FPlatformTime::Seconds() - byeSeconds > HandBackSeconds)
			{
				Judge(4, false, cs::Cat(byeSeat != nullptr ? byeSeat->Name() : cs::String("no seat"), " not handed back ", cs::Fmt(HandBackSeconds, "F1"),
					" s after the bye (frame ", peer.Frame(), ")"));
				Summary();
			}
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
		if (!Active() || app == nullptr || summarized) return;
		hostApp = app;
		Waive(*app);
		Scale(peer, *app);
		if (judged == 0)
		{
			if (askedAt >= 0 && peer.Frame() >= askedAt + 30) JudgeOneHolder(peer, *app);
			return;
		}
		if (judged < 3 && !peer.AnyBye()) HostSteps(peer, *app);
		else HostBye(peer, *app);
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
		else if (station != nullptr)
		{
			CoopPeer::Log(cs::Cat("seats: step 2: host ", down ? "takes " : "presses P at ", station->Name(), " at frame ", peer->Frame()));
			if (down) hostApp->PickSeat(station);
			else hostApp->PickCommand();
		}
		return true;
	}

	bool ClientFrame(CoopPeer& peer, UnitySpaceApp& app)
	{
		if (!Active()) return false;
		auto* script = CoopSmoke::Script();
		if (finished || script == nullptr) return true;
		Waive(app);
		if (replayed >= 60) Scale(peer, app);
		if (Waits(120, scaled && !app.ScaleAnimating(), "the scale", peer)) return true;
		if (Waits(240, station != nullptr && !HolderOf(app, station).IsNone(), "the station's holder", peer)) return true;
		if (Waits(360, station != nullptr && HolderOf(app, station).IsNone(), "the station let go", peer)) return true;
		if (Waits(420, station != nullptr && HolderOf(app, station) == Other(peer, first), "the other player's take", peer)) return true;
		if (Waits(480, app.CoopHelmSeat() == 0 && app.Piloted.Ship != nullptr, "the host's helm", peer)) return true;
		if (Waits(560, !MechBay(app).empty(), "a fight with a mech bay", peer)) return true;
		if (Waits(640, cs::Is<MechWalker>(app.Seat()), "the mech", peer)) return true;
		if (Waits(760, cs::Is<SatelliteSeat>(app.Seat()), "the satellite", peer)) return true;
		if (replayed >= 480 && replayed < ByeAt && !AtHelm(app)) helmKept = false;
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
			// Step 2: the holder lets go (P), the station goes back to its AI, then the other player takes it.
			case 300:
				if (station == nullptr || first.IsNone()) break;
				CoopPeer::Log(cs::Cat("seats: step 2: ", Who(peer, first), " presses P at ", station->Name(), " at frame ", peer.Frame()));
				if (first.Seat == peer.LocalSeat()) script->Tap(Input::Key::P);
				else peer.SmokeHostHold(false);
				break;
			case 360:
			{
				if (station == nullptr) break;
				aiBack = !station->Embodied();
				auto other = Other(peer, first);
				CoopPeer::Log(cs::Cat("seats: step 2: ", station->Name(), " is held by nobody; its AI runs it again: ", aiBack ? "True" : "False", "; ",
					Who(peer, other), " takes it at frame ", peer.Frame()));
				if (other.Seat == peer.LocalSeat()) app.PickSeat(station);
				else peer.SmokeHostHold(true);
				break;
			}
			case 420:
				if (station == nullptr) break;
				Judge(2, aiBack && HolderOf(app, station) == Other(peer, first), cs::Cat(station->Name(), " went back to its AI and on to ",
					Who(peer, HolderOf(app, station)), " at frame ", peer.Frame()));
				break;
			// Step 3: the host takes a helm (its own step after step 2), the client starts a fight, inhabits a mech there, then a satellite.
			case 480:
				helmShip = app.Piloted.Ship;
				CoopPeer::Log(cs::Cat("seats: step 3: the host holds the helm of ", helmShip != nullptr ? helmShip->Name : cs::String("nothing"),
					"; client starts a fight off Uranus at frame ", peer.Frame()));
				peer.Submit(cs::Cat("x ", Wire::I(peer.LocalSeat()), " hrfight"));
				break;
			case 560:
			{
				cs::String bay = MechBay(app);
				CoopPeer::Log(cs::Cat("seats: step 3: client sends out the mech of fight and unit ", bay, " and inhabits it at frame ", peer.Frame()));
				if (!bay.empty()) peer.Submit(cs::Cat("x ", Wire::I(peer.LocalSeat()), " mech ", bay));
				break;
			}
			case 640:
				mechSeen = cs::Is<MechWalker>(app.Seat());
				CoopPeer::Log(cs::Cat("seats: step 3: client inhabits ", app.Seat() != nullptr ? app.Seat()->Name() : cs::String("nothing"), "; the host holds the helm: ",
					AtHelm(app) ? "True" : "False", " at frame ", peer.Frame()));
				break;
			case 700:
			{
				auto satellite = FreeSatellite(app);
				if (satellite == nullptr)
				{
					CoopPeer::Warn("seats: no satellite to take in the active system");
					break;
				}
				CoopPeer::Log(cs::Cat("seats: step 3: client takes ", satellite->Name(), " (key ", app.CoopSeatKey(satellite), ") at frame ", peer.Frame()));
				app.PickSeat(satellite);
				break;
			}
			case 760:
			{
				auto held = app.Seat();
				bool mine = held != nullptr && HolderOf(app, held).Seat == peer.LocalSeat();
				bool kept = helmKept && AtHelm(app);
				Judge(3, mechSeen && mine && kept, cs::Cat("client went from the mech to ", held != nullptr ? held->Name() : cs::String("nothing"), "; the helm of ",
					helmShip != nullptr ? helmShip->Name : cs::String("nothing"), " the host's throughout: ", kept ? "True" : "False", " at frame ", peer.Frame()));
				break;
			}
			// Step 4: the client leaves holding the satellite; the host judges the hand-back once it has gone.
			case ByeAt:
			{
				auto held = app.Seat();
				Judge(4, cs::Is<SatelliteSeat>(held), cs::Cat("client says bye holding ", held != nullptr ? held->Name() : cs::String("nothing"),
					" (the host's SeatAuthority hands it back once it has gone) at frame ", peer.Frame()));
				Summary();
				peer.SayBye();
				byeFrame = n;
				break;
			}
			default:
				break;
		}
		if (byeFrame >= 0 && n >= byeFrame + 30) Quit(peer);
		return true;
	}
}
