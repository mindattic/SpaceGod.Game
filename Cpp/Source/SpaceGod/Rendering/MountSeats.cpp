// US-T1253: where a hull's hardpoints sit on the hull that is drawn (see MountSeats.h).
#include "Rendering/MountSeats.h"

#include "Rendering/ImportedGeometry.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <unordered_map>
#include <vector>

namespace SpaceGod::Rendering
{
	namespace
	{
		constexpr float Cell = 0.005f; // of the hull's length
		constexpr float Half = 0.6f;
		constexpr int Side = 240; // cells across, Half * 2 / Cell
		constexpr float Nothing = -100.0f;

		/// The highest point of the surface over each cell of a plane, or Nothing.
		struct HeightMap
		{
			std::vector<float> Top = std::vector<float>(static_cast<size_t>(Side * Side), Nothing);

			static int Index(float v) { return static_cast<int>(std::floor((v + Half) / Cell)); }

			float At(float u, float v) const
			{
				int i = Index(u), j = Index(v);
				return i < 0 || j < 0 || i >= Side || j >= Side ? Nothing : Top[static_cast<size_t>(j * Side + i)];
			}

			void Put(int i, int j, float h)
			{
				if (i < 0 || j < 0 || i >= Side || j >= Side) return;
				float& t = Top[static_cast<size_t>(j * Side + i)];
				t = std::max(t, h);
			}

			/// Each corner is (u, v, height).
			void Triangle(const Vector3& a, const Vector3& b, const Vector3& c)
			{
				float area = (b.x - a.x) * (c.y - a.y) - (c.x - a.x) * (b.y - a.y);
				if (std::fabs(area) < 1e-12f) return; // edge on
				int i0 = std::max(0, Index(std::min({ a.x, b.x, c.x }))), i1 = std::min(Side - 1, Index(std::max({ a.x, b.x, c.x })));
				int j0 = std::max(0, Index(std::min({ a.y, b.y, c.y }))), j1 = std::min(Side - 1, Index(std::max({ a.y, b.y, c.y })));
				for (int j = j0; j <= j1; j++)
					for (int i = i0; i <= i1; i++)
					{
						float u = (i + 0.5f) * Cell - Half, v = (j + 0.5f) * Cell - Half;
						float s = ((u - a.x) * (c.y - a.y) - (c.x - a.x) * (v - a.y)) / area;
						float t = ((b.x - a.x) * (v - a.y) - (u - a.x) * (b.y - a.y)) / area;
						if (s < -0.001f || t < -0.001f || s + t > 1.001f) continue;
						Put(i, j, a.z + (b.z - a.z) * s + (c.z - a.z) * t);
					}
				// A sliver between cell centres still has its corners.
				for (const Vector3* p : { &a, &b, &c }) Put(Index(p->x), Index(p->y), p->z);
			}
		};

		std::unordered_map<const Core::Subsystem*, Vector3>& Shifts()
		{
			static std::unordered_map<const Core::Subsystem*, Vector3> shifts;
			return shifts;
		}
	}

	struct MountSeats::Maps
	{
		HeightMap Above; // u = x, v = z, height = y
		HeightMap Below; // u = x, v = z, height = -y
		HeightMap Ahead; // u = x, v = y, height = z
	};

