// Port of Unity.SpaceGod Runtime/Views/BattleFx.cs (US-T30).
#include "Views/BattleFx.h"
#include "Rendering/MountSeats.h"

#include "UnitySpaceApp.h"
#include "Rendering/Materials.h"
#include "Views/ShipView.h"
#include "Views/EffectsTune.h"
#include "Views/WorldFx.h"
#include "PlayerOptions.h"

#include "Combat/Battle.h"
#include "Combat/CombatState.h"
#include "Combat/War.h"
#include "Settings/GameSetting.h"
#include "ScaleModel.h"
#include "Ships.h"
#include "World.h"

#include <cstdint>

using namespace SpaceGod::Core;

namespace SpaceGod::Views
{
	using Rendering::Materials;

	const cs::Ref<RangeSetting>& BattleFx::EffectsBudget()
	{
		static const cs::Ref<RangeSetting> value = cs::New<RangeSetting>("lod.battleEffects", SettingGroups::RenderBudget,
			"Battle effects budget", 4000, 500, 8000, 500,
			"The most beams, tracers, missiles and explosions drawn at once; the oldest give way first in a big fight.",
			cs::Func<cs::String, double>([](double v) { return cs::Fmt(v, "0") + " effects"; }), "weapons fire particles performance");
		return value;
	}

	int BattleFx::MaxEffects() { return EffectsBudget()->IntValue(); }

	BattleFx::BattleFx(UnitySpaceApp* app_, const cs::Ref<Transform>& parent)
		: app(app_)
	{
		auto go = NewGameObject("Battle FX");
		go->transform->SetParent(parent, false);
		auto m = cs::New<Mesh>("Battle FX");
		m->indexFormat = IndexFormat::UInt32;
		mesh = Materials::Own(m);
		mesh->MarkDynamic();
		AddComponent<MeshFilter>(go)->sharedMesh = mesh;
		auto mr = AddComponent<MeshRenderer>(go);
		mr->SetSharedMaterial(Materials::Create(Materials::Fx(), "BattleFx"));
		mr->shadowCastingMode = ShadowCastingMode::Off;
		mr->receiveShadows = false;
		// Whatever the battles already hold is history (a fight kept in War.Ended holds hundreds of events for good):
		// drawing it now would replay old fire at old sites as if it were new (U.SPC-T385).
		auto war = app->World() ? app->World()->War : nullptr;
		if (war != nullptr)
		{
			for (const auto& b : war->Battles) seen[b] = b->FxSeq;
			for (const auto& b : war->Ended) seen[b] = b->FxSeq;
		}
	}

	void BattleFx::Update()
	{
		// US-T421: while a hold rewind plays the past back, the effects' clock runs backward with it (an explosion contracts
		// to its birth and is gone before it); when it ends, the effects of the moments undone go and the rest go on from
		// the moment played on from, without a jump.
		float real = Time::unscaledTime;
		float resumeFx = 0;
		if (app->HoldRewindFxEnded(fxEndsSeen, resumeFx))
		{
			effects.RemoveAll([&](const Effect& e) { return e.Born > resumeFx + 1e-4f; });
			history.RemoveAll([&](const Effect& e) { return e.Born > resumeFx + 1e-4f; });
			// Over at the moment played on from: kept as history; still alive then: drawn again from there.
			for (const auto& e : history)
				if (resumeFx - e.Born <= e.Life) effects.Add(e);
			history.RemoveAll([&](const Effect& e) { return resumeFx - e.Born <= e.Life; });
			float shift = real - resumeFx;
			for (auto& e : effects) e.Born += shift;
			for (auto& e : history) e.Born += shift;
		}
		float now = app->HoldRewindFxClock(real);
		bool rewinding = now != real;
		auto war = app->World()->War;
		for (const auto& b : war->Battles) Collect(b, now);
		for (const auto& b : war->Ended) Collect(b, now);
		PruneSeen(war);

		if (!rewinding)
		{
			// US-T421: an effect over is kept for the rewind's window (a hold may play it back), out of the budget below.
			constexpr float keep = static_cast<float>(UnitySpaceApp::HoldRewindTuning::WindowS);
			for (const auto& e : effects)
				if (now - e.Born > e.Life && now - e.Born <= e.Life + keep) history.Add(e);
			effects.RemoveAll([&](const Effect& e) { return now - e.Born > e.Life; });
			history.RemoveAll([&](const Effect& e) { return now - e.Born > e.Life + keep; });
			if (history.Count() > MaxEffects() * 4) history.RemoveRange(0, history.Count() - MaxEffects() * 4);
		}
		if (effects.Count() > MaxEffects()) effects.RemoveRange(0, effects.Count() - MaxEffects());

		vertices.Clear();
		colors.Clear();
		uvs.Clear();
		indices.Clear();
		for (const auto& e : effects) Draw(e, now);
		if (rewinding)
			for (const auto& e : history) Draw(e, now);
		for (const auto& b : war->Battles) DrawMissiles(b);
		for (const auto& b : war->Battles) DrawRounds(b);
		for (const auto& b : war->Battles) DrawMines(b);

		mesh->Clear();
		mesh->SetVertices(vertices);
		mesh->SetColors(colors);
		mesh->SetUVs(0, uvs);
		mesh->SetIndices(indices, MeshTopology::Triangles, 0, false);
		mesh->SetBounds(Bounds(Vector3::zero(), Vector3::one() * 1e9f));
	}

	void BattleFx::Collect(const cs::Ref<Battle>& b, float now)
	{
		int last = 0;
		seen.TryGetValue(b, last);
		if (b->FxSeq == last) return;
		// Only the newest events are worth drawing; at high warp thousands arrive per frame.
		int start = b->Fx.Count();
		int taken = 0;
		while (start > 0 && b->Fx[start - 1].Seq > last && taken < MaxNewPerBattlePerFrame)
		{
			start--;
			taken++;
		}
		for (int i = start; i < b->Fx.Count(); i++) Spawn(b, b->Fx[i], now);
		seen[b] = b->FxSeq;
	}

	void BattleFx::PruneSeen(const cs::Ref<War>& war)
	{
		if (seen.Count() <= 64) return;
		staleSeen.Clear();
		for (const auto& b : seen.Keys())
			if (!war->Battles.Contains(b) && !war->Ended.Contains(b)) staleSeen.Add(b);
		for (const auto& b : staleSeen) seen.Remove(b);
	}

