// mad2 - ReXGlue Recompiled Project
//
// Customize your app by overriding virtual hooks from rex::ReXApp.

#pragma once

#include <rex/rex_app.h>

REXCVAR_DECLARE(uint32_t, user_language);
REXCVAR_DECLARE(uint32_t, user_country);

#if defined(__EMSCRIPTEN__)
#include "web/null_graphics_system.h"
#include "web/web_files.h"
#include "fallback_audio.h"
#include "web/web_input.h"
#include <rex/input/web/web_input_driver.h>
#include <rex/system/gpu_plugin.h>
#if defined(MAD2_WEB_WEBGPU)
// The WebGPU renderer, linked in (src/gpu_webgpu/plugin_main.cpp).
extern "C" uint32_t rex_gpu_abi_version(void);
extern "C" rex::system::IGraphicsSystem* rex_gpu_create(uint32_t abi_version,
                                                        const rex::system::GpuCreateInfo* info);
#endif
#endif

class mad2App : public rex::ReXApp {
 public:
  using rex::ReXApp::ReXApp;

  static std::unique_ptr<rex::ui::WindowedApp> Create(
      rex::ui::WindowedAppContext& ctx) {
    return std::unique_ptr<mad2App>(new mad2App(ctx, "mad2",
        PPCImageConfig));
  }

 protected:
  void OnConfigurePaths(rex::PathConfig& paths) override {
#if defined(__EMSCRIPTEN__)
    if (auto root = mad2::web::PersistentDataRoot(); !root.empty()) {
      paths.config_path = root / "mad2.toml";
    }
    if (paths.game_data_root.empty()) {
      paths.game_data_root = mad2::web::MountServedAssets();
    }
#endif
    auto base_dir = paths.config_path.parent_path();
    if (base_dir.empty()) {
      base_dir = rex::filesystem::GetExecutableFolder();
    }

    if (rex::cvar::GetFlagSource("user_data_root") == rex::cvar::Source::kDefault) {
      paths.user_data_root = base_dir;
    }
    if (rex::cvar::GetFlagSource("cache_root") == rex::cvar::Source::kDefault) {
#if defined(__EMSCRIPTEN__)
      paths.cache_root = "/tmp/mad2/cache";
#else
      paths.cache_root = base_dir / "cache";
#endif
    }
  }

#if defined(__EMSCRIPTEN__)
  bool SetupEnvironment() override {
    return mad2::web::InitializeStorage() && rex::ReXApp::SetupEnvironment();
  }
#endif

