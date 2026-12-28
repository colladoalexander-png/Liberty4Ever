/**
 * @file        adapters/window09.cpp
 * @brief       Liberty4Ever: the parts of the 0.9 window the renderer's presenter needs
 *
 * On 0.9 the app owned an SDL window, created the presenter on its UI thread
 * and attached it with Window::SetPresenter; the window then created the
 * Vulkan surface from the ANativeWindow and painted when the presenter asked.
 * On 0.16 the graphics driver receives the ANativeWindow through
 * IGraphicsDriver::SetSurface and is called from the 0.16 present thread,
 * which takes the place of the UI thread (adapters/renderer09.cpp).
 *
 * Only the presenter-facing part of rex09::ui::Window is kept: surface
 * attachment, size updates and painting. The renderer registers no window or
 * input listeners (0.16 owns input), so the listener lists stay empty.
 */
#include <rex09/ui/presenter.h>
#include <rex09/ui/window.h>
#include <rex09/ui/windowed_app_context.h>

namespace rex09::ui {

// The present thread is the UI thread of the renderer: work runs inline.
bool WindowedAppContext::CallInUIThreadSynchronous(std::function<void()> function) {
  if (function) {
    function();
  }
  return true;
}

WindowedAppContext::~WindowedAppContext() = default;

Window::Window(WindowedAppContext& app_context, const std::string_view title,
               uint32_t desired_logical_width, uint32_t desired_logical_height)
    : app_context_(app_context),
      title_(title),
      desired_logical_width_(desired_logical_width),
      desired_logical_height_(desired_logical_height) {}

Window::~Window() {
  EnterDestructor();
  if (presenter_) {
    Presenter* old_presenter = presenter_;
    presenter_ = nullptr;
    old_presenter->SetWindowSurfaceFromUIThread(nullptr, nullptr);
    presenter_surface_.reset();
  }
  while (innermost_destruction_receiver_) {
    innermost_destruction_receiver_->window_ = nullptr;
    innermost_destruction_receiver_ = innermost_destruction_receiver_->outer_receiver_;
  }
}

bool Window::Open() {
  if (phase_ != Phase::kClosedOpenable) {
    return true;
  }
  phase_ = Phase::kOpening;
  if (!OpenImpl()) {
    phase_ = Phase::kClosedOpenable;
    return false;
  }
  phase_ = Phase::kOpen;
  OnSurfaceChanged(true);
  return true;
}

void Window::SetPresenter(Presenter* presenter) {
  if (presenter_ == presenter) {
    return;
  }
  if (presenter_) {
    presenter_->SetWindowSurfaceFromUIThread(nullptr, nullptr);
    presenter_surface_.reset();
  }
  presenter_ = presenter;
  if (presenter_) {
    presenter_surface_ = CreateSurface(presenter_->GetSupportedSurfaceTypes());
    presenter_->SetWindowSurfaceFromUIThread(this, presenter_surface_.get());
  }
}

void Window::OnSurfaceChanged(bool new_surface_potentially_exists) {
  if (!presenter_) {
    return;
  }
  // Detach from the old surface before the new one exists.
  if (presenter_surface_) {
    presenter_->SetWindowSurfaceFromUIThread(this, nullptr);
    presenter_surface_.reset();
  }
  if (!new_surface_potentially_exists) {
    return;
  }
  presenter_surface_ = CreateSurface(presenter_->GetSupportedSurfaceTypes());
  if (presenter_surface_) {
    presenter_->SetWindowSurfaceFromUIThread(this, presenter_surface_.get());
  }
}

bool Window::OnActualSizeUpdate(uint32_t new_physical_width, uint32_t new_physical_height,
                                WindowDestructionReceiver& destruction_receiver) {
  (void)destruction_receiver;
  if (actual_physical_width_ == new_physical_width &&
      actual_physical_height_ == new_physical_height) {
    return false;
  }
  actual_physical_width_ = new_physical_width;
  actual_physical_height_ = new_physical_height;
  if (presenter_surface_) {
    presenter_->OnSurfaceResizeFromUIThread();
  }
  return true;
}

void Window::OnPaint(bool force_paint) {
  if (is_painting_) {
    return;
  }
  is_painting_ = true;
  if (presenter_surface_) {
    presenter_->PaintFromUIThread(force_paint);
  }
  is_painting_ = false;
}

// No listeners are registered on 0.16; kept for any presenter path that notifies them.
void Window::SendEventToListeners(std::function<void(WindowListener*)> fn,
                                  WindowDestructionReceiver& destruction_receiver) {
  (void)fn;
  (void)destruction_receiver;
}

}  // namespace rex09::ui
