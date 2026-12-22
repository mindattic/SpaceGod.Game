// US-T1238: terraforming projects (see Economy/Terraforming.h).

#include "Economy/Terraforming.h"

#include "BodyCatalog.h"
#include "BodyDefinition.h"
#include "Economy/Economy.h"
#include "Economy/Goods.h"
#include "Economy/Industry.h"
#include "Economy/Settlement.h"
#include "Lore/ScanTabs.h"
#include "Persistence/ObjectGraph.h"
#include "Settings/GameSetting.h"
#include "Ships.h"
#include "Systems/Polities.h"
#include "World.h"

namespace SpaceGod::Core
{
	const cs::Ref<RangeSetting>& Terraforming::Years()
	{
		static const cs::Ref<RangeSetting> s = cs::New<RangeSetting>("economy.terraformYears", SettingGroups::Civilizations,
			"Terraforming time", 12, 1, 200, 1, "How many years it takes to give a world air, then water, then life, paid for and supplied throughout.",
			[](double v) { return cs::Cat(cs::Fmt(v, "0"), " years"); }, "terraform world air water life years");
		return s;
	}

	const cs::Ref<ToggleSetting>& Terraforming::AiTerraforms()
	{
		static const cs::Ref<ToggleSetting> s = cs::New<ToggleSetting>("economy.aiTerraforms", SettingGroups::Civilizations,
			"Powers terraform", true, "Rich powers at peace begin to terraform their most peopled world that can be changed.", "terraform ai power world");
		return s;
	}

	const char* Terraforming::StageName(int stage) { return stage <= 0 ? "air" : stage == 1 ? "water" : "life"; }

	Good Terraforming::StageGood(int stage) { return stage <= 0 ? Good::Nitrogen : stage == 1 ? Good::Water : Good::Machinery; }

	cs::Ref<Settlement> Terraforming::KeeperOf(const cs::Ref<World>& world, int body)
	{
		cs::Ref<Settlement> best;
		if (world == nullptr || world->Economy == nullptr) return best;
		for (const auto& s : world->Economy->Settlements)
			if (s->Body == body && !s->Fallen && s->Owner != nullptr && (best == nullptr || s->Population > best->Population)) best = s;
		return best;
	}

	cs::Ref<TerraformProject> Terraforming::Find(const cs::Ref<World>& world, int body)
	{
		if (world != nullptr && world->Terraforming != nullptr)
			for (const auto& p : world->Terraforming->Projects)
				if (p->Body == body) return p;
		return nullptr;
	}

	cs::String Terraforming::WhyNot(const cs::Ref<World>& world, int body, const cs::Ref<Faction>& f)
	{
		auto cat = world != nullptr ? world->Catalog() : nullptr;
		if (cat == nullptr || body < 0 || body >= cat->Count() || f == nullptr) return "Nothing there to change";
		const auto& b = (*cat)[body];
		if (b->Name == "Earth") return "Earth needs no terraforming";
		if (b->GasGiant || (b->Kind != BodyKind::Planet && b->Kind != BodyKind::DwarfPlanet && b->Kind != BodyKind::Moon)) return cs::Cat(b->Name, " has no ground to change");
		double g = ScanFacts::SurfaceGravityG(*b), k = ScanFacts::EquilibriumK(*cat, body);
		if (g < LightestG) return cs::Cat(b->Name, " is too light to hold air");
		if (g > HeaviestG) return cs::Cat(b->Name, " is too heavy to live on");
		if (!(k >= ColdestK)) return cs::Cat(b->Name, " is too cold");
		if (k > HottestK) return cs::Cat(b->Name, " is too hot");
		auto port = KeeperOf(world, body);
		if (port == nullptr || port->Owner != f) return cs::Cat("The ", f->Name, " does not hold ", b->Name);
		if (port->Kind == SettlementKind::Haven || port->Population < FewestPeople) return cs::Cat(b->Name, " needs a settlement of ", cs::Fmt(FewestPeople, "N0"), " people first");
		if (f->Treasury < StartPurse) return cs::Cat("It takes ", cs::Fmt(StartPurse, "N0"), " cr in the treasury to begin");
		return cs::String();
	}

