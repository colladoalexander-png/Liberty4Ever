/**
 * @file        adapters/window09.cpp
 * @brief       Liberty4Ever: temporary 0.9 window entry points for the renderer on 0.16
 *
 * On 0.9 the renderer created its presenter on the UI thread of the 0.9 app
 * and attached it to the 0.9 window. On 0.16 the driver receives the native
 * window through IGraphicsDriver::SetSurface and is called from the present
 * thread; the driver step of phase 3 replaces these with that path. Until then
 * work runs inline and attaching a presenter to a window does nothing.
 */
#include <rex09/ui/window.h>
#include <rex09/ui/windowed_app_context.h>

namespace rex09::ui {

bool WindowedAppContext::CallInUIThreadSynchronous(std::function<void()> function) {
  if (function) {
    function();
  }
  return true;
}

void Window::SetPresenter(Presenter* presenter) {
  (void)presenter;
}

}  // namespace rex09::ui
