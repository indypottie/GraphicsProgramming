#pragma once
#include <fstream>
#include "Maths.h"
#include "DataTypes.h"

namespace dae
{
	namespace GeometryUtils
	{
#pragma region Sphere HitTest
		//SPHERE HIT-TESTS
		inline bool HitTest_Sphere(const Sphere& sphere, const Ray& ray, HitRecord& hitRecord, bool ignoreHitRecord = false)
		{
			const Vector3 OC{ ray.origin - sphere.origin }; // pre calc once to avoid re calc 

			const float A{ Vector3::Dot(ray.direction, ray.direction) };
			const float B{ 2.f * Vector3::Dot(ray.direction, OC) };
			const float C{ Vector3::Dot(OC, OC) - Square(sphere.radius) };

			const float discriminant{ B * B - (4 * A * C) };

			if (discriminant <= 0) return false;

			const float sqrt_Discriminant{ sqrt(discriminant) }; // pre calc
			const float twoA			 { 2 * A };				 // more pre calc

			const float t_add{ (-B + sqrt_Discriminant) / twoA };
			const float t_sub{ (-B - sqrt_Discriminant) / twoA };
				
			float t = t_sub;
			if (t < ray.min or t > ray.max)
			{
				t = t_add;
				if (t < ray.min or t > ray.max) return false;  
			}

			if (!ignoreHitRecord) 
			{
				const Vector3 p{ ray.origin + (t * ray.direction) };

				hitRecord.didHit = true;
				hitRecord.t = t;
				hitRecord.materialIndex = sphere.materialIndex;
				hitRecord.origin = p;
				hitRecord.normal = (p - sphere.origin) / sphere.radius;
			}

			return true;
		}

		inline bool HitTest_Sphere(const Sphere& sphere, const Ray& ray)
		{
			HitRecord temp{};
			return HitTest_Sphere(sphere, ray, temp, true);
		}
#pragma endregion
#pragma region Plane HitTest
		//PLANE HIT-TESTS
		inline bool HitTest_Plane(const Plane& plane, const Ray& ray, HitRecord& hitRecord, bool ignoreHitRecord = false)
		{
			const Vector3 OC{ plane.origin - ray.origin };
			const float denom{ Vector3::Dot(ray.direction, plane.normal) };

			const float t{ Vector3::Dot(OC , plane.normal) / denom };

			if (t < ray.min or t > ray.max) return false;

			if (!ignoreHitRecord)
			{
				const Vector3 p{ ray.origin + (t * ray.direction) };

				hitRecord.didHit = true;
				hitRecord.t = t;
				hitRecord.materialIndex = plane.materialIndex;
				hitRecord.origin = p;
				hitRecord.normal = plane.normal;
			}

			return true;

		}

		inline bool HitTest_Plane(const Plane& plane, const Ray& ray)
		{
			HitRecord temp{};
			return HitTest_Plane(plane, ray, temp, true);
		}
#pragma endregion
#pragma region Triangle HitTest
		//TRIANGLE HIT-TESTS
		inline bool HitTest_Triangle(const Triangle& triangle, const Ray& ray, HitRecord& hitRecord, bool ignoreHitRecord = false)
		{
			const Vector3& n = triangle.normal;
			float normalViewDot = ignoreHitRecord ? -Vector3::Dot(n, ray.direction) : Vector3::Dot(n, ray.direction);

			// Culling conditions in a single check to reduce branching
			if ((triangle.cullMode == TriangleCullMode::FrontFaceCulling && normalViewDot <= 0) ||
				(triangle.cullMode == TriangleCullMode::BackFaceCulling && normalViewDot >= 0) ||
				(triangle.cullMode == TriangleCullMode::NoCulling && AreEqual(normalViewDot, 0)))
			{
				return false;
			}

			// Calculate edges
			const Vector3 edge1 = triangle.v1 - triangle.v0;
			const Vector3 edge2 = triangle.v2 - triangle.v0;

			// Calculate cross product and determinant
			const Vector3 cross = Vector3::Cross(ray.direction, edge2);
			const float det = Vector3::Dot(edge1, cross);

			// Early exit if the determinant is too small
			if (std::abs(det) < FLT_EPSILON) return false;
			const float invDet = 1.0f / det;

			// Calculate distance from ray origin to the first vertex
			const Vector3 distToOrigin = ray.origin - triangle.v0;

			// Calculate u parameter and check bounds
			const float u = Vector3::Dot(distToOrigin, cross) * invDet;
			if (u < 0.0f || u > 1.0f) return false;

			// Calculate v parameter and check bounds
			const Vector3 crossForV = Vector3::Cross(distToOrigin, edge1);
			const float v = Vector3::Dot(ray.direction, crossForV) * invDet;
			if (v < 0.0f || u + v > 1.0f) return false;

			// Calculate t and verify within ray bounds
			float t = Vector3::Dot(edge2, crossForV) * invDet;
			if (t < ray.min || t > ray.max) return false;

			// Set hit record if needed
			if (!ignoreHitRecord)
			{
				hitRecord.didHit = true;
				hitRecord.materialIndex = triangle.materialIndex;
				hitRecord.t = t;
				hitRecord.normal = n;
				hitRecord.origin = ray.origin + ray.direction * t;
			}

			return true;
		}

