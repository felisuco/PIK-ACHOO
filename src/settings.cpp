#include "settings.hpp"

#include "SDL3/SDL.h"

#include <memory>
#include <string>
#include <string_view>

#include <pikaball/config_file.hpp>

namespace pika {

namespace {

// The same preferences directory as controls.ini (see key_bindings.cpp)
constexpr char pref_org[] = "butakus";
constexpr char pref_app[] = "pikaball";
constexpr char settings_filename[] = "settings.ini";
constexpr char fullscreen_name[] = "fullscreen";

/** @return The full path of the settings file, or empty if the preferences directory can't be used */
std::string settings_path() {
  const std::unique_ptr<char, decltype(&SDL_free)> dir {SDL_GetPrefPath(pref_org, pref_app), SDL_free};
  if (!dir) {
    SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "No preferences directory for the settings: %s", SDL_GetError());
    return {};
  }
  return std::string(dir.get()) + settings_filename;
}

} // namespace

Settings load_settings() {
  Settings settings {};
  const std::string path = settings_path();
  if (path.empty()) {
    return settings;
  }
  std::size_t size = 0;
  const std::unique_ptr<char, decltype(&SDL_free)> data {
    static_cast<char*>(SDL_LoadFile(path.c_str(), &size)), SDL_free};
  if (!data) {
    return settings;  // No file yet: it's written when a setting changes
  }
  const ConfigFile config = parse_config(std::string_view(data.get(), size));
  for (const std::string& error : config.errors) {
    SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "%s, %s (ignored)", path.c_str(), error.c_str());
  }
  for (const ConfigEntry& entry : config.entries) {
    if (entry.name == fullscreen_name && (entry.value == "yes" || entry.value == "no")) {
      settings.fullscreen = entry.value == "yes";
    } else {
      SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "%s, line %d: unknown setting '%s = %s' (ignored)",
                  path.c_str(), entry.line, entry.name.c_str(), entry.value.c_str());
    }
  }
  return settings;
}

bool save_settings(const Settings& settings) {
  const std::string path = settings_path();
  if (path.empty()) {
    return false;
  }
  const std::string text =
    "# Settings of PIK-ACHOO Volley, changed in the game (Config). The keys are in controls.ini.\n"
    "# fullscreen: start in fullscreen (yes) or in a window (no).\n"
    + std::string(fullscreen_name) + " = " + (settings.fullscreen ? "yes" : "no") + "\n";
  if (!SDL_SaveFile(path.c_str(), text.data(), text.size())) {
    SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "Could not write the settings file %s: %s", path.c_str(), SDL_GetError());
    return false;
  }
  return true;
}

} // namespace pika
