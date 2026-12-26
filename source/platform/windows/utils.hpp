#pragma once

#include <crtdbg.h>
#include <windows.h>
#include <windowsx.h>
#include <dwmapi.h>
#include <shlwapi.h>
#include <tchar.h>

#include "common.hpp"

#if !defined(UNICODE) || !defined(_UNICODE)
#error "Only UNICODE configuration is supported!"
#endif

namespace engine::internal::windows
{
	RECT GetWorkArea() noexcept;
	LPTSTR RegisterWindowClass(HINSTANCE, WNDPROC) noexcept;
	HWND CreateNativeWindow(HINSTANCE, LPCTSTR, LPCTSTR lpName, const RECT&, DWORD dwStyle, DWORD dwExStyle, LPVOID) noexcept;
	LRESULT CALLBACK DefaultWindowProc(HWND, UINT, WPARAM, LPARAM) noexcept;

	constexpr RECT make_rect(const SIZE& size, const POINT& position) noexcept {
		return { position.x, position.y, position.x + size.cx, position.y + size.cy };
	}

	constexpr RECT make_rect_center(const SIZE& size, const RECT& bounds) noexcept {
		return make_rect(size, {
			bounds.left + (bounds.right - bounds.left - size.cx) / 2,
			bounds.top + (bounds.bottom - bounds.top - size.cy) / 2
		});
	}

	template<class type> requires std::is_class_v<type> && std::is_invocable_r_v<LRESULT, type&, HWND, UINT, WPARAM, LPARAM>
	class base_handler : public type {
	public:
		using type::type;
		using type::operator();
	public:
		static LRESULT CALLBACK start(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam) noexcept {
			if(uMsg == WM_NCCREATE) {
				SetWindowLongPtr(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(reinterpret_cast<LPCREATESTRUCT>(lParam)->lpCreateParams));
				SetWindowLongPtr(hWnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(redirect));
				return redirect(hWnd, uMsg, wParam, lParam);
			}
			return DefWindowProc(hWnd, uMsg, wParam, lParam);
		}
	private:
		static LRESULT CALLBACK redirect(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam) noexcept {
			if(auto object = reinterpret_cast<base_handler*>(GetWindowLongPtr(hWnd, GWLP_USERDATA)); object) {
				return std::invoke(*object, hWnd, uMsg, wParam, lParam);
			}
			return DefWindowProc(hWnd, uMsg, wParam, lParam);
		}
	};
}