		inline bool HitTest_Triangle(const Triangle& triangle, const Ray& ray)
		{
			HitRecord temp{};
			return HitTest_Triangle(triangle, ray, temp, true);
		}
#pragma endregion
#pragma region TriangeMesh HitTest
		inline bool SlabTest_TriangleMesh(const TriangleMesh& mesh, const Ray& ray)
		{
			float tx1 = (mesh.transformedMinAABB.x - ray.origin.x) / ray.direction.x;
			float tx2 = (mesh.transformedMaxAABB.x - ray.origin.x) / ray.direction.x;

			float tmin = std::min(tx1, tx2);
			float tmax = std::max(tx1, tx2);

			float ty1 = (mesh.transformedMinAABB.y - ray.origin.y) / ray.direction.y;
			float ty2 = (mesh.transformedMaxAABB.y - ray.origin.y) / ray.direction.y;

			tmin = std::max(tmin, std::min(ty1, ty2));
			tmax = std::min(tmax, std::max(ty1, ty2));

			float tz1 = (mesh.transformedMinAABB.z - ray.origin.z) / ray.direction.z;
			float tz2 = (mesh.transformedMaxAABB.z - ray.origin.z) / ray.direction.z;

			tmin = std::max(tmin, std::min(tz1, tz2));
			tmax = std::min(tmax, std::max(tz1, tz2));

			return tmax > 0 && tmax >= tmin;
		}

		inline bool HitTest_TriangleMesh(const TriangleMesh& mesh, const Ray& ray, HitRecord& hitRecord, bool ignoreHitRecord = false)
		{

			if (!SlabTest_TriangleMesh(mesh, ray))
			{
				return false;
			}


			const int numTriangles = static_cast<int>(mesh.indices.size() / 3);
			bool hit = false;

			// Reusable Triangle instance
			Triangle triangle;
			triangle.cullMode = mesh.cullMode;
			triangle.materialIndex = mesh.materialIndex;

			for (int index = 0; index < numTriangles; ++index)
			{
				const int baseIndex = index * 3;

				// Set triangle vertices and normal
				triangle.v0 = mesh.transformedPositions[mesh.indices[baseIndex]];
				triangle.v1 = mesh.transformedPositions[mesh.indices[baseIndex + 1]];
				triangle.v2 = mesh.transformedPositions[mesh.indices[baseIndex + 2]];
				triangle.normal = mesh.transformedNormals[index];

				// Perform hit test
				if (HitTest_Triangle(triangle, ray, hitRecord, ignoreHitRecord))
				{
					hit = true;
				}
			}

			return hit;
		}



		inline bool HitTest_TriangleMesh(const TriangleMesh& mesh, const Ray& ray)
		{
			HitRecord temp{};
			return HitTest_TriangleMesh(mesh, ray, temp, true);
		}


#pragma endregion
	}

	namespace LightUtils
	{
		//Direction from target to light
		inline Vector3 GetDirectionToLight(const Light& light, const Vector3 origin)
		{
			return light.origin - origin; // Return un-normalized for distance calculation

			//if (light.type == LightType::Directional)
			//{
			//	return { light.direction * FLT_MAX };
			//}
			//else
			//{
			//	return { light.origin - origin };
			//}
		}

		inline ColorRGB GetRadiance(const Light& light, const Vector3& target, float distanceSq)
		{
			// use pre-computed distance squared to avoid sqrt
			const float falloff = 1.0f / std::max(distanceSq, 0.01f); // avoid division by zero
			return light.color * light.intensity * falloff;


			//// For directional lights, radiance is constant
			//if (light.type == LightType::Directional)
			//{
			//	return (light.color * light.intensity);
			//}
			//const Vector3 radius{ light.origin, target };
			//return light.color * (light.intensity / radius.SqrMagnitude());
		}
	}

	namespace Utils
	{
		//Just parses vertices and indices
#pragma warning(push)
#pragma warning(disable : 4505) //Warning unreferenced local function
		static bool ParseOBJ(const std::string& filename, std::vector<Vector3>& positions, std::vector<Vector3>& normals, std::vector<int>& indices)
		{
			std::ifstream file(filename);
			if (!file)
				return false;

			std::string sCommand;
			// start a while iteration ending when the end of file is reached (ios::eof)
			while (!file.eof())
			{
				//read the first word of the string, use the >> operator (istream::operator>>) 
				file >> sCommand;
				//use conditional statements to process the different commands	
				if (sCommand == "#")
				{
					// Ignore Comment
				}
				else if (sCommand == "v")
				{
					//Vertex
					float x, y, z;
					file >> x >> y >> z;
					positions.push_back({ x, y, z });
				}
				else if (sCommand == "f")
				{
					float i0, i1, i2;
					file >> i0 >> i1 >> i2;

					indices.push_back((int)i0 - 1);
					indices.push_back((int)i1 - 1);
					indices.push_back((int)i2 - 1);
				}
				//read till end of line and ignore all remaining chars
				file.ignore(1000, '\n');

				if (file.eof())
					break;
			}

			//Precompute normals
			for (uint64_t index = 0; index < indices.size(); index += 3)
			{
				uint32_t i0 = indices[index];
				uint32_t i1 = indices[index + 1];
				uint32_t i2 = indices[index + 2];

				Vector3 edgeV0V1 = positions[i1] - positions[i0];
				Vector3 edgeV0V2 = positions[i2] - positions[i0];
				Vector3 normal = Vector3::Cross(edgeV0V1, edgeV0V2);

				if (std::isnan(normal.x))
				{
					int k = 0;
				}

				normal.Normalize();
				if (std::isnan(normal.x))
				{
					int k = 0;
				}

				normals.push_back(normal);
			}

			return true;
		}
#pragma warning(pop)
	}
}