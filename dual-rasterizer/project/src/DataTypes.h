#pragma once


namespace dae
{
	struct Vertex
	{
		Vector3	position{};
		Vector2	uv{};
		Vector3	normal{};
		Vector3	tangent{};
	};

	struct Vertex_Out
	{
		Vector4 position{};
		Vector4 worldPosition{};
		Vector2 uv{};
		Vector3 normal{};
		Vector3 tangent{};
	};

	enum class PrimitiveTopology
	{
		TriangleList,
		TriangleStrip
	};
}