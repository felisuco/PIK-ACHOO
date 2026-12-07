#include "settings.hpp"

#include "SDL3/SDL.h"

#include <algorithm>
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
    "# language: es (Spanish), en (English), ja (Japanese), ko (Korean), or auto (the system's).\n"
    + std::string(fullscreen_name) + " = " + (settings.fullscreen ? "yes" : "no") + "\n"
    + language_name + " = " + language_code(settings.language) + "\n";
  if (!SDL_SaveFile(path.c_str(), text.data(), text.size())) {
    SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "Could not write the settings file %s: %s", path.c_str(), SDL_GetError());
    return false;
  }
  return true;
}

} // namespace pika
