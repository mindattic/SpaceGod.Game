#pragma once

namespace SpaceGod { class UnitySpaceApp; }

namespace SpaceGod::Audio
{
	/// The interface's feedback sounds (US-T244), all on the Interface bus (so Settings > Audio > Interface volume sets
	/// them) and all local to this machine; silent wherever GameAudio is (no device, -muted, capture and other scripted
	/// runs unless -GameAudio).
	///
	/// - Every GUI::Button and GUI::Toggle on every screen (the main menu, pause menu, HUD, boards, galaxy map, dev menu;
	///   tabs are buttons too) hovers and presses through the GUI's control-sound hook, which this installs at start-up.
	/// - Poll, once a frame after the app's Update (the actor's Step, on every co-op peer), hears what changed: a panel
	///   opened or closed, a toast, a news report, an incoming hail, a comms line, a contract taken, completed or failed,
	///   credits gained or spent.
	/// - SaveDone is called where a save finishes (UnitySpaceApp::SaveTo and a toasted autosave).
	/// - US-T751: HitConfirm is called by the HUD's hit feedback (UI/Hud.Hits.cpp) when the held unit's own fire lands or
	///   a hull it hit falls: a cue per kind, heard over the battle's own impacts.
	/// - US-T1157: PipChange is called by the HUD when the held seat's pips move.
	/// - US-T1178: Focus is called where the god's camera sets off to frame a target (F, the HUD's Focus).
	namespace InterfaceSounds
	{
		/// US-T751: what the held unit's fire did: struck a shield, the hull, an exposed weak point, or downed the hull
		/// (destroyed) or left it crippled or striking its colours.
		enum class HitCue : unsigned char { Shield, Hull, WeakPoint, Kill, Disabled };

		void Poll(UnitySpaceApp* app);
		void SaveDone();
		void HitConfirm(HitCue cue);
		/// US-T1157: the held seat's reactor split moved (a pip to weapons, shields or engines, a preset): a short click,
		/// called by the HUD (UI/Hud.Radar.cpp TrackPips).
		void PipChange();
		/// US-T1178: the camera sets off to frame the selection: a soft rising sweep under the camera's flight.
		void Focus();
	}
}
