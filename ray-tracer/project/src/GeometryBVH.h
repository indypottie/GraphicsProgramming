#pragma once
#include <memory>
#include <vector>

#include "Vector3.h"

namespace dae
{
    struct HitRecord;
	struct Ray;
	class Scene;
}

class GeometryBVH
{
public:
    struct GeometryRef {
        enum Type { SPHERE, PLANE, TRIANGLE, MESH } type;
        uint32_t index;
        dae::Vector3 minBounds, maxBounds;
        dae::Vector3 centroid;
    };

    struct BVHNode {
        dae::Vector3 minBounds, maxBounds;
        std::vector<GeometryRef> geometries;
        std::unique_ptr<BVHNode> left, right;
        bool IsLeaf() const { return left == nullptr && right == nullptr; }
    };

private:
    std::unique_ptr<BVHNode> m_Root;
	dae::Scene* m_pScene = nullptr;




/// FUNCTIONS ///
public:
    // build BVH from geometry container
    void BuildBVH(dae::Scene* pScene);

    // BVH shadow ray intersection
    bool IntersectShadow(const dae::Ray& ray) const;

    // BVH closest hit
    void IntersectClosest(const dae::Ray& ray, dae::HitRecord& closestHit) const;


private:
    std::unique_ptr<BVHNode> BuildNode(std::vector<GeometryRef>& geometries, int depth);

    bool IntersectNodeShadow(BVHNode* pNode, const dae::Ray& ray) const;

    void IntersectNodeClosest(BVHNode* pNode, const dae::Ray& ray, dae::HitRecord& closestHit) const;

    bool TestGeometry(const GeometryRef& geom, const dae::Ray& ray, dae::HitRecord& hit) const;

    bool IntersectAABB(const dae::Vector3& minBounds, const dae::Vector3& maxBounds, const dae::Ray& ray) const;
};
