#pragma once
// US-T1238: changing a world: a project of years in three stages (air, water, life), paid for and supplied day by day by
// whoever holds the world, that lets it hold more people and grow more food, and shows on its globe.

#include "Cs/Cs.h"
#include "Persistence/Serializable.h"

namespace SpaceGod::Core
{
	class Faction;
	class Polities;
	class RangeSetting;
	class Settlement;
	class ToggleSetting;
	class World;
	enum class Good : int;

	/// <summary>One world being changed, or changed (<see cref="Progress"/> 1).</summary>
	class SPACEGODCORE_API TerraformProject final
	{
	public:
		int Body = -1;
		/// <summary>0..1 over the whole project; each third is a stage.</summary>
		double Progress = 0;
		double StartedJd = 0;
		/// <summary>Stopped by its keeper: what is done stays done.</summary>
		bool Paused = false;
		/// <summary>How well it was paid and supplied on its last day, 0..1.</summary>
		double Supply = 1;

		bool Done() const { return Progress >= 1; }
		int Stage() const { return cs::Math::Min(2, static_cast<int>(Progress * 3)); }

		SG_SERIALIZABLE(TerraformProject);
	};

	/// <summary>
	/// The worlds of one system being terraformed (US-T1238). A project belongs to its world: whoever holds the world's
	/// biggest settlement pays for it, takes its goods out of that port's stock and may stop it. Each stage done raises what
	/// the settlements there can house (<see cref="Settlement.InitialPopulation"/>) and their farms. Made only when a project is
	/// started, by the player from COMMAND or by a rich power at peace (<see cref="Consider"/>), so the Bench never has one.
	/// </summary>
	class SPACEGODCORE_API Terraforming final
	{
	public:
		cs::List<cs::Ref<TerraformProject>> Projects;

		/// <summary>What a project costs a day, credits, and takes a day out of the port's stock, tonnes of its stage's good.</summary>
		static constexpr double CostPerDay = 400000;
		static constexpr double TonnesPerDay = 40;
		/// <summary>How fast a paid project goes with none of its goods, against one fully supplied.</summary>
		static constexpr double BarePace = 0.25;
		/// <summary>What each stage multiplies the people the world's settlements can house by, and their farms.</summary>
		static constexpr double HousingPerStage = 1.5;
		static constexpr double FarmPerStage = 1.25;
		/// <summary>What a world must be: its bare-rock temperature (K), its gravity (g) and the people already on it.</summary>
		static constexpr double ColdestK = 180;
		static constexpr double HottestK = 320;
		static constexpr double LightestG = 0.3;
		static constexpr double HeaviestG = 2;
		static constexpr double FewestPeople = 100000;
		/// <summary>What a power must have in its treasury to begin, credits.</summary>
		static constexpr double StartPurse = 1e9;

		/// <summary>How long a project takes, fully paid and supplied, years.</summary>
		static const cs::Ref<RangeSetting>& Years();
		/// <summary>Rich powers at peace begin projects of their own.</summary>
		static const cs::Ref<ToggleSetting>& AiTerraforms();

		static const char* StageName(int stage);
		static Good StageGood(int stage);

		/// <summary>The biggest standing settlement on <paramref name="body"/>, whose owner keeps its project; or null.</summary>
		static cs::Ref<Settlement> KeeperOf(const cs::Ref<World>& world, int body);

		/// <summary>Why <paramref name="f"/> cannot begin on <paramref name="body"/>, or empty if it can.</summary>
		static cs::String WhyNot(const cs::Ref<World>& world, int body, const cs::Ref<Faction>& f);

		static cs::Ref<TerraformProject> Find(const cs::Ref<World>& world, int body);

		/// <summary>Begins on <paramref name="body"/>, or stops or takes up again what was begun there; what happened, for the player.</summary>
		static cs::String Order(const cs::Ref<World>& world, int body, const cs::Ref<Faction>& f, double jd);

		/// <summary>A power's own choice: its most peopled world that can be changed, one project at a time.</summary>
		static void Consider(const Polities& polities, const cs::Ref<Faction>& f, double jd);

		void Update(const cs::Ref<World>& world, double jd);

	private:
		double nextDailyJd = cs::Double::NaN;

		void Day(const cs::Ref<World>& world, const cs::Ref<TerraformProject>& p, double jd);

		SG_SERIALIZABLE(Terraforming);
	};
}
