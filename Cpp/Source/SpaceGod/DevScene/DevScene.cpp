// US-T1186: the Developer Scene (DevScene.h). A stage is staged the way the game itself makes the thing: hulls spawned into the
// fleet, a real Battle holding them with the clock paused, its effects raised by Battle::Emit (so the drawing, the light and the
// sound are the game's own), projectiles carried along by hand, a kill through the wreck the war would leave.
#include "DevScene/DevScene.h"

#include "DevScene/DevCatalog.h"

#include "UnitySpaceApp.h"

#include "Camera/SpaceCamera.h"
#include "GameLaunch.h"
#include "Input/InputDevice.h"
#include "SimClock.h"
#include "SpaceGodLog.h"
#include "Target.h"
#include "Tour/ShowcaseTour.h"
#include "UI/CheatMenu.h"
#include "UI/Hud.h"
#include "UnitySpaceAppActor.h"
#include "Views/GateView.h"
#include "Views/StructureViews.h"
#include "Views/WorldFx.h"

#include "Astro.h"
#include "BodyCatalog.h"
#include "BodyDefinition.h"
#include "Combat/Battle.h"
#include "Combat/CombatSpecs.h"
#include "Combat/CombatState.h"
#include "Combat/War.h"
#include "Combat/Wreck.h"
#include "Ephemeris.h"
#include "Fleet.h"
#include "Infrastructure/Infrastructure.h"
#include "ScaleModel.h"
#include "Ships.h"
#include "Systems/Galaxy.h"
#include "Systems/JumpGate.h"
#include "World.h"

#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMisc.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

#include <algorithm>
#include <vector>

using namespace SpaceGod::Core;

namespace SpaceGod::DevScene
{
	using Input::InputDevice;
	using Input::Key;

	namespace
	{
		enum class Phase { Game, Settle, Play, Shot };

		struct Flying
		{
			cs::Ref<Missile> Round;
			cs::Ref<KineticRound> Slug;
			DVec3 To;
			double Left = 0;
			DevCue Cue;
			cs::Ref<BattleUnit> Victim;
		};

		struct Pending
		{
			double At = 0;
			DevCue Cue;
			int Index = 0;
			/// The strike a shot has already worked out, for its hit.
			bool Landing = false;
			DVec3 Where;
			cs::Ref<BattleUnit> Victim;
		};

		struct State
		{
			bool active = false;
			/// Started from the command line: Esc quits the game instead of going to the main menu.
			bool launched = false;
			FString wanted;
			UnitySpaceApp* app = nullptr;
			int index = 0;
			Phase phase = Phase::Game;
			double phaseReal = 0;
			int phaseFrames = 0;
			double t = 0;

			cs::Ref<Ship> subject, target, visitor;
			cs::Ref<Battle> battle;
			cs::Ref<BattleUnit> subjectUnit, targetUnit;
			cs::Ref<OrbitalStructure> station;
			const Tour::TourStop* stop = nullptr;
			DVec3 at;
			int places = 0, loops = 0, muzzle = 0;
			bool dirty = false, boosting = false;
			std::vector<Pending> queue;
			std::vector<Flying> flying;
			FString trouble;
			uint32 dice = 1;

			// The player's own look: on top of the stage's camera.
			double yaw = 0, pitch = 0, zoom = 1;
			DVec3 follow;
			double distance = 0;
			bool hasFollow = false;
			float speed = 1;
			bool frozen = false, list = false, caption = true;

			// Stills.
			bool shooting = false, quit = false;
			FString dir, file;
			std::vector<int> toShoot;
			size_t shootAt = 0;
			size_t shot = 0;
			int taken = 0, missed = 0;
		};

		State& S()
		{
			static State s;
			return s;
		}

		const DevAsset* Current()
		{
			const auto& all = DevCatalog::All();
			auto& s = S();
			return s.index >= 0 && s.index < static_cast<int>(all.size()) ? &all[s.index] : nullptr;
		}

		cs::String C(const FString& f) { return cs::String(TCHAR_TO_UTF8(*f)); }
		Vector3 V(DVec3 d) { return Vector3(static_cast<float>(d.X), static_cast<float>(d.Y), static_cast<float>(d.Z)); }

		/// The same scatter every time a stage plays, so a still taken again shows the same moment.
		double Dice()
		{
			auto& d = S().dice;
			d ^= d << 13;
			d ^= d >> 17;
			d ^= d << 5;
			return (d & 0xFFFFFF) / static_cast<double>(0x1000000);
		}
		double Dice(double a, double b) { return a + (b - a) * Dice(); }

		void SetLit(int v)
		{
			if (auto* lit = IConsoleManager::Get().FindConsoleVariable(TEXT("sg.ThrustersLit"))) lit->Set(v, ECVF_SetByCode);
		}

		template <typename E>
		struct Named
		{
			const TCHAR* Name;
			E Value;
		};

		template <typename E, size_t N>
		const E* Pick(const Named<E> (&table)[N], const FString& name)
		{
			for (const auto& n : table)
				if (name.Equals(n.Name, ESearchCase::IgnoreCase)) return &n.Value;
			return nullptr;
		}

		const Named<ShipClass> Hulls[] = {
			{ TEXT("Carrier"), ShipClass::Carrier }, { TEXT("Battleship"), ShipClass::Battleship }, { TEXT("Cruiser"), ShipClass::Cruiser },
			{ TEXT("Destroyer"), ShipClass::Destroyer }, { TEXT("Freighter"), ShipClass::Freighter }, { TEXT("Miner"), ShipClass::Miner },
			{ TEXT("Courier"), ShipClass::Courier }, { TEXT("Fighter"), ShipClass::Fighter }, { TEXT("Explorer"), ShipClass::Explorer },
			{ TEXT("Gunship"), ShipClass::Gunship }, { TEXT("OreTug"), ShipClass::OreTug }, { TEXT("Interceptor"), ShipClass::Interceptor },
			{ TEXT("Bomber"), ShipClass::Bomber }, { TEXT("LaneTender"), ShipClass::LaneTender }, { TEXT("GatePicket"), ShipClass::GatePicket },
			{ TEXT("CommandCruiser"), ShipClass::CommandCruiser }, { TEXT("Frigate"), ShipClass::Frigate }, { TEXT("Corvette"), ShipClass::Corvette },
			{ TEXT("Recon"), ShipClass::Recon }, { TEXT("AssaultShuttle"), ShipClass::AssaultShuttle }, { TEXT("GateBreaker"), ShipClass::GateBreaker },
			{ TEXT("CaptureTug"), ShipClass::CaptureTug },
		};

		struct StationKind
		{
			StructureKind Kind;
			double LengthKm;
		};
		const Named<StationKind> Stations[] = {
			{ TEXT("Shipyard"), { StructureKind::Shipyard, 3.0 } }, { TEXT("Factory"), { StructureKind::Factory, 2.0 } },
			{ TEXT("Habitat"), { StructureKind::Habitat, 4.0 } }, { TEXT("CrewedStation"), { StructureKind::CrewedStation, 0.2 } },
			{ TEXT("Telescope"), { StructureKind::Telescope, 0.05 } }, { TEXT("Probe"), { StructureKind::Probe, 0.02 } },
			{ TEXT("Depot"), { StructureKind::Depot, 1.0 } }, { TEXT("Relay"), { StructureKind::Relay, 0.4 } },
			{ TEXT("Gateway"), { StructureKind::Gateway, 1.0 } },
			{ TEXT("JWST"), { StructureKind::Telescope, 0.021 } }, { TEXT("Tiangong"), { StructureKind::CrewedStation, 0.055 } },
		};

