/**
 * @file        adapters/overlay09.cpp
 * @brief       Liberty4Ever: draws ReXGlue 0.16's ImGui overlays with the port's presenter
 *
 * On 0.9 the app's ImGui drawer was a UI drawer of the presenter: it turned
 * ImGui's draw lists into immediate-drawer calls (the touch controls, the
 * layout editor and dialogs all draw this way). On 0.16 the UI system builds
 * the ImGui frame and hands it to the graphics driver between BeginPresent and
 * EndPresent. This file keeps the 0.9 drawing: the frame is kept until the
 * paint in EndPresent, where the presenter calls Draw with the other UI
 * drawers. ImGui's managed textures (the font atlas) are created and updated
 * here; a texture the game made with liberty_gta4_native_create_overlay_texture
 * is used as its ImTextureID directly, as on 0.9.
 *
 * All calls come from 0.16's present thread, except the texture exports, which
 * the UI thread calls while it builds a frame; one mutex covers the drawer.
 */
#include "overlay09.h"

#include <bit>
#include <cstdint>
#include <deque>
#include <mutex>
#include <unordered_map>
#include <vector>

#include <imgui.h>

#include <rex09/ui/graphics_provider.h>
#include <rex09/ui/immediate_drawer.h>
#include <rex09/ui/presenter.h>
#include <rex09/ui/ui_drawer.h>

namespace liberty016 {
namespace {

using rex09::ui::ImmediateDraw;
using rex09::ui::ImmediateDrawBatch;
using rex09::ui::ImmediateDrawer;
using rex09::ui::ImmediatePrimitiveType;
using rex09::ui::ImmediateTexture;
using rex09::ui::ImmediateTextureFilter;
using rex09::ui::ImmediateVertex;
using rex09::ui::Presenter;
using rex09::ui::UIDrawContext;

static_assert(sizeof(ImDrawVert) == sizeof(ImmediateVertex));
static_assert(sizeof(ImDrawIdx) == sizeof(uint16_t));

// Textures replaced or destroyed by ImGui stay alive for a few frames, in case
// a frame that still uses them is being drawn.
constexpr uint64_t kRetireFrames = 4;
// The overlay sits above everything else the presenter draws.
constexpr size_t kOverlayZOrder = 1000;

}  // namespace

class OverlayDrawer final : public rex09::ui::UIDrawer {
 public:
  ~OverlayDrawer() { Detach(); }

  void Attach(rex09::ui::GraphicsProvider* provider, Presenter* presenter) {
    std::lock_guard lock(mutex_);
    if (presenter_ == presenter) {
      return;
    }
    DetachLocked();
    presenter_ = presenter;
    if (presenter_ && provider) {
      immediate_ = provider->CreateImmediateDrawer();
      if (immediate_) {
        immediate_->SetPresenter(presenter_);
      }
    }
  }

  void Detach() {
    std::lock_guard lock(mutex_);
    DetachLocked();
  }

  void SetFrame(ImDrawData& draw_data) {
    std::lock_guard lock(mutex_);
    if (!immediate_) {
      return;
    }
    UpdateTexturesLocked(draw_data);
    frame_ = &draw_data;
    if (!registered_) {
      presenter_->AddUIDrawerFromUIThread(this, kOverlayZOrder);
      registered_ = true;
    }
  }

  // After the paint: the frame is only valid until the next one is built.
  void EndFrame() {
    std::lock_guard lock(mutex_);
    if (!frame_ && registered_) {
      // No overlay this present (every dialog closed): stop drawing.
      presenter_->RemoveUIDrawerFromUIThread(this);
      registered_ = false;
    }
    frame_ = nullptr;
  }

  void* CreateTexture(uint32_t width, uint32_t height, const uint8_t* rgba) {
    std::lock_guard lock(mutex_);
    if (!immediate_ || !rgba || !width || !height) {
      return nullptr;
    }
    std::unique_ptr<ImmediateTexture> texture =
        immediate_->CreateTexture(width, height, ImmediateTextureFilter::kLinear, false, rgba);
    ImmediateTexture* handle = texture.get();
    if (handle) {
      game_textures_.emplace(handle, std::move(texture));
    }
    return handle;
  }

  void DestroyTexture(void* handle) {
    std::lock_guard lock(mutex_);
    auto found = game_textures_.find(static_cast<ImmediateTexture*>(handle));
    if (found != game_textures_.end()) {
      retired_.push_back({frame_index_, std::move(found->second)});
      game_textures_.erase(found);
    }
  }

  void Draw(UIDrawContext& context) override {
    std::lock_guard lock(mutex_);
    ImDrawData* data = frame_;
    if (!immediate_ || !data || data->CmdListsCount == 0 || data->DisplaySize.x <= 0.0f ||
        data->DisplaySize.y <= 0.0f) {
      return;
    }
    immediate_->Begin(context, data->DisplaySize.x, data->DisplaySize.y);
    for (const ImDrawList* list : data->CmdLists) {
      ImmediateDrawBatch batch;
      batch.vertices = reinterpret_cast<const ImmediateVertex*>(list->VtxBuffer.Data);
      batch.vertex_count = list->VtxBuffer.Size;
      batch.indices = list->IdxBuffer.Data;
      batch.index_count = list->IdxBuffer.Size;
      immediate_->BeginDrawBatch(batch);
      for (const ImDrawCmd& cmd : list->CmdBuffer) {
        if (cmd.UserCallback != nullptr || cmd.ElemCount == 0) {
          continue;
        }
        ImmediateDraw draw;
        draw.primitive_type = ImmediatePrimitiveType::kTriangles;
        draw.count = static_cast<int>(cmd.ElemCount);
        draw.index_offset = static_cast<int>(cmd.IdxOffset);
        draw.base_vertex = static_cast<int>(cmd.VtxOffset);
        const ImTextureID texture_id = cmd.GetTexID();
        draw.texture = texture_id == ImTextureID_Invalid
                           ? nullptr
                           : std::bit_cast<ImmediateTexture*>(static_cast<uintptr_t>(texture_id));
        draw.scissor = true;
        draw.scissor_left = cmd.ClipRect.x - data->DisplayPos.x;
        draw.scissor_top = cmd.ClipRect.y - data->DisplayPos.y;
        draw.scissor_right = cmd.ClipRect.z - data->DisplayPos.x;
        draw.scissor_bottom = cmd.ClipRect.w - data->DisplayPos.y;
        immediate_->Draw(draw);
      }
      immediate_->EndDrawBatch();
    }
    immediate_->End();
  }

