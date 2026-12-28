/**
 * @file        adapters/overlay09.h
 * @brief       Liberty4Ever: 0.16's ImGui overlays drawn by the port's presenter (overlay09.cpp)
 */
#pragma once

#include <cstdint>
#include <memory>

struct ImDrawData;

namespace rex09::ui {
class GraphicsProvider;
class Presenter;
}  // namespace rex09::ui

namespace liberty016 {

class OverlayDrawer;
struct OverlayDrawerDeleter {
  void operator()(OverlayDrawer* drawer) const;
};
using OverlayDrawerPtr = std::unique_ptr<OverlayDrawer, OverlayDrawerDeleter>;

OverlayDrawerPtr CreateOverlayDrawer();
void AttachOverlayDrawer(OverlayDrawer* drawer, rex09::ui::GraphicsProvider* provider,
                         rex09::ui::Presenter* presenter);
void DetachOverlayDrawer(OverlayDrawer* drawer);
/** Between BeginPresent and EndPresent: the frame to draw with the next paint. */
void SetOverlayFrame(OverlayDrawer* drawer, ImDrawData& draw_data);
/** After the paint. */
void EndOverlayFrame(OverlayDrawer* drawer);
/** An RGBA8 texture whose handle is an ImTextureID for the overlays; null on failure. */
void* CreateOverlayTexture(OverlayDrawer* drawer, uint32_t width, uint32_t height,
                           const uint8_t* rgba);
void DestroyOverlayTexture(OverlayDrawer* drawer, void* texture);

}  // namespace liberty016