		const Named<FxKind> Effects[] = {
			{ TEXT("Beam"), FxKind::Beam }, { TEXT("Railgun"), FxKind::Railgun }, { TEXT("PointDefense"), FxKind::PointDefense },
			{ TEXT("Guns"), FxKind::Guns }, { TEXT("TachyonLance"), FxKind::TachyonLance }, { TEXT("Phaser"), FxKind::Phaser },
			{ TEXT("Plasma"), FxKind::Plasma }, { TEXT("Vulcan"), FxKind::Vulcan }, { TEXT("FlakBurst"), FxKind::FlakBurst },
			{ TEXT("ShieldHit"), FxKind::ShieldHit }, { TEXT("Impact"), FxKind::Impact }, { TEXT("SubsystemDestroyed"), FxKind::SubsystemDestroyed },
			{ TEXT("SectionLost"), FxKind::SectionLost }, { TEXT("MissileKill"), FxKind::MissileKill }, { TEXT("Breach"), FxKind::Breach },
			{ TEXT("PodBounce"), FxKind::PodBounce }, { TEXT("Captured"), FxKind::Captured }, { TEXT("Latch"), FxKind::Latch },
			{ TEXT("Pulse"), FxKind::Pulse }, { TEXT("Hail"), FxKind::Hail }, { TEXT("MineBlast"), FxKind::MineBlast },
			{ TEXT("EmpBurst"), FxKind::EmpBurst }, { TEXT("Deployed"), FxKind::Deployed }, { TEXT("HiveSplit"), FxKind::HiveSplit },
			{ TEXT("FtlSpool"), FxKind::FtlSpool }, { TEXT("FtlAbort"), FxKind::FtlAbort }, { TEXT("FtlJump"), FxKind::FtlJump },
		};

		const Named<MissileKind> Rounds[] = {
			{ TEXT("Missile"), MissileKind::Missile }, { TEXT("Torpedo"), MissileKind::Torpedo }, { TEXT("Pod"), MissileKind::Pod },
			{ TEXT("Emp"), MissileKind::Emp }, { TEXT("Antimatter"), MissileKind::Antimatter }, { TEXT("Interceptor"), MissileKind::Interceptor },
			{ TEXT("Breacher"), MissileKind::Breacher }, { TEXT("Rocket"), MissileKind::Rocket }, { TEXT("Hive"), MissileKind::Hive },
			{ TEXT("HiveMicro"), MissileKind::HiveMicro },
		};

		cs::Ref<Faction> FactionOf(UnitySpaceApp& app, const FString& name)
		{
			auto w = app.World();
			cs::Ref<Faction> f;
			if (name.Equals(TEXT("RivalA"), ESearchCase::IgnoreCase)) f = w->RivalA;
			else if (name.Equals(TEXT("RivalB"), ESearchCase::IgnoreCase)) f = w->RivalB;
			else if (name.Equals(TEXT("Pirates"), ESearchCase::IgnoreCase)) f = w->Pirates;
			else if (name.Equals(TEXT("Independents"), ESearchCase::IgnoreCase)) f = w->Independents;
			else if (name.Equals(TEXT("Belt"), ESearchCase::IgnoreCase)) f = w->Belt;
			else if (name.Equals(TEXT("Reach"), ESearchCase::IgnoreCase)) f = w->Reach;
			return f != nullptr ? f : w->Sol;
		}

		cs::Ref<JumpGate> Gate(UnitySpaceApp& app)
		{
			return app.ActiveSystem != nullptr && app.ActiveSystem->Gates().Count() > 0 ? app.ActiveSystem->Gates()[0] : nullptr;
		}

		// ---------------------------------------------------------------- staging

		cs::Ref<Ship> Spawn(UnitySpaceApp& app, const FString& hull, const FString& faction, DVec3 offset, DVec3 forward)
		{
			auto& s = S();
			const ShipClass* cls = Pick(Hulls, hull);
			if (cls == nullptr)
			{
				s.trouble = FString::Printf(TEXT("no hull class '%s'"), *hull);
				return nullptr;
			}
			auto ship = app.Fleet()->SpawnAt(cs::Cat("Dev ", C(hull)), *cls, FactionOf(app, faction), app.Catalog()->Root()->Index, s.at + offset, forward, app.Clock->Jd);
			if (ship == nullptr) s.trouble = FString::Printf(TEXT("a %s would not spawn"), *hull);
			return ship;
		}

		void Strike(UnitySpaceApp& app)
		{
			// Everything the last stage put out goes: hulls retired without a wreck, the staged battle off the war's list.
			auto& s = S();
			for (auto* ship : { &s.subject, &s.target, &s.visitor })
			{
				if (*ship == nullptr) continue;
				if (auto wreck = app.World()->War->Wrecks->Of(*ship)) app.World()->War->Wrecks->Items.Remove(wreck);
				(*ship)->Battle = nullptr;
				(*ship)->Destroyed = true;
				*ship = nullptr;
			}
			if (s.battle != nullptr) app.World()->War->Battles.Remove(s.battle);
			s.battle = nullptr;
			s.subjectUnit = nullptr;
			s.targetUnit = nullptr;
			if (s.station != nullptr)
			{
				// Its view lives as long as the world does: off the books, and too small and far to be drawn.
				app.World()->Infrastructure->Structures.Remove(s.station);
				s.station->LengthKm = 1e-6;
				s.station->Orbit->Center = DVec3(0, 0, 60 * Astro::AuKm);
			}
			s.station = nullptr;
			s.flying.clear();
			s.queue.clear();
			s.boosting = false;
			s.dirty = false;
		}

		bool NeedsBattle(const DevStage& stage)
		{
			if (!stage.Target.IsEmpty()) return true;
			for (const auto& c : stage.Cues)
				if (Pick(Effects, c.Do) != nullptr || c.Do == TEXT("kill") || c.Do == TEXT("mine") || c.Do == TEXT("missile") || c.Do == TEXT("round")) return true;
			return false;
		}

