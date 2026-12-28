/**
 * @file        rex09/ui/imgui_drawer.h
 * @brief       Liberty4Ever: the 0.9 ImGui drawer, replaced by ReXGlue 0.16's UI system
 *
 * On 0.9 dialogs were drawn by an ImGuiDrawer the app owned. On 0.16 the UI
 * system owns ImGui and draws every dialog added with IUISystem::AddDialog
 * (the port's renderer draws the frame, see overlay09.cpp in the renderer).
 * The type stays so the 0.9 dialog constructors keep their signature.
 */
#pragma once

namespace rex09::ui {

class ImGuiDrawer;

}  // namespace rex09::ui