  void OnPreSetup(rex::RuntimeConfig& config) override {
#if defined(__EMSCRIPTEN__)
    // Web (docs/web-port/README.md 7.9.10): renderers are linked in. "null"
    // runs the GPU command stream without drawing (?gpu_plugin=null).
    mad2::web::RegisterNullGpuPlugin();
    mad2::web::InitializeInput();
        auto set_default_bind = [](const char* name, const char* value) {
      if (rex::cvar::GetFlagSource(name) == rex::cvar::Source::kDefault) {
        rex::cvar::SetFlagByName(name, value);
      }
    };

    // Aspyr PC Port Default Keyboard Layout
    set_default_bind("mnk_mode", "true");
    set_default_bind("mnk_mouse", "false");

    // Face Buttons
    set_default_bind("keybind_a", "Space,Return,C");       // Jump / Confirm
    set_default_bind("keybind_b", "F,Backspace");          // Special / Menu Back
    set_default_bind("keybind_x", "Q,LShift");             // Primary Attack / Action
    set_default_bind("keybind_y", "E");                    // Secondary Action

    // Shoulders & Triggers
    set_default_bind("keybind_left_shoulder", "F1,1");
    set_default_bind("keybind_right_shoulder", "F2,3");
    set_default_bind("keybind_left_trigger", "Z");
    set_default_bind("keybind_right_trigger", "X");

    // Left Stick (WASD)
    set_default_bind("keybind_lstick_up", "W");
    set_default_bind("keybind_lstick_down", "S");
    set_default_bind("keybind_lstick_left", "A");
    set_default_bind("keybind_lstick_right", "D");

    // Right Stick / Camera (Arrow Keys)
    set_default_bind("keybind_rstick_up", "Up");
    set_default_bind("keybind_rstick_down", "Down");
    set_default_bind("keybind_rstick_left", "Left");
    set_default_bind("keybind_rstick_right", "Right");

    // D-Pad (Shift + Arrow Keys for menu stepping)
    set_default_bind("keybind_dpad_up", "Shift+Up");
    set_default_bind("keybind_dpad_down", "Shift+Down");
    set_default_bind("keybind_dpad_left", "Shift+Left");
    set_default_bind("keybind_dpad_right", "Shift+Right");

    // Start / Back
    set_default_bind("keybind_start", "Escape");
    set_default_bind("keybind_back", "Tab");
    if (rex::cvar::GetFlagSource("present_letterbox") == rex::cvar::Source::kDefault) {
      rex::cvar::SetFlagByName("present_letterbox", "false");
    }
#if defined(MAD2_WEB_WEBGPU)
    rex::system::RegisterStaticGpuPlugin("webgpu", rex_gpu_abi_version, rex_gpu_create);
    if (rex::cvar::GetFlagSource("present_fps_limit") == rex::cvar::Source::kDefault) {
      rex::cvar::SetFlagByName("present_fps_limit", "60");
    }
    if (config.gpu_plugin.empty()) {
      config.gpu_plugin = "webgpu";
    }
    config.audio_factory = REX_AUDIO_BACKEND(mad2::FallbackAudioSystem);
#endif
#endif
    if (config.gpu_plugin.empty()) {
      config.gpu_plugin = "xenos";
    }

#ifdef __EMSCRIPTEN__
  // Set game language based on the browser (Chrome, Firefox, Microsoft Edge, whatever browser) language.
  int browser_lang = EM_ASM_INT({
    const lang = (navigator.language || (navigator.languages && navigator.languages[0]) || "en").toLowerCase();
    if (lang.startsWith("de")) return 3;  // German
    if (lang.startsWith("fr")) return 4;  // French
    if (lang.startsWith("es")) return 5;  // Spanish
    if (lang.startsWith("it")) return 6;  // Italian
    if (lang.startsWith("sv")) return 90; // Swedish
    return 1;                             // English (default)
  });

  switch (browser_lang) {
    case 3:  REXCVAR_SET(user_language, 3); break;
    case 4:  REXCVAR_SET(user_language, 4); break;
    case 5:  REXCVAR_SET(user_language, 5); break;
    case 6:  REXCVAR_SET(user_language, 6); break;
    case 90: REXCVAR_SET(user_country, 90); [[fallthrough]];
    default: REXCVAR_SET(user_language, 1); break;
  }
#elif defined(_WIN32)
    // Set game language based on Windows language
    switch (PRIMARYLANGID(GetUserDefaultUILanguage())) {
      case LANG_GERMAN:     REXCVAR_SET(user_language, 3); break;
      case LANG_FRENCH:     REXCVAR_SET(user_language, 4); break;
      case LANG_SPANISH:    REXCVAR_SET(user_language, 5); break;
      case LANG_ITALIAN:    REXCVAR_SET(user_language, 6); break;
      // Game ISO Claims to also have Dutch but it doesn't seem the bitmask is enabled here.
      case LANG_SWEDISH:    REXCVAR_SET(user_country, 90); [[fallthrough]]; // Sweden = 90 (case 85 -> 32 -> Swedish 22) then a fallthrough to default aka user_country = 90 and user_language = 1
      default:              REXCVAR_SET(user_language, 1); break;
    }
#endif
  }

  void OnPostSetup() override {
    // Without this param Madagascar 2 goes black screen when no HUD is shown.
    rex::cvar::SetFlagByName("execute_unclipped_draw_vs_on_cpu", "true");
  }
};
