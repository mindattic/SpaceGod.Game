// US-T1102: relic artefact ledger (see Systems/Relics.h).

#include "Systems/Relics.h"

#include "Persistence/ObjectGraph.h"
#include "Ships.h"
#include "Systems/Galaxy.h"
#include "Systems/Territory.h"

namespace SpaceGod::Core
{
	const char* ToString(ArtefactKind v)
	{
		switch (v)
		{
		case ArtefactKind::RingAlloyPlate: return "RingAlloyPlate";
		case ArtefactKind::LatticeShard: return "LatticeShard";
		case ArtefactKind::ArchiveCore: return "ArchiveCore";
		case ArtefactKind::DriveFragment: return "DriveFragment";
		}
		return "?";
	}

	// ================================================================ Relics

	cs::Ref<Relics> Relics::Of(Galaxy& galaxy)
	{
		auto t = Territory::Of(galaxy);
		if (t->Relics == nullptr) t->Relics = cs::New<Relics>();
		return t->Relics;
	}

	cs::Ref<Relics> Relics::Find(const Galaxy& galaxy)
	{
		return galaxy.Territory != nullptr ? galaxy.Territory->Relics : nullptr;
	}

	cs::List<cs::Ref<Artefact>> Relics::HeldBy(const cs::Ref<Ship>& hull) const
	{
		cs::List<cs::Ref<Artefact>> r;
		if (hull == nullptr || hull->Destroyed) return r;
		for (const auto& h : Held)
			if (h->Hull == hull) r.Add(h);
		return r;
	}

	double Relics::ValueHeldBy(const cs::Ref<Ship>& hull) const
	{
		double v = 0;
		for (const auto& h : HeldBy(hull)) v += h->Value;
		return v;
	}

	double Relics::BaseValue(ArtefactKind kind)
	{
		switch (kind)
		{
		case ArtefactKind::RingAlloyPlate: return 40000;
		case ArtefactKind::LatticeShard: return 70000;
		case ArtefactKind::ArchiveCore: return 150000;
		case ArtefactKind::DriveFragment: return 220000;
		}
		return 40000;
	}

	void Relics::Update(Galaxy& galaxy, double jd)
	{
		(void)galaxy;
		(void)jd;
		// An artefact dies with the hull that carried it, same as survey data (Exploration::Update).
		Held.RemoveAll([](const cs::Ref<Artefact>& h) { return h == nullptr || h->Hull == nullptr || h->Hull->Destroyed; });
	}

	// ================================================================ ObjectGraph registrations (docs/PERSISTENCE.md)

	SG_ENUM(ArtefactKind, "SpaceGod.Core.ArtefactKind")

	SG_SERIALIZE(Artefact, "SpaceGod.Core.Artefact",
		SG_F(Kind), SG_F(RelicKey), SG_F(Place), SG_F(BeyondLy), SG_F(Value), SG_F(Jd), SG_F(Hull), SG_F(Pilot))

	SG_SERIALIZE(Relics, "SpaceGod.Core.Relics",
		SG_F(Taken), SG_F(Held), SG_F(Sold), SG_F(Traded), SG_F(Earned))
}