	void BattleFx::Spawn(const cs::Ref<Battle>& b, const CombatFx& fx, float now)
	{
		auto side = fx.Side >= 0 && fx.Side < 2 ? b->SideLeaders[fx.Side] : nullptr;
		auto faction = side != nullptr ? Color(side->Color.R, side->Color.G, side->Color.B) : Color::white();
		Effect e;
		e.Battle = b;
		e.Kind = fx.Kind;
		e.A = fx.A;
		// US-T1253: a shot leaves the gun where it is drawn, not where the layout has it.
		if (fx.By != nullptr && fx.ByMount != nullptr && DVec3::Distance(fx.A, fx.By->PointOf(fx.ByMount->Def)) < fx.By->LengthKm * 0.002)
		{
			auto shift = Rendering::MountSeats::ShiftOf(fx.ByMount.get());
			e.A = fx.A + fx.By->LocalDirToWorld(DVec3(shift.x, shift.y, shift.z)) * fx.By->LengthKm;
		}
		e.B = fx.B;
		e.Size = fx.Size;
		e.Born = now;
		e.Unit = fx.Unit;
		e.Sub = fx.Sub;
		switch (fx.Kind)
		{
			case FxKind::Beam:
			case FxKind::BeamMiss:
				e.Color = Color::Lerp(faction, Color::white(), 0.15f) * (fx.Size > 100 ? 1.7f : 1.25f);
				e.Life = fx.Size > 100 ? 0.5f : 0.3f;
				break;
			case FxKind::Railgun:
			case FxKind::RailgunMiss:
				// A hypervelocity kinetic round, not an energy pulse: near-white, thinner, and
				// gone faster than even a heavy laser beam.
				e.Color = Color::Lerp(Color::white(), Color(0.75f, 0.85f, 1.0f), 0.3f) * 2.2f;
				e.Life = 0.16f;
				break;
			case FxKind::TachyonLance:
			case FxKind::TachyonLanceMiss:
				// A tachyon lance (U.SPC-T487): no sweep and no travelling round, the whole line there at once,
				// violet-white and far brighter than any beam, lingering a moment as an afterimage.
				e.Color = Color::Lerp(Color(0.7f, 0.45f, 1.0f), Color::white(), 0.35f) * 3.0f;
				e.Life = 0.6f;
				break;
			case FxKind::PointDefense:
				e.Color = Color(1.0f, 0.85f, 0.5f) * 0.8f;
				e.Life = 0.08f;
				break;
			case FxKind::Guns:
				e.Color = Color::Lerp(faction, Color(1.0f, 0.9f, 0.6f), 0.5f);
				e.Life = 0.1f;
				break;
			case FxKind::ShieldHit:
				// Coloured at draw time by the struck patch's emitter (see DrawShieldHit); this is only the
				// fallback for a hit that names none.
				e.Color = Color(0.35f, 0.7f, 1.0f) * 0.55f;
				e.Life = 0.55f;
				if (fx.Unit != nullptr) e.Local = fx.Unit->ToLocal(fx.A);
				break;
			case FxKind::Impact:
				e.Color = Color(1.0f, 0.7f, 0.35f);
				e.Life = 0.45f;
				break;
			case FxKind::SubsystemDestroyed:
				e.Color = Color(1.0f, 0.6f, 0.25f) * 1.5f;
				e.Life = 1.4f;
				break;
			case FxKind::MissileKill:
				e.Color = Color(1.0f, 0.75f, 0.4f);
				e.Life = 0.35f;
				break;
			case FxKind::UnitDestroyed:
				e.Color = Color(1.0f, 0.8f, 0.5f) * 2.0f;
				e.Life = 3.2f;
				break;
			case FxKind::Breach:
				e.Color = Color(0.85f, 0.92f, 1.0f) * 1.2f;
				e.Life = 2.2f;
				break;
			case FxKind::PodBounce:
				e.Color = Color(0.4f, 0.75f, 1.0f);
				e.Life = 0.5f;
				break;
			case FxKind::Captured:
				e.Color = Color::Lerp(faction, Color::white(), 0.3f) * 1.4f;
				e.Life = 2.5f;
				break;
			case FxKind::Latch:
				e.Color = Color(1.0f, 0.9f, 0.6f);
				e.Life = 0.8f;
				break;
			case FxKind::Pulse:
				e.Color = Color(0.45f, 0.85f, 1.0f) * 1.3f;
				e.Life = 3.5f;
				break;
			case FxKind::Hail:
				e.Color = Color(1.0f, 1.0f, 0.8f) * 1.3f;
				e.Life = 3.0f;
				break;
			case FxKind::MineBlast:
				e.Color = Color(1.0f, 0.55f, 0.2f) * 2.0f;
				e.Life = 0.9f;
				break;
			case FxKind::EmpBurst:
				e.Color = Color(0.45f, 0.85f, 1.0f) * 1.6f;
				e.Life = 1.1f;
				break;
			case FxKind::Deployed:
				e.Color = Color::Lerp(faction, Color::white(), 0.5f);
				e.Life = 0.5f;
				break;
			case FxKind::Phaser:
			case FxKind::PhaserMiss:
				// A phaser (U.SPC-T488): amber, tinted to the faction; a lance holds as one long hard line, a sweep
				// (low damage per pulse) is a brief thin flicker.
				e.Color = Color::Lerp(Color(1.0f, 0.6f, 0.2f), faction, 0.2f) * (fx.Size > 50 ? 1.8f : 1.1f);
				e.Life = fx.Size > 50 ? 0.5f : 0.12f;
				break;
			case FxKind::Plasma:
			case FxKind::PlasmaMiss:
				// A plasma bolt (U.SPC-T488): a fat green-white slug of plasma that visibly crosses the gap.
				e.Color = Color::Lerp(Color(0.4f, 1.0f, 0.5f), Color::white(), 0.25f) * 2.0f;
				e.Life = 0.45f;
				break;
			case FxKind::FlakBurst:
				e.Color = Color(1.0f, 0.7f, 0.35f);
				e.Life = 0.6f;
				break;
			case FxKind::Vulcan:
				// A vulcan's burst (US-T101): hot orange-red tracers, brighter and redder than a gun's, gone in a blink.
				e.Color = Color::Lerp(Color(1.0f, 0.45f, 0.15f), faction, 0.15f) * 1.6f;
				e.Life = 0.07f;
				break;
			case FxKind::HiveSplit:
				// A hive round splitting (US-T101): an amber flash and its seekers' streaks fanning out.
				e.Color = Color(1.0f, 0.75f, 0.3f) * 1.8f;
				e.Life = 0.5f;
				break;
			case FxKind::FtlSpool:
				// An FTL drive charging to jump out (US-T98): a cold blue-white pulse, a touch of the faction in it.
				e.Color = Color::Lerp(Color(0.55f, 0.8f, 1.0f), faction, 0.2f) * 1.4f;
				e.Life = 1.0f;
				break;
			case FxKind::FtlAbort:
				// The charge broken: the field spits out hot and collapses.
				e.Color = Color(1.0f, 0.5f, 0.25f) * 1.6f;
				e.Life = 0.8f;
				break;
			case FxKind::FtlJump:
				e.Color = Color(0.7f, 0.88f, 1.0f) * 2.2f;
				e.Life = 0.9f;
				break;
			case FxKind::SectionLost:
				// A piece of hull torn away (US-T91): hot at the break, the piece itself a dark, burning hulk tumbling off.
				e.Color = Color(1.0f, 0.62f, 0.28f) * 1.8f;
				e.Life = 7.0f;
				break;
			default:
				return;
		}
		effects.Add(e);
		HandToWorld(b, fx);
	}