 private:
  struct Retired {
    uint64_t frame;
    std::unique_ptr<ImmediateTexture> texture;
  };

  void DetachLocked() {
    if (registered_ && presenter_) {
      presenter_->RemoveUIDrawerFromUIThread(this);
    }
    registered_ = false;
    frame_ = nullptr;
    managed_.clear();
    game_textures_.clear();
    retired_.clear();
    if (immediate_) {
      immediate_->SetPresenter(nullptr);
    }
    immediate_.reset();
    presenter_ = nullptr;
  }

  void UploadLocked(ImTextureData& texture) {
    const uint32_t width = static_cast<uint32_t>(texture.Width);
    const uint32_t height = static_cast<uint32_t>(texture.Height);
    if (texture.Pixels == nullptr || width == 0 || height == 0) {
      return;
    }
    const uint8_t* pixels = static_cast<const uint8_t*>(texture.GetPixels());
    std::vector<uint8_t> expanded;
    if (texture.Format == ImTextureFormat_Alpha8) {
      expanded.resize(size_t(width) * height * 4);
      for (size_t i = 0; i < size_t(width) * height; ++i) {
        expanded[i * 4 + 0] = 0xFF;
        expanded[i * 4 + 1] = 0xFF;
        expanded[i * 4 + 2] = 0xFF;
        expanded[i * 4 + 3] = pixels[i];
      }
      pixels = expanded.data();
    }
    std::unique_ptr<ImmediateTexture> created =
        immediate_->CreateTexture(width, height, ImmediateTextureFilter::kLinear, true, pixels);
    if (!created) {
      return;
    }
    std::unique_ptr<ImmediateTexture>& slot = managed_[&texture];
    if (slot) {
      retired_.push_back({frame_index_, std::move(slot)});
    }
    slot = std::move(created);
    texture.SetTexID(static_cast<ImTextureID>(std::bit_cast<uintptr_t>(slot.get())));
    texture.SetStatus(ImTextureStatus_OK);
  }

  void RetireLocked(ImTextureData& texture) {
    if (auto found = managed_.find(&texture); found != managed_.end()) {
      retired_.push_back({frame_index_, std::move(found->second)});
      managed_.erase(found);
    }
    texture.SetTexID(ImTextureID_Invalid);
    texture.SetStatus(ImTextureStatus_Destroyed);
  }

  void UpdateTexturesLocked(ImDrawData& draw_data) {
    ++frame_index_;
    while (!retired_.empty() && frame_index_ - retired_.front().frame >= kRetireFrames) {
      retired_.pop_front();
    }
    if (draw_data.Textures == nullptr) {
      return;
    }
    for (ImTextureData* texture : *draw_data.Textures) {
      switch (texture->Status) {
        case ImTextureStatus_WantCreate:
        case ImTextureStatus_WantUpdates:
          UploadLocked(*texture);
          break;
        case ImTextureStatus_WantDestroy:
          RetireLocked(*texture);
          break;
        default:
          break;
      }
    }
  }

  std::mutex mutex_;
  Presenter* presenter_ = nullptr;
  std::unique_ptr<ImmediateDrawer> immediate_;
  bool registered_ = false;
  ImDrawData* frame_ = nullptr;
  uint64_t frame_index_ = 0;
  std::unordered_map<ImTextureData*, std::unique_ptr<ImmediateTexture>> managed_;
  std::unordered_map<ImmediateTexture*, std::unique_ptr<ImmediateTexture>> game_textures_;
  std::deque<Retired> retired_;
};

OverlayDrawerPtr CreateOverlayDrawer() {
  return OverlayDrawerPtr(new OverlayDrawer());
}

void AttachOverlayDrawer(OverlayDrawer* drawer, rex09::ui::GraphicsProvider* provider,
                         Presenter* presenter) {
  if (drawer) {
    drawer->Attach(provider, presenter);
  }
}

void DetachOverlayDrawer(OverlayDrawer* drawer) {
  if (drawer) {
    drawer->Detach();
  }
}

void SetOverlayFrame(OverlayDrawer* drawer, ImDrawData& draw_data) {
  if (drawer) {
    drawer->SetFrame(draw_data);
  }
}

void EndOverlayFrame(OverlayDrawer* drawer) {
  if (drawer) {
    drawer->EndFrame();
  }
}

void* CreateOverlayTexture(OverlayDrawer* drawer, uint32_t width, uint32_t height,
                           const uint8_t* rgba) {
  return drawer ? drawer->CreateTexture(width, height, rgba) : nullptr;
}

void DestroyOverlayTexture(OverlayDrawer* drawer, void* texture) {
  if (drawer && texture) {
    drawer->DestroyTexture(texture);
  }
}

void OverlayDrawerDeleter::operator()(OverlayDrawer* drawer) const {
  delete drawer;
}

}  // namespace liberty016
