#pragma once
#include <algorithm>

#include "Maths.h"

namespace dae
{
	namespace BRDF
	{
		/**
		 * \param kd Diffuse Reflection Coefficient
		 * \param cd Diffuse Color
		 * \return Lambert Diffuse Color
		 */
		static ColorRGB Lambert(float kd, const ColorRGB& cd)
		{
			return cd * kd * INV_PI;
		}

		static ColorRGB Lambert(const ColorRGB& kd, const ColorRGB& cd)
		{
			return (kd * cd) / M_PI;
		}

		/**
		 * \brief todo
		 * \param ks Specular Reflection Coefficient
		 * \param exp Phong Exponent
		 * \param l Incoming (incident) Light Direction
		 * \param v View Direction
		 * \param n Normal of the Surface
		 * \return Phong Specular Color
		 */
		static ColorRGB Phong(float ks, float exp, const Vector3& l, const Vector3& v, const Vector3& n)
		{
			const Vector3 reflect = Vector3::Reflect(l, n);// normalizedL - (2.0f * dotNL) * normalizedN;

			const float cosA = abs(Vector3::Dot(reflect, v));

			const float phongTerm = ks * std::powf(cosA, exp);

			return ColorRGB(phongTerm, phongTerm, phongTerm);
		}

		/**
		 * \brief BRDF Fresnel Function >> Schlick
		 * \param h Normalized Halfvector between View and Light directions
		 * \param v Normalized View direction
		 * \param f0 Base reflectivity of a surface based on IOR (Indices Of Refrection), this is different for Dielectrics (Non-Metal) and Conductors (Metal)
		 * \return
		 */
		static ColorRGB FresnelFunction_Schlick(const Vector3& h, const Vector3& v, const ColorRGB& f0)
		{
			const float HdotV = std::clamp(Vector3::Dot(h, v), 0.f, 1.f); // Clamp to [0, 1]
			const float HdotV_inv = 1.0f - HdotV; // Calculate (1 - HdotV) once

			const float factor = HdotV_inv * HdotV_inv * HdotV_inv * HdotV_inv * HdotV_inv; // (1 - HdotV)^5

			// Constant for white color
			static const ColorRGB white(1.f, 1.f, 1.f);

			return f0 + (white - f0) * factor;
		}

		/**
		 * \brief BRDF NormalDistribution >> Trowbridge-Reitz GGX (UE4 implemetation - squared(roughness))
		 * \param n Surface normal
		 * \param h Normalized half vector
		 * \param roughness Roughness of the material
		 * \return BRDF Normal Distribution Term using Trowbridge-Reitz GGX
		 */
		static float NormalDistribution_GGX(const Vector3& n, const Vector3& h, float roughness)
		{
			const float alpha = roughness * roughness;   // Precompute alpha (roughness squared)
			const float alphaSquared = alpha * alpha;    // Precompute alpha squared
			const float dotNH = std::clamp(Vector3::Dot(n, h), 0.f, 1.f); // Ensure dotNH stays in the valid range

			// Precompute dotNH^2
			const float dotNH_squared = dotNH * dotNH;

			// Combine terms for the denominator: (dotNH^2 * (alpha^2 - 1) + 1)
			const float denominator = (dotNH_squared * (alphaSquared - 1.f)) + 1.f;

			// Return the GGX distribution term (avoid division by multiplying reciprocal)
			const float denominatorSquared = denominator * denominator;

			return alphaSquared / (M_PI * denominatorSquared);
		}


		/**
		 * \brief BRDF Geometry Function >> Schlick GGX (Direct Lighting + UE4 implementation - squared(roughness))
		 * \param n Normal of the surface
		 * \param v Normalized view direction
		 * \param roughness Roughness of the material
		 * \return BRDF Geometry Term using SchlickGGX
		 */
		static float GeometryFunction_SchlickGGX(const Vector3& n, const Vector3& v, float roughness)
		{
			// Precompute constants
			const float dotNV = std::max(Vector3::Dot(n, v), 0.f);

			// (roughness + 1)^2 * 0.125f is the same as ((roughness + 1) / 2)^2, which saves a multiplication.
			const float k = (roughness + 1.f) * 0.5f;
			const float k_Direct = k * k;

			// Precompute the denominator for better performance
			const float denominator = dotNV * (1.f - k_Direct) + k_Direct;

			return dotNV / denominator;
		}

		/**
		 * \brief BRDF Geometry Function >> Smith (Direct Lighting)
		 * \param n Normal of the surface
		 * \param v Normalized view direction
		 * \param l Normalized light direction
		 * \param roughness Roughness of the material
		 * \return BRDF Geometry Term using Smith (> SchlickGGX(n,v,roughness) * SchlickGGX(n,l,roughness))
		 */
		static float GeometryFunction_Smith(const Vector3& n, const Vector3& v, const Vector3& l, float roughness)
		{
			const float ggx1 = GeometryFunction_SchlickGGX(n, v, roughness);
			const float ggx2 = GeometryFunction_SchlickGGX(n, l, roughness);
			return ggx1 * ggx2;
		}

	}
}