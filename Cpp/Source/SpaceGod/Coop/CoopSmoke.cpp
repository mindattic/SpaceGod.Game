// US-T44: CoopSmoke.cs (US-T39 + US-T43) in C++; see CoopSmoke.h. The same steps at the same replayed frames, the same
// log lines: the client joins, presses '.' and '3', takes a station's seat through the picker, keeps it through a
// deliberate resync, flies a freighter's helm (on every peer, on its input stream), trades at Earth, spawns a pirate
// carrier to start a fight and takes a fighter's cockpit there (its keys as commands), takes the party to another star
// and has the host load its quicksave.

#include "Coop/CoopSmoke.h"

#include "Coop/CoopPeer.h"
#include "Coop/CoopSeatsSmoke.h"
#include "Coop/CoopSettings.h"
#include "Camera/SpaceCamera.h"
#include "Smoke/ScriptedDevice.h"
#include "UnitySpaceApp.h"
#include "UI/Hud.h"

#include "Combat/Battle.h"
#include "Combat/PilotCareer.h"
#include "Combat/War.h"
#include "Economy/Economy.h"
#include "Economy/Goods.h"
#include "Economy/Settlement.h"
#include "Embodiment/Embodiables.h"
#include "Embodiment/Embodiment.h"
#include "Embodiment/FighterSeat.h"
#include "Embodiment/ShipHelm.h"
#include "Embodiment/StationSeat.h"
#include "Fleet.h"
#include "Persistence/SaveGame.h"
#include "Ships.h"
#include "SimClock.h"
#include "Systems/Galaxy.h"
#include "Systems/Polities.h" // US-T47
#include "Systems/Statecraft.h"
#include "Systems/StrategicCommand.h"
#include "Target.h"
#include "UI/GalaxyMapScreen.h"
#include "World.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

#include <memory>

using namespace SpaceGod::Core;

namespace SpaceGod::Coop::CoopSmoke
{
	namespace
	{
		constexpr double TimeoutSeconds = 9 * 60;

		double Since()
		{
			static const double start = FPlatformTime::Seconds();
			return FPlatformTime::Seconds() - start;
		}

		std::unique_ptr<Smoke::ScriptedDevice> script;
		long long byeAt = -1;
		double byeSeconds = 0; // US-T47
		long long replayed = 0;
		int quitIn = -1;
		bool finished = false, hostSaved = false;
		cs::String warpBefore;
		long long fighterFrom = -1, travelFrom = -1, loadFrom = -1;
		cs::Ref<FighterSeat> fighter;
		bool fighterHeld = false; // US-T68
		int fighterRetakes = 0;
		cs::Ref<Faction> speaker; // US-T47
		cs::Ref<Ship> hailed;
		cs::String productionBefore;
		int objectivesBefore = 0, recordBefore = 0;
		double treasuryBefore = 0;
		UnitySpaceApp* lastApp = nullptr;
		cs::Ref<StarSystem> travelTo; // US-T64
		// US-T423: the hold rewind: the host's own key (held at the client's ask), and the frames the client held alone.
		bool hostHoldsRewind = false;
		int aloneFrames = 0, aloneActive = 0;
		// US-T424: the fight born for the birth hold. US-T1117: the fight going on before it, and the second born.
		cs::Ref<Battle> bornFight, firstFight, secondBorn;
		// US-T1116: the seated hold: the client in a fighter's cockpit (Fly this off a Sol carrier sent into a fresh fight), the
		// host at a helm in that fight. The host counts the client's let-go asks: after the two holds before it, a client in a
		// cockpit is its cue to take a helm.
		int holdsLetGo = 0;
		long long seatedHoldOverAt = -1;
		cs::Ref<Ship> seatedCarrier, hostHelm;
		cs::Ref<FighterSeat> seatedFighter;
		// US-T1139: the Fly-this fight: a skirmish with no carrier in it ("flyfight"), a Sol carrier the client holds the helm
		// of (so its crew launches nothing: no free fighter on its side), the host's Fly this (a launch), then the client's.
		// The host's steps go by what the frames show: the fight born, the client at the carrier's helm, the cockpits, the end.
		int flyFightId = -1, hostFly = 0;
		long long flyOverAt = -1;
		double flyScaleBefore = 0;
		cs::Ref<Battle> flyFight;
		cs::Ref<Ship> flyCarrier;

		// US-T64: a step that needs an earlier ask carried out waits for it to come back in a host frame. A client's ask
		// reaches the host while the host is as far ahead as the client's backlog, so it comes back only once the client
		// has replayed that far: on a client that replays more slowly than the host makes frames (the C++ client under
		// load, its backlog growing to hundreds of frames), a fixed number of frames is no answer. The script's frame
		// count stands still while it waits (as at 729 for the freighter's helm), so every later step keeps its place
		// after the one it follows; a wait gives up after MaxWait replayed frames and the step goes on (its check then
		// fails, with a warning naming the wait).
		constexpr int MaxWait = 3600;
		int waited = 0;
		long long waitingAt = -1;
		int mostBehind = 0; // the client's largest backlog, for the done line

		/// US-T64: where the camera is (the spawns are at it): a packaged client's went NaN on its first focus (Cs.h IsNaNFast).
		cs::String CameraText(UnitySpaceApp& app)
		{
			auto p = app.SpaceCamera->ScenePosition;
			auto f = app.SpaceCamera->FocusTarget;
			return cs::Cat("camera scene (", cs::Fmt(p.X, "G6"), ", ", cs::Fmt(p.Y, "G6"), ", ", cs::Fmt(p.Z, "G6"), ") ", Cameras::ToString(app.SpaceCamera->Mode), " on ",
				app.CoopTargetKey(f), ", selected ", app.CoopTargetKey(app.Selected));
		}

		/// True while the script waits at step `at` for `ready`: the step is held.
		bool Waits(long long at, bool ready, const char* what, CoopPeer& peer)
		{
			if (ready || replayed + 1 != at)
			{
				if (waitingAt == at && waited > 0)
					CoopPeer::Log(cs::Cat("smoke: step ", at, " waited ", waited, " frames for ", what, " (to frame ", peer.Frame(), ")"));
				if (waitingAt == at) { waitingAt = -1; waited = 0; }
				return false;
			}
			if (waitingAt != at) { waitingAt = at; waited = 0; }
			if (++waited <= MaxWait) return true;
			CoopPeer::Warn(cs::Cat("smoke: step ", at, " gave up waiting for ", what, " after ", MaxWait, " frames (frame ", peer.Frame(), ", backlog ", peer.Backlog(), ")"));
			waitingAt = -1;
			waited = 0;
			return false;
		}

		/// US-T1116: what this peer holds, for the seated hold's lines: the seat and the helm.
		cs::String HeldText(UnitySpaceApp& app)
		{
			auto seat = app.Seat();
			return cs::Cat(seat != nullptr ? seat->Name() : cs::String("no seat"), cs::Is<FighterSeat>(seat) ? " (a cockpit)" : "", ", the helm ",
				app.Piloted.Ship != nullptr ? cs::Cat(app.Piloted.Ship->Name, " (helm seat ", app.CoopHelmSeat(), ")") : cs::String("flown by nobody"));
		}

