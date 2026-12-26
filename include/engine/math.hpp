#pragma once

#include <cmath>

namespace engine::math
{
	union alignas(16) float4 {
		float value[4];
		struct { float x, y, z, w; };
		struct { float r, g, b, a; };
	};

	float4 operator+(const float4& lhs, const float4& rhs) noexcept;
	float4 operator-(const float4& lhs, const float4& rhs) noexcept;
	float4 operator*(const float4& lhs, const float4& rhs) noexcept;
	float4 operator/(const float4& lhs, const float4& rhs) noexcept;
}