		void SetStage(UnitySpaceApp& app)
		{
			auto& s = S();
			const DevAsset* asset = Current();
			Strike(app);
			s.trouble.Reset();
			s.stop = nullptr;
			if (asset == nullptr)
			{
				s.trouble = DevCatalog::Problem().IsEmpty() ? FString(TEXT("no such asset")) : DevCatalog::Problem();
				return;
			}
			const auto& stage = asset->Stage;
			app.SkyLeaveHelm();
			if (!app.SpaceCamera->FocusTarget.IsNone()) app.SpaceCamera->ExitFocus();
			SetLit(stage.Lit);

			if (stage.Kind == TEXT("tour"))
			{
				for (const auto& [chapter, stop] : Tour::TourRegistry::Flat())
					if (stop->Id == C(stage.Tour)) s.stop = stop;
				if (s.stop == nullptr) s.trouble = FString::Printf(TEXT("no showcase stop '%s'"), *stage.Tour);
				else if (s.stop->Setup)
				{
					app.Clock->SetPaused(false);
					const cs::String why = s.stop->Setup(app);
					if (!why.empty()) s.trouble = UTF8_TO_TCHAR(why.c_str());
				}
				return;
			}
			if (stage.Kind == TEXT("console"))
			{
				app.Clock->SetPaused(false);
				if (GEngine) GEngine->Exec(nullptr, *stage.Command);
				return;
			}

			app.Clock->SetPaused(true);
			// A fresh patch of empty space each time, far from the last one's leavings.
			// (a little way round the star, so the light always falls across the bow quarter; millions of km on, so the last smoke is out of sight at either scale).
			const double around = 3.6 + 0.012 * (++s.places % 24);
			s.at = DVec3(cs::Math::Cos(around), cs::Math::Sin(around), 0.04) * (1.36 * Astro::AuKm);
			const int root = app.Catalog()->Root()->Index;
			const double jd = app.Clock->Jd;

			if (stage.Kind == TEXT("station"))
			{
				const StationKind* kind = Pick(Stations, stage.Subject);
				if (kind == nullptr || app.World()->Infrastructure == nullptr || app.Structures == nullptr)
				{
					s.trouble = FString::Printf(TEXT("no station '%s'"), *stage.Subject);
					return;
				}
				auto orbit = cs::New<ParkingOrbit>();
				orbit->Body = root;
				orbit->RadiusKm = 0;
				orbit->Center = s.at;
				orbit->U = DVec3::UnitX;
				orbit->V = DVec3::UnitY;
				orbit->EpochJd = jd;
				orbit->Fixed = true;
				auto st = cs::New<OrbitalStructure>();
				// US-T1250: these two are told apart by name.
				st->Name = stage.Subject == TEXT("JWST") || stage.Subject == TEXT("Tiangong") ? C(stage.Subject) : cs::Cat("Dev ", C(stage.Subject));
				st->Kind = kind->Kind;
				st->Body = root;
				st->Orbit = orbit;
				st->SetOwner(FactionOf(app, stage.SubjectFaction));
				st->LengthKm = kind->LengthKm;
				app.World()->Infrastructure->Structures.Add(st);
				app.Structures->Add(st);
				s.station = st;
				return;
			}

			if (stage.Frame == TEXT("gate"))
			{
				if (Gate(app) == nullptr) s.trouble = TEXT("no jump gate in this system");
				return;
			}

			s.subject = Spawn(app, stage.Subject, stage.SubjectFaction, DVec3::Zero, DVec3::UnitY);
			if (s.subject == nullptr) return;
			double gap = 0;
			if (!stage.Target.IsEmpty())
			{
				gap = stage.GapKm;
				s.target = Spawn(app, stage.Target, stage.TargetFaction, DVec3(0, gap > 0 ? gap : 1, 0), DVec3::UnitX);
				if (s.target == nullptr) return;
				if (gap <= 0) gap = 1.9 * cs::Math::Max(s.subject->LengthKm(), s.target->LengthKm());
			}
			if (!NeedsBattle(stage)) return;
			auto war = app.World()->War;
			s.battle = cs::New<Battle>(900000 + s.places, root, cs::String("Developer Scene"), s.at, jd, 7);
			s.battle->SideLeaders[0] = FactionOf(app, stage.SubjectFaction);
			s.battle->SideLeaders[1] = FactionOf(app, stage.Target.IsEmpty() ? stage.SubjectFaction : stage.TargetFaction);
			s.subjectUnit = s.battle->AddShip(s.subject, 0, DVec3::Zero, DVec3::UnitY);
			if (s.target != nullptr) s.targetUnit = s.battle->AddShip(s.target, 1, DVec3(0, gap, 0), stage.TargetFaces ? -DVec3::UnitY : DVec3::UnitX);
			war->Battles.Add(s.battle);
		}

		void Queue()
		{
			auto& s = S();
			s.t = 0;
			s.muzzle = 0;
			s.dice = 0x2F6E2B1u;
			s.queue.clear();
			const DevAsset* asset = Current();
			if (asset == nullptr) return;
			for (const auto& c : asset->Stage.Cues)
				for (int i = 0; i < c.Count; i++) s.queue.push_back({ c.At + i * c.Every, c, i });
		}

		// ---------------------------------------------------------------- cues

		/// The hull the stage happens to: the target, or the subject alone.
		cs::Ref<BattleUnit> Victim(bool back = false)
		{
			auto& s = S();
			return back || s.targetUnit == nullptr ? s.subjectUnit : s.targetUnit;
		}

		DVec3 PlaceOn(const cs::Ref<BattleUnit>& u, const DevCue& c)
		{
			if (c.HasPlace) return u->PointLocal(DVec3(c.X, c.Y, c.Z));
			return u->Pos;
		}

		/// Where a shot from <paramref name="from"/> meets the hull: near its middle, on the side facing the gun.
		DVec3 StrikeOn(const cs::Ref<BattleUnit>& u, DVec3 from, const DevCue& c)
		{
			if (c.HasPlace) return u->PointLocal(DVec3(c.X, c.Y, c.Z));
			auto toGun = from - u->Pos;
			toGun = toGun.LengthSquared() > 1e-12 ? toGun.Normalized() : -DVec3::UnitY;
			const double facing = cs::Math::Abs(DVec3::Dot(toGun, u->Forward));
			const double depth = 0.09 + 0.36 * facing;
			return u->Pos + (toGun * depth + u->Forward * (Dice(-0.24, 0.24) * (1 - facing)) + DVec3::UnitZ * Dice(-0.03, 0.03)) * u->LengthKm;
		}

		DVec3 Muzzle(const cs::Ref<BattleUnit>& u, FxKind kind, const cs::Ref<BattleUnit>& at)
		{
			// One of the hull's own mounts of that weapon, in turn; one that has none fires from its bow.
			auto wants = [&](SubsystemKind k)
			{
				switch (kind)
				{
					case FxKind::Beam: return k == SubsystemKind::LaserTurret || k == SubsystemKind::HeavyLaser;
					case FxKind::Railgun: return k == SubsystemKind::Railgun || k == SubsystemKind::LightRailgun;
					case FxKind::PointDefense:
					case FxKind::FlakBurst: return k == SubsystemKind::PointDefense;
					case FxKind::Guns:
					case FxKind::Vulcan: return k == SubsystemKind::FighterGuns || k == SubsystemKind::Autocannon;
					case FxKind::MissileLaunch: return k == SubsystemKind::MissileLauncher || k == SubsystemKind::Torpedo || k == SubsystemKind::TorpedoTube;
					default: return false;
				}
			};
			std::vector<DVec3> mounts;
			for (const auto& sub : u->Combat->Subsystems)
				if (wants(sub->Kind()) && sub->Def != nullptr)
				{
					auto p = u->PointOf(sub->Def);
					// Only those with a line on the target: not the ones the hull itself hides.
					if (at == nullptr || DVec3::Dot(p - u->Pos, at->Pos - u->Pos) > -0.1 * u->LengthKm * u->LengthKm) mounts.push_back(p);
				}
			if (mounts.empty()) return u->PointLocal(DVec3(0, 0.02, 0.48));
			return mounts[S().muzzle++ % mounts.size()];
		}

