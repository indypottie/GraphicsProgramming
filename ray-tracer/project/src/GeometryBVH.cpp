#include "GeometryBVH.h"

#include <algorithm>

#include "Scene.h"
#include "Utils.h"


void GeometryBVH::BuildBVH(dae::Scene* pScene)
{
	m_pScene = pScene;
	std::vector<GeometryRef> finiteGeometry; // Only finite geometry goes in BVH

	// Add finite geometry to BVH (spheres, triangles, meshes)
	for (uint32_t i = 0; i < pScene->GetSphereGeometries().size(); ++i)
	{
		const auto& sphere = pScene->GetSphereGeometries().at(i);
		GeometryRef ref;
		ref.type = GeometryRef::SPHERE;
		ref.index = i;
		ref.minBounds = sphere.origin - dae::Vector3(sphere.radius);
		ref.maxBounds = sphere.origin + dae::Vector3(sphere.radius);
		ref.centroid = sphere.origin;
		finiteGeometry.push_back(ref);
	}

	for (uint32_t i = 0; i < pScene->GetTriangles().size(); ++i)
	{
		const auto& tri = pScene->GetTriangles().at(i);
		GeometryRef ref;
		ref.type = GeometryRef::TRIANGLE;
		ref.index = i;
		ref.minBounds = dae::Vector3::Min(dae::Vector3::Min(tri.v0, tri.v1), tri.v2);
		ref.maxBounds = dae::Vector3::Max(dae::Vector3::Max(tri.v0, tri.v1), tri.v2);
		ref.centroid = (tri.v0 + tri.v1 + tri.v2) / 3.0f;
		finiteGeometry.push_back(ref);
	}

	for (uint32_t i = 0; i < pScene->GetTriangleMeshGeometries().size(); ++i)
	{
		const auto& mesh = pScene->GetTriangleMeshGeometries().at(i);
		GeometryRef ref;
		ref.type = GeometryRef::MESH;
		ref.index = i;
		ref.minBounds = mesh.transformedMinAABB;
		ref.maxBounds = mesh.transformedMaxAABB;
		ref.centroid = (mesh.transformedMinAABB + mesh.transformedMaxAABB) * 0.5f;
		finiteGeometry.push_back(ref);
	}

	// Build BVH only for finite geometry
	m_Root = BuildNode(finiteGeometry, 0);
}

bool GeometryBVH::IntersectShadow(const dae::Ray& ray) const
{
	// First test BVH (finite geometry)
	if (IntersectNodeShadow(m_Root.get(), ray)) {
		return true; // Early exit if BVH geometry blocks light
	}

	// Then test planes separately (since they're not in BVH)
	dae::HitRecord tempHit;
	for (const auto& plane : m_pScene->GetPlaneGeometries()) {
		if (dae::GeometryUtils::HitTest_Plane(plane, ray, tempHit)) {
			return true; // Plane blocks light
		}
	}

	return false;
}

void GeometryBVH::IntersectClosest(const dae::Ray& ray, dae::HitRecord& closestHit) const
{
	closestHit.t = FLT_MAX;
	closestHit.didHit = false;

	// Test BVH geometry first
	IntersectNodeClosest(m_Root.get(), ray, closestHit);

	// Then test planes separately
	dae::HitRecord planeHit;
	for (const auto& plane : m_pScene->GetPlaneGeometries()) {
		if (dae::GeometryUtils::HitTest_Plane(plane, ray, planeHit) && planeHit.t < closestHit.t) {
			closestHit = planeHit;
		}
	}
}