	void BattleFx::HandToWorld(const cs::Ref<Battle>& b, const CombatFx& fx)
	{
		auto* world = app->Effects();
		if (world == nullptr || world->Rewinding() || !app->PerceivesInBattle(b, fx.A, FireSeenKm)) return; // US-T1222
		auto at = app->BattleScene(b, fx.A);
		// A direction in the battle's km, as a unit vector in scene axes.
		auto toScene = [&](DVec3 dirKm)
		{
			if (dirKm.LengthSquared() < 1e-24) return Vector3::up();
			auto d = app->BattleScene(b, fx.A + dirKm.Normalized() * 0.01) - at;
			Vector3 v(static_cast<float>(d.X), static_cast<float>(d.Y), static_cast<float>(d.Z));
			return v.sqrMagnitude() > 1e-30f ? v.normalized() : Vector3::up();
		};
		auto hull = [&](double km) { return static_cast<float>(app->Scale()->ShipLength(km)); };
		const auto& u = fx.Unit;
		switch (fx.Kind)
		{
			case FxKind::Impact:
				if (u != nullptr) world->Impact(at, toScene(fx.A - u->Pos), hull(ScaleModel::DrawnLengthKm(u)), Mathf::Clamp01(static_cast<float>(fx.Size) / 400.0f));
				break;
			case FxKind::SubsystemDestroyed:
				if (u != nullptr) world->Blast(at, hull(ScaleModel::DrawnLengthKm(u)), EffectsTune::SubsystemBlastShare);
				break;
			case FxKind::UnitDestroyed:
				world->Blast(at, hull(fx.Unit != nullptr ? ScaleModel::DrawnLengthKm(fx.Unit) : fx.Size), 1.0f); // US-T1187: by the hull as drawn, or a fighter's blast is a frigate's
				break;
			case FxKind::Breach:
				if (u != nullptr) world->BreachJet(at, toScene(fx.A - fx.B), hull(ScaleModel::DrawnLengthKm(u)));
				break;
			case FxKind::FtlJump:
				if (u != nullptr) world->FtlJump(at, toScene(fx.B - fx.A), hull(ScaleModel::DrawnLengthKm(u)), false);
				break;
			default:
				break;
		}
	}

