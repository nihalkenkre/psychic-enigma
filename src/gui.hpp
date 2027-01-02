#pragma once

#include <volk.h>

void GUI_Create(HWND h_wnd);
void GUI_Render(VkCommandBuffer cmd_buff);
void GUI_Destroy();