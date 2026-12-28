/**
 * @file        rex09/ui/imgui_dialog.h
 * @brief       Liberty4Ever: the 0.9 ImGui dialog base on ReXGlue 0.16's dialogs
 *
 * A 0.9 dialog overrode OnDraw(ImGuiIO&) and called Close() to go away. Here
 * it is a 0.16 rex::ui::IDialog: the app adds it with IUISystem::AddDialog,
 * the UI system calls Draw once per frame on its UI thread, and the dialog
 * leaves after Close. It never asks for exclusive input, so the game keeps
 * reading the controller and the touch controls while it shows.
 */
#pragma once

#include <imgui.h>

#include <rex/ui/ui_system.h>

namespace rex09::ui {

class ImGuiDrawer;

class ImGuiDialog : public ::rex::ui::IDialog {
 public:
  ~ImGuiDialog() override = default;

  bool Draw(ImGuiIO& io) override {
    if (!shown_) {
      shown_ = true;
      OnShow();
    }
    OnDraw(io);
    return !close_pending_;
  }
  void OnClose() override {}
  bool NeedsContinuousPaint() const override { return WantsContinuousRepaint(); }
  bool WantsExclusiveInput() const override { return false; }
  void OnShow() override {}
  bool OnToggle() override { return true; }

  virtual bool WantsContinuousRepaint() const { return true; }

 protected:
  explicit ImGuiDialog(ImGuiDrawer* imgui_drawer) : imgui_drawer_(imgui_drawer) {}

  ImGuiDrawer* imgui_drawer() const { return imgui_drawer_; }
  ImGuiIO& GetIO() { return ImGui::GetIO(); }
  void Close() { close_pending_ = true; }

  virtual void OnDraw(ImGuiIO& io) { (void)io; }

 private:
  ImGuiDrawer* imgui_drawer_ = nullptr;
  bool shown_ = false;
  bool close_pending_ = false;
};

}  // namespace rex09::ui