	void BattleFx::Draw(const Effect& e, float now)
	{
		float age = now - e.Born;
		if (age < 0 || age > e.Life) return; // US-T421: a hold rewind has gone back to before it (or not yet into it)
		if (!app->PerceivesInBattle(e.Battle, e.A, FireSeenKm) && !app->PerceivesInBattle(e.Battle, e.B, FireSeenKm)) return; // US-T1222
		float t = age / e.Life;
		float fade = 1 - t;
		switch (e.Kind)
		{
			case FxKind::Vulcan:
			{
				// A vulcan's burst (US-T101): a short, thick tracer dash flying out from the muzzle down the line, with a
				// ragged muzzle flare that flickers as the barrels turn.
				auto a = Point(e.Battle, e.A);
				auto bFull = Point(e.Battle, e.B);
				float fly = Mathf::Clamp01(t);
				auto head = Vector3::Lerp(a, bFull, Mathf::Min(1.0f, fly * 1.2f));
				auto tail = Vector3::Lerp(a, bFull, Mathf::Max(0.0f, fly * 1.2f - 0.25f));
				Ribbon(tail, head, 2.2f, e.Color * fade, HullKm(0.002f));
				Ribbon(tail, head, 0.8f, Color(1.0f, 0.95f, 0.8f) * fade, HullKm(0.0007f));
				Flare(a, 13.0f, 0.02f, Color(1.0f, 0.7f, 0.35f) * 1.4f * fade, age * 9.0f);
				break;
			}
			case FxKind::HiveSplit:
			{
				// A hive round splitting (US-T101): a hot flash where the casing opened, a ring racing out, and a fan of
				// short streaks round its heading, one per seeker.
				auto c = Point(e.Battle, e.A);
				auto ahead = Point(e.Battle, e.B) - c;
				if (age < 0.12f) Sprite(c, PixelSize(c, 22.0f) * (1 - age / 0.12f), Color::white() * 1.5f, Shape::Radial);
				Sprite(c, PixelSize(c, 8.0f + 26.0f * t), e.Color * fade, Shape::Ring);
				int n = Mathf::Max(1, static_cast<int>(e.Size));
				auto cam = app->UnityCamera->transform;
				for (int k = 0; k < n; k++)
				{
					float ang = Mathf::Pi * 2 * k / n;
					auto across = (cam->right() * Mathf::Cos(ang) + cam->up() * Mathf::Sin(ang)) * ahead.magnitude() * 0.6f;
					auto tip = c + (ahead + across) * (0.4f + 1.4f * t);
					Ribbon(c + (ahead + across) * (0.2f + 1.2f * t), tip, 1.2f, e.Color * fade);
				}
				break;
			}
			case FxKind::Beam:
			case FxKind::BeamMiss:
			case FxKind::PointDefense:
			case FxKind::Guns:
			case FxKind::Railgun:
			case FxKind::RailgunMiss:
			{
				auto a = Point(e.Battle, e.A);
				auto bFull = Point(e.Battle, e.B);
				// A beam sweeps onto its target across the first slice of its life instead of
				// appearing full-length the instant it's fired; a kinetic round's own travelling
				// Round entity (see DrawRounds) already reads as motion, so only the beam needs it.
				bool isBeam = e.Kind == FxKind::Beam || e.Kind == FxKind::BeamMiss;
				float sweepT = isBeam ? Mathf::Clamp01(age / Mathf::Max(e.Life * 0.3f, 1e-4f)) : 1.0f;
				auto b = Vector3::Lerp(a, bFull, sweepT);
				float px = e.Kind == FxKind::PointDefense || e.Kind == FxKind::Guns ? 1.6f
					: e.Kind == FxKind::Railgun || e.Kind == FxKind::RailgunMiss ? 1.8f
					: e.Size > 100 ? 4.0f : 2.6f;
				bool heavy = e.Size > 100;
				if (isBeam) Energy(a, b, px, heavy ? 0.018f : 0.009f, e.Color * fade, age);
				else
				{
					float km = e.Kind == FxKind::Railgun || e.Kind == FxKind::RailgunMiss ? 0.0035f : 0.0012f;
					Ribbon(a, b, px * 3.0f, e.Color * fade * 0.18f, HullKm(km * 4));
					Ribbon(a, b, px, e.Color * fade, HullKm(km));
				}

				// Muzzle flash and a brief recoil kick at the gun itself, for every discrete shot
				// (not the continuous point-defence stream).
				if (e.Kind != FxKind::PointDefense)
				{
					constexpr float muzzleWindow = 0.08f;
					if (age < muzzleWindow)
					{
						float k = 1 - age / muzzleWindow;
						Flare(a, 26.0f, heavy ? 0.09f : e.Kind == FxKind::Guns ? 0.02f : 0.05f, Color::Lerp(e.Color, Color::white(), 0.5f) * k * 1.6f, e.Born);
						auto kick = a - (bFull - a).normalized() * PixelSize(a, 7.0f) * k;
						Ribbon(kick, a, px * 1.6f, Color::white() * k * 0.8f);
					}
				}

				// A laser leaves a scorch where it actually hit; a miss has nothing to scorch.
				if (e.Kind == FxKind::Beam)
				{
					// Where it burns: a flickering flare in the beam's colour over molten plate that stays a moment.
					if (sweepT >= 1) Flare(bFull, 18.0f, heavy ? 0.09f : 0.045f, e.Color * fade * (1.1f + 0.4f * Mathf::Sin(age * 90.0f)), age * 3.0f);
					Sprite(bFull, Mathf::Max(PixelSize(bFull, 6.0f), HullKm(heavy ? 0.03f : 0.015f)) * (0.7f + 0.3f * t), Color(1.0f, 0.42f, 0.14f) * fade, Shape::Radial);
				}
				break;
			}
			case FxKind::TachyonLance:
			case FxKind::TachyonLanceMiss:
				DrawLance(e, age, fade);
				break;
			case FxKind::Phaser:
			case FxKind::PhaserMiss:
			{
				// The beam lances out across the first fifth of its life, then holds and fades; it burns a bright
				// spot where it lands on a hull.
				auto a = Point(e.Battle, e.A);
				auto bFull = Point(e.Battle, e.B);
				auto b = Vector3::Lerp(a, bFull, Mathf::Clamp01(age / Mathf::Max(e.Life * 0.2f, 1e-4f)));
				float px = e.Size > 50 ? 3.4f : 1.4f;
				bool lance = e.Size > 50;
				Energy(a, b, px, lance ? 0.012f : 0.006f, e.Color * fade, age);
				Flare(a, lance ? 16.0f : 9.0f, lance ? 0.045f : 0.018f, e.Color * fade * 0.8f, age * 2.0f);
				if (e.Kind == FxKind::Phaser && e.Size > 0)
					Flare(bFull, lance ? 24.0f : 11.0f, lance ? 0.08f : 0.03f, e.Color * fade * (1.2f + 0.4f * Mathf::Sin(age * 60.0f)), age * 4.0f);
				break;
			}
			case FxKind::Plasma:
			case FxKind::PlasmaMiss:
			{
				// The bolt is a short fat streak with a glowing head that flies from the muzzle to where it lands over
				// the first two-thirds of its life, then bursts there (a hit) or flies on and fades (a miss).
				auto a = Point(e.Battle, e.A);
				auto bFull = Point(e.Battle, e.B);
				float flight = Mathf::Clamp01(t / 0.66f);
				auto head = Vector3::Lerp(a, bFull, flight);
				auto tail = Vector3::Lerp(a, bFull, Mathf::Max(0.0f, flight - 0.18f));
				if (flight < 1)
				{
					Ribbon(tail, head, 14.0f, e.Color * 0.22f, HullKm(0.07f));
					Ribbon(tail, head, 5.0f, e.Color * 0.7f, HullKm(0.022f), 4.0f + age * 1.7f);
					Sprite(head, Mathf::Max(PixelSize(head, 14.0f), HullKm(0.05f)), e.Color, Shape::Radial);
					Sprite(head, Mathf::Max(PixelSize(head, 5.0f), HullKm(0.018f)), Color::white() * 1.4f, Shape::Radial);
					if (age < 0.1f) Flare(a, 30.0f, 0.1f, Color::Lerp(e.Color, Color::white(), 0.4f) * (1 - age / 0.1f), e.Born);
				}
				else if (e.Kind == FxKind::Plasma)
				{
					float burst = (t - 0.66f) / 0.34f;
					// The splash grows with what the bolt still carried: a close shot blooms, a long one fizzles.
					float px = Mathf::Lerp(10.0f, 34.0f, Mathf::Clamp01(static_cast<float>(e.Size) / 480.0f));
					float splash = Mathf::Clamp01(static_cast<float>(e.Size) / 480.0f);
					Sprite(bFull, Mathf::Max(PixelSize(bFull, px), HullKm(0.09f * splash)) * (0.6f + burst), e.Color * (1 - burst), Shape::Radial);
					Flare(bFull, px * 1.6f, 0.16f * splash, e.Color * (1 - burst) * 1.3f, e.Born);
					Sprite(bFull, Mathf::Max(PixelSize(bFull, px), HullKm(0.12f * splash)) * (0.5f + burst), e.Color * (1 - burst) * 0.5f, Shape::Ring);
				}
				break;
			}
			case FxKind::ShieldHit:
				DrawShieldHit(e, t, fade);
				break;
			case FxKind::Breach:
			{
				// Atmosphere venting from the hole: a bright puff and a jet streaming outward.
				auto c = Point(e.Battle, e.A);
				auto outward = Point(e.Battle, e.A + (e.A - e.B).Normalized() * (0.3 + 1.2 * t)) - c;
				float r = static_cast<float>(e.Size * app->BattleKmScale()) * (0.3f + t);
				Sprite(c, Mathf::Max(Mathf::Min(r, PixelSize(c, 40)), PixelSize(c, 10)), e.Color * fade * 0.8f, Shape::Radial);
				Ribbon(c, c + outward, 3.0f, e.Color * fade);
				break;
			}
			case FxKind::PodBounce:
			case FxKind::Captured:
			{
				auto c = e.Unit != nullptr && e.Unit->Present() ? Point(e.Battle, e.Unit->Pos) : Point(e.Battle, e.A);
				float r = static_cast<float>(e.Size * 0.8 * app->BattleKmScale()) * (e.Kind == FxKind::Captured ? 0.8f + t : 1.0f);
				Sprite(c, Mathf::Max(r, PixelSize(c, e.Kind == FxKind::Captured ? 22.0f : 10.0f)), e.Color * fade, Shape::Ring);
				break;
			}
			case FxKind::Hail:
			{
				// A hull hailing for terms: a slow-blinking signal ring around it, weapons cold.
				auto c = e.Unit != nullptr && e.Unit->Present() ? Point(e.Battle, e.Unit->Pos) : Point(e.Battle, e.A);
				float r = static_cast<float>(e.Size * 1.1 * app->BattleKmScale());
				float blink = Mathf::Sin(age * 6.0f) > 0 ? 1.0f : 0.35f;
				Sprite(c, Mathf::Max(r, PixelSize(c, 26)), e.Color * fade * blink, Shape::Ring);
				break;
			}
			case FxKind::MineBlast:
			{
				// A fireball swelling to the blast's reach, and its shock ring racing past it.
				auto c = Point(e.Battle, e.A);
				float r = static_cast<float>(e.Size * app->BattleKmScale());
				for (int k = 0; k < 3; k++) Fireball(c, Mathf::Max(Mathf::Min(r * (0.35f + 0.65f * Mathf::Sqrt(t)), PixelSize(c, 110)), PixelSize(c, 14)) * (1.0f - 0.2f * k), Color::white() * 1.1f, static_cast<int>(e.Born * 37.0f) + k * 11, t);
				if (age < 0.18f) Flare(c, 60.0f, static_cast<float>(e.Size) * 0.8f, Color(1.0f, 0.85f, 0.6f) * (1 - age / 0.18f) * PlayerOptions::FlashScale(), e.Born);
				Sprite(c, Mathf::Max(Mathf::Min(r * (0.5f + t), PixelSize(c, 100)), PixelSize(c, 20)), e.Color * fade * 0.6f, Shape::Ring);
				break;
			}
			case FxKind::EmpBurst:
			{
				// A crackling blue shell out to the burst's reach (the interdiction pulse in miniature).
				auto c = Point(e.Battle, e.A);
				float r = static_cast<float>(e.Size * app->BattleKmScale()) * (0.2f + 0.8f * Mathf::Sqrt(t));
				float flicker = 0.75f + 0.25f * Mathf::Sin(age * 60.0f);
				SpriteAt(c, Mathf::Max(r, PixelSize(c, 18)), e.Color * Mathf::Sqrt(fade) * flicker * 1.2f, 7.005f + Mathf::Repeat(age * 1.3f, 0.985f));
				if (age < 0.15f) Flare(c, 46.0f, static_cast<float>(e.Size) * 0.35f, Color(0.8f, 0.95f, 1.0f) * (1 - age / 0.15f) * PlayerOptions::FlashScale(), e.Born);
				break;
			}
			case FxKind::Deployed:
			{
				auto c = Point(e.Battle, e.A);
				Sprite(c, PixelSize(c, 8 + 16 * t), e.Color * fade, Shape::Ring);
				break;
			}
			case FxKind::FlakBurst:
			{
				// A flak shell (U.SPC-T489): a quick tracer out to the burst, then a hot flash and a dirty grey puff
				// swelling to the burst's reach and hanging there as it fades.
				auto a = Point(e.Battle, e.A);
				auto c = Point(e.Battle, e.B);
				constexpr float flight = 0.12f;
				if (age < flight) Ribbon(a, Vector3::Lerp(a, c, age / flight), 1.4f, Color(1.0f, 0.85f, 0.5f) * (1 - age / flight));
				else
				{
					float bt = Mathf::Clamp01((age - flight) / (e.Life - flight));
					// US-T216: a burst is hundreds of metres across at realistic scale, a grey disc swallowing a fighter and the
						// hull behind it: its reach is true, the drawn puff stops at a few dozen pixels.
						float r = Mathf::Min(static_cast<float>(e.Size * app->BattleKmScale()) * (0.35f + 0.65f * Mathf::Sqrt(bt)), PixelSize(c, 34));
					if (bt < 0.2f) Flare(c, 16.0f, 0.05f, e.Color * 1.8f * (1 - bt / 0.2f), e.Born);
					Fireball(c, Mathf::Max(r * 0.8f, PixelSize(c, 7)), Color::white() * 0.9f, static_cast<int>(e.Born * 53.0f), Mathf::Clamp01(bt * 1.6f));
					Sprite(c, Mathf::Max(r, PixelSize(c, 5)), Color(0.55f, 0.5f, 0.45f) * (1 - bt) * 0.7f, Shape::Radial);
				}
				break;
			}
			case FxKind::FtlSpool:
			case FxKind::FtlAbort:
			case FxKind::FtlJump:
				DrawEscapeJump(e, age, t, fade);
				break;
			case FxKind::SectionLost:
				DrawSectionLost(e, age, t, fade);
				break;
			case FxKind::Pulse:
			{
				// The interdiction pulse: a shell racing outward far past the battle.
				auto c = Point(e.Battle, e.A);
				float r = static_cast<float>(e.Size * app->BattleKmScale()) * (0.1f + 3.0f * Mathf::Sqrt(t));
				Sprite(c, Mathf::Max(r, PixelSize(c, 40 + 400 * t)), e.Color * fade, Shape::Ring);
				// US-T1187: and the charge itself leaving the ship that fired it.
				if (age < 0.9f && e.Unit != nullptr)
					SpriteAt(c, HullKm(static_cast<float>(ScaleModel::DrawnLengthKm(e.Unit))) * (0.7f + 4.5f * age), e.Color * (1.0f - age / 0.9f) * 1.4f, 7.005f + Mathf::Repeat(age * 0.8f, 0.985f));
				if (age < 0.3f) Sprite(c, PixelSize(c, 50), Color::white() * (1 - age / 0.3f), Shape::Radial);
				break;
			}
			case FxKind::UnitDestroyed:
			{
				auto c = Point(e.Battle, e.A);
				// US-T1187: by the hull as drawn; its battle length is many times a true-scale fighter's.
				float len = e.Unit != nullptr ? HullKm(static_cast<float>(ScaleModel::DrawnLengthKm(e.Unit))) : static_cast<float>(e.Size * app->BattleKmScale());
				float r = len * (0.6f + 2.2f * Mathf::Sqrt(t));
				// US-T216: the fireball grows with the hull but never past ~160 px, its white flash ~240.
					Sprite(c, Mathf::Max(Mathf::Min(r, PixelSize(c, 160)), PixelSize(c, 24 * (0.5f + t))), e.Color * fade * fade * 0.3f, Shape::Radial); // US-T1187: only the glow about it, the fire is WorldFx's
				// US-T447: the white flash dims for Reduce flashes (the shockwave, embers and cloud are WorldFx's).
				if (age < 0.25f) Sprite(c, Mathf::Max(Mathf::Min(r * 3, PixelSize(c, 240)), PixelSize(c, 60)), Color::white() * (1 - age / 0.25f) * 0.8f * PlayerOptions::FlashScale(), Shape::Radial);
				break;
			}
			default:
			{
				auto c = Point(e.Battle, e.A);
				float r = static_cast<float>(Mathf::Max(0.05f, static_cast<float>(e.Size) * (e.Kind == FxKind::Impact ? 0.002f : 1.0f)) * app->BattleKmScale()) * (0.5f + t);
				float minPx = e.Kind == FxKind::SubsystemDestroyed ? 14.0f : e.Kind == FxKind::Impact ? 5.0f : 6.0f;
				float cap = 0;
				if (e.Unit != nullptr)
				{
					// US-T161: sized from the struck hull's drawn size (hardware is one linear 7 units/km now, so the
					// old km floor and damage-scaled disc swamped a small hull): an impact is a fraction of the hull,
					// growing a little with the damage, and nothing here outgrows the hull.
					float hull = static_cast<float>(app->Scale()->ShipLength(ScaleModel::DrawnLengthKm(e.Unit)));
					if (e.Kind == FxKind::Impact) r = hull * Mathf::Clamp(0.06f + static_cast<float>(e.Size) * 0.00003f, 0.06f, 0.25f) * (0.5f + t);
					else r = Mathf::Min(r, hull * 0.5f);
					cap = hull * 0.5f;
				}
				float rr = Mathf::Max(r, PixelSize(c, minPx));
				if (cap > 0) rr = Mathf::Min(rr, Mathf::Max(cap, PixelSize(c, minPx)));
				Sprite(c, rr, e.Color * fade * 0.55f, Shape::Radial);
				// US-T1187: fire where it struck, and a flare as it lands.
				int seed = static_cast<int>(e.Born * 61.0f) + static_cast<int>(Mathf::Abs(static_cast<float>(e.A.X + e.A.Y)) * 97.0f);
				Fireball(c, rr * 1.15f, Color::white() * 1.15f, seed, t);
				if (age < 0.14f) Flare(c, minPx * 4.0f, 0, Color(1.0f, 0.88f, 0.66f) * (1 - age / 0.14f) * 1.5f, e.Born, rr * 2.6f);
				break;
			}
		}
	}