	MountSeats::MountSeats(const cs::Ref<Transform>& section, const cs::List<cs::Ref<Renderer>>& hull)
	{
		if (!section) return;
		struct Piece
		{
			const ImportedGeometry* Shape;
			std::array<Vector3, 4> Frame; // the mesh's origin and unit axes, in the section's frame
		};
		std::vector<Piece> pieces;
		cs::String key;
		auto base = WorldMatrix::Of(*section);
		Vector3 bx = base.MultiplyVector(Vector3(1, 0, 0)), by = base.MultiplyVector(Vector3(0, 1, 0)), bz = base.MultiplyVector(Vector3(0, 0, 1));
		// The section is only ever turned and evenly scaled, so its axes are square to each other.
		auto into = [&](Vector3 v) { return Vector3(Vector3::Dot(v, bx) / bx.sqrMagnitude(), Vector3::Dot(v, by) / by.sqrMagnitude(), Vector3::Dot(v, bz) / bz.sqrMagnitude()); };
		if (!(bx.sqrMagnitude() > 0) || !(by.sqrMagnitude() > 0) || !(bz.sqrMagnitude() > 0)) return;
		for (const auto& r : hull)
		{
			if (!r || !r->transform()) continue;
			auto mesh = r->DrawnMesh();
			const ImportedGeometry* shape = ImportedGeometry::Of(mesh);
			if (shape == nullptr) continue;
			auto m = WorldMatrix::Of(*r->transform());
			Piece p{ shape, { into(m.t - base.t), into(m.MultiplyVector(Vector3(1, 0, 0))), into(m.MultiplyVector(Vector3(0, 1, 0))), into(m.MultiplyVector(Vector3(0, 0, 1))) } };
			key = cs::Cat(key, mesh->ImportedAsset, "@", mesh->ImportedScale);
			for (const auto& f : p.Frame)
				for (float v : { f.x, f.y, f.z }) key = cs::Cat(key, ",", static_cast<int>(std::lround(v * 2000)));
			pieces.push_back(p);
		}
		if (pieces.empty()) return;
		static std::unordered_map<cs::String, cs::Ref<Maps>> known;
		auto& kept = known[key];
		if (!kept)
		{
			kept = cs::New<Maps>();
			std::vector<Vector3> at;
			for (const auto& p : pieces)
			{
				at.clear();
				at.reserve(p.Shape->Vertices.size());
				for (const auto& v : p.Shape->Vertices) at.push_back(p.Frame[0] + p.Frame[1] * v.x + p.Frame[2] * v.y + p.Frame[3] * v.z);
				const auto& t = p.Shape->Triangles;
				for (size_t i = 0; i + 2 < t.size(); i += 3)
				{
					const Vector3 &a = at[static_cast<size_t>(t[i])], &b = at[static_cast<size_t>(t[i + 1])], &c = at[static_cast<size_t>(t[i + 2])];
					kept->Above.Triangle(Vector3(a.x, a.z, a.y), Vector3(b.x, b.z, b.y), Vector3(c.x, c.z, c.y));
					kept->Below.Triangle(Vector3(a.x, a.z, -a.y), Vector3(b.x, b.z, -b.y), Vector3(c.x, c.z, -c.y));
					kept->Ahead.Triangle(a, b, c);
				}
			}
		}
		maps = kept.get();
	}

	Vector3 MountSeats::Seat(Core::SubsystemKind kind, Vector3 at)
	{
		using Core::SubsystemKind;
		// Guns and drills in a nose or a wing root point out of the hull where they are.
		if (maps == nullptr || kind == SubsystemKind::FighterGuns || kind == SubsystemKind::Drill) return at;
		const bool ahead = kind == SubsystemKind::Hangar, under = !ahead && at.y < -0.005f;
		const HeightMap& map = ahead ? maps->Ahead : under ? maps->Below : maps->Above;
		const float u0 = at.x, v0 = ahead ? at.y : at.z, h0 = ahead ? at.z : under ? -at.y : at.y;
		const float out = u0 < 0 ? -1.0f : 1.0f; // steps mirror from side to side, so a pair stays a pair
		const float reachU = ahead ? 0.026f : 0.010f, reachV = ahead ? 0.008f : 0.012f;
		float best = 1e9f;
		Vector3 seat = at;
		for (int i = -8; i <= 8; i++)
			for (int j = -4; j <= 4; j++)
			{
				float du = i * 0.0125f * out, dv = j * 0.0125f;
				float u = u0 + du, v = v0 + dv;
				float h = map.At(u, v);
				if (h <= Nothing) continue;
				// Even and whole under the whole foot of it.
				float low = h, high = h, cost = std::sqrt(du * du + dv * dv) + 0.4f * std::fabs(h - h0);
				for (float su : { -1.0f, 1.0f })
					for (float sv : { -1.0f, 1.0f })
					{
						float c = map.At(u + su * reachU, v + sv * reachV);
						if (c <= Nothing) cost += 0.03f;
						else
						{
							low = std::min(low, c);
							high = std::max(high, c);
						}
					}
				cost += 2.0f * (high - low);
				Vector3 there = ahead ? Vector3(u, v, h) : Vector3(u, under ? -h : h, v);
				for (const auto& s : seated)
					if (Vector3::Distance(s, there) < 0.035f) cost += 0.1f;
				if (cost < best)
				{
					best = cost;
					seat = there;
				}
			}
		if (best < 1e8f) seated.Add(seat);
		return seat;
	}

	void MountSeats::SetShift(const Core::Subsystem* mount, Vector3 shift) { Shifts()[mount] = shift; }

	void MountSeats::Forget(const Core::Subsystem* mount) { Shifts().erase(mount); }

	Vector3 MountSeats::ShiftOf(const Core::Subsystem* mount)
	{
		auto it = Shifts().find(mount);
		return it == Shifts().end() ? Vector3::zero() : it->second;
	}
}
