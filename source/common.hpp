#pragma once

#include "engine/engine.hpp"
#include <memory>

namespace engine::internal
{
	template<typename type>
	class window : public engine::window {
	public:
		using value_t = type;
		constexpr explicit window(value_t value) noexcept : _value(value) {}
		constexpr value_t value() const noexcept { return _value; }
	private:
		value_t _value;
	};
}
