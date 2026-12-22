#include "Audio/SeatSounds.h"
#include "Audio/GameAudio.h"
#include "Audio/SynthSound.h"
#include "UnitySpaceApp.h"

#include "Combat/Battle.h"
#include "Combat/War.h"
#include "Embodiment/EvaPilot.h"
#include "Embodiment/MechWalker.h"
#include "Embodiment/RepairWorker.h"
#include "World.h"

#include "HAL/PlatformTime.h"

#include <algorithm>
#include <cmath>
#include <unordered_map>

using namespace SpaceGod::Core;
using SpaceGod::UnityCompat::Vector3;

namespace SpaceGod::Audio::SeatSounds
{
	namespace
	{
		using namespace Synth;

		constexpr double TwoPi = 6.283185307179586;

		/// A mech not held is heard at full within this many of its own heights and out of hearing past the second.
		constexpr float NearHeights = 5.0f, FarHeights = 90.0f;
		/// The most of the walk cycle between two frames that is still heard as a step (more is a jump of the clock).
		constexpr double MaxPhaseStep = 0.45;

		const SoundClip& Footfall()
		{
			static const SoundClip clip = []
			{
				// The sole through the plating: a heavy low knock, the plate ringing after it, the ankle's hiss.
				auto b = Buffer(0.5f);
				Tone(b, 0, 0.22f, 78, 34, 1.0f, Wave::Sine, 0.001f);
				Noise(b, 0, 0.05f, 0.7f, 0.5f, 0.0005f, 81);
				Tone(b, 0.01f, 0.35f, 310, 296, 0.12f, Wave::Triangle, 0.001f);
				Tone(b, 0.01f, 0.28f, 437, 425, 0.07f, Wave::Sine, 0.001f);
				Noise(b, 0.12f, 0.2f, 0.12f, 0.9f, 0.03f, 82);
				return Finish(b, "MechFootfall", 0.75f);
			}();
			return clip;
		}

		const SoundClip& Landing()
		{
			static const SoundClip clip = []
			{
				auto b = Buffer(1.1f);
				Tone(b, 0, 0.5f, 70, 24, 1.0f, Wave::Sine, 0.001f);
				Noise(b, 0, 0.18f, 0.9f, 0.4f, 0.0005f, 83);
				Tone(b, 0.01f, 0.8f, 205, 196, 0.16f, Wave::Triangle, 0.001f);
				Noise(b, 0.15f, 0.7f, 0.2f, 0.85f, 0.08f, 84);
				return Finish(b, "MechLanding", 0.85f);
			}();
			return clip;
		}

		/// White noise, the same every run.
		struct White
		{
			std::uint32_t state;
			float low = 0;
			explicit White(std::uint32_t seed) : state(seed) {}
			float Next()
			{
				state ^= state << 13; state ^= state >> 17; state ^= state << 5;
				return static_cast<float>(state) / 2147483648.0f - 1.0f;
			}
			float Low(float a) { low += a * (Next() - low); return low; }
		};

		/// A seamless two-second loop (FinishLoop cross-fades the 20 ms made past the end into the start).
		template <class F>
		SoundClip Loop(const char* name, float peak, F sample)
		{
			std::vector<float> b(static_cast<size_t>(2 * Rate + Rate / 50));
			for (size_t i = 0; i < b.size(); i++) b[i] = sample(static_cast<double>(i) / Rate);
			return FinishLoop(std::move(b), name, peak);
		}

		const SoundClip& JetsLoop()
		{
			static const SoundClip clip = [] { White n(85); return Loop("MechJets", 0.6f, [&n](double t)
			{
				const float flutter = 0.85f + 0.15f * static_cast<float>(std::sin(TwoPi * 17.0 * t));
				return flutter * n.Low(0.28f) * 1.5f + 0.18f * static_cast<float>(std::sin(TwoPi * 62.0 * t));
			}); }();
			return clip;
		}