	cs::String Terraforming::Order(const cs::Ref<World>& world, int body, const cs::Ref<Faction>& f, double jd)
	{
		if (auto p = Find(world, body))
		{
			auto port = KeeperOf(world, body);
			const cs::String& name = (*world->Catalog())[body]->Name;
			if (port == nullptr || port->Owner != f) return cs::Cat("The ", f != nullptr ? f->Name : cs::String("nobody"), " does not hold ", name);
			if (p->Done()) return cs::Cat(name, " is finished");
			p->Paused = !p->Paused;
			return cs::Cat("Terraforming on ", name, p->Paused ? " stopped" : " taken up again");
		}
		cs::String why = WhyNot(world, body, f);
		if (!why.empty()) return why;
		if (world->Terraforming == nullptr) world->Terraforming = cs::New<Terraforming>();
		auto p = cs::New<TerraformProject>();
		p->Body = body;
		p->StartedJd = jd;
		world->Terraforming->Projects.Add(p);
		cs::String told = cs::Cat("The ", f->Name, " begins to terraform ", (*world->Catalog())[body]->Name, ": air first, then water, then life, ", cs::Fmt(Years()->Value, "0"), " years at best");
		world->Log(jd, told, WorldEventKind::Info, body);
		return told;
	}

	void Terraforming::Consider(const Polities& polities, const cs::Ref<Faction>& f, double jd)
	{
		cs::Ref<World> where;
		int body = -1;
		double people = 0;
		for (const auto& w : polities.Worlds())
		{
			if (w == nullptr || w->Economy == nullptr) continue;
			if (w->Terraforming != nullptr)
				for (const auto& p : w->Terraforming->Projects)
				{
					auto port = KeeperOf(w, p->Body);
					if (port != nullptr && port->Owner == f && !p->Done()) return;
				}
			for (const auto& s : w->Economy->Settlements)
			{
				if (s->Owner != f || s->Population <= people || Find(w, s->Body) != nullptr || !WhyNot(w, s->Body, f).empty()) continue;
				where = w;
				body = s->Body;
				people = s->Population;
			}
		}
		if (where != nullptr) Order(where, body, f, jd);
	}

	void Terraforming::Update(const cs::Ref<World>& world, double jd)
	{
		if (cs::Double::IsNaN(nextDailyJd)) nextDailyJd = cs::Math::Floor(jd) + 1;
		while (jd >= nextDailyJd)
		{
			for (const auto& p : Projects)
				if (!p->Done() && !p->Paused) Day(world, p, nextDailyJd);
			nextDailyJd += 1;
		}
	}

	void Terraforming::Day(const cs::Ref<World>& world, const cs::Ref<TerraformProject>& p, double jd)
	{
		auto port = KeeperOf(world, p->Body);
		if (port == nullptr || port->Owner->Treasury < CostPerDay)
		{
			p->Supply = 0;
			return;
		}
		port->Owner->Treasury -= CostPerDay;
		// What the market can spare: never the last tenth of what the people live on.
		int stage = p->Stage();
		double& stock = port->Stock[static_cast<int>(StageGood(stage))];
		double taken = cs::Math::Min(TonnesPerDay, cs::Math::Max(0.0, stock * 0.1));
		stock -= taken;
		p->Supply = BarePace + (1 - BarePace) * taken / TonnesPerDay;
		p->Progress = cs::Math::Min(1.0, p->Progress + p->Supply * port->Owner->TerraformPace / (cs::Math::Max(1.0, Years()->Value) * 365.25));
		if (!p->Done() && p->Stage() == stage) return;

		for (const auto& s : world->Economy->Settlements)
		{
			if (s->Body != p->Body || s->Fallen) continue;
			s->InitialPopulation *= HousingPerStage;
			for (const auto& fac : s->Facilities)
				if (fac->Recipe != nullptr && fac->Recipe->Kind == IndustryKind::Farm) fac->Level *= FarmPerStage;
		}
		const cs::String& name = (*world->Catalog())[p->Body]->Name;
		world->Log(jd, stage == 0 ? cs::Cat(name, " has air: thin, cold and new, but people walk outside in masks")
			: stage == 1 ? cs::Cat("It rains on ", name, ". The first rivers run")
			: cs::Cat(name, " is alive: grass on open ground, and nobody needs a mask"), WorldEventKind::Info, p->Body);
	}

	SG_SERIALIZE(TerraformProject, "SpaceGod.Core.TerraformProject",
		SG_F(Body), SG_F(Progress), SG_F(StartedJd), SG_F(Paused), SG_F(Supply))

	SG_SERIALIZE(Terraforming, "SpaceGod.Core.Terraforming",
		SG_F(Projects), SG_F(nextDailyJd))
}