		void Hit(const cs::Ref<BattleUnit>& u, DVec3 at, const DevCue& c)
		{
			auto& b = S().battle;
			if (u == nullptr || b == nullptr) return;
			if (c.Hit.Equals(TEXT("shield"), ESearchCase::IgnoreCase))
			{
				auto generator = u->Combat->EmitterFor(u->ShieldStrike(at));
				b->Emit(FxKind::ShieldHit, at, u->Pos, u->LengthKm, u->Side, u, generator ? generator->Index : -1);
			}
			else if (c.Hit.Equals(TEXT("hull"), ESearchCase::IgnoreCase)) b->Emit(FxKind::Impact, at, at, c.Damage, u->Side, u, -1);
		}

		void Kill(UnitySpaceApp& app, const cs::Ref<BattleUnit>& u)
		{
			auto& s = S();
			if (u == nullptr || u->Ship == nullptr) return;
			u->Combat->Hull = 0;
			u->Dead = true;
			s.battle->Emit(FxKind::UnitDestroyed, u->Pos, u->Pos, u->LengthKm, u->Side, u, -1);
			u->Ship->Destroyed = true;
			app.World()->War->Wrecks->Add(u, s.battle->Body, s.battle->Anchor, app.Clock->Jd);
			s.dirty = true;
		}

		double SpeedOf(MissileKind k)
		{
			switch (k)
			{
				case MissileKind::Torpedo: return 0.9;
				case MissileKind::Pod: return 0.8;
				case MissileKind::Interceptor: return 3.2;
				case MissileKind::Rocket: return 2.4;
				case MissileKind::Hive: return 1.3;
				default: return 1.4;
			}
		}

		void Fire(UnitySpaceApp& app, const Pending& p)
		{
			auto& s = S();
			const DevCue& c = p.Cue;
			if (p.Landing)
			{
				Hit(p.Victim, p.Where, c);
				return;
			}
			auto scene = [&](const cs::Ref<Ship>& ship, DVec3& at, Vector3& forward, float& length)
			{
				if (ship == nullptr) return false;
				at = app.FocusScene(Target::OfShip(ship));
				length = static_cast<float>(app.ShipDisplayLength(ship));
				forward = V(DVec3::UnitY.SwapYZ());
				return true;
			};
			const FString& act = c.Do;
			// ---- the drives
			if (act == TEXT("lit")) { SetLit(static_cast<int>(c.Size)); return; }
			if (act == TEXT("boost")) { s.boosting = c.Size != 0; s.dirty = true; return; }
			if (act == TEXT("cruise") || act == TEXT("ftlArrive") || act == TEXT("ftl"))
			{
				DVec3 at;
				Vector3 forward;
				float length = 0;
				if (app.Effects() == nullptr || !scene(s.subject, at, forward, length)) return;
				if (act == TEXT("cruise")) app.Effects()->CruiseEngage(at, forward, length);
				else app.Effects()->FtlJump(at, forward, length, act == TEXT("ftlArrive"));
				return;
			}
			if (act == TEXT("gateArrive"))
			{
				auto gate = Gate(app);
				if (gate == nullptr) return;
				auto in = -gate->PositionKm.Normalized();
				const ShipClass* cls = Pick(Hulls, c.Kind);
				s.visitor = app.Fleet()->SpawnAt("Dev arrival", cls ? *cls : ShipClass::Destroyer, app.World()->Sol, app.Catalog()->Root()->Index, gate->PositionKm + in * 3.0, in, app.Clock->Jd);
				s.dirty = true;
				return;
			}
			if (act == TEXT("gateDepart"))
			{
				if (s.visitor == nullptr) return;
				s.visitor->GateDeparted = true;
				s.visitor->Destroyed = true;
				return;
			}

			// ---- the fight
			if (s.battle == nullptr || s.subjectUnit == nullptr) return;
			auto shooter = c.Back && s.targetUnit != nullptr ? s.targetUnit : s.subjectUnit;
			auto victim = Victim(c.Back);
			auto b = s.battle;
			if (act == TEXT("kill")) { Kill(app, victim); return; }
			if (act == TEXT("shieldsDown"))
			{
				for (const auto& sub : victim->Combat->Subsystems) sub->Shield = 0;
				s.dirty = true;
				return;
			}
			if (act == TEXT("hurt"))
			{
				// Shot through: its hull at this share of whole, so its breaches vent and burn.
				victim->Combat->Hull *= FMath::Clamp(c.Size, 0.01, 1.0);
				for (const auto& sub : victim->Combat->Subsystems)
					if (Dice() > c.Size) sub->Hp = 0;
				s.dirty = true;
				return;
			}
			if (act == TEXT("mine"))
			{
				auto m = cs::New<Mine>();
				m->Pos = PlaceOn(victim, c);
				m->Side = shooter->Side;
				m->BlastKm = 0.6;
				m->Life = 1e6;
				b->Mines.Add(m);
				b->Emit(FxKind::Deployed, m->Pos, m->Pos, 0.02, m->Side, shooter, -1);
				s.dirty = true;
				return;
			}
			if (act == TEXT("missile") || act == TEXT("round"))
			{
				Flying f;
				f.Cue = c;
				f.Victim = victim;
				auto from = Muzzle(shooter, act == TEXT("missile") ? FxKind::MissileLaunch : c.Kind == TEXT("railgun") ? FxKind::Railgun : FxKind::Guns, victim);
				f.To = StrikeOn(victim, from, c);
				auto way = f.To - from;
				if (act == TEXT("missile"))
				{
					const MissileKind* kind = Pick(Rounds, c.Kind);
					f.Round = cs::New<Missile>();
					f.Round->Kind = kind ? *kind : MissileKind::Missile;
					f.Round->Torpedo = f.Round->Kind == MissileKind::Torpedo;
					f.Round->Side = shooter->Side;
					f.Round->Owner = shooter->Faction;
					f.Round->Target = victim;
					f.Round->Hp = 1;
					f.Round->Life = 1e6;
					f.Round->Pos = from;
					f.Left = cs::Math::Max(way.Length() / SpeedOf(f.Round->Kind), 0.3);
					f.Round->Speed = SpeedOf(f.Round->Kind);
					f.Round->Vel = way * (1 / f.Left);
					b->Missiles.Add(f.Round);
					b->Emit(FxKind::MissileLaunch, from, f.To, c.Damage, shooter->Side, shooter, -1);
				}
				else
				{
					f.Slug = cs::New<KineticRound>();
					f.Slug->Railgun = c.Kind == TEXT("railgun");
					f.Slug->Tracer = c.Kind == TEXT("vulcan");
					f.Slug->Side = shooter->Side;
					f.Slug->Target = victim;
					f.Slug->Pos = from;
					f.Slug->Life = 1e6;
					f.Left = cs::Math::Max(way.Length() / (f.Slug->Railgun ? 14.0 : 3.5), 0.05);
					f.Slug->Vel = way * (1 / f.Left);
					b->Rounds.Add(f.Slug);
					b->Emit(f.Slug->Railgun ? FxKind::Railgun : f.Slug->Tracer ? FxKind::Vulcan : FxKind::Guns, from, f.To, 0, shooter->Side, shooter, -1);
				}
				s.flying.push_back(f);
				return;
			}

			const FxKind* kind = Pick(Effects, act);
			if (kind == nullptr)
			{
				s.trouble = FString::Printf(TEXT("the stage asks for '%s', which nothing here does"), *act);
				return;
			}
			switch (*kind)
			{
				case FxKind::Beam:
				case FxKind::Railgun:
				case FxKind::PointDefense:
				case FxKind::Guns:
				case FxKind::TachyonLance:
				case FxKind::Phaser:
				case FxKind::Plasma:
				case FxKind::Vulcan:
				{
					auto from = Muzzle(shooter, *kind, victim);
					auto at = StrikeOn(victim, from, c);
					b->Emit(*kind, from, at, cs::Math::Max(c.Size, 0.0), shooter->Side, victim, -1);
					Pending land = p;
					land.Landing = true;
					land.Where = at;
					land.Victim = victim;
					land.At = s.t + c.After;
					if (c.After > 0) s.queue.push_back(land);
					else Hit(victim, at, c);
					break;
				}
				case FxKind::FlakBurst:
				{
					auto from = Muzzle(shooter, *kind, victim);
					auto to = victim->Pos + DVec3(Dice(-0.5, 0.5), Dice(-0.9, -0.1), Dice(-0.35, 0.35)) * cs::Math::Max(victim->LengthKm, 0.3);
					b->Emit(*kind, from, to, c.Size > 0 ? c.Size : 0.4, shooter->Side, shooter, -1);
					break;
				}
				case FxKind::ShieldHit:
				case FxKind::Impact:
				{
					DevCue hit = c;
					hit.Hit = *kind == FxKind::ShieldHit ? TEXT("shield") : TEXT("hull");
					if (c.Size > 0) hit.Damage = c.Size;
					auto from = victim == s.subjectUnit ? victim->Pos + DVec3::UnitX * victim->LengthKm * 5 : s.subjectUnit->Pos;
					Hit(victim, StrikeOn(victim, from, c), hit);
					break;
				}
				case FxKind::SubsystemDestroyed:
				{
					auto from = victim == s.subjectUnit ? victim->Pos + DVec3::UnitX * victim->LengthKm * 5 : s.subjectUnit->Pos;
					auto at = StrikeOn(victim, from, c);
					b->Emit(*kind, at, at, victim->LengthKm * 0.12, victim->Side, victim, 0);
					break;
				}
				case FxKind::SectionLost:
				{
					auto at = PlaceOn(victim, c);
					auto out = at - victim->Pos;
					out = out.LengthSquared() > 1e-12 ? out.Normalized() : victim->Forward;
					b->Emit(*kind, at, at + out * victim->LengthKm, victim->LengthKm * (c.Size > 0 ? c.Size : 0.22), victim->Side, victim, p.Index);
					break;
				}
				case FxKind::Breach:
				{
					auto at = PlaceOn(victim, c);
					b->Emit(*kind, at, at + (victim->Pos - at).Normalized() * 0.05, victim->LengthKm * 0.12, victim->Side, victim, -1);
					break;
				}
				case FxKind::FtlSpool:
					b->Emit(*kind, victim->Pos, victim->Pos, c.Size > 0 ? c.Size * (p.Index + 1) / c.Count : (p.Index + 1.0) / c.Count, victim->Side, victim, -1);
					break;
				case FxKind::FtlJump:
					b->Emit(*kind, victim->Pos, victim->Pos + victim->Forward * victim->LengthKm * 4, victim->Radius(), victim->Side, victim, -1);
					// Gone with the flash, as the fight takes it: retired with no wreck.
					victim->Fled = true;
					if (victim->Ship != nullptr) victim->Ship->Destroyed = true;
					s.dirty = true;
					break;
				case FxKind::FtlAbort:
				case FxKind::PodBounce:
				case FxKind::Captured:
				case FxKind::Latch:
				case FxKind::Hail:
					b->Emit(*kind, victim->Pos, victim->Pos, victim->LengthKm, *kind == FxKind::Captured ? shooter->Side : victim->Side, victim, -1);
					break;
				case FxKind::HiveSplit:
				{
					auto at = PlaceOn(victim, c);
					b->Emit(*kind, at, at + DVec3::UnitY * 0.15, c.Size > 0 ? c.Size : 8, shooter->Side, nullptr, -1);
					break;
				}
				default:
				{
					// A burst in open space: a mine, an EMP round, a missile shot down, an interdiction pulse.
					auto at = PlaceOn(victim, c);
					for (const auto& m : b->Mines)
						if (*kind == FxKind::MineBlast && !m->Gone) { at = m->Pos; m->Gone = true; break; }
					b->Emit(*kind, *kind == FxKind::Pulse ? victim->Pos : at, at, c.Size > 0 ? c.Size : 0.5, shooter->Side, *kind == FxKind::Pulse ? victim : cs::Ref<BattleUnit>(), -1);
					break;
				}
			}
		}