	void BattleFx::DrawEscapeJump(const Effect& e, float age, float t, float fade)
	{
		// US-T98: a hull spooling its FTL drive to jump out of the fight, and how the charge ends. Each pulse of the charge
		// is a ring drawing in on the hull, wider and brighter the fuller the charge, with a glow at its heart; a broken
		// charge is the ring flickering out; the jump is a white flash where the hull was and a streak along its nose.
		auto at = e.Unit != nullptr && e.Unit->Present() ? e.Unit->Pos : e.A;
		auto c = Point(e.Battle, at);
		float hull = e.Unit != nullptr ? static_cast<float>(app->Scale()->ShipLength(ScaleModel::DrawnLengthKm(e.Unit))) : PixelSize(c, 20);
		switch (e.Kind)
		{
			case FxKind::FtlSpool:
			{
				float charge = Mathf::Clamp01(static_cast<float>(e.Size));
				float r = Mathf::Max(hull * (0.75f + 0.6f * charge) * (1.0f - 0.3f * t), PixelSize(c, 14.0f + 16.0f * charge));
				SpriteAt(c, r, e.Color * fade * (0.45f + 1.1f * charge), 7.005f + Mathf::Repeat(age * 0.9f + charge, 0.985f));
				Sprite(c, Mathf::Max(hull * 0.4f, PixelSize(c, 6.0f)), e.Color * fade * (0.15f + 0.6f * charge), Shape::Radial);
				break;
			}
			case FxKind::FtlAbort:
			{
				float flick = Mathf::Sin(age * 55.0f) > 0 ? 1.0f : 0.3f;
				Sprite(c, Mathf::Max(hull * (1.2f - 0.9f * t), PixelSize(c, 8.0f)), e.Color * fade * flick, Shape::Ring);
				SpriteAt(c, Mathf::Max(hull * (1.2f - 0.9f * t), PixelSize(c, 8.0f)), e.Color * fade, 7.005f + Mathf::Repeat(age * 2.3f, 0.985f));
				if (age < 0.1f) Sprite(c, Mathf::Max(hull * 0.6f, PixelSize(c, 12.0f)), e.Color * (1 - age / 0.1f), Shape::Radial);
				break;
			}
			default:
			{
				auto a = Point(e.Battle, e.A);
				auto b = Point(e.Battle, e.B);
				if (age < 0.2f) Sprite(a, Mathf::Max(hull * 0.9f, PixelSize(a, 30.0f)) * (1 - age / 0.2f), Color::white() * PlayerOptions::FlashScale(), Shape::Radial);
				auto head = Vector3::Lerp(a, b, Mathf::Min(1.0f, t * 3.0f));
				Ribbon(a, head, 7.0f * fade, e.Color * fade);
				Ribbon(a, head, 2.0f * fade, Color::white() * fade);
				break;
			}
		}
	}

