#pragma once
// US-T1186: the asset catalogue (Data/Assets/Assets.json): every ship, station, weapon, explosion, drive and world piece the
// owner signs off before the game is published, each with how the Developer Scene stages it. SpaceGod.Studio's sign-off board
// reads the same file. docs/DeveloperScene.md has the format.

#include "CoreMinimal.h"

#include <vector>

namespace SpaceGod::DevScene
{
	/// One thing that happens in a stage, <c>At</c> seconds into its loop.
	struct DevCue
	{
		double At = 0;
		/// A battle effect's FxKind name ("Beam"), or an action ("missile", "round", "kill", "boost"...: DevScene.cpp's Fire).
		FString Do;
		/// The effect's size as the fight gives it (damage for a shot or a hit, km for a burst); negative: the kind's own.
		double Size = -1;
		int Count = 1;
		double Every = 0.2;
		/// What a shot does where it lands: "hull", "shield" or "none"; <c>After</c> seconds later.
		FString Hit = TEXT("hull");
		double After = 0;
		double Damage = 120;
		/// A projectile's seconds from the muzzle to the target; and which kind it is ("Torpedo", "railgun").
		double Flight = 4;
		FString Kind;
		/// Fired by the target at the subject instead.
		bool Back = false;
		/// Where on (or off) the hull, in its own lengths: right, up, forward.
		double X = 0, Y = 0, Z = 0;
		bool HasPlace = false;
	};

	struct DevStage
	{
		/// "scene" (hulls and cues, below), "station", "tour" (a showcase stop by id) or "console" (a command's own staging).
		FString Kind = TEXT("scene");
		FString Subject, SubjectFaction = TEXT("Sol");
		FString Target, TargetFaction = TEXT("RivalA");
		/// Between the two hulls, km; not positive: three of the longer hull's lengths.
		double GapKm = 0;
		/// The target lies across the line of fire (its flank showing) unless it faces the subject.
		bool TargetFaces = false;
		/// What the camera frames: "both", "subject", "target", "round" (the projectile in flight) or "gate".
		FString Frame = TEXT("subject");
		double Azimuth = 35, Elevation = 18, Distance = 1, Turn = 0;
		/// sg.ThrustersLit from the start: 0 off, 1 every jet, 2 the main engines.
		int Lit = 0;
		FString Tour, Command;
		std::vector<DevCue> Cues;
	};

	struct DevAsset
	{
		FString Id, Name, Category, Look;
		double Seconds = 6;
		/// The moments the sign-off board's stills are taken, seconds into the loop.
		std::vector<double> Shots;
		DevStage Stage;
	};

	class DevCatalog final
	{
	public:
		/// The catalogue, read on first use: beside the packaged game (Assets/Assets.json), else the repo's Data/Assets.
		static const std::vector<DevAsset>& All();
		static FString Path();
		/// An asset's place by its id (ignoring case), or by a unique start of it; -1 for none.
		static int Find(const FString& id);
		/// Why the catalogue could not be read, empty when it was.
		static const FString& Problem();
	};
}