		const SoundClip& TorchLoop()
		{
			// An arc on plate, felt through the suit: a mains buzz broken up by spatter.
			static const SoundClip clip = [] { White n(86), gate(87); return Loop("RepairTorch", 0.45f, [&n, &gate](double t)
			{
				const float arc = std::clamp(0.55f + 6.0f * gate.Low(0.004f), 0.1f, 1.0f);
				const float buzz = std::sin(TwoPi * 100.0 * t) > 0 ? 0.22f : -0.22f;
				return arc * (n.Next() * 0.35f + buzz + 0.1f * static_cast<float>(std::sin(TwoPi * 2400.0 * t)));
			}); }();
			return clip;
		}

		/// The show's own times (Views::PossessionTune): the motes cross in the first second, the hull lights at about 1.05 s.
		const SoundClip& CrossingIn()
		{
			static const SoundClip clip = []
			{
				auto b = Buffer(2.7f);
				Noise(b, 0, 1.2f, 0.2f, 0.8f, 0.7f, 88);
				Tone(b, 0.05f, 1.1f, 330, 660, 0.22f, Wave::Sine, 0.6f);
				Tone(b, 0.05f, 1.1f, 495, 990, 0.14f, Wave::Sine, 0.6f);
				Tone(b, 0.95f, 1.7f, 220, 218, 0.4f, Wave::Sine, 0.12f);
				Tone(b, 0.95f, 1.6f, 330, 328, 0.25f, Wave::Sine, 0.15f);
				Tone(b, 0.95f, 1.2f, 55, 52, 0.5f, Wave::Sine, 0.05f);
				return Finish(b, "PossessionIn", 0.5f);
			}();
			return clip;
		}

		const SoundClip& CrossingOut()
		{
			static const SoundClip clip = []
			{
				auto b = Buffer(2.0f);
				Tone(b, 0, 0.7f, 220, 215, 0.35f, Wave::Sine, 0.04f);
				Tone(b, 0.1f, 1.6f, 660, 300, 0.22f, Wave::Sine, 0.15f);
				Tone(b, 0.1f, 1.5f, 990, 450, 0.12f, Wave::Sine, 0.15f);
				Noise(b, 0.1f, 1.7f, 0.18f, 0.7f, 0.3f, 89);
				return Finish(b, "PossessionOut", 0.45f);
			}();
			return clip;
		}

		struct MechHeard
		{
			double phase = 0, sinceLanding = 0;
			LoopId jets = 0;
			bool here = false;
		};

		struct Heard
		{
			const void* world = nullptr;
			std::unordered_map<const MechWalker*, MechHeard> mechs;
			LoopId torch = 0;
			bool showing = false, entering = false, held = false;
			float showT = 0;
		} heard;

		void StopEverything()
		{
			for (auto& [mech, h] : heard.mechs) GameAudio::StopLoop(h.jets, 0.2f);
			GameAudio::StopLoop(heard.torch, 0.1f);
			heard = Heard();
		}

