#pragma once

#include <rex09/ui/imgui_dialog.h>
#include <filesystem>
#include <chrono>
#include <memory>
#include <string>
#include <unordered_map>

#include "input/context_touch_draw.h"
#include "renderer_bridge016.h"

namespace gta4::input {

class ContextTouchOverlay final : public rex09::ui::ImGuiDialog {
 public:
  // 0.16: icons are textures of the port's renderer (liberty::renderer::OverlayTexture);
  // the desktop layout-editor mouse is not used.
  explicit ContextTouchOverlay(rex09::ui::ImGuiDrawer* drawer,
                               std::filesystem::path icon_directory = {});
  void SetIconResolver(ContextTouchIconResolver resolver, void* context = nullptr) noexcept;
  bool WantsContinuousRepaint() const override { return repaint_needed_; }

 protected:
  void OnDraw(ImGuiIO& io) override;

 private:
  bool repaint_needed_ = false;
  static bool ResolveIcon(void* context, std::string_view id, ContextTouchIcon* icon);
  std::filesystem::path icon_directory_;
  std::unordered_map<std::string, std::unique_ptr<liberty::renderer::OverlayTexture>> icons_;
  size_t decoded_icon_bytes_ = 0;
  std::unordered_map<std::string,uint8_t> icon_attempts_;
  std::unordered_map<std::string,std::chrono::steady_clock::time_point> icon_retries_;
  ContextTouchIconResolver icon_resolver_ = nullptr;
  void* icon_context_ = nullptr;
};

}  // namespace gta4::input