	void BattleFx::DrawSectionLost(const Effect& e, float age, float t, float fade)
	{
		// US-T91: a piece of hull breaking off. A flash and a ring of debris where it tore away, then the piece itself
		// (a tumbling cross of dark plate, its broken edge burning) thrown out the way it came away, slowing as it goes,
		// with a thin trail of venting smoke back to where it was.
		auto a = Point(e.Battle, e.A);
		auto b = Point(e.Battle, e.B);
		float size = Mathf::Max(static_cast<float>(app->Scale()->ShipLength(e.Size)), PixelSize(a, 6.0f));
		if (age < 0.3f)
		{
			float k = 1 - age / 0.3f;
			Sprite(a, Mathf::Max(size * 1.4f, PixelSize(a, 18.0f)) * (0.6f + 0.4f * k), Color::white() * 1.8f * k, Shape::Radial);
		}
		if (age < 1.6f) Sprite(a, Mathf::Max(size * (0.6f + 1.8f * age), PixelSize(a, 10.0f + 30.0f * age)), e.Color * (1 - age / 1.6f) * 0.6f, Shape::Ring);
		float travel = 1 - (1 - t) * (1 - t); // fast off the hull, slowing as it drifts clear
		auto c = Vector3::Lerp(a, b, travel);
		Ribbon(a, c, 1.6f, Color(0.45f, 0.42f, 0.4f) * fade * 0.5f);
		// The piece: two crossed slabs turning about its centre in the camera's plane, a different spin per piece.
		auto cam = app->UnityCamera->transform;
		float spin = (1.2f + 0.35f * static_cast<float>((e.Sub + 1) % 4)) * age;
		auto u = (cam->right() * Mathf::Cos(spin) + cam->up() * Mathf::Sin(spin)) * size * 0.5f;
		auto v = (cam->right() * -Mathf::Sin(spin) + cam->up() * Mathf::Cos(spin)) * size * 0.22f;
		auto hull = Color(0.16f, 0.15f, 0.14f) * Mathf::Min(1.0f, fade * 3.0f);
		float wide = Mathf::Max(2.5f, size / Mathf::Max(PixelSize(c, 1.0f), 1e-6f) * 0.35f);
		Ribbon(c - u, c + u, wide, hull);
		Ribbon(c - v, c + v, wide * 0.8f, hull);
		// Its broken edge burns, flickering, until it is far enough off to be cold.
		float flicker = 0.7f + 0.3f * Mathf::Sin(age * 23.0f + e.Sub);
		Sprite(c - u * 0.8f, Mathf::Max(size * 0.25f, PixelSize(c, 4.0f)) * flicker, e.Color * fade, Shape::Radial);
	}

	void BattleFx::DrawLance(const Effect& e, float age, float fade)
	{
		auto a = Point(e.Battle, e.A);
		auto b = Point(e.Battle, e.B);
		float flash = age < 0.1f ? 1 - age / 0.1f : 0;
		Ribbon(a, b, 26.0f * fade + 10.0f * flash, e.Color * 0.12f * fade, HullKm(0.16f) * fade);
		Energy(a, b, 6.0f * fade + 4.0f * flash, 0.026f * (0.4f + 0.6f * fade), e.Color * fade, age);
		Ribbon(a, b, 2.6f, Color::white() * (0.6f * fade + flash), HullKm(0.009f));
		Flare(a, 44.0f, 0.3f * (0.4f + flash), e.Color * (0.5f * fade + flash), 0.1f);
		if (e.Kind == FxKind::TachyonLance)
		{
			Flare(b, 40.0f, 0.26f * (0.6f + 0.4f * fade), e.Color * fade, 0.35f + age);
			Fireball(b, Mathf::Max(PixelSize(b, 14.0f), HullKm(0.1f)) * (0.6f + age), Color(1.0f, 0.75f, 1.0f) * fade, static_cast<int>(e.Born * 41.0f), 1 - fade);
		}
	}

	void BattleFx::DrawShieldHit(const Effect& e, float t, float fade)
	{
		auto u = e.Unit;
		cs::Ref<Subsystem> gen = nullptr;
		if (u != nullptr && u->Combat != nullptr && e.Sub >= 0 && e.Sub < u->Combat->Subsystems.Count())
			gen = u->Combat->Subsystems[e.Sub];
		if (gen == nullptr || u == nullptr || !u->Present())
		{
			auto c0 = u != nullptr && u->Present() ? Point(e.Battle, u->Pos) : Point(e.Battle, e.B);
			float r0 = static_cast<float>(app->Scale()->ShipLength(e.Size) * 0.75);
			Sprite(c0, Mathf::Max(r0, PixelSize(c0, 10)), e.Color * fade, Shape::Ring);
			return;
		}
		float charge = static_cast<float>(gen->ShieldFraction());
		if (charge <= 0) return;
		auto tint = ShipView::ShieldColor(charge);
		auto color = Color(tint.r, tint.g, tint.b, 1.0f) * (tint.a * fade);

		auto centre = Point(e.Battle, u->Pos);
		float shellR = static_cast<float>(app->Scale()->ShipLength(ScaleModel::DrawnLengthKm(u)) * BubbleRadius);
		if (shellR < PixelSize(centre, 14))
		{
			Sprite(centre, Mathf::Max(shellR, PixelSize(centre, 10)), color, Shape::Ring);
			return;
		}

		auto d = e.Local.LengthSquared() > 1e-12 ? e.Local.Normalized() : DVec3(0, 0, 1);
		auto reference = cs::Math::Abs(d.Y) < 0.9 ? DVec3(0, 1, 0) : DVec3(1, 0, 0);
		auto t1 = DVec3::Cross(reference, d).Normalized();
		auto t2 = DVec3::Cross(d, t1);
		double k = cs::Math::Tan(BubbleHalfAngleDeg * Mathf::Deg2Rad);
		float z = static_cast<float>(Shape::Bubble) + Mathf::Min(t, 0.999f);
		int i0 = vertices.Count();
		for (int j = 0; j <= BubbleGrid; j++)
		{
			float v = static_cast<float>(j) / BubbleGrid;
			for (int i = 0; i <= BubbleGrid; i++)
			{
				float uu = static_cast<float>(i) / BubbleGrid;
				auto dir = (d + (t1 * (uu * 2 - 1) + t2 * (v * 2 - 1)) * k).Normalized();
				vertices.Add(Point(e.Battle, u->PointLocal(dir * BubbleRadius)));
				colors.Add(color);
				uvs.Add(Vector3(uu, v, z));
			}
		}
		int row = BubbleGrid + 1;
		for (int j = 0; j < BubbleGrid; j++)
			for (int i = 0; i < BubbleGrid; i++)
			{
				int a = i0 + j * row + i;
				indices.Add(a);
				indices.Add(a + 1);
				indices.Add(a + row + 1);
				indices.Add(a);
				indices.Add(a + row + 1);
				indices.Add(a + row);
			}
	}