		void StepMechs(UnitySpaceApp* app)
		{
			for (auto& [mech, h] : heard.mechs) h.here = false;
			const auto mine = cs::As<MechWalker>(app->Seat());
			for (const auto& battle : app->World()->War->Battles)
			{
				if (battle == nullptr || battle->Over) continue;
				for (const auto& m : MechWalker::DeployedIn(battle))
				{
					DVec3 scene, up, forward;
					double height = 0;
					if (!app->MechPose(m, scene, up, forward, height)) continue;
					const Vector3 rel = app->Relative(scene);
					const bool held = m == mine;
					const float h = static_cast<float>(height);
					const bool known = heard.mechs.count(m.get()) != 0;
					MechHeard& was = heard.mechs[m.get()];
					was.here = true;
					if (!held && rel.magnitude() > h * FarHeights)
					{
						GameAudio::StopLoop(was.jets, 0.3f);
						was.jets = 0;
						was.phase = m->GaitPhase;
						was.sinceLanding = m->SinceLanding;
						continue;
					}
					auto play = [&](const SoundClip& clip, float volume, float pitch)
					{
						if (held) GameAudio::Play2D(clip, AudioBus::Effects, volume, pitch);
						else GameAudio::Play3D(clip, AudioBus::Effects, rel, volume, pitch, h * NearHeights, h * FarHeights);
					};
					if (known)
					{
						// The legs are half a cycle apart, so a sole comes down at each half of it (MechView::Pose).
						const double step = m->GaitPhase - was.phase;
						if (m->OnHull() && step > 0 && step < MaxPhaseStep && std::floor(m->GaitPhase * 2) != std::floor(was.phase * 2))
							play(Footfall(), 0.8f, std::fmod(std::floor(m->GaitPhase * 2), 2.0) == 0 ? 1.0f : 0.94f);
						if (m->OnHull() && m->SinceLanding < was.sinceLanding) play(Landing(), 0.95f, 1.0f);
					}
					was.phase = m->GaitPhase;
					was.sinceLanding = m->SinceLanding;
					if (m->JetsLit)
					{
						if (was.jets == 0 || !GameAudio::LoopPlaying(was.jets))
							was.jets = GameAudio::StartLoop(JetsLoop(), AudioBus::Effects, held ? 0.6f : 0.7f, !held, rel, h * NearHeights, h * FarHeights);
						else if (!held) GameAudio::SetLoopPosition(was.jets, rel);
					}
					else if (was.jets != 0)
					{
						GameAudio::StopLoop(was.jets, 0.15f);
						was.jets = 0;
					}
				}
			}
			for (auto i = heard.mechs.begin(); i != heard.mechs.end();)
			{
				if (i->second.here) { ++i; continue; }
				GameAudio::StopLoop(i->second.jets, 0.2f);
				i = heard.mechs.erase(i);
			}
		}

		void StepTorch(UnitySpaceApp* app)
		{
			// When the torch's spark is drawn (Views::EvaWorkerView::Update).
			const auto worker = cs::As<RepairWorker>(app->Seat());
			const auto pilot = cs::As<EvaPilot>(app->Seat());
			const bool lit = worker != nullptr ? worker->Job != nullptr : pilot != nullptr && pilot->Latched != nullptr && pilot->Along >= EvaPilot::WarheadAt;
			if (lit && (heard.torch == 0 || !GameAudio::LoopPlaying(heard.torch))) heard.torch = GameAudio::StartLoop(TorchLoop(), AudioBus::Effects, 0.4f);
			else if (!lit && heard.torch != 0)
			{
				GameAudio::StopLoop(heard.torch, 0.12f);
				heard.torch = 0;
			}
		}

		void StepPossession(UnitySpaceApp* app)
		{
			const bool showing = app->PossessionShowing(), entering = app->PossessionEntering();
			const float t = app->PossessionT();
			if (showing && (!heard.showing || entering != heard.entering || t < heard.showT))
			{
				// From one seat straight to the next the show runs faster, and its sound with it.
				const float pitch = entering && heard.held ? 1.35f : 1.0f;
				GameAudio::Play2D(entering ? CrossingIn() : CrossingOut(), AudioBus::Effects, 0.55f, pitch);
			}
			heard.showing = showing;
			heard.entering = entering;
			heard.showT = t;
			heard.held = app->IsPiloting() || app->IsSeated();
		}
	}

	void Poll(UnitySpaceApp* app)
	{
		if (app == nullptr || app->Galaxy == nullptr || app->ActiveSystem == nullptr || app->World() == nullptr || !GameAudio::Enabled())
		{
			StopEverything();
			return;
		}
		if (heard.world != app->World().get())
		{
			StopEverything();
			heard.world = app->World().get();
			// A seat already held in a save just loaded is not a crossing.
			heard.showing = app->PossessionShowing();
			heard.entering = app->PossessionEntering();
			heard.showT = app->PossessionT();
		}
		StepMechs(app);
		StepTorch(app);
		StepPossession(app);
	}
}