		void Fly(double dt)
		{
			auto& s = S();
			for (auto& f : s.flying)
			{
				f.Left -= dt;
				if (f.Round) f.Round->Pos = f.Round->Pos + f.Round->Vel * dt;
				if (f.Slug) f.Slug->Pos = f.Slug->Pos + f.Slug->Vel * dt;
				if (f.Left > 0) continue;
				if (f.Round) { f.Round->Gone = true; s.battle->Missiles.Remove(f.Round); }
				if (f.Slug) { f.Slug->Gone = true; s.battle->Rounds.Remove(f.Slug); }
				Hit(f.Victim, f.To, f.Cue);
			}
			s.flying.erase(std::remove_if(s.flying.begin(), s.flying.end(), [](const Flying& f) { return f.Left <= 0; }), s.flying.end());
		}

		// ---------------------------------------------------------------- the camera

		void PlaceCamera(UnitySpaceApp& app)
		{
			auto& s = S();
			const DevAsset* asset = Current();
			if (asset == nullptr || !app.UnityCamera) return;
			const auto& stage = asset->Stage;
			if (stage.Kind == TEXT("console")) return;
			if (stage.Kind == TEXT("tour"))
			{
				if (s.stop != nullptr && s.stop->Camera && s.trouble.IsEmpty()) s.stop->Camera(app, s.t);
				return;
			}

			DVec3 centre;
			double radius = 0;
			bool wide = false;
			DVec3 line = DVec3::UnitY.SwapYZ(); // the way the subject heads, in scene axes
			auto shipAt = [&](const cs::Ref<Ship>& ship, const cs::Ref<BattleUnit>& u)
			{
				// A hull lost keeps its place: its wreck lies where it died.
				return u != nullptr && s.battle != nullptr ? app.BattleScene(s.battle, u->Pos) : app.FocusScene(Target::OfShip(ship));
			};
			if (stage.Frame == TEXT("gate"))
			{
				auto gate = Gate(app);
				if (gate == nullptr) return;
				centre = app.Scale()->MapNear(app.Ephemeris(), app.BodyScenes(), app.Catalog()->Root()->Index, gate->PositionKm);
				radius = app.Scale()->ShipLength(Views::GateView::DiameterKm) * 0.62;
				line = -gate->PositionKm.Normalized().SwapYZ();
			}
			else if (s.station != nullptr)
			{
				centre = app.FocusScene(Target::OfStructure(s.station));
				radius = app.TargetRadius(Target::OfStructure(s.station));
			}
			else if (s.subject != nullptr)
			{
				const double own = app.ShipDisplayLength(s.subject) * 0.5;
				const auto a = shipAt(s.subject, s.subjectUnit);
				centre = a;
				radius = own;
				if (s.target != nullptr)
				{
					const double theirs = app.ShipDisplayLength(s.target) * 0.5;
					const auto b = shipAt(s.target, s.targetUnit);
					if (stage.Frame == TEXT("target")) { centre = b; radius = theirs; }
					else if (stage.Frame == TEXT("both"))
					{
						centre = (a + b) * 0.5;
						radius = (b - a).Length() * 0.5 + cs::Math::Max(own, theirs) * 0.8;
						wide = true;
					}
					else if (stage.Frame == TEXT("round"))
					{
						// Riding beside the first projectile still flying; the hull it struck once it has.
						if (!s.flying.empty())
						{
							const auto& f = s.flying.front();
							s.follow = f.Round ? f.Round->Pos : f.Slug->Pos;
							s.hasFollow = true;
						}
						const bool struck = s.flying.empty() && s.hasFollow;
						centre = struck ? b : app.BattleScene(s.battle, s.hasFollow ? s.follow : s.subjectUnit->Pos);
						radius = struck ? theirs * 1.3 : app.Scale()->ShipLength(0.16);
					}
				}
			}
			else return;
			if (!(radius > 0)) return;

			// Round the lit side: azimuth 0 looks square on from the star's side, positive swings behind the subject.
			line = line.LengthSquared() > 1e-20 ? line.Normalized() : DVec3::UnitX;
			const auto toSun = (app.BodyScenes()[app.Catalog()->Root()->Index] - centre).Normalized();
			auto abeam = DVec3::Cross(DVec3::UnitY, line);
			abeam = abeam.LengthSquared() > 1e-12 ? abeam.Normalized() : DVec3::UnitX;
			if (DVec3::Dot(abeam, toSun) < 0) abeam = -abeam;
			const double az = FMath::DegreesToRadians(stage.Azimuth + s.yaw + stage.Turn * s.t);
			const double el = FMath::DegreesToRadians(FMath::Clamp(stage.Elevation + s.pitch, -88.0, 88.0));
			auto flat = abeam * cs::Math::Cos(az) - line * cs::Math::Sin(az);
			auto out = flat * cs::Math::Cos(el) + DVec3::UnitY * cs::Math::Sin(el);

			const double tall = FMath::Tan(FMath::DegreesToRadians(app.UnityCamera->fieldOfView * 0.5));
			const double aspect = Screen::height > 0 ? static_cast<double>(Screen::width) / Screen::height : 16.0 / 9.0;
			const double fit = wide ? tall * aspect : tall;
			const double distance = radius / fit * (wide ? 1.2 : 1.25) * stage.Distance * s.zoom;
			const auto eye = centre + out * distance;
			s.distance = distance;
			app.SpaceCamera->SetPose(eye, Quaternion::LookRotation(V(centre - eye).normalized(), Vector3::up()));
		}