	void BattleFx::DrawMissiles(const cs::Ref<Battle>& b)
	{
		for (const auto& m : b->Missiles)
		{
			if (m->Gone || !app->PerceivesInBattle(b, m->Pos, ShotSeenKm)) continue; // US-T1222
			auto p = Point(b, m->Pos);
			auto side = m->Side >= 0 && m->Side < 2 ? b->SideLeaders[m->Side] : nullptr;
			auto c = side != nullptr ? Color::Lerp(Color(side->Color.R, side->Color.G, side->Color.B), Color::white(), 0.6f) : Color::white();
			bool pod = m->Kind == MissileKind::Pod;
			if (pod) c = Color(1.0f, 0.75f, 0.35f);
			if (m->Kind == MissileKind::Antimatter)
			{
				// An antimatter torpedo (U.SPC-T489): a pulsing violet star with a long glowing wake.
				// (C#'s m.GetHashCode() is the object's identity hash, only a per-missile phase: the pointer stands in.)
				int hash = static_cast<int>(reinterpret_cast<std::uintptr_t>(m.get()));
				float pulse = 0.8f + 0.2f * Mathf::Sin(Time::unscaledTime * 14.0f + hash);
				auto violet = Color::Lerp(Color(0.75f, 0.4f, 1.0f), c, 0.25f);
				Sprite(p, Mathf::Max(PixelSize(p, 11 * pulse), HullKm(0.03f * pulse)), violet * 1.8f, Shape::Radial);
				Sprite(p, Mathf::Max(PixelSize(p, 4), HullKm(0.01f)), Color::white() * 1.6f, Shape::Radial);
				Flare(p, 30.0f * pulse, 0.09f * pulse, violet * 1.3f, Time::unscaledTime * 0.35f);
				Trail(b, m->Pos, m->Vel, 4.0, 1.8f, violet);
				continue;
			}
			if (m->Kind == MissileKind::Breacher)
			{
				// A Breacher round (U.SPC-T466): a big, hot slug in the firing side's colour with a long straight wake,
				// round its own round model (EmbeddedPods, U.SPC-T517).
				auto slug = Color::Lerp(c, Color(1.0f, 0.85f, 0.6f), 0.5f);
				Sprite(p, PixelSize(p, 9), slug * 1.6f, Shape::Radial);
				Flare(p, 20.0f, 0.05f, slug, Time::unscaledTime * 0.5f);
				Trail(b, m->Pos, m->Vel, 1.5, 2.0f, slug);
				continue;
			}
			if (m->Kind == MissileKind::Interceptor)
			{
				// An interceptor (U.SPC-T489): a small, hot blue-white dart with a short, thin streak.
				auto ice = Color(0.65f, 0.9f, 1.0f);
				Sprite(p, Mathf::Max(PixelSize(p, 3.5f), HullKm(0.006f)), ice * 1.6f, Shape::Radial);
				Flare(p, 9.0f, 0.02f, ice, Time::unscaledTime);
				Trail(b, m->Pos, m->Vel, 0.8, 0.6f, ice);
				continue;
			}
			if (m->Kind == MissileKind::Rocket)
			{
				// A dumb-fire rocket (US-T101): a small hot motor flame on a long, widening grey smoke trail that thins
				// to nothing behind it.
				Sprite(p, Mathf::Max(PixelSize(p, 3.0f), HullKm(0.006f)), Color(1.0f, 0.8f, 0.45f) * 1.8f, Shape::Radial);
				Flare(p, 9.0f, 0.022f, Color(1.0f, 0.7f, 0.35f) * 1.2f, Time::unscaledTime);
				auto smoke = Color(0.62f, 0.6f, 0.58f);
				auto prev = p;
				for (int k = 1; k <= 4; k++)
				{
					auto next = Point(b, m->Pos - m->Vel * (0.12 * k));
					Ribbon(next, prev, 1.4f + 1.1f * k, smoke * (0.55f - 0.12f * k), HullKm(0.004f + 0.004f * k));
					prev = next;
				}
				continue;
			}
			if (m->Kind == MissileKind::Hive)
			{
				// A hive round before it splits (US-T101): a fat amber casing, its seekers' lights winking along it.
				auto amber = Color::Lerp(Color(1.0f, 0.7f, 0.25f), c, 0.2f);
				float wink = Mathf::Sin(Time::unscaledTime * 22.0f) > 0 ? 1.0f : 0.6f;
				Sprite(p, PixelSize(p, 7.0f), amber * 1.5f * wink, Shape::Radial);
				Ribbon(Point(b, m->Pos - m->Vel * 2.0), p, 2.0f, amber * 0.5f);
				continue;
			}
			if (m->Kind == MissileKind::HiveMicro)
			{
				// A hive seeker (US-T101): a tiny amber spark on a short, thin streak, one of a swarm.
				auto amber = Color(1.0f, 0.75f, 0.3f);
				Sprite(p, PixelSize(p, 2.5f), amber * 1.6f, Shape::Radial);
				Ribbon(Point(b, m->Pos - m->Vel * 0.6), p, 0.8f, amber * 0.55f);
				continue;
			}
			bool emp = m->Kind == MissileKind::Emp;
			if (emp) c = Color(0.45f, 0.85f, 1.0f);
			float big = pod ? 1.7f : m->Torpedo ? 1.5f : 1.0f;
			// US-T1187: the motor: a white-hot point with a flare, a short hard flame, and a smoke trail widening and thinning out.
			Sprite(p, Mathf::Max(PixelSize(p, pod ? 8.0f : m->Torpedo ? 7.0f : 5.0f), HullKm(0.012f * big)), c * 1.4f, Shape::Radial);
			Flare(p, 11.0f * big, 0.03f * big, c * (1.0f + 0.25f * Mathf::Sin(Time::unscaledTime * 47.0f)), Time::unscaledTime * 0.7f);
			Ribbon(Point(b, m->Pos - m->Vel * (0.06 * big)), p, 3.0f * big, Color::Lerp(c, Color::white(), 0.4f) * 1.3f, HullKm(0.008f * big), 4.0f + Mathf::Repeat(Time::unscaledTime * 2.0f, 0.99f));
			Trail(b, m->Pos, m->Vel, pod ? 4.0 : m->Torpedo ? 3.0 : 2.0, big, Color::Lerp(c, Color(0.6f, 0.6f, 0.62f), 0.65f));
		}
	}

