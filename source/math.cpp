#include "engine/math.hpp"
#include <xmmintrin.h>

namespace engine::math
{
	using vector = __m128;
	static inline vector add(vector a, vector b) noexcept { return _mm_add_ps(a, b); }
	static inline vector sub(vector a, vector b) noexcept { return _mm_sub_ps(a, b); }
	static inline vector mul(vector a, vector b) noexcept { return _mm_mul_ps(a, b); }
	static inline vector div(vector a, vector b) noexcept { return _mm_div_ps(a, b); }

	template<class func>
	inline float4 apply(const float4& a, const float4& b, const func& cb) noexcept {
		float4 temp{};
		_mm_store_ps(temp.value, cb(_mm_load_ps(a.value), _mm_load_ps(b.value)));
		return temp;
	}

	float4 operator+(const float4& a, const float4& b) noexcept { return apply(a, b, add); }
	float4 operator-(const float4& a, const float4& b) noexcept { return apply(a, b, sub); }
	float4 operator*(const float4& a, const float4& b) noexcept { return apply(a, b, mul); }
	float4 operator/(const float4& a, const float4& b) noexcept { return apply(a, b, div); }
}