		/// US-T1116: the newest fight under way (the seated hold's, off Uranus) and the first Sol ship present in it; null if none.
		cs::Ref<BattleUnit> SeatedSolUnit(UnitySpaceApp& app, cs::Ref<Battle>& fight)
		{
			fight = nullptr;
			for (const auto& b : app.World()->War->Battles)
				if (b != nullptr && !b->Over && (fight == nullptr || b->Id > fight->Id)) fight = b;
			if (fight != nullptr)
				for (const auto& u : fight->Units)
					if (u->Kind == UnitKind::Ship && u->Present() && u->Ship != nullptr && u->Ship->Faction == app.World()->Sol) return u;
			return nullptr;
		}

		/// US-T1139: the Fly-this fight once "flyfight" has started it on this peer; null before.
		cs::Ref<Battle> FlyFight(UnitySpaceApp& app)
		{
			if (flyFight == nullptr && flyFightId >= 0)
				for (const auto& b : app.World()->War->Battles)
					if (b != nullptr && b->Id == flyFightId) flyFight = b;
			return flyFight;
		}

		/// US-T1139: the fighter's cockpit the host (or the client) holds, as every peer's seats have it; null if none.
		cs::Ref<FighterSeat> CockpitOf(UnitySpaceApp& app, bool host)
		{
			for (const auto& u : app.EmbodiedNow())
				if ((u.Player.Seat == 0) == host && !u.Helm)
					if (auto f = cs::As<FighterSeat>(u.Seat)) return f;
			return nullptr;
		}

		int FightersAloft(const cs::Ref<Battle>& fight)
		{
			int n = 0;
			if (fight != nullptr)
				for (const auto& u : fight->Units)
					if (u->Kind == UnitKind::Fighter && u->Present()) n++;
			return n;
		}

		const char* ScaleText(UnitySpaceApp& app) { return app.ScaleGoal > 0.5 ? "gameplay" : "realistic"; }

		/// US-T1139: both cockpits of the Fly-this fight, the same line on every peer.
		void FlySeats(UnitySpaceApp& app)
		{
			auto h = CockpitOf(app, true), c = CockpitOf(app, false);
			CoopPeer::Log(cs::Cat("smoke: fly this seats: host ", h != nullptr ? app.CoopSeatKey(h) : cs::String("none"), " client ",
				c != nullptr ? app.CoopSeatKey(c) : cs::String("none"), "; different fighters: ", h != nullptr && c != nullptr && h->Unit != c->Unit ? "True" : "False"));
		}

		/// US-T1139: the Fly-this fight's end as this peer has it: the winner, the career's tally and the newest debriefing (the
		/// same three lines on every peer), then this peer's own scale and whether its mission board opened on the debriefing.
		void FlyResult(UnitySpaceApp& app, const cs::Ref<Battle>& fight)
		{
			auto career = PilotCareer::Find(app.World());
			cs::String newest = career != nullptr && career->History.Count() > 0 ? career->History[career->History.Count() - 1]->Debriefing : cs::String();
			auto firstLine = newest.find('\n');
			CoopPeer::Log(cs::Cat("smoke: fly this fight: ", fight != nullptr ? cs::Cat(fight->Name, " #", fight->Id, " over: ", fight->Over ? "True" : "False", ", winner side ", fight->Winner) : cs::String("missing")));
			if (career == nullptr) CoopPeer::Log("smoke: fly this career: none");
			else CoopPeer::Log(cs::Cat("smoke: fly this career: ", PilotCareer::RankName(career->Rank), " \"", career->Callsign, "\", merit ", cs::Fmt(career->Merit, "0.###"),
				", sorties ", career->Sorties, " (", career->Victories, " won, ", career->Defeats, " lost), kills ", career->Kills, " + ", career->CraftKills,
				" craft, capitals ", career->CapitalsCrippled, ", missions ", career->MissionsWon, "/", career->MissionsWon + career->MissionsFailed,
				", history ", career->History.Count()));
			CoopPeer::Log(cs::Cat("smoke: fly this debriefing: ", Wire::Hex(Wire::Fnv1a64(newest)), " (", static_cast<int>(newest.size()), " chars) '",
				firstLine == cs::String::npos ? newest : newest.substr(0, firstLine), "'"));
			CoopPeer::Log(cs::Cat("smoke: fly this (", Role(), "): flies in ", ScaleText(app), " scale; debrief shown: ", app.ShowMissions ? "True" : "False",
				" (unread: ", career != nullptr && career->DebriefPending ? "True" : "False", "); holds ", HeldText(app)));
		}

		/// US-T1139: the host's part of the Fly-this fight, each step taken when the frames show what it follows.
		void HostFliesThis(CoopPeer& peer, UnitySpaceApp& app, const FrameRecord& rec)
		{
			auto fight = FlyFight(app);
			if (fight == nullptr) return;
			if (hostFly == 0)
			{
				CoopPeer::Log(cs::Cat("smoke: fly this: ", fight->Name, " is born; the host lets go of ", HeldText(app), " at frame ", peer.Frame()));
				app.PickCommand();
				hostFly = 1;
			}
			else if (hostFly == 1 && app.Seat() == nullptr && app.CoopHelmSeat() > 0 && app.Piloted.Ship != nullptr && app.Piloted.Ship->Battle == fight)
			{
				CoopPeer::Log(cs::Cat("smoke: fly this: the client holds the helm of ", app.Piloted.Ship->Name, " in ", fight->Name, ", ", FightersAloft(fight),
					" fighters aloft there; the host Flies this on it at frame ", peer.Frame()));
				app.FlyThis(Target::OfShip(app.Piloted.Ship));
				hostFly = 2;
			}
			else if (hostFly == 2 && CockpitOf(app, true) != nullptr)
			{
				auto mine = CockpitOf(app, true);
				CoopPeer::Log(cs::Cat("smoke: fly this: the host is in the cockpit of ", mine->Name(), " (key ", app.CoopSeatKey(mine), ") in ",
					mine->Battle != nullptr ? mine->Battle->Name : cs::String("no fight"), ", ", ScaleText(app), " scale, at frame ", peer.Frame()));
				hostFly = 3;
			}
			else if (hostFly == 3 && CockpitOf(app, true) != nullptr && CockpitOf(app, false) != nullptr)
			{
				FlySeats(app);
				hostFly = 4;
			}
			else if (hostFly < 5 && fight->Over)
			{
				flyOverAt = rec.Frame + 60; // the board opens on the debriefing with the HUD's next passes
				hostFly = 5;
			}
			else if (hostFly == 5 && rec.Frame >= flyOverAt)
			{
				FlyResult(app, fight);
				hostFly = 6;
			}
		}