	void BattleFx::DrawRounds(const cs::Ref<Battle>& b)
	{
		for (const auto& r : b->Rounds)
		{
			if (r->Gone || !app->PerceivesInBattle(b, r->Pos, ShotSeenKm)) continue; // US-T1222
			auto p = Point(b, r->Pos);
			auto side = r->Side >= 0 && r->Side < 2 ? b->SideLeaders[r->Side] : nullptr;
			auto faction = side != nullptr ? Color(side->Color.R, side->Color.G, side->Color.B) : Color::white();
			if (r->Tracer)
			{
				// A vulcan's round (US-T101): every one a tracer, a long hot orange-red streak.
				auto hot = Color(1.0f, 0.5f, 0.2f) * 2.0f;
				Sprite(p, Mathf::Max(PixelSize(p, 2.2f), HullKm(0.0025f)), hot, Shape::Radial);
				Ribbon(Point(b, r->Pos - r->Vel * 0.03), p, 1.6f, hot * 0.8f, HullKm(0.002f));
				continue;
			}
			auto c = r->Railgun ? Color::Lerp(Color::white(), Color(0.75f, 0.85f, 1.0f), 0.3f) * 2.2f
				: Color::Lerp(faction, Color(1.0f, 0.9f, 0.6f), 0.5f);
			Sprite(p, Mathf::Max(PixelSize(p, r->Railgun ? 3.0f : 2.0f), HullKm(r->Railgun ? 0.007f : 0.0025f)), c * 1.2f, Shape::Radial);
			auto tail = Point(b, r->Pos - r->Vel * (r->Railgun ? 0.05 : 0.03));
			if (r->Railgun) Ribbon(tail, p, 6.0f, c * 0.14f, HullKm(0.03f));
			Ribbon(tail, p, r->Railgun ? 1.8f : 1.4f, c * 0.8f, HullKm(r->Railgun ? 0.006f : 0.002f));
		}
	}

	void BattleFx::DrawMines(const cs::Ref<Battle>& b)
	{
		float now = Time::unscaledTime;
		for (const auto& m : b->Mines)
		{
			if (m->Gone || !app->PerceivesInBattle(b, m->Pos, ShotSeenKm)) continue; // US-T1222
			auto p = Point(b, m->Pos);
			auto c = SideColour(b, m->Side, Color(1.0f, 0.35f, 0.25f));
			float blink = m->Armed() ? (Mathf::Sin(now * 9.0f) > 0 ? 1.3f : 0.35f) : 0.4f;
			Sprite(p, PixelSize(p, 4.0f), c * blink, Shape::Radial);
		}
	}

	Color BattleFx::SideColour(const cs::Ref<Battle>& b, int side, Color fallback)
	{
		auto f = side >= 0 && side < 2 ? b->SideLeaders[side] : nullptr;
		return f != nullptr ? Color::Lerp(Color(f->Color.R, f->Color.G, f->Color.B), Color::white(), 0.35f) : fallback;
	}

	Vector3 BattleFx::Point(const cs::Ref<Battle>& b, DVec3 local) { return app->Relative(app->BattleScene(b, local)); }

	float BattleFx::PixelSize(Vector3 p, float pixels) { return pixels * Mathf::Max(p.magnitude(), 1e-6f) / static_cast<float>(app->PixelsPerUnitAtUnitDistance()); }

	void BattleFx::Sprite(Vector3 c, float radius, Color color, Shape shape)
	{
		auto cam = app->UnityCamera->transform;
		auto right = cam->right() * radius;
		auto up = cam->up() * radius;
		Quad(c - right - up, c + right - up, c + right + up, c - right + up, color, shape);
	}

	float BattleFx::HullKm(float km) { return static_cast<float>(app->Scale()->ShipLength(km)); }

	void BattleFx::Energy(Vector3 a, Vector3 b, float pixels, float km, Color color, float age)
	{
		// US-T1187: three layers: a soft wash of its light, the beam with energy running down it, and a white heart.
		Ribbon(a, b, pixels * 4.5f, color * 0.16f, HullKm(km * 5.0f));
		Ribbon(a, b, pixels * 1.5f, color, HullKm(km * 1.5f), 4.005f + Mathf::Repeat(age * 1.7f, 0.985f));
		// The core is the beam's own colour run hot, not white, so a side's fire is told by its colour.
		float peak = Mathf::Max(color.r, Mathf::Max(color.g, color.b));
		if (peak > 1e-4f) Ribbon(a, b, pixels * 0.5f, Color::Lerp(color * (1.0f / peak), Color::white(), 0.35f) * Mathf::Clamp01(peak) * 0.8f, HullKm(km * 0.4f));
	}

	void BattleFx::Flare(Vector3 c, float pixels, float km, Color color, float turn, float radius)
	{
		SpriteAt(c, Mathf::Max(radius, Mathf::Max(PixelSize(c, pixels), HullKm(km))), color, 5.005f + Mathf::Repeat(turn, 0.985f)); // never the whole number: rounding turns it into the beam's shape
	}

	void BattleFx::Fireball(Vector3 c, float radius, Color color, int seed, float age)
	{
		SpriteAt(c, radius, color, 10.0f + static_cast<float>(((seed % 64) + 64) % 64) + Mathf::Clamp(age, 0.005f, 0.995f));
	}

	void BattleFx::Trail(const cs::Ref<Battle>& b, DVec3 at, DVec3 vel, double seconds, float big, Color color)
	{
		constexpr int Pieces = 7;
		auto prev = Point(b, at);
		for (int k = 1; k <= Pieces; k++)
		{
			float f = static_cast<float>(k) / Pieces;
			auto next = Point(b, at - vel * (seconds * f * f));
			Ribbon(next, prev, (1.4f + 2.6f * f) * big, color * (0.6f * (1 - f) * (1 - f) + 0.02f), HullKm((0.006f + 0.02f * f) * big));
			prev = next;
		}
	}

	void BattleFx::SpriteAt(Vector3 c, float radius, Color color, float shape)
	{
		auto cam = app->UnityCamera->transform;
		auto right = cam->right() * radius;
		auto up = cam->up() * radius;
		int i = vertices.Count();
		vertices.Add(c - right - up);
		vertices.Add(c + right - up);
		vertices.Add(c + right + up);
		vertices.Add(c - right + up);
		AddCorners(color, shape);
		Indices(i);
	}

	void BattleFx::Ribbon(Vector3 a, Vector3 b, float pixels, Color color, float width, float shape)
	{
		auto mid = (a + b) * 0.5f;
		auto along = b - a;
		if (along.sqrMagnitude() < 1e-12f) return;
		auto side = Vector3::Cross(along, mid).normalized();
		// Never thinner than its pixels far off, never thinner than itself close by (US-T1187).
		float wa = Mathf::Max(PixelSize(a, pixels), width) * 0.5f, wb = Mathf::Max(PixelSize(b, pixels), width) * 0.5f;
		int i = vertices.Count();
		vertices.Add(a - side * wa);
		vertices.Add(b - side * wb);
		vertices.Add(b + side * wb);
		vertices.Add(a + side * wa);
		AddCorners(color, shape);
		Indices(i);
	}

	void BattleFx::Quad(Vector3 a, Vector3 b, Vector3 c, Vector3 d, Color color, Shape shape)
	{
		int i = vertices.Count();
		vertices.Add(a);
		vertices.Add(b);
		vertices.Add(c);
		vertices.Add(d);
		AddCorners(color, static_cast<float>(shape));
		Indices(i);
	}

	void BattleFx::AddCorners(Color color, float z)
	{
		for (int k = 0; k < 4; k++) colors.Add(color);
		uvs.Add(Vector3(0, 0, z));
		uvs.Add(Vector3(1, 0, z));
		uvs.Add(Vector3(1, 1, z));
		uvs.Add(Vector3(0, 1, z));
	}

	void BattleFx::Indices(int i)
	{
		indices.Add(i);
		indices.Add(i + 1);
		indices.Add(i + 2);
		indices.Add(i);
		indices.Add(i + 2);
		indices.Add(i + 3);
	}
}
