#include "utils.hpp"

namespace engine::internal::windows
{
	class window final : public internal::window<HWND> {
	public:
	};

	class handler
	{
	public:
		BOOL operator()(HINSTANCE hInstance, LPCTSTR lpClass) noexcept {
			return IsWindow(CreateNativeWindow(hInstance, lpClass, nullptr, make_rect_center({ 640, 480 }, GetWorkArea()), WS_OVERLAPPEDWINDOW, WS_EX_APPWINDOW, this));
		}

		LRESULT operator()(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam) noexcept {
			return std::invoke([&]() {
				const internal::window window(hWnd);
				switch(uMsg) {
					case WM_CREATE: return main(window, event_create{});
					case WM_DESTROY: return main(window, event_destroy{});
					case WM_MOVE: return main(window, event_move{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) });
					case WM_SIZE: return main(window, event_size{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) });
					case WM_CLOSE: return main(window, event_close{});
					case WM_GETMINMAXINFO:
					{
						const auto temp = reinterpret_cast<LPMINMAXINFO>(lParam);
						event_size min{ temp->ptMinTrackSize.x, temp->ptMinTrackSize.y }, max{ temp->ptMaxTrackSize.x, temp->ptMaxTrackSize.y };
						const auto result{ main(window, event_sizeinfo{ min, max }) };
						temp->ptMinTrackSize = { min.x, min.y };
						temp->ptMaxTrackSize = { max.x, max.y };
						return result;
					}
				}
				return false;
			}) ? 0 : DefaultWindowProc(hWnd, uMsg, wParam, lParam);
		}
	};
}

namespace engine
{
	template<>
	internal::windows::window::value_t window::get() const noexcept {
		return static_cast<const internal::windows::window*>(this)->value();
	}

	double clock() noexcept {
		LARGE_INTEGER frequency{}, counter{};
		if(QueryPerformanceFrequency(&frequency) && QueryPerformanceCounter(&counter)) {
			return static_cast<double>(counter.QuadPart) / static_cast<double>(frequency.QuadPart);
		}
		return {};
	}
}

_Use_decl_annotations_
int WINAPI _tWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPTSTR lpCmdLine, int nShowCmd) {
	_CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);
	engine::internal::windows::base_handler<engine::internal::windows::handler> object;
	if(auto lpClass = engine::internal::windows::RegisterWindowClass(hInstance, object.start); lpClass && object(hInstance, lpClass)) {
		MSG msg{};
		while(GetMessage(&msg, nullptr, 0, 0)) {
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}
		return static_cast<int>(msg.wParam);
	}
	return static_cast<int>(GetLastError());
}
