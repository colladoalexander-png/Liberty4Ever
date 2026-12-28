#pragma once

#include <filesystem>

namespace rex::kernel {
class TitleRuntime;
}

namespace gta4::button_prompts {

// Builds (or reuses) a controller-specific shadow xbox360.rpf and redirects
// only that archive path in the guest VFS. The installed archive is read-only.
// 0.16: call after the title is loaded and before it launches (Gta4App::OnTitleLaunch);
// the archive is laid over game: as a VFS overlay holding only xbox360.rpf.
bool PrepareAndMount(::rex::kernel::TitleRuntime& title, const std::filesystem::path& game_data_root,
                     const std::filesystem::path& cache_root);

// button_prompts016.cpp: lays the folder over the game's files.
bool MountOverlay(::rex::kernel::TitleRuntime& title, const std::filesystem::path& folder);

}  // namespace gta4::button_prompts
