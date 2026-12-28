/**
 * @file        button_prompts016.cpp
 * @brief       Liberty4Ever: mounting the controller button prompts on ReXGlue 0.16
 *
 * On 0.9 the shadow xbox360.rpf (rpf_button_prompts.cpp) was mounted as a host
 * device and game:\xbox360.rpf was linked to it. 0.16 lays folders over a
 * mount instead: the folder holding only xbox360.rpf goes over game:, so that
 * one archive is replaced and every other file still comes from the game.
 * Kept apart from rpf_button_prompts.cpp: 0.16's file system headers and the
 * port's 0.9 headers define the same status macros.
 */
#include <filesystem>

#include <rex/filesystem/file_system.h>
#include <rex/filesystem/mount.h>
#include <rex/kernel/title_runtime.h>
#include <rex/logging/log_category.h>

namespace gta4::button_prompts {

bool MountOverlay(::rex::kernel::TitleRuntime& title, const std::filesystem::path& folder) {
  ::rex::filesystem::MountSource source;
  source.path = folder;
  auto added = title.GetFileSystem().AddVFSOverlay("game:", std::move(source));
  if (!added) {
    REXLOG_WARN("Button prompts: could not lay '{}' over game: ({})", folder.string(),
                added.error().message);
    return false;
  }
  return true;
}

}  // namespace gta4::button_prompts
