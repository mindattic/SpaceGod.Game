#pragma once
// US-T1227: what a player has done, kept on their profile across every game they start: a list fed by the pilot's career
// (kills, medals, rank, missions), the god's Influence (its level, contracts, discoveries) and the ships they own.
//
// It only reads the world: earned here, on this machine, for this profile, so a co-op peer keeps their own list and nothing
// of it is in a save. An older save loaded earns at once what it already holds.

#include "Cs/Cs.h"

namespace SpaceGod
{
	class UnitySpaceApp;

	class Achievements final
	{
	public:
		struct Entry
		{
			cs::String Id, Name, What;
			/// <summary>The count that earns it, of the figure it is about.</summary>
			int Goal = 1;
			int (*Have)(UnitySpaceApp& app) = nullptr;
		};

		static const cs::List<Entry>& All();

		/// <summary>The day this profile earned <paramref name="id"/> ("2026-12-22"), or empty.</summary>
		static cs::String EarnedOn(const cs::String& id);
		static int EarnedCount();

		/// <summary>Once a frame after the app's Update (null in a scene without it): every few seconds, what is newly earned is
		/// written to the profile and toasted. Never in a scripted run.</summary>
		static void Poll(UnitySpaceApp* app);
	};
}