		/// US-T1116: on the host, once the client sits in a fighter's cockpit after the two holds: the helm of a ship on the
		/// cockpit's side of that fight.
		void HostTakesHelm(CoopPeer& peer, UnitySpaceApp& app)
		{
			cs::Ref<FighterSeat> cockpit;
			for (const auto& u : app.EmbodiedNow())
				if (u.Player.Seat != 0 && !u.Helm)
					if (auto f = cs::As<FighterSeat>(u.Seat)) cockpit = f;
			if (cockpit == nullptr || cockpit->Battle == nullptr || cockpit->Unit == nullptr) return;
			for (const auto& u : cockpit->Battle->Units)
			{
				if (!u->Present() || u->Side != cockpit->Unit->Side || u->Ship == nullptr || u->Ship->Destroyed) continue;
				auto helm = Embodiables::HelmOf(app.World(), u->Ship);
				if (helm == nullptr || !helm->CanEmbody()) continue;
				hostHelm = u->Ship;
				CoopPeer::Log(cs::Cat("smoke: seated hold: the client is in the cockpit of ", cockpit->Name(), "; the host takes the helm of ", hostHelm->Name,
					" in ", cockpit->Battle->Name, " at frame ", peer.Frame()));
				app.PickSeat(helm);
				return;
			}
		}

		void Finish(const cs::String& why, CoopPeer& peer, UnitySpaceApp* app)
		{
			if (finished) return;
			finished = true;
			CoopPeer::Log(cs::Cat("smoke (", Role(), ") done: ", why, "; frame ", peer.Frame(), ", ",
				peer.IsHost() ? cs::Cat(peer.DigestMatches, " digest matches, ", peer.Desyncs, " desyncs") : cs::Cat(peer.ClockCorrections, " clock corrections, at most ", mostBehind, " frames behind the host"),
				app != nullptr ? cs::Cat(", ", app->CoopPilotFrames, " helm frames made here, ", peer.PilotSent, " helm inputs sent, ", app->CoopCockpitKeys, " cockpit keys, ",
					app->CoopActions, " actions, ", peer.Retakes, " seats kept through syncs, ", CoopSettings::Applied(), " settings taken") : cs::String(),
				", ", cs::Fmt(Since(), "F0"), " s; quitting"));
			if (GEngine)
				for (const FWorldContext& c : GEngine->GetWorldContexts())
					if (c.World() && c.World()->IsGameWorld())
					{
						GEngine->Exec(c.World(), TEXT("quit"));
						return;
					}
		}
	}

	const cs::String& Role()
	{
		static const cs::String role = []
		{
			Since(); // the clock starts with the process's first look at the run
			FString v;
			if (!FParse::Value(FCommandLine::Get(), TEXT("-SpaceGodCoopSmoke="), v)) return cs::String();
			return cs::String(TCHAR_TO_UTF8(*v.ToLower()));
		}();
		return role;
	}

	bool Active() { return !Role().empty(); }

	void FlyFightBorn(int battleId) { flyFightId = battleId; }

	bool HostHoldsRewind() { return hostHoldsRewind; }

	void SetHostHoldsRewind(bool down)
	{
		if (CoopSeatsSmoke::HostAsked(down)) return; // US-T1132
		if (down == hostHoldsRewind) return;
		hostHoldsRewind = down;
		if (!down) holdsLetGo++; // US-T1116
		CoopPeer::Log(cs::Cat("smoke: host ", down ? "holds" : "lets go of", " Shift+R (the client asked)"));
	}

	Smoke::ScriptedDevice* Script() { return script.get(); }

	void UseScript()
	{
		if (!script) script = std::make_unique<Smoke::ScriptedDevice>();
	}

	void HostFrame(CoopPeer& peer, UnitySpaceApp* app, const FrameRecord& rec)
	{
		if (Role() != "host" || finished) return;
		CoopSeatsSmoke::HostFrame(peer, app, rec); // US-T1132
		// The host's quicksave, early (the client asks for it to be loaded near the end).
		if (!hostSaved && app != nullptr && peer.DigestMatches >= 2)
		{
			hostSaved = true;
			bool saved = app->SaveTo(SaveSlots::Quick, "Quicksave");
			CoopPeer::Log(cs::Cat("smoke: host quicksaves at frame ", rec.Frame, ": ", saved ? "True" : "False"));
		}
		// US-T1116: the seated hold's helm, and what the host plays on with after it.
		if (app != nullptr && holdsLetGo >= 2 && hostHelm == nullptr) HostTakesHelm(peer, *app);
		if (app != nullptr && hostHelm != nullptr && holdsLetGo >= 3 && seatedHoldOverAt < 0) seatedHoldOverAt = rec.Frame + 30;
		if (app != nullptr && rec.Frame == seatedHoldOverAt)
			CoopPeer::Log(cs::Cat("smoke: seated hold: the host plays on with ", HeldText(*app), " at frame ", peer.Frame()));
		if (app != nullptr) HostFliesThis(peer, *app, rec); // US-T1139
		if (peer.AnyBye() && byeAt < 0) { byeAt = rec.Frame; byeSeconds = Since(); }
		// US-T47: and 5 s, so the client (30 of its own ticks, slower than the host's frames when catching up) quits first:
		// a client whose host has gone goes back to the start map, which is no end for the smoke.
		if (byeAt >= 0 && rec.Frame >= byeAt + 30 && Since() - byeSeconds >= 5) Finish("the client said bye", peer, app);
		else if (Since() > TimeoutSeconds) Finish("TIMEOUT", peer, app);
	}

	void ClientTick(CoopPeer& peer)
	{
		if (Role() != "client" || finished) return;
		if (quitIn > 0 && --quitIn == 0) Finish("said bye", peer, lastApp);
		else if (Since() > TimeoutSeconds) Finish("TIMEOUT", peer, lastApp);
	}

