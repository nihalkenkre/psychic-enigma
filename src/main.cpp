#include <Windows.h>
#include <windowsx.h>
#include <imgui.h>

#include "utils.hpp"
#include "renderer.hpp"


extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

LRESULT WndProc(HWND h_wnd, UINT msg, WPARAM w_param, LPARAM l_param)
{
	if (ImGui_ImplWin32_WndProcHandler(h_wnd, msg, w_param, l_param))
		return TRUE;

	switch (msg)
	{
	case WM_QUIT:
	case WM_CLOSE:
	case WM_DESTROY:
		PostQuitMessage(0);
		return FALSE;

	case WM_MOUSEMOVE:
		return FALSE;

	case WM_PAINT:
		Renderer_Render();
		return FALSE;

	case WM_SIZE:
		Renderer_OnWindowResized(LOWORD(l_param), HIWORD(l_param));
		return FALSE;
	}

	return DefWindowProcA(h_wnd, msg, w_param, l_param);
}

int main(int argc, char** argv)
{
	HINSTANCE h_instance = GetModuleHandleA(nullptr);

	const WNDCLASS wc = {
		.style = CS_CLASSDC,
		.lpfnWndProc = WndProc,
		.hInstance = h_instance,
		.hIcon = nullptr,
		.hCursor = nullptr,
		.lpszClassName = "Cuddly-Guacamole"
	};

	if (!RegisterClassA(&wc))
	{
		printf("RegisterClassA failed with %d\n", GetLastError());
		return 1;
	}

	HWND h_wnd = CreateWindowA(wc.lpszClassName, "Cuddly-Guacamole", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 1280, 720, nullptr, nullptr, h_instance, nullptr);

	if (!h_wnd)
	{
		printf("CreateWindowA failed with %x\n", GetLastError());
		return 1;
	}

	Renderer_Create(h_instance, h_wnd);

	ShowWindow(h_wnd, SW_SHOWDEFAULT);
	UpdateWindow(h_wnd);

	MSG msg = {};
	while (GetMessageA(&msg, 0, 0, 0))
	{
		TranslateMessage(&msg);
		DispatchMessageA(&msg);
	}

	Renderer_Destroy();

	DestroyWindow(h_wnd);
	UnregisterClassA(wc.lpszClassName, h_instance);

	return 0;
}