		// ---------------------------------------------------------------- the run

		void Enter(Phase p)
		{
			auto& s = S();
			s.phase = p;
			s.phaseReal = 0;
			s.phaseFrames = 0;
		}

		void Restage(UnitySpaceApp& app)
		{
			auto& s = S();
			SetStage(app);
			s.loops = 0;
			s.hasFollow = false;
			Queue();
			Enter(Phase::Settle);
		}

		/// Another asset. A stage run by a console command leaves its own things behind, so it is left with the game it was in.
		void Go(UnitySpaceApp& app, int index)
		{
			auto& s = S();
			const int count = static_cast<int>(DevCatalog::All().size());
			if (count == 0) return;
			const DevAsset* was = Current();
			const bool fresh = was != nullptr && was->Stage.Kind != TEXT("scene") && was->Stage.Kind != TEXT("station");
			s.index = (index % count + count) % count;
			s.yaw = s.pitch = 0;
			s.zoom = 1;
			s.shot = 0;
			SetLit(0);
			s.distance = 0;
			if (fresh)
			{
				s.app = nullptr;
				Enter(Phase::Game);
				GameLaunch::NewGame();
				return;
			}
			Restage(app);
		}

		void Leave(UnitySpaceApp& app)
		{
			auto& s = S();
			SetLit(0);
			const bool quit = s.launched;
			s = State();
			app.ScreenCleared = false;
			if (quit) FPlatformMisc::RequestExit(false);
			else GameLaunch::ToMainMenu();
		}

		void NextShoot(UnitySpaceApp& app)
		{
			auto& s = S();
			s.shootAt++;
			if (s.shootAt < s.toShoot.size())
			{
				Go(app, s.toShoot[s.shootAt]);
				return;
			}
			UE_LOG(LogSpaceGod, Display, TEXT("sg.DevScene: done, %d stills in %s, %d missed"), s.taken, *s.dir, s.missed);
			if (s.quit) s.launched = true;
			Leave(app);
		}

		void Keys(UnitySpaceApp& app)
		{
			auto& s = S();
			auto& in = InputDevice::current();
			if (!in.present) return;
			auto down = [&](Key k) { return in[k].wasPressedThisFrame; };
			if (down(Key::RightArrow)) { Go(app, s.index + 1); return; }
			if (down(Key::LeftArrow)) { Go(app, s.index - 1); return; }
			if (down(Key::R)) { Restage(app); return; }
			if (down(Key::Space)) s.frozen = !s.frozen;
			if (down(Key::UpArrow)) s.speed = FMath::Min(s.speed * 2, 4.0f);
			if (down(Key::DownArrow)) s.speed = FMath::Max(s.speed * 0.5f, 0.0625f);
			if (down(Key::L)) s.list = !s.list;
			if (down(Key::H)) s.caption = !s.caption;
			if (down(Key::Backspace)) { s.yaw = s.pitch = 0; s.zoom = 1; }
			if (in.leftButton.isPressed || in.rightButton.isPressed)
			{
				s.yaw -= in.delta.x * 0.3;
				s.pitch = FMath::Clamp(s.pitch - in.delta.y * 0.3, -100.0, 100.0);
			}
			if (in.scrollY != 0) s.zoom = FMath::Clamp(s.zoom * FMath::Pow(0.88, in.scrollY / 120.0), 0.08, 12.0);
			if (down(Key::Escape)) Leave(app);
		}

