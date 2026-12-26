#include "utils.hpp"

namespace engine::internal::windows
{
	RECT GetWorkArea() noexcept {
		if(RECT rect{}; SystemParametersInfo(SPI_GETWORKAREA, 0, &rect, 0)) {
			return rect;
		}
		return {};
	}

	LPTSTR RegisterWindowClass(HINSTANCE hInstance, WNDPROC lpfnWndProc) noexcept {
		std::array<TCHAR, 64> name;
		wnsprintf(std::data(name), std::size(name), TEXT("%p"), lpfnWndProc);
		const WNDCLASSEXW desc{
			.cbSize = sizeof(desc),
			.style = CS_VREDRAW | CS_HREDRAW,
			.lpfnWndProc = lpfnWndProc,
			.hInstance = hInstance,
			.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(1)),
			.hCursor = LoadCursor(nullptr, IDC_ARROW),
			.hbrBackground = GetStockBrush(BLACK_BRUSH),
			.lpszClassName = std::data(name),
		};
		return MAKEINTATOM(RegisterClassEx(&desc));
	}

	HWND CreateNativeWindow(HINSTANCE hInstance, LPCTSTR lpClass, LPCTSTR lpName, const RECT& rect, DWORD dwStyle, DWORD dwExStyle, LPVOID lpParam) noexcept {
		if(RECT temp{ rect }; AdjustWindowRectEx(&temp, dwStyle, false, dwExStyle)) {
			return CreateWindowEx(dwExStyle, lpClass, lpName, dwStyle, temp.left, temp.top, temp.right - temp.left, temp.bottom - temp.top, nullptr, nullptr, hInstance, lpParam);
		}
		return {};
	}

	LRESULT CALLBACK DefaultWindowProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam) noexcept {
		switch(uMsg) {
			case WM_NCCREATE:
			case WM_SETTINGCHANGE:
			{
				DWORD dwData = {}, dwSize = sizeof(dwData);
				if(RegGetValue(HKEY_CURRENT_USER, TEXT("SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize"), TEXT("AppsUseLightTheme"), RRF_RT_DWORD, nullptr, &dwData, &dwSize) == ERROR_SUCCESS) {
					const BOOL bDarkMode = (dwData == 0);
					DwmSetWindowAttribute(hWnd, DWMWA_USE_IMMERSIVE_DARK_MODE, &bDarkMode, sizeof(bDarkMode));
				}
				break;
			}

			case WM_DESTROY:
			{
				PostQuitMessage(0);
				return 0;
			}
		}
		return DefWindowProc(hWnd, uMsg, wParam, lParam);
	}
}

//BOOL StringToUTF8(LPCTSTR lpszString, STRING_TO_CALLBACK lpfnCallback, LPVOID lpParam)
//{
//	BOOL bResult = FALSE;
//	const int nLength = WideCharToMultiByte(CP_UTF8, 0, lpszString, -1, NULL, 0, NULL, NULL);
//	if(nLength > 0)
//	{
//		const SIZE_T nBufferSize = (SIZE_T)nLength;
//		LPSTR lpszBuffer = HeapAlloc(GetProcessHeap(), 0, sizeof(*lpszBuffer) * nBufferSize);
//		if(lpszBuffer != NULL)
//		{
//			if(WideCharToMultiByte(CP_UTF8, 0, lpszString, -1, lpszBuffer, nLength, NULL, NULL) > 0)
//			{
//				bResult = lpfnCallback(lpszBuffer, nBufferSize - 1, lpParam);
//			}
//			HeapFree(GetProcessHeap(), 0, lpszBuffer);
//		}
//	}
//	return bResult;
//}
//
//BOOL StringFromUTF8(LPCSTR lpszString, STRING_FROM_CALLBACK lpfnCallback, LPVOID lpParam)
//{
//	BOOL bResult = FALSE;
//	const int nLength = MultiByteToWideChar(CP_UTF8, 0, lpszString, -1, NULL, 0);
//	if(nLength > 0)
//	{
//		const SIZE_T nBufferSize = (SIZE_T)nLength;
//		LPTSTR lpszBuffer = HeapAlloc(GetProcessHeap(), 0, sizeof(*lpszBuffer) * nBufferSize);
//		if(lpszBuffer != NULL)
//		{
//			if(MultiByteToWideChar(CP_UTF8, 0, lpszString, -1, lpszBuffer, nLength) > 0)
//			{
//				bResult = lpfnCallback(lpszBuffer, nBufferSize - 1, lpParam);
//			}
//			HeapFree(GetProcessHeap(), 0, lpszBuffer);
//		}
//	}
//	return bResult;
//}
//
//static SIZE_T StringLengthFromHWND(HWND hWnd)
//{
//	const int nLength = GetWindowTextLength(hWnd);
//	return (SIZE_T)((nLength > 0) ? (nLength + 1) : 0);
//}
//
//static BOOL StringFromHWNDCallback(LPVOID lpMemory, SIZE_T nBytes, LPVOID lpParam)
//{
//	LPSTRING_FROM_HWND lpConfig = (LPSTRING_FROM_HWND)lpParam;
//	if(GetWindowText(lpConfig->hWnd, lpMemory, nBytes) > 0)
//	{
//		return lpfnCallback(lpMemory, nBytes - 1, lpParam);
//	}
//	return FALSE;
//}
//
//BOOL StringFromHWND(LPSTRING_FROM_HWND lpConfig)
//{
//	const SIZE_T nLength = StringLengthFromHWND(lpConfig->hWnd);
//	return MemoryCallback(lpConfig->lpfnCallback, nLength, lpConfig);
//}
