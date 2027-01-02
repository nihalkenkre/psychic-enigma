#pragma once

#include <windows.h>

void Renderer_Create(HINSTANCE h_instance, HWND h_wnd);
void Renderer_OnWindowResized(int width, int height);
void Renderer_Render();
void Renderer_Destroy();
