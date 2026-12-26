#pragma once

#include <array>
#include <string>
#include <variant>
#include <algorithm>
#include "math.hpp"

namespace engine
{
	double clock() noexcept;

	class window {
	public:
		template<typename type>
		type get() const noexcept;
	};

	struct event_create {};
	struct event_close {};
	struct event_destroy {};
	struct event_size { int x, y; };
	struct event_move { int x, y; };
	struct event_sizeinfo { event_size &min, &max; };
	using event = std::variant<event_create, event_close, event_destroy, event_size, event_move, event_sizeinfo>;

	class handler {
	public:
		virtual bool operator()(const window&, const event&) noexcept = 0;
	};

	extern handler& main;

	namespace detail
	{
		template<class type> requires std::is_class_v<type>
		class handler : public engine::handler, private type {
		public:
			using type::type;
			using type::operator();
		public:
			bool operator()(const engine::window& window, const engine::event& event) noexcept override {
				return std::visit([this, &window](const auto& value) noexcept(std::is_nothrow_invocable_r_v<bool, type&, decltype(window), decltype(value)>) -> bool {
					if constexpr(std::is_invocable_r_v<bool, type&, decltype(window), decltype(value)>) {
						return std::invoke(static_cast<type&>(*this), window, value);
					} else {
						return false;
					}
				}, event);
			}
		};
	}

	template<class type, typename... args> requires std::constructible_from<type, args...>
	constexpr type& make_static(args&&... params) noexcept(std::is_nothrow_constructible_v<type, args...>) {
		static type object(std::forward<args>(params)...);
		return object;
	}

	template<class type, typename... args> requires std::constructible_from<type, args...>
	constexpr handler& make_handler(args&&... params) noexcept(std::is_nothrow_constructible_v<type, args...>) {
		return make_static<detail::handler<type>>(std::forward<args>(params)...);
	}
}