		void Begin(const FString& id)
		{
			auto& s = S();
			const bool launched = s.launched;
			s = State();
			s.launched = launched;
			s.active = true;
			s.wanted = id;
			const int found = id.IsEmpty() ? 0 : DevCatalog::Find(id);
			if (found < 0) UE_LOG(LogSpaceGod, Warning, TEXT("sg.DevScene: no asset '%s', opening the first"), *id);
			s.index = FMath::Max(found, 0);
			// On launch the first map is still starting: the scene loader is set, and the menu up, a moment later.
			if (GameLaunch::SceneLoader) { GameLaunch::NewGame(); return; }
			FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([](float)
			{
				if (!GameLaunch::SceneLoader) return true;
				GameLaunch::NewGame();
				return false;
			}), 1.5f);
		}
	}

	void DevScene::Open(const FString& id) { Begin(id); }

	void DevScene::Shoot(const FString& dir, const TArray<FString>& ids, bool quit)
	{
		std::vector<int> which;
		if (ids.Num() == 0)
			for (int i = 0; i < static_cast<int>(DevCatalog::All().size()); i++) which.push_back(i);
		for (const FString& id : ids)
		{
			const int i = DevCatalog::Find(id);
			if (i >= 0) which.push_back(i);
			else UE_LOG(LogSpaceGod, Warning, TEXT("sg.DevScene: no asset '%s'"), *id);
		}
		if (which.empty()) return;
		IFileManager::Get().MakeDirectory(*dir, true);
		Begin(DevCatalog::All()[which[0]].Id);
		auto& s = S();
		s.shooting = true;
		s.quit = quit;
		s.dir = dir;
		s.toShoot = which;
	}

	bool DevScene::Active() { return S().active; }

	double DevScene::EyeDistance() { return S().active && S().phase != Phase::Game ? S().distance : 0; }

	void DevScene::Abandon(UnitySpaceApp& app)
	{
		auto& s = S();
		if (!s.active || s.app != &app) return;
		// Its game is gone with everything staged in it; it goes on in the next one unless it was left.
		s.app = nullptr;
		s.subject = s.target = s.visitor = nullptr;
		s.battle = nullptr;
		s.subjectUnit = s.targetUnit = nullptr;
		s.station = nullptr;
		s.flying.clear();
		s.queue.clear();
		Enter(Phase::Game);
	}

	float DevScene::FrameSeconds(float real)
	{
		const auto& s = S();
		if (!s.active || s.phase == Phase::Game) return real;
		// Never quite nothing: the frame still counts.
		constexpr float Still = 1e-6f;
		if (s.shooting) return s.phase == Phase::Shot ? Still : FMath::Min(real, 1.0f / 30.0f);
		return s.frozen ? Still : real * s.speed;
	}

	bool DevScene::Update(UnitySpaceApp& app, bool keysFree)
	{
		auto& s = S();
		if (!s.active) return false;
		app.ScreenCleared = true;
		app.ShowOrbits = app.ShowLanes = app.ShowLabels = app.ShowSatellites = false;
		const double real = FApp::GetDeltaTime();
		const double dt = FMath::Min(static_cast<double>(Time::unscaledDeltaTime), 0.1);
		s.phaseReal += real;
		s.phaseFrames++;
		if (s.phase == Phase::Game)
		{
			s.app = &app;
			// The world's own loading: its first frames, its shaders and its models.
			if (s.phaseReal < 5.0) return true;
			Restage(app);
			return true;
		}
		if (keysFree && !s.shooting)
		{
			const int before = s.index;
			Keys(app);
			if (!s.active || s.app == nullptr || s.index != before) return true;
		}
		const DevAsset* asset = Current();
		if (asset == nullptr) return true;
		const bool staged = asset->Stage.Kind == TEXT("scene") || asset->Stage.Kind == TEXT("station");

		// The staged hulls hold where they were put; a boost is its charge draining.
		for (const auto& ship : { s.subject, s.target, s.visitor })
			if (ship != nullptr && !ship->Destroyed) { ship->Phase = ShipPhase::Parked; ship->PhaseEndJd = app.Clock->Jd + 1; }
		if (s.boosting && s.subject != nullptr && s.subject->Combat != nullptr)
			s.subject->Combat->BoostFraction = cs::Math::Max(0.0, s.subject->Combat->BoostFraction - 0.12 * dt);

		switch (s.phase)
		{
			case Phase::Settle:
			{
				// The first time a hull is seen its model is built; after a loop's respawn it is ready at once.
				bool ready = s.phaseFrames >= 4 && s.phaseReal >= (s.loops > 0 ? 0.05 : s.shooting ? (s.taken + s.missed == 0 ? 14.0 : 2.5) : 0.8);
				if (s.stop != nullptr && s.stop->Ready && s.trouble.IsEmpty()) ready = ready && (s.stop->Ready(app, s.phaseReal) || s.phaseReal > s.stop->ReadyTimeout);
				if (ready) Enter(Phase::Play);
				break;
			}
			case Phase::Play:
			{
				s.t += dt;
				if (staged)
				{
					for (size_t i = 0; i < s.queue.size();)
					{
						if (s.queue[i].At > s.t) { i++; continue; }
						const Pending p = s.queue[i];
						s.queue.erase(s.queue.begin() + i);
						Fire(app, p);
					}
					Fly(dt);
				}
				if (s.shooting)
				{
					if (s.shot >= asset->Shots.size()) { NextShoot(app); return true; }
					if (s.t >= asset->Shots[s.shot]) Enter(Phase::Shot);
				}
				else if (staged && s.t >= asset->Seconds)
				{
					s.loops++;
					if (s.dirty)
					{
						SetStage(app);
						Queue();
						Enter(Phase::Settle);
					}
					else Queue();
					s.hasFollow = false;
				}
				break;
			}
			case Phase::Shot:
			{
				if (s.phaseFrames == 3)
				{
					s.file = FPaths::ConvertRelativePathToFull(FPaths::Combine(s.dir, FString::Printf(TEXT("%s-%d.png"), *asset->Id, static_cast<int>(s.shot) + 1)));
					IFileManager::Get().Delete(*s.file, false, true, true);
					FScreenshotRequest::RequestScreenshot(s.file, false, false);
					break;
				}
				if (s.phaseFrames < 3) break;
				const bool written = IFileManager::Get().FileExists(*s.file);
				if (!written && s.phaseReal < 15) break;
				if (written) s.taken++;
				else s.missed++;
				UE_LOG(LogSpaceGod, Display, TEXT("sg.DevScene: %s %s%s"), written ? TEXT("still") : TEXT("MISSED"), *s.file, s.trouble.IsEmpty() ? TEXT("") : *FString::Printf(TEXT(" (%s)"), *s.trouble));
				s.shot++;
				Enter(Phase::Play);
				break;
			}
			default: break;
		}
		PlaceCamera(app);
		return true;
	}

	// ---------------------------------------------------------------- on screen

	namespace
	{
		struct Styles
		{
			bool ready = false;
			cs::Ref<Texture2D> panelTex, rowTex, pickTex;
			cs::Ref<GUIStyle> panel, small, title, text, keys, row, pick, warn;
		};

		Styles& St()
		{
			static Styles s;
			return s;
		}

		cs::Ref<GUIStyle> Text(int size, bool bold, Color color)
		{
			auto g = cs::New<GUIStyle>();
			g->fontSize = size;
			if (bold) g->fontStyle = FontStyle::Bold;
			g->normal.textColor = color;
			g->clipping = TextClipping::Clip;
			return g;
		}

		void EnsureStyles()
		{
			auto& st = St();
			if (st.ready) return;
			st.ready = true;
			st.panelTex = UI::Hud::Solid(Color(0.03f, 0.05f, 0.08f, 0.82f), Color(0.45f, 0.85f, 1.0f, 0.5f));
			st.pickTex = UI::Hud::Solid(Color(0.16f, 0.32f, 0.42f, 0.95f), Color::clear());
			st.panel = cs::New<GUIStyle>();
			st.panel->normal.background = st.panelTex;
			st.panel->border = RectOffset(2, 2, 2, 2);
			st.small = Text(11, true, UI::Hud::Accent);
			st.title = Text(17, true, Color::white());
			st.text = Text(13, false, Color(0.84f, 0.89f, 0.94f, 1.0f));
			st.text->wordWrap = true;
			st.keys = Text(11, false, Color(0.62f, 0.7f, 0.78f, 1.0f));
			st.warn = Text(13, true, Color(1.0f, 0.72f, 0.35f, 1.0f));
			st.row = Text(12, false, Color(0.8f, 0.86f, 0.92f, 1.0f));
			st.pick = Text(12, true, Color::white());
			st.pick->normal.background = st.pickTex;
		}
	}

	void DevScene::Draw(UnitySpaceApp& app)
	{
		auto& s = S();
		if (!s.active || s.shooting) return;
		EnsureStyles();
		auto& st = St();
		const float width = static_cast<float>(Screen::width), height = static_cast<float>(Screen::height);
		const auto& all = DevCatalog::All();
		const DevAsset* asset = Current();
		if (s.phase == Phase::Game || asset == nullptr)
		{
			const FString line = asset == nullptr ? DevCatalog::Problem() : FString::Printf(TEXT("Opening %s"), *asset->Name);
			GUI::Label(Rect(24, height - 44, width - 48, 22), C(line), asset == nullptr ? st.warn : st.title);
			return;
		}
		if (s.caption)
		{
			const float w = FMath::Min(860.0f, width - 48), x = 24;
			const float textH = FMath::Max(18.0f, st.text->CalcHeight(GUIContent(C(asset->Look)), w - 32));
			const float h = 66 + textH + (s.trouble.IsEmpty() ? 0 : 22) + 8;
			const float y = height - h - 24;
			GUI::Box(Rect(x, y, w, h), GUIContent::none(), st.panel);
			const FString pace = s.frozen ? FString(TEXT("frozen")) : FMath::IsNearlyEqual(s.speed, 1.0f) ? FString() : FString::Printf(TEXT("%gx speed"), s.speed);
			GUI::Label(Rect(x + 16, y + 9, w - 32, 16), C(FString::Printf(TEXT("%s   %d of %d   %s"), *asset->Category, s.index + 1, static_cast<int>(all.size()), *pace)), st.small);
			GUI::Label(Rect(x + 16, y + 24, w - 32, 22), C(asset->Name), st.title);
			GUI::Label(Rect(x + 16, y + 47, w - 32, textH), C(asset->Look), st.text);
			float at = y + 50 + textH;
			if (!s.trouble.IsEmpty())
			{
				GUI::Label(Rect(x + 16, at, w - 32, 18), C(FString::Printf(TEXT("Cannot be staged: %s"), *s.trouble)), st.warn);
				at += 22;
			}
			GUI::Label(Rect(x + 16, at, w - 32, 16), UI::Hud::FitText(cs::String("Left / Right asset     Space freeze     Up / Down speed     R replay     drag orbit     wheel zoom     Backspace reset view     L list     H hide     Esc leave"), st.keys, w - 32), st.keys);
		}
		if (s.list)
		{
			const float w = 330, rowH = 19, top = 24;
			const int rows = FMath::Max(5, static_cast<int>((height - 260) / rowH));
			const int count = static_cast<int>(all.size());
			const int first = FMath::Clamp(s.index - rows / 2, 0, FMath::Max(0, count - rows));
			const int last = FMath::Min(count, first + rows);
			GUI::Box(Rect(24, top, w, (last - first) * rowH + 16), GUIContent::none(), st.panel);
			for (int i = first; i < last; i++)
			{
				const Rect r(32, top + 8 + (i - first) * rowH, w - 16, rowH);
				if (GUI::Button(r, C(FString::Printf(TEXT("  %s"), *all[i].Name)), i == s.index ? st.pick : st.row) && i != s.index)
				{
					Go(app, i);
					return;
				}
			}
		}
	}

	void DevScene::DestroyOwnedTextures() { St() = Styles(); }

	// ---------------------------------------------------------------- the command and the dev menu

	namespace
	{
		void Command(const TArray<FString>& args)
		{
			if (args.Num() > 0 && args[0].Equals(TEXT("list"), ESearchCase::IgnoreCase))
			{
				for (const auto& a : DevCatalog::All()) UE_LOG(LogSpaceGod, Display, TEXT("  %-26s %s: %s"), *a.Id, *a.Category, *a.Name);
				return;
			}
			if (args.Num() > 0 && args[0].Equals(TEXT("stop"), ESearchCase::IgnoreCase))
			{
				if (S().active && S().app != nullptr) { S().launched = false; Leave(*S().app); }
				return;
			}
			if (args.Num() > 1 && args[0].Equals(TEXT("shots"), ESearchCase::IgnoreCase))
			{
				TArray<FString> ids;
				bool quit = false;
				for (int i = 2; i < args.Num(); i++)
				{
					if (args[i].Equals(TEXT("quit"), ESearchCase::IgnoreCase)) quit = true;
					else ids.Add(args[i]);
				}
				DevScene::Shoot(args[1], ids, quit);
				return;
			}
			// -DevScene= comes through here from the game mode with "launched": leaving it then quits the game.
			S().launched = args.Num() > 1 && args[1] == TEXT("launched");
			DevScene::Open(args.Num() > 0 && args[0] != TEXT("-") ? args[0] : FString());
		}

		FAutoConsoleCommand GDevSceneCommand(
			TEXT("sg.DevScene"),
			TEXT("US-T1186: one asset alone, over and over: sg.DevScene [id]; sg.DevScene list; sg.DevScene stop; "
				"sg.DevScene shots <dir> [id ...] [quit] takes the sign-off board's stills."),
			FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& args) { Command(args); }));

		void RegisterCheats()
		{
			using UI::CheatEntry;
			using UI::CheatRegistry;
			CheatRegistry::DeclareCategory("Developer Scene", 6, "one ship, weapon or effect alone, over and over, in a game of its own (US-T1186)");
			std::vector<FString> categories;
			for (const auto& a : DevCatalog::All())
				if (std::find(categories.begin(), categories.end(), a.Category) == categories.end()) categories.push_back(a.Category);
			for (const FString& category : categories)
				CheatRegistry::Add("Developer Scene", CheatEntry::Menu(C(category), "leaves this game for a new one", [category](UnitySpaceApp&)
				{
					std::vector<CheatEntry> out;
					for (const auto& a : DevCatalog::All())
						if (a.Category == category)
							out.push_back(CheatEntry::Action(C(a.Name), C(a.Look), [id = a.Id](UnitySpaceApp&) { DevScene::Open(id); }));
					return out;
				}));
		}

		UI::CheatRegistration GDevSceneCheats(&RegisterCheats);
	}
}
