#include "settings.hpp"
#include "pikaball/skins.hpp"

#include "SDL3/SDL.h"

#include <algorithm>
#include <array>
#include <cstddef>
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
constexpr char language_name[] = "language";

struct LanguageCode {
  txt::Language language;
  const char* code;
};
constexpr LanguageCode language_codes[] {
  {txt::Language::Es, "es"},
  {txt::Language::En, "en"},
  {txt::Language::Ja, "ja"},
  {txt::Language::Ko, "ko"},
  {txt::Language::Zh, "zh"},
};

/** @return The full path of the settings file, or empty if the preferences directory can't be used */
std::string settings_path() {
  const std::unique_ptr<char, decltype(&SDL_free)> dir {SDL_GetPrefPath(pref_org, pref_app), SDL_free};
  if (!dir) {
    SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "No preferences directory for the settings: %s", SDL_GetError());
    return {};
  }
  return std::string(dir.get()) + settings_filename;
}

/** @return The code of a language in the file */
std::string language_code(const std::optional<txt::Language> language) {
  if (!language) {
    return "auto";
  }
  const auto code = std::ranges::find(language_codes, *language, &LanguageCode::language);
  return code != std::ranges::end(language_codes) ? code->code : "auto";
}

} // namespace

txt::Language system_language() {
  int count = 0;
  const std::unique_ptr<SDL_Locale*, decltype(&SDL_free)> locales {SDL_GetPreferredLocales(&count), SDL_free};
  // The first of the user's languages that the game has
  for (int i = 0; locales && i < count; ++i) {
    for (const LanguageCode& code : language_codes) {
      if (SDL_strcasecmp(locales.get()[i]->language, code.code) == 0) {
        return code.language;
      }
    }
  }
  return txt::Language::Es;
}

namespace {

// The skin settings, left and right side
constexpr std::array<std::string_view, 2> skin_names {"skin_left", "skin_right"};

/** @return The side (0 left, 1 right) of a skin setting, or 2 if the name isn't one */
std::size_t skin_side(const std::string_view name) {
  return static_cast<std::size_t>(std::ranges::find(skin_names, name) - skin_names.begin());
}

/** @return The index of the skin with that code, or skin_count if there's none */
std::size_t skin_index(const std::string_view code) {
  return static_cast<std::size_t>(std::ranges::find(skins, code, [](const Skin& skin) {
    return std::string_view(skin.code);
  }) - skins.begin());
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
    const auto code = std::ranges::find(language_codes, entry.value, &LanguageCode::code);
    if (entry.name == fullscreen_name && (entry.value == "yes" || entry.value == "no")) {
      settings.fullscreen = entry.value == "yes";
    } else if (entry.name == language_name && code != std::ranges::end(language_codes)) {
      settings.language = code->language;
    } else if (entry.name == language_name && entry.value == "auto") {
      settings.language.reset();
    } else if (const std::size_t side = skin_side(entry.name); side < 2 && skin_index(entry.value) < skin_count) {
      settings.skins[side] = skin_index(entry.value);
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
    "# language: es (Spanish), en (English), ja (Japanese), ko (Korean), zh (Chinese), or auto (the system's).\n"
    "# skin_left, skin_right: the look of each side's Pikachu (classic, orange, ice, lime, pink, shadow, fire).\n"
    + std::string(fullscreen_name) + " = " + (settings.fullscreen ? "yes" : "no") + "\n"
    + language_name + " = " + language_code(settings.language) + "\n"
    + std::string(skin_names[0]) + " = " + skins[std::min(settings.skins[0], skin_count - 1)].code + "\n"
    + std::string(skin_names[1]) + " = " + skins[std::min(settings.skins[1], skin_count - 1)].code + "\n";
  if (!SDL_SaveFile(path.c_str(), text.data(), text.size())) {
    SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "Could not write the settings file %s: %s", path.c_str(), SDL_GetError());
    return false;
  }
  return true;
}

} // namespace pika
