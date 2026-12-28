/**
 * @file        data_mods016.cpp
 * @brief       Liberty4Ever: loose data mods on ReXGlue 0.16
 *
 * On 0.9, with data_file_mods on, every valid folder in <install>/mods
 * (rex09/filesystem/data_mod_policy.h: xhyn-mod.cfg, size and layout checks)
 * was laid read-only over the game files (its game/ folder) and the title
 * update (its update/ folder), lowest priority first, and the result was
 * written to <install>/data-mod-last-run.txt and data_file_mod_status for the
 * launcher. On 0.16 each folder becomes a VFS overlay of game: or update:,
 * added after the title is loaded and before it launches; a later overlay wins,
 * so the order and the checks are those of 0.9.
 */
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include <rex/filesystem/file_system.h>
#include <rex/filesystem/mount.h>
#include <rex/kernel/title_runtime.h>
#include <rex/logging/log_category.h>

#include <rex09/cvar.h>
#include <rex09/filesystem/data_mod_policy.h>

REXCVAR_DECLARE(bool, data_file_mods);
REXCVAR_DEFINE_STRING(data_file_mod_status, "disabled", "Runtime",
                      "Result of the last data mod scan (read by the launcher)");

namespace liberty {
namespace {

namespace data_mods = rex09::filesystem::data_mods;

bool AddOverlay(::rex::filesystem::IFileSystem& files, std::string_view mount,
                const std::filesystem::path& folder) {
  ::rex::filesystem::MountSource source;
  source.path = folder;
  auto added = files.AddVFSOverlay(mount, std::move(source));
  if (!added) {
    REXLOG_WARN("data-mod: could not lay '{}' over {}: {}", folder.string(), mount,
                added.error().message);
  }
  return static_cast<bool>(added);
}

void WriteReport(const std::filesystem::path& install_root, const std::string& report) {
  // Reporting an optional mod must never stop the base game from launching.
  try {
    const auto target = install_root / data_mods::kReport;
    const auto temporary = std::filesystem::path(target.string() + ".tmp");
    if (std::filesystem::is_symlink(std::filesystem::symlink_status(target)) ||
        std::filesystem::is_symlink(std::filesystem::symlink_status(temporary))) {
      REXLOG_WARN("data-mod: refusing a symlinked launch report");
      return;
    }
    std::ofstream output(temporary, std::ios::binary | std::ios::trunc);
    output << report;
    output.close();
    if (!output) {
      REXLOG_WARN("data-mod: could not write last-launch report");
      return;
    }
    std::filesystem::rename(temporary, target);
  } catch (const std::filesystem::filesystem_error& error) {
    REXLOG_WARN("data-mod: could not write last-launch report: {}", error.what());
  }
}

}  // namespace

void ApplyDataMods(::rex::kernel::TitleRuntime& title, const std::filesystem::path& game_root) {
  if (!REXCVAR_GET(data_file_mods) || game_root.empty()) {
    REXCVAR_SET(data_file_mod_status, std::string("disabled"));
    return;
  }
  const auto install_root = game_root.parent_path();
  auto& files = title.GetFileSystem();
  const bool has_update = files.FindLink("update:").has_value();
  size_t mounted = 0, mounted_files = 0, rejected = 0, disabled = 0;
  std::string report;
  try {
    for (const auto& mod : data_mods::Scan(install_root / "mods")) {
      std::string result;
      if (!mod.enabled) {
        ++disabled;
        result = "disabled";
      } else if (!mod.error.empty()) {
        ++rejected;
        result = "rejected: " + mod.error;
      } else {
        size_t game_files = 0, update_files = 0;
        for (const auto& path : mod.files) {
          if (path.starts_with("game/")) ++game_files;
          if (path.starts_with("update/")) ++update_files;
        }
        if (update_files && !has_update) {
          ++rejected;
          result = "rejected: update files require installed title-update data";
        } else if ((game_files && !AddOverlay(files, "game:", mod.folder / "game")) ||
                   (update_files && !AddOverlay(files, "update:", mod.folder / "update"))) {
          ++rejected;
          result = "rejected: overlay mount failed";
        } else {
          ++mounted;
          mounted_files += game_files + update_files;
          result = "mounted: " + std::to_string(game_files) + " game / " +
                   std::to_string(update_files) + " update files";
        }
      }
      for (char& c : result) {
        if (static_cast<unsigned char>(c) < 32 || c == 127) c = ' ';
      }
      REXLOG_INFO("data-mod: {}: {}", mod.folder.filename().string(), result);
      const auto line =
          data_mods::Identity(data_mods::Utf8(mod.folder.filename())) + "\t" + result + "\n";
      if (report.size() + line.size() <= 128 * 1024) report += line;
    }
  } catch (const std::filesystem::filesystem_error& error) {
    ++rejected;
    REXLOG_WARN("data-mod: optional mod scan failed: {}", error.what());
  }
  REXCVAR_SET(data_file_mod_status,
              "Mounted " + std::to_string(mounted) + " mods / " + std::to_string(mounted_files) +
                  " files; rejected " + std::to_string(rejected) + "; disabled " +
                  std::to_string(disabled));
  WriteReport(install_root, report);
}

}  // namespace liberty
