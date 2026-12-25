// mad2 - web build: where the game data comes from.

#include "web/web_files.h"

#include <cerrno>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>

#include <sys/stat.h>

#if defined(__EMSCRIPTEN__)
#include <emscripten/wasmfs.h>
#endif

#include <rex/cvar.h>
#include <rex/logging.h>

REXCVAR_DEFINE_STRING(web_assets_url, "", "Web",
                      "Development: URL of your game folder served by tools/web/serve.py --assets "
                      "(for example /assets); mounted read-only at /assets");

namespace mad2::web {

namespace {
constexpr const char* kMountPoint = "/assets";

#if defined(__EMSCRIPTEN__)
void EnsureParentDirs(const std::filesystem::path& file_path) {
  std::filesystem::path current;
  for (const auto& part : file_path.parent_path()) {
    current /= part;
    if (!current.empty() && current != "/") {
      mkdir(current.c_str(), 0755);
    }
  }
}
#endif
}  // namespace

std::filesystem::path PersistentDataRoot() {
#if defined(__EMSCRIPTEN__)
  static bool opfs_mounted = false;
  if (!opfs_mounted) {
    backend_t opfs = wasmfs_create_opfs_backend();
    if (opfs && (wasmfs_create_directory("/opfs", 0777, opfs) == 0 || errno == EEXIST)) {
      mkdir("/opfs/mad2", 0777);
      opfs_mounted = true;
    }
  }
  if (opfs_mounted) {
    return "/opfs/mad2";
  }
#endif
  return {};
}

bool InitializeStorage() {
  return !PersistentDataRoot().empty();
}

std::filesystem::path MountServedAssets() {
  std::string url = REXCVAR_GET(web_assets_url);
  if (url.empty()) {
    const auto root = PersistentDataRoot();
    return root.empty() ? root : root / "assets";
  }

#if defined(__EMSCRIPTEN__)
  static bool assets_mounted = false;
  if (!assets_mounted) {
    backend_t fetch_backend = wasmfs_create_fetch_backend(url.c_str(), 256 * 1024 * 1024);
    if (!fetch_backend) {
      REXLOG_ERROR("web: failed to create WasmFS fetch backend for '{}'", url);
      return {};
    }
    if (wasmfs_create_directory(kMountPoint, 0555, fetch_backend) != 0 && errno != EEXIST) {
      REXLOG_ERROR("web: failed to mount '{}' at '{}': {}", url, kMountPoint, strerror(errno));
      return {};
    }

    const std::string manifest_path = std::string(kMountPoint) + "/manifest.txt";
    wasmfs_create_file(const_cast<char*>(manifest_path.c_str()), 0444, fetch_backend);

    std::ifstream manifest(manifest_path);
    if (!manifest.is_open()) {
      REXLOG_ERROR("web: failed to read '{}'", manifest_path);
      return {};
    }

    std::string line;
    size_t file_count = 0;
    while (std::getline(manifest, line)) {
      if (line.empty()) continue;
      const size_t space = line.find(' ');
      if (space == std::string::npos || space + 1 >= line.size()) continue;
      std::string rel_path = line.substr(space + 1);
      if (!rel_path.empty() && rel_path.back() == '\r') {
        rel_path.pop_back();
      }
      std::filesystem::path full_path = std::filesystem::path(kMountPoint) / rel_path;
      EnsureParentDirs(full_path);
      std::string full_str = full_path.generic_string();
      wasmfs_create_file(const_cast<char*>(full_str.c_str()), 0444, fetch_backend);
      ++file_count;
    }

    assets_mounted = true;
    REXLOG_INFO("web: mounted '{}' at '{}' ({} files from manifest.txt)", url, kMountPoint, file_count);
  }
  return kMountPoint;
#else
  REXLOG_ERROR("web: --web_assets_url needs WasmFS");
  return {};
#endif
}

}  // namespace mad2::web
