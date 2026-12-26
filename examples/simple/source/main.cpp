#include "engine/engine.hpp"
#include <windows.h>
#include <windowsx.h>
#include <format>

class application {
public:
	bool operator()(const engine::window& window, const engine::event_create& object) noexcept {
		auto handle = window.get<HWND>();
		SetWindowText(handle, TEXT("Game"));
		SetWindowLong(handle, GWL_STYLE, WS_OVERLAPPEDWINDOW);
		SetWindowLong(handle, GWL_EXSTYLE, WS_EX_APPWINDOW);
		const auto rect{ calc_rect(window,{ 200, 200, 640, 480 }) };
		SetWindowPos(handle, NULL, rect.left, rect.top, rect.right, rect.bottom, SWP_NOZORDER | SWP_FRAMECHANGED | SWP_SHOWWINDOW);
		return true;
	}

	bool operator()(const engine::window& window, const engine::event_close& object) noexcept {
		return MessageBox(window.get<HWND>(), TEXT("Exit?"), TEXT("Exit"), MB_YESNO | MB_ICONQUESTION) != IDYES;
	}

	bool operator()(const engine::window& window, const engine::event_sizeinfo& object) noexcept {
		const auto rect{ calc_rect(window,{ 0, 0, 640, 480 }) };
		object.min = { rect.right, rect.bottom };
		return true;
	}
private:
	static RECT calc_rect(const engine::window& window, const RECT& rect) noexcept {
		auto handle = window.get<HWND>();
		RECT temp{ rect.left, rect.top, rect.right + rect.left, rect.bottom + rect.top };
		AdjustWindowRectEx(&temp, GetWindowStyle(handle), false, GetWindowExStyle(handle));
		return { temp.left, temp.top, temp.right - temp.left, temp.bottom - temp.top, };
	}
};

namespace engine
{
	extern handler& main = make_handler<application>();
}