	void ClientFrame(CoopPeer& peer, UnitySpaceApp& app)
	{
		lastApp = &app;
		if (Role() != "client" || finished || !script) return;
		if (CoopSeatsSmoke::ClientFrame(peer, app)) return; // US-T1132
		if (peer.Backlog() > mostBehind) mostBehind = peer.Backlog();
		// The flying (from 730 on: W, X, F) waits until the spawned freighter's helm has come back in a host frame: the C++
		// client replays the host's backlog more slowly than the C# one, so the helm can still be in flight at 730, and X
		// (roll at the helm) would then open the news panel in command (InputState: X is also ToggleNews), which keeps the
		// cockpit's keys off later on. The C# run reaches the helm a frame before its X; the steps after are unchanged.
		if (replayed == 729 && app.Piloted.IsNone()) return;
		// US-T64: the other steps that follow an ask (see Waits): the selection (applied with the frames) before the camera
		// goes to it; the seat held before the resync that must keep it, and handed back before Earth is picked again; the freighter's helm handed back before the carrier; the carrier's helm held
		// before it goes to its crew; the fighter's cockpit held before its keys, and handed back before the trip; the
		// party arrived before the galaxy map's screens; the speaker carried before the orders given as it; the orders and
		// the gift carried before they are checked, and so before the load (whose sync would skip the frames that carry
		// them on this client).
		auto strategy = app.Galaxy->Polities->Command;
		bool bodySelected = Wire::StartsWith(app.CoopTargetKey(app.Selected), "b ");
		if (Waits(200, bodySelected, "the selection", peer)) return;
		if (Waits(480, app.Seat() != nullptr, "the station's seat", peer)) return;
		if (Waits(670, app.Seat() == nullptr, "the station's seat handed back", peer)) return;
		if (Waits(680, bodySelected, "the selection", peer)) return;
		if (Waits(1040, app.Piloted.IsNone(), "the freighter's helm handed back", peer)) return;
		if (Waits(1340, app.Piloted.Ship != nullptr, "the carrier's helm", peer)) return;
		// US-T68 (CoopSmoke.cs's US-T67): a fighter shot down under the client before its keys (a Shipping run: 44 frames
		// after the take) leaves no cockpit to wait for; the client takes another, a few times at most.
		if (fighter != nullptr && replayed < fighterFrom + 100)
		{
			if (cs::Is<FighterSeat>(app.Seat())) fighterHeld = true;
			else if (fighterHeld && fighterRetakes < 3)
			{
				CoopPeer::Log(cs::Cat("smoke: client lost the cockpit of ", fighter->Name(), " before its keys at frame ", peer.Frame(), "; takes another"));
				fighter = nullptr;
				fighterHeld = false;
				fighterRetakes++;
				fighterFrom = replayed + 1;
			}
		}
		if (fighter != nullptr && Waits(fighterFrom + 60, cs::Is<FighterSeat>(app.Seat()), "the fighter's cockpit", peer)) return;
		if (Waits(1760, app.Seat() == nullptr, "the fighter's cockpit handed back", peer)) return;
		if (Waits(2050, travelTo == nullptr || app.ActiveSystem == travelTo, "the party's trip", peer)) return;
		if (Waits(2080, speaker == nullptr || strategy->Player == speaker, "the speaker", peer)) return;
		if (speaker != nullptr && hailed != nullptr)
		{
			auto directives = strategy->Find(speaker);
			bool carried = directives != nullptr && directives->Production->Name != productionBefore && app.Galaxy->Polities->Statecraft->Record().Count() > recordBefore;
			if (Waits(2320, carried, "the orders and the gift", peer)) return;
		}
		// US-T423: the hold rewind waits for its fight to have been recorded a while, then for each hold to take.
		if (Waits(3100, app.HoldRewindRecordedS() >= 4.0, "the fight recorded for the hold rewind", peer)) return;
		if (Waits(3200, app.HoldRewindActive(), "the hold to start with every player holding", peer)) return;
		if (Waits(3330, !app.HoldRewindActive(), "the hold to end", peer)) return;
		// US-T424: the birth hold waits for the cooldown to let it start, then for it to end.
		if (Waits(3960, app.HoldRewindActive(), "the birth hold to start with every player holding", peer)) return;
		if (Waits(4160, !app.HoldRewindActive(), "the birth hold to end", peer)) return;
		// US-T1116: the seated hold waits for its fight, the carrier's helm in that fight, its hand-back, the cockpit (a free
		// fighter or a launch), the host's helm, the fight recorded a while, then for the hold to start and to end.
		cs::Ref<Battle> seatedFight;
		if (Waits(4230, SeatedSolUnit(app, seatedFight) != nullptr, "the fight off Uranus with a Sol ship in it", peer)) return;
		if (Waits(4300, app.Piloted.Ship != nullptr && app.Piloted.Ship->Battle != nullptr && app.Piloted.Ship->Battle == seatedFight,
			"the Sol carrier's helm in the fight", peer)) return;
		if (Waits(4330, app.Piloted.IsNone(), "the carrier's helm handed back", peer)) return;
		if (Waits(4460, cs::Is<FighterSeat>(app.Seat()), "the fighter's cockpit (Fly this)", peer)) return;
		if (Waits(4520, app.CoopHelmSeat() == 0, "the host at a helm in the fight", peer)) return;
		if (Waits(4700, app.HoldRewindRecordedS() >= 4.0 && app.HoldRewindCanStart(), "the fight recorded for the seated hold and the cooldown out", peer)) return;
		if (Waits(4710, app.HoldRewindActive(), "the seated hold to start with every player holding", peer)) return;
		if (Waits(4870, !app.HoldRewindActive(), "the seated hold to end", peer)) return;
		// US-T1139: the Fly-this fight waits for the cockpit handed back, the fight born, the carrier's helm in it, the host's
		// cockpit (a launch), the helm handed back, the client's own cockpit, the fight's end and the way back to command.
		auto flying = FlyFight(app);
		if (Waits(4950, app.Seat() == nullptr && app.Piloted.IsNone(), "the cockpit handed back before the Fly-this fight", peer)) return;
		if (Waits(4980, flying != nullptr, "the Fly-this fight", peer)) return;
		if (Waits(5040, app.Piloted.Ship != nullptr && app.Piloted.Ship->Battle != nullptr && app.Piloted.Ship->Battle == flying,
			"the Sol carrier's helm in the Fly-this fight", peer)) return;
		if (Waits(5100, CockpitOf(app, true) != nullptr, "the host in a fighter's cockpit (Fly this)", peer)) return;
		if (Waits(5130, app.Piloted.IsNone(), "the carrier's helm handed back", peer)) return;
		if (Waits(5190, cs::Is<FighterSeat>(app.Seat()), "the client's cockpit (Fly this)", peer)) return;
		if (Waits(5330, flying == nullptr || flying->Over, "the Fly-this fight's end", peer)) return;
		if (Waits(5460, app.Seat() == nullptr && app.Piloted.IsNone(), "the client back at command after its debrief", peer)) return;
		long long n = ++replayed;
		if (n > 3100 && n <= 3190)
		{
			aloneFrames++;
			if (app.HoldRewindActive()) aloneActive++;
		}
		// The stick at the helm: throttle up, the mouse swinging the nose, a roll.
		if (n >= 740 && n < 800) script->mouseDelta = Vector2(4.0f, 2.0f);
		switch (n)
		{
			case 30:
				warpBefore = app.Clock->Warp().Label;
				script->Tap(Input::Key::Period);
				CoopPeer::Log(cs::Cat("smoke: client presses '.' (time warp up) at frame ", peer.Frame(), ", warp ", warpBefore));
				break;
			case 180:
				script->Tap(Input::Key::Digit3);
				CoopPeer::Log(cs::Cat("smoke: client presses '3' (select) at frame ", peer.Frame()));
				break;
			case 200:
				app.FocusSelected();
				break;
			case 300:
				CoopPeer::Log(cs::Cat("smoke: client's warp ", warpBefore, " -> ", app.Clock->Warp().Label, " (the host's clock) at frame ", peer.Frame()));
				break;
			case 330:
			{
				auto me = peer.Players[peer.LocalSeat()];
				CoopPeer::Log(cs::Cat("smoke: client selected ", app.CoopTargetName(app.CoopTargetKey(app.Selected)), "; the host's roster has it as '",
					me != nullptr ? me->Selection : cs::String(), "'"));
				break;
			}
			case 360:
			{
				auto stations = Embodiables::StationsIn(app.World());
				cs::Ref<IEmbodiable> seat = stations.Count() > 0 ? cs::Ref<IEmbodiable>(stations[0]) : nullptr;
				if (seat == nullptr)
					for (const auto& b : app.World()->War->Battles)
					{
						for (const auto& s : Embodiables::SeatsIn(app.World(), b))
							if (!cs::Is<ShipHelm>(s)) { seat = s; break; }
						if (seat != nullptr) break;
					}
				if (seat == nullptr)
				{
					CoopPeer::Warn(cs::Cat("smoke: no seat to take in ", app.ActiveSystem->Name));
					break;
				}
				CoopPeer::Log(cs::Cat("smoke: client picks seat '", seat->Name(), "' (key ", app.CoopSeatKey(seat), ") at frame ", peer.Frame()));
				app.PickSeat(seat);
				break;
			}
			case 480:
			{
				auto held = app.Seat();
				CoopPeer::Log(cs::Cat("smoke: client holds ", held != nullptr ? held->Name() : cs::String("nothing"), " and asks for a resync at frame ", peer.Frame(),
					" (a deliberate one: the seat must be kept)"));
				peer.RequestResync("a deliberate resync (smoke)");
				break;
			}
			case 600:
			{
				auto held = app.Seat();
				CoopPeer::Log(cs::Cat("smoke: after the resync the client holds ", held != nullptr ? held->Name() : cs::String("nothing"), " at frame ", peer.Frame(),
					", warp ", app.Clock->Warp().Label));
				break;
			}
			case 640:
				script->Tap(Input::Key::P); // back to command: the seat goes back to its AI (a release command)
				break;
			case 670:
				script->Tap(Input::Key::Digit3); // Earth again, and the camera on it (the spawns below are at the camera)
				break;
			case 680:
				app.FocusSelected();
				break;
			case 700:
				CoopPeer::Log(cs::Cat("smoke: client spawns a freighter at its camera (the spawn grid's call) at frame ", peer.Frame(), "; ", CameraText(app)));
				app.SpawnShip(ShipClass::Freighter, false);
				break;
			case 730:
				CoopPeer::Log(cs::Cat("smoke: client at the helm of ", app.Piloted.Ship != nullptr ? app.Piloted.Ship->Name : cs::String("nothing"), " (helm seat ",
					app.CoopHelmSeat(), ") at frame ", peer.Frame(), "; flies it"));
				script->Hold(Input::Key::W);
				break;
			// US-T445: the roll is Ctrl+D now (Z/X freed).
			case 760: script->Hold(Input::Key::LeftCtrl); script->Hold(Input::Key::D); break;
			case 780: script->Release(Input::Key::D); script->Release(Input::Key::LeftCtrl); break;
			case 820:
				script->Tap(Input::Key::F); // flight assist off, in the pilot loop on every peer
				break;
			case 900:
				script->Release(Input::Key::W);
				CoopPeer::Log(cs::Cat("smoke: client's helm at frame ", peer.Frame(), ": ", cs::Fmt(app.PilotSpeedKmS(), "0.000"), " km/s, flight assist ",
					app.PilotFlightAssist() ? "on" : "off"));
				break;
			case 920:
			{
				cs::Ref<Settlement> market;
				for (const auto& s : app.Economy()->Settlements)
					if (s->Discovered() && app.CanTradeNow(s)) { market = s; break; }
				if (market == nullptr)
				{
					CoopPeer::Warn(cs::Cat("smoke: no market in reach of the helm at frame ", peer.Frame()));
					break;
				}
				Good good = Good::Water;
				for (int g = 0; g < GoodInfo::Count; g++)
					if (market->Stock[g] > 50) { good = static_cast<Good>(g); break; }
				CoopPeer::Log(cs::Cat("smoke: client buys 1 crate of ", GoodInfo::Of(good)->Name, " at ", market->Name, " (the market board's Buy) at frame ", peer.Frame()));
				app.CoopHud()->CoopSmokeBuy(market, good);
				break;
			}
			case 1000:
				CoopPeer::Log(cs::Cat("smoke: client's hold: ", app.Piloted.Ship != nullptr ? app.Piloted.Ship->Cargo : cs::String("?"), "; releases the helm at frame ", peer.Frame()));
				script->Tap(Input::Key::P);
				break;
			case 1040:
				CoopPeer::Log(cs::Cat("smoke: client spawns a pirate carrier at its camera to start a fight at frame ", peer.Frame()));
				app.SpawnShip(ShipClass::Carrier, true);
				break;
			case 1340:
			{
				// Its crew takes it back (a carrier's AI launches its squadrons in a fight); the cockpits are then there to take.
				auto carrier = app.Piloted.Ship;
				CoopPeer::Log(cs::Cat("smoke: client's carrier ", carrier != nullptr ? carrier->Name : cs::String("?"), " is ",
					carrier != nullptr && carrier->Battle != nullptr ? cs::Cat("in ", carrier->Battle->Name) : cs::String("in no fight"), "; ",
					app.World()->War->Battles.Count(), " battles in ", app.ActiveSystem->Name, "; hands the helm to its crew at frame ", peer.Frame()));
				script->Tap(Input::Key::P);
				fighterFrom = n + 20;
				break;
			}
			case 1700:
				if (fighter == nullptr) CoopPeer::Warn(cs::Cat("smoke: no fighter aloft to take by frame ", peer.Frame()));
				script->Tap(Input::Key::P);
				break;
			case 1760:
			{
				cs::Ref<StarSystem> to;
				for (const auto& s : app.Galaxy->Systems)
					if (s != app.ActiveSystem && !s->IsVoidBase) { to = s; break; }
				CoopPeer::Log(cs::Cat("smoke: client asks for the party's trip to ", to != nullptr ? to->Name : cs::String(), " at frame ", peer.Frame(), " (from ",
					app.ActiveSystem->Name, ")"));
				if (to != nullptr) app.TravelTo(to);
				travelFrom = n;
				travelTo = to;
				break;
			}
			// US-T47: the galaxy map's strategy and envoy screens and a hail (F12), from the client.
			case 2050:
			{
				cs::Ref<Ship> other;
				for (const auto& s : app.World()->Fleet->Ships())
					if (!s->Destroyed && Statecraft::Party(s->Faction)) { other = s; break; }
				speaker = nullptr;
				for (const auto& f : app.Galaxy->Polities->Factions())
					if (Statecraft::Party(f) && (other == nullptr || f != other->Faction)) { speaker = f; break; }
				hailed = other;
				CoopPeer::Log(cs::Cat("smoke: client speaks for the ", speaker != nullptr ? speaker->Name : cs::String(), " (the COMMAND panel's arrows) at frame ", peer.Frame()));
				if (speaker != nullptr) app.CoopHud()->CoopMap()->CoopSmokeSpeak(speaker);
				break;
			}
			case 2080:
			{
				if (speaker == nullptr) break;
				auto d = app.Galaxy->Polities->Command->Find(speaker);
				productionBefore = d != nullptr ? d->Production->Name : ProductionFocus::Balanced()->Name;
				CoopPeer::Log(cs::Cat("smoke: client clicks Production (", productionBefore, ") at frame ", peer.Frame()));
				app.CoopHud()->CoopMap()->CoopSmokeProduction();
				break;
			}
			case 2110:
				if (speaker == nullptr) break;
				objectivesBefore = app.Galaxy->Polities->Command->ObjectiveCount();
				CoopPeer::Log(cs::Cat("smoke: client orders the ", speaker->Name, "'s navy to EXPLORE ", app.ActiveSystem->Name, " at frame ", peer.Frame()));
				app.CoopHud()->CoopMap()->CoopSmokeExplore(app.ActiveSystem);
				break;
			case 2160:
				if (hailed == nullptr)
				{
					CoopPeer::Warn(cs::Cat("smoke: no ship of a state to hail in ", app.ActiveSystem->Name));
					break;
				}
				app.Select(Target::OfShip(hailed));
				break;
			case 2170:
				if (hailed == nullptr) break;
				CoopPeer::Log(cs::Cat("smoke: client selects ", hailed->Name, " (", hailed->Faction->Name, ") and presses F12 (hail) at frame ", peer.Frame()));
				script->Tap(Input::Key::F12);
				break;
			case 2240:
				if (hailed == nullptr || speaker == nullptr) break;
				recordBefore = app.Galaxy->Polities->Statecraft->Record().Count();
				treasuryBefore = hailed->Faction->Treasury;
				CoopPeer::Log(cs::Cat("smoke: client sends the ", hailed->Faction->Name, " a gift (the envoy screen's button) at frame ", peer.Frame(), "; envoy open: ",
					app.ShowGalaxyMap ? "True" : "False"));
				app.CoopHud()->CoopMap()->CoopSmokeGift(hailed->Faction);
				break;
			case 2320:
			{
				if (speaker == nullptr || hailed == nullptr) break;
				const auto& command = app.Galaxy->Polities->Command;
				auto d = command->Find(speaker);
				cs::String production = d != nullptr ? d->Production->Name : cs::String("-");
				int record = app.Galaxy->Polities->Statecraft->Record().Count();
				bool ok = command->Player == speaker && production != productionBefore && record > recordBefore;
				CoopPeer::Log(cs::Cat("smoke: statecraft at frame ", peer.Frame(), ": speaker ", command->Player != nullptr ? command->Player->Name : cs::String(), ", production ",
					productionBefore, " -> ", production, ", objectives ", objectivesBefore, " -> ", command->ObjectiveCount(), ", record ", recordBefore, " -> ", record,
					", the ", hailed->Faction->Name, "'s treasury ", cs::Fmt(treasuryBefore, "N0"), " -> ", cs::Fmt(hailed->Faction->Treasury, "N0"), "; carried out: ", ok ? "True" : "False"));
				app.ShowGalaxyMap = false;
				break;
			}
			case 2500:
				CoopPeer::Log(cs::Cat("smoke: client is in ", app.ActiveSystem->Name, " at frame ", peer.Frame(), "; asks the host to load its quicksave"));
				app.LoadFrom(SaveSlots::Quick);
				loadFrom = n;
				break;
			case 2800:
				CoopPeer::Log(cs::Cat("smoke: after the load the client is in ", app.ActiveSystem->Name, " at frame ", peer.Frame()));
				break;
			// US-T423: the hold rewind in co-op: a fight (started in the frames, on every peer), held by the client alone (no
			// rewind: it waits for every player), then by both (it plays on both), then let go (both play on from the same
			// resume point; the digests after it must still match).
			case 2820:
				CoopPeer::Log(cs::Cat("smoke: client starts a fight off Uranus for the hold rewind (an action in the frames) at frame ", peer.Frame()));
				peer.Submit(cs::Cat("x ", Wire::I(peer.LocalSeat()), " hrfight"));
				break;
			case 3100:
				CoopPeer::Log(cs::Cat("smoke: the fight has been recorded ", cs::Fmt(app.HoldRewindRecordedS(), "F1"), " s; client holds Shift+R alone at frame ", peer.Frame()));
				script->Hold(Input::Key::LeftShift);
				script->Hold(Input::Key::R);
				break;
			case 3190:
				CoopPeer::Log(cs::Cat("smoke: client held Shift+R alone for ", aloneFrames, " frames (to frame ", peer.Frame(), "): the rewind played on ", aloneActive,
					" of them; the readout: '", app.CoopHoldRewindWaiting(), "'; asks the host to hold it too"));
				peer.SmokeHostHold(true);
				break;
			case 3200:
				CoopPeer::Log(cs::Cat("smoke: every player holds: the rewind plays at frame ", peer.Frame(), ", ", cs::Fmt(app.HoldRewindBackS(), "F2"), " s back"));
				break;
			case 3320:
				CoopPeer::Log(cs::Cat("smoke: held 120 frames: the rewind is ", cs::Fmt(app.HoldRewindBackS(), "F2"), " s back at frame ", peer.Frame(), "; client and host let go"));
				script->Release(Input::Key::R);
				script->Release(Input::Key::LeftShift);
				peer.SmokeHostHold(false);
				break;
			case 3330:
				CoopPeer::Log(cs::Cat("smoke: the hold is over at frame ", peer.Frame(), ": playing on"));
				break;
			// US-T424: a fight born in the window, taken back in co-op. US-T1117: three fights. The first hold's fight goes on
			// (watched), a fresh one is born off Neptune in its place (the first kept), and a second off Saturn while the first
			// is kept; once the cooldown is out every player holds back past both starts: every peer takes both back, newest
			// first, at the same frame, watches the first again and plays on from before them (the digests after must match).
			case 3800:
				firstFight = nullptr;
				for (const auto& b : app.World()->War->Battles)
					if (b != nullptr && !b->Over && (firstFight == nullptr || b->Id > firstFight->Id)) firstFight = b;
				CoopPeer::Log(cs::Cat("smoke: client starts a fight off Neptune (born now, ", firstFight != nullptr ? firstFight->Name : cs::String("no fight"),
					" going on) at frame ", peer.Frame()));
				peer.Submit(cs::Cat("x ", Wire::I(peer.LocalSeat()), " hrborn"));
				bornFight = nullptr;
				break;
			case 3860:
				// The newest fight the war holds: the one born at 3800.
				for (const auto& b : app.World()->War->Battles)
					if (b != nullptr && (bornFight == nullptr || b->Id > bornFight->Id)) bornFight = b;
				CoopPeer::Log(cs::Cat("smoke: client starts a second fight off Saturn (born now, ", bornFight != nullptr ? bornFight->Name : cs::String("no fight"),
					" watched, ", firstFight != nullptr ? firstFight->Name : cs::String("no fight"), " kept) at frame ", peer.Frame()));
				peer.Submit(cs::Cat("x ", Wire::I(peer.LocalSeat()), " hrborn Saturn"));
				secondBorn = nullptr;
				break;
			case 3950:
			{
				// The newest fight the war holds: the one born at 3860.
				for (const auto& b : app.World()->War->Battles)
					if (b != nullptr && b != bornFight && (secondBorn == nullptr || b->Id > secondBorn->Id)) secondBorn = b;
				CoopPeer::Log(cs::Cat("smoke: the born fights are ", bornFight != nullptr ? bornFight->Name : cs::String("missing"), " and ",
					secondBorn != nullptr ? secondBorn->Name : cs::String("missing"), "; client and host hold Shift+R at frame ", peer.Frame()));
				script->Hold(Input::Key::LeftShift);
				script->Hold(Input::Key::R);
				peer.SmokeHostHold(true);
				break;
			}
			case 4150:
				CoopPeer::Log(cs::Cat("smoke: held 200 frames: the rewind is ", cs::Fmt(app.HoldRewindBackS(), "F2"), " s back at frame ", peer.Frame(), "; client and host let go"));
				script->Release(Input::Key::R);
				script->Release(Input::Key::LeftShift);
				peer.SmokeHostHold(false);
				break;
			case 4170:
			{
				const auto& battles = app.World()->War->Battles;
				CoopPeer::Log(cs::Cat("smoke: after the birth hold the war holds the born fights: ",
					(bornFight != nullptr && battles.Contains(bornFight)) || (secondBorn != nullptr && battles.Contains(secondBorn)) ? "True" : "False",
					" (", bornFight != nullptr ? bornFight->Name : cs::String("missing"), ", ", secondBorn != nullptr ? secondBorn->Name : cs::String("missing"),
					"), the first fight: ", firstFight != nullptr && battles.Contains(firstFight) ? "True" : "False", " at frame ", peer.Frame()));
				break;
			}
			case 4180:
				// The first fight off the war (as before the birth hold), so the seated hold's fight is the only one off Uranus.
				CoopPeer::Log(cs::Cat("smoke: client takes the first fight off for the seated hold at frame ", peer.Frame()));
				peer.Submit(cs::Cat("x ", Wire::I(peer.LocalSeat()), " hrdrop"));
				break;
			// US-T1116: a hold rewind while seated in a shared fight. A fresh fight off Uranus (in the frames, watched on every
			// peer), a Sol carrier sent into it beside a Sol ship there, its helm handed to its crew, then "Fly this" on it (the
			// god view's action: a free fighter of its side, else a launch, "flylaunch" in the frames); the host takes a helm in
			// the fight; after 4 s of it both hold Shift+R, let go, and each says what it plays on with.
			case 4200:
				CoopPeer::Log(cs::Cat("smoke: client starts a fight off Uranus for the seated hold at frame ", peer.Frame()));
				peer.Submit(cs::Cat("x ", Wire::I(peer.LocalSeat()), " hrfight"));
				break;
			case 4230:
			{
				cs::Ref<Battle> fight;
				auto sol = SeatedSolUnit(app, fight);
				CoopPeer::Log(cs::Cat("smoke: seated hold: the fight is ", fight != nullptr ? fight->Name : cs::String("missing"), "; client looks at ",
					sol != nullptr ? sol->Ship->Name : cs::String("nothing"), " at frame ", peer.Frame()));
				if (sol != nullptr) app.Select(Target::OfShip(sol->Ship));
				break;
			}
			case 4240:
				app.FocusSelected();
				break;
			case 4270:
			{
				// The carrier is put where the fight is, beside a Sol ship in it (the camera's spot, as a spawn key's, is the
				// chase camera's, too far off for the fight to take a hull flown from there): at the helm it joins the fight.
				cs::Ref<Battle> fight;
				auto sol = SeatedSolUnit(app, fight);
				if (sol == nullptr)
				{
					CoopPeer::Warn(cs::Cat("smoke: seated hold: no Sol ship in a fight to send the carrier to at frame ", peer.Frame()));
					break;
				}
				auto at = fight->Anchor + sol->Pos + DVec3(0, 0, 20);
				CoopPeer::Log(cs::Cat("smoke: seated hold: client spawns a Sol carrier beside ", sol->Ship->Name, " in ", fight->Name, " at frame ", peer.Frame()));
				peer.Submit(cs::Cat("x ", Wire::I(peer.LocalSeat()), " spawn ", static_cast<int>(ShipClass::Carrier), " 0 ", Wire::I(fight->Body), " ",
					Wire::D(at.X), " ", Wire::D(at.Y), " ", Wire::D(at.Z), " ", Wire::D(sol->Forward.X), " ", Wire::D(sol->Forward.Y), " ", Wire::D(sol->Forward.Z)));
				break;
			}
			case 4300:
				seatedCarrier = app.Piloted.Ship;
				CoopPeer::Log(cs::Cat("smoke: seated hold: client's carrier ", seatedCarrier != nullptr ? seatedCarrier->Name : cs::String("nothing"), " is ",
					seatedCarrier != nullptr && seatedCarrier->Battle != nullptr ? cs::Cat("in ", seatedCarrier->Battle->Name) : cs::String("in no fight"), "; hands the helm to its crew at frame ", peer.Frame()));
				script->Tap(Input::Key::P);
				break;
			case 4400:
				CoopPeer::Log(cs::Cat("smoke: seated hold: client Flies this on ", seatedCarrier != nullptr ? seatedCarrier->Name : cs::String("nothing"), " (",
					seatedCarrier != nullptr && seatedCarrier->Battle != nullptr ? cs::Cat("in ", seatedCarrier->Battle->Name) : cs::String("in no fight"), ") at frame ", peer.Frame()));
				if (seatedCarrier != nullptr) app.FlyThis(Target::OfShip(seatedCarrier));
				break;
			case 4460:
				seatedFighter = cs::As<FighterSeat>(app.Seat());
				if (seatedFighter == nullptr) CoopPeer::Log(cs::Cat("smoke: seated hold: client in no fighter's cockpit at frame ", peer.Frame()));
				else CoopPeer::Log(cs::Cat("smoke: seated hold: client in the cockpit of ", seatedFighter->Name(), " (key ", app.CoopSeatKey(seatedFighter), ") in ",
					seatedFighter->Battle != nullptr ? seatedFighter->Battle->Name : cs::String("no fight"), " at frame ", peer.Frame()));
				break;
			case 4700:
				CoopPeer::Log(cs::Cat("smoke: seated hold: the fight has been recorded ", cs::Fmt(app.HoldRewindRecordedS(), "F1"), " s; the client's fighter lost: ",
					seatedFighter != nullptr && seatedFighter->Unit != nullptr && seatedFighter->Unit->Dead ? "True" : "False", "; client holds ", HeldText(app),
					"; client and host hold Shift+R at frame ", peer.Frame()));
				script->Hold(Input::Key::LeftShift);
				script->Hold(Input::Key::R);
				peer.SmokeHostHold(true);
				break;
			case 4860:
				CoopPeer::Log(cs::Cat("smoke: seated hold: held 150 frames: the rewind is ", cs::Fmt(app.HoldRewindBackS(), "F2"), " s back at frame ", peer.Frame(),
					"; client and host let go"));
				script->Release(Input::Key::R);
				script->Release(Input::Key::LeftShift);
				peer.SmokeHostHold(false);
				break;
			case 4900:
				CoopPeer::Log(cs::Cat("smoke: seated hold: the client plays on with ", HeldText(app), " at frame ", peer.Frame()));
				break;
			// US-T1139: the shared Fly-this fight. A skirmish with no carrier in it, started in the frames; a Sol carrier sent into
			// it with the client at its helm (its crew launches nothing meanwhile: its side has no free fighter); the host Flies
			// this on it (a launch, "flylaunch"), the client hands the helm back and Flies this too (another fighter); the client
			// switches scale (G) mid-fight; the fight is ended in the frames ("flyend"); both say who won, the career's tally and
			// the newest debriefing; the client closes its debrief and is back at command.
			case 4920:
				CoopPeer::Log(cs::Cat("smoke: fly this: client lets go of ", HeldText(app), " at frame ", peer.Frame()));
				script->Tap(Input::Key::P);
				break;
			case 4950:
				CoopPeer::Log(cs::Cat("smoke: fly this: client starts a fight off Pluto with no carrier in it at frame ", peer.Frame()));
				peer.Submit(cs::Cat("x ", Wire::I(peer.LocalSeat()), " flyfight"));
				break;
			case 4980:
			{
				cs::Ref<Battle> fight;
				auto sol = SeatedSolUnit(app, fight);
				CoopPeer::Log(cs::Cat("smoke: fly this: the fight is ", flying != nullptr ? flying->Name : cs::String("missing"), "; client looks at ",
					sol != nullptr && fight == flying ? sol->Ship->Name : cs::String("nothing"), " at frame ", peer.Frame()));
				if (sol != nullptr && fight == flying) app.Select(Target::OfShip(sol->Ship));
				break;
			}
			case 4990:
				app.FocusSelected();
				break;
			case 5010:
			{
				cs::Ref<Battle> fight;
				auto sol = SeatedSolUnit(app, fight);
				if (sol == nullptr || fight != flying)
				{
					CoopPeer::Warn(cs::Cat("smoke: fly this: no Sol ship in the fight to send the carrier to at frame ", peer.Frame()));
					break;
				}
				auto at = fight->Anchor + sol->Pos + DVec3(0, 0, 20);
				CoopPeer::Log(cs::Cat("smoke: fly this: client spawns a Sol carrier beside ", sol->Ship->Name, " in ", fight->Name, " at frame ", peer.Frame()));
				peer.Submit(cs::Cat("x ", Wire::I(peer.LocalSeat()), " spawn ", static_cast<int>(ShipClass::Carrier), " 0 ", Wire::I(fight->Body), " ",
					Wire::D(at.X), " ", Wire::D(at.Y), " ", Wire::D(at.Z), " ", Wire::D(sol->Forward.X), " ", Wire::D(sol->Forward.Y), " ", Wire::D(sol->Forward.Z)));
				break;
			}
			case 5040:
				flyCarrier = app.Piloted.Ship;
				CoopPeer::Log(cs::Cat("smoke: fly this: client holds the helm of ", flyCarrier != nullptr ? flyCarrier->Name : cs::String("nothing"), " (",
					flyCarrier != nullptr && flyCarrier->Battle != nullptr ? cs::Cat("in ", flyCarrier->Battle->Name) : cs::String("in no fight"), "), ",
					FightersAloft(flying), " fighters aloft there, at frame ", peer.Frame()));
				break;
			case 5100:
			{
				auto theirs = CockpitOf(app, true);
				CoopPeer::Log(cs::Cat("smoke: fly this: the host is in ", theirs != nullptr ? theirs->Name() : cs::String("no cockpit"),
					"; client hands the carrier's helm to its crew at frame ", peer.Frame()));
				script->Tap(Input::Key::P);
				break;
			}
			case 5130:
				CoopPeer::Log(cs::Cat("smoke: fly this: client Flies this on ", flyCarrier != nullptr ? flyCarrier->Name : cs::String("nothing"), " (",
					flyCarrier != nullptr && flyCarrier->Battle != nullptr ? cs::Cat("in ", flyCarrier->Battle->Name) : cs::String("in no fight"), ") at frame ", peer.Frame()));
				if (flyCarrier != nullptr) app.FlyThis(Target::OfShip(flyCarrier));
				break;
			case 5190:
			{
				auto mine = cs::As<FighterSeat>(app.Seat());
				CoopPeer::Log(cs::Cat("smoke: fly this: client is in ", mine != nullptr ? cs::Cat("the cockpit of ", mine->Name(), " (key ", app.CoopSeatKey(mine), ")") : cs::String("no cockpit"),
					", ", ScaleText(app), " scale, at frame ", peer.Frame()));
				FlySeats(app);
				break;
			}
			case 5200:
				flyScaleBefore = app.ScaleGoal;
				script->Tap(Input::Key::G);
				break;
			case 5230:
			{
				bool byKey = app.ScaleGoal != flyScaleBefore;
				if (!byKey) app.ToggleScale(); // the key did nothing in the seat: the same switch, called
				CoopPeer::Log(cs::Cat("smoke: fly this: client switches scale mid-fight (G", byKey ? "" : ", not taken in the seat: ToggleScale called", ") to ",
					ScaleText(app), " at frame ", peer.Frame()));
				break;
			}
			case 5300:
				CoopPeer::Log(cs::Cat("smoke: fly this: client ends the fight (an action in the frames) at frame ", peer.Frame(), "; holds ", HeldText(app)));
				peer.Submit(cs::Cat("x ", Wire::I(peer.LocalSeat()), " flyend"));
				break;
			case 5390:
				FlyResult(app, flying);
				break;
			case 5400:
				if (app.ShowMissions)
				{
					CoopPeer::Log(cs::Cat("smoke: fly this: client closes its debrief (Back to command) at frame ", peer.Frame()));
					app.ShowMissions = false;
				}
				else
				{
					CoopPeer::Log(cs::Cat("smoke: fly this: client has no debrief open to close at frame ", peer.Frame(), "; presses P"));
					script->Tap(Input::Key::P);
				}
				break;
			case 5460:
				CoopPeer::Log(cs::Cat("smoke: fly this: client closed its debrief and is back at command: ", app.Seat() == nullptr && app.Piloted.IsNone() ? "True" : "False",
					" (holds ", HeldText(app), ") at frame ", peer.Frame()));
				break;
			case ClientFrames:
				peer.SayBye();
				quitIn = 30;
				break;
			default:
				break;
		}
		// The fight: once a fighter is aloft, take its cockpit, then its keys (power to weapons, flight assist, a flare).
		if (fighterFrom >= 0 && n >= fighterFrom && fighter == nullptr && n % 20 == 0)
		{
			for (const auto& b : app.World()->War->Battles)
			{
				for (const auto& s : Embodiables::SeatsIn(app.World(), b))
					if (auto f = cs::As<FighterSeat>(s)) { fighter = f; break; }
				if (fighter != nullptr) break;
			}
			if (fighter != nullptr)
			{
				CoopPeer::Log(cs::Cat("smoke: client takes the cockpit of ", fighter->Name(), " (key ", app.CoopSeatKey(fighter), ") at frame ", peer.Frame()));
				app.PickSeat(fighter); // hands the carrier's helm back first (a release), then the take
				fighterFrom = n;
			}
		}
		else if (fighter != nullptr && n == fighterFrom + 60)
		{
			auto held = app.Seat();
			CoopPeer::Log(cs::Cat("smoke: client in ", held != nullptr ? held->Name() : cs::String("nothing"), " presses 7 (power to weapons) at frame ", peer.Frame()));
			script->Tap(Input::Key::Digit7);
		}
		else if (fighter != nullptr && n == fighterFrom + 80) script->Tap(Input::Key::F);
		// US-T445: a mine is Ctrl+M now.
		else if (fighter != nullptr && n == fighterFrom + 100) script->Hold(Input::Key::LeftCtrl);
		else if (fighter != nullptr && n == fighterFrom + 101) script->Tap(Input::Key::M);
		else if (fighter != nullptr && n == fighterFrom + 103) script->Release(Input::Key::LeftCtrl);
	}
}