std::unique_ptr<GeometryBVH::BVHNode> GeometryBVH::BuildNode(std::vector<GeometryRef>& geometries, int depth)
{
	auto node = std::make_unique<BVHNode>();

	// calculate bounding box
	if (geometries.empty()) return node;

	node->minBounds = geometries[0].minBounds;
	node->maxBounds = geometries[0].maxBounds;
	for (const auto& geom : geometries)
	{
		node->minBounds = dae::Vector3::Min(node->minBounds, geom.minBounds);
		node->maxBounds = dae::Vector3::Max(node->maxBounds, geom.maxBounds);
	}

	// leaf condition
	if (geometries.size() <= 4 || depth > 20)
	{
		node->geometries = std::move(geometries);
		return node;
	}

	// choose split axis (longest axis)
	dae::Vector3 extend = node->maxBounds - node->minBounds;
	int splitAxis = 0;
	if (extend.y > extend.x) splitAxis = 1;
	if (extend.z > extend[splitAxis]) splitAxis = 2;

	// sort by centroid along split axis
	std::ranges::sort(geometries, [splitAxis](const GeometryRef& a, const GeometryRef& b)
	{
		return a.centroid[splitAxis] < b.centroid[splitAxis];
	});

	// split in half
	size_t mid = geometries.size() / 2;
	std::vector<GeometryRef> leftGeom(geometries.begin(), geometries.begin() + mid);
	std::vector<GeometryRef> rightGeom(geometries.begin() + mid, geometries.end());

	node->left = BuildNode(leftGeom, depth + 1);
	node->right = BuildNode(rightGeom, depth + 1);

	return node;
}

bool GeometryBVH::IntersectNodeShadow(BVHNode* pNode, const dae::Ray& ray) const
{
	if (!pNode || !IntersectAABB(pNode->minBounds, pNode->maxBounds, ray)) return false;

	if (pNode->IsLeaf())
	{
		dae::HitRecord tempHit;
		for (const auto& geom : pNode->geometries)
		{
			if (TestGeometry(geom, ray, tempHit)) return true; // early exit for shadows
		}

		return false;
	}

	return IntersectNodeShadow(pNode->left.get(), ray) || IntersectNodeShadow(pNode->right.get(), ray);
}

void GeometryBVH::IntersectNodeClosest(BVHNode* pNode, const dae::Ray& ray, dae::HitRecord& closestHit) const
{
	if (!pNode || !IntersectAABB(pNode->minBounds, pNode->maxBounds, ray)) return;

	if (pNode->IsLeaf())
	{
		dae::HitRecord currentHit;
		for (const auto& geom : pNode->geometries)
		{
			if (TestGeometry(geom, ray, currentHit) && currentHit.t < closestHit.t)
			{
				closestHit = currentHit;
			}
		}

		return;
	}

	IntersectNodeClosest(pNode->left.get(), ray, closestHit);
	IntersectNodeClosest(pNode->right.get(), ray, closestHit);
}

bool GeometryBVH::TestGeometry(const GeometryRef& geom, const dae::Ray& ray, dae::HitRecord& hit) const
{
	switch (geom.type)
	{
	case GeometryRef::SPHERE:
		return dae::GeometryUtils::HitTest_Sphere(m_pScene->GetSphereGeometries().at(geom.index), ray, hit);

	case GeometryRef::PLANE:
		return dae::GeometryUtils::HitTest_Plane(m_pScene->GetPlaneGeometries().at(geom.index), ray, hit);

	case GeometryRef::TRIANGLE:
		return dae::GeometryUtils::HitTest_Triangle(m_pScene->GetTriangles().at(geom.index), ray, hit);

	case GeometryRef::MESH:
		return dae::GeometryUtils::HitTest_TriangleMesh(m_pScene->GetTriangleMeshGeometries().at(geom.index), ray, hit);

		default:
			return false;
	}
}

bool GeometryBVH::IntersectAABB(const dae::Vector3& minBounds, const dae::Vector3& maxBounds, const dae::Ray& ray) const
{
	dae::Vector3 invDir = dae::Vector3(1.0f / ray.direction.x, 1.0f / ray.direction.y, 1.0f / ray.direction.z);
	dae::Vector3 t1 = (minBounds - ray.origin) * invDir;
	dae::Vector3 t2 = (maxBounds - ray.origin) * invDir;

	dae::Vector3 tMin = dae::Vector3::Min(t1, t2);
	dae::Vector3 tMax = dae::Vector3::Max(t1, t2);

	float tNear = std::max({ tMin.x, tMin.y, tMin.z, ray.min });
	float tFar = std::min({ tMax.x, tMax.y, tMax.z, ray.max });

	return tNear <= tFar;
}
