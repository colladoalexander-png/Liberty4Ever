/**
 * @file        android/jni_onload016.cpp
 * @brief       Liberty4Ever: libmain's JNI_OnLoad, which runs SDL3's
 *
 * The activity loads only libmain.so, so SDL3 (and libc++_shared, and the
 * ReXGlue libraries) load as its dependencies and bind to the single 0.16
 * allocator libmain exports (LibertyActivity.getLibraries explains why). The
 * system calls JNI_OnLoad only for the library it loaded, so this one runs
 * SDL3's (it registers SDL's Java natives and keeps the Java VM) and 0.16's
 * base library's (its document picker binding), each found in its own
 * library.
 */
#include <dlfcn.h>
#include <jni.h>

namespace {

jint RunOnLoad(const char* library, JavaVM* vm, void* reserved, jint fallback) {
  void* handle = dlopen(library, RTLD_NOW | RTLD_NOLOAD);
  if (!handle) {
    return fallback;
  }
  using OnLoad = jint (*)(JavaVM*, void*);
  auto on_load = reinterpret_cast<OnLoad>(dlsym(handle, "JNI_OnLoad"));
  const jint version = on_load ? on_load(vm, reserved) : fallback;
  dlclose(handle);  // drops only the reference taken above
  return version;
}

}  // namespace

extern "C" JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM* vm, void* reserved) {
  jint version = RunOnLoad("libSDL3.so", vm, reserved, JNI_VERSION_1_6);
  (void)RunOnLoad("librexbase.so", vm, reserved, JNI_VERSION_1_6);
  return version < JNI_VERSION_1_6 ? JNI_VERSION_1_6 : version;
}
