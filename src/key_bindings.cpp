#include "key_bindings.hpp"

#include "SDL3/SDL.h"

#include <array>
#include <memory>
#include <string_view>

#include <pikaball/common.hpp>
#include <pikaball/config_file.hpp>

namespace pika {

namespace {

// Directory of the preferences, as SDL_GetPrefPath(org, app). The same as the app id io.github.butakus.pikaball.
constexpr char pref_org[] = "butakus";
constexpr char pref_app[] = "pikaball";
constexpr char controls_filename[] = "controls.ini";
// Value that unbinds an action
constexpr std::string_view no_key = "none";

/** An action of the controls file: its name in the file, and the key it sets */
struct Action {
  const char* name;
  SDL_Scancode PlayerKeys::* key;
  bool left_player;
};

// The actions, in the order they are written in the file
constexpr std::array<Action, 12> actions {{
  {"p1_left", &PlayerKeys::left, true},
  {"p1_right", &PlayerKeys::right, true},
  {"p1_up", &PlayerKeys::up, true},
  {"p1_down", &PlayerKeys::down, true},
  {"p1_hit", &PlayerKeys::hit, true},
  {"p1_hit_alt", &PlayerKeys::hit_alt, true},
  {"p2_left", &PlayerKeys::left, false},
  {"p2_right", &PlayerKeys::right, false},
  {"p2_up", &PlayerKeys::up, false},
  {"p2_down", &PlayerKeys::down, false},
  {"p2_hit", &PlayerKeys::hit, false},
  {"p2_hit_alt", &PlayerKeys::hit_alt, false},
}};

// assign_key swaps: giving G (left player's right) to the left player's left gives D (its old key) to the right
static_assert([] {
  KeyBindings bindings {};
  assign_key(bindings, true, &PlayerKeys::left, SDL_SCANCODE_G);
  return bindings.left.left == SDL_SCANCODE_G && bindings.left.right == SDL_SCANCODE_D;
}());
// ...also between players: the right player's Up taken by the left player's hit
static_assert([] {
  KeyBindings bindings {};
  assign_key(bindings, true, &PlayerKeys::hit, SDL_SCANCODE_UP);
  return bindings.left.hit == SDL_SCANCODE_UP && bindings.right.up == SDL_SCANCODE_Z;
}());

SDL_Scancode& key_of(KeyBindings& bindings, const Action& action) {
  return (action.left_player ? bindings.left : bindings.right).*action.key;
}

SDL_Scancode key_of(const KeyBindings& bindings, const Action& action) {
  return (action.left_player ? bindings.left : bindings.right).*action.key;
}

/** @return The name of a key in the file ("none" if unbound) */
std::string key_name(const SDL_Scancode key) {
  if (key == SDL_SCANCODE_UNKNOWN) {
    return std::string(no_key);
  }
  return SDL_GetScancodeName(key);
}

/** @return The full path of the controls file, or empty if the preferences directory can't be used */
std::string controls_path() {
  const std::unique_ptr<char, decltype(&SDL_free)> dir {SDL_GetPrefPath(pref_org, pref_app), SDL_free};
  if (!dir) {
    SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "No preferences directory, using the default keys: %s",
                SDL_GetError());
    return {};
  }
  return std::string(dir.get()) + controls_filename;
}

/** Apply the entries of the file over the defaults, and warn about the ones that can't be used */
KeyBindings apply_config(const ConfigFile& config, const std::string& path) {
  KeyBindings bindings {};
  for (const std::string& error : config.errors) {
    SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "%s, %s (ignored)", path.c_str(), error.c_str());
  }
  for (const ConfigEntry& entry : config.entries) {
    const Action* action = nullptr;
    for (const Action& candidate : actions) {
      if (entry.name == candidate.name) {
        action = &candidate;
      }
    }
    if (action == nullptr) {
      SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "%s, line %d: unknown action '%s' (ignored)",
                  path.c_str(), entry.line, entry.name.c_str());
      continue;
    }
    if (SDL_strcasecmp(entry.value.c_str(), no_key.data()) == 0) {
      key_of(bindings, *action) = SDL_SCANCODE_UNKNOWN;
      continue;
    }
    const SDL_Scancode key = SDL_GetScancodeFromName(entry.value.c_str());
    if (key == SDL_SCANCODE_UNKNOWN) {
      SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "%s, line %d: unknown key '%s' for %s (using %s)",
                  path.c_str(), entry.line, entry.value.c_str(), action->name,
                  key_name(key_of(bindings, *action)).c_str());
      continue;
    }
    key_of(bindings, *action) = key;
  }

  // The same key for two actions works, but both happen at once: it's most likely a mistake
  for (std::size_t i = 0; i < actions.size(); ++i) {
    for (std::size_t j = i + 1; j < actions.size(); ++j) {
      const SDL_Scancode key = key_of(bindings, actions[i]);
      if (key != SDL_SCANCODE_UNKNOWN && key == key_of(bindings, actions[j])) {
        SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "%s: '%s' is used by both %s and %s",
                    path.c_str(), key_name(key).c_str(), actions[i].name, actions[j].name);
      }
    }
  }
  return bindings;
}

/** @return "Label: key / key" for a player's hit keys, or empty if both are unbound */
std::string side_hint(const char* label, const PlayerKeys& keys) {
  std::string names;
  for (const SDL_Scancode key : {keys.hit, keys.hit_alt}) {
    if (key == SDL_SCANCODE_UNKNOWN) {
      continue;
    }
    names += (names.empty() ? "" : " / ") + key_display_name(key);
  }
  return names.empty() ? std::string{} : std::string(label) + ": " + names;
}

} // namespace

std::string key_display_name(const SDL_Scancode key) {
  if (key == SDL_SCANCODE_UNKNOWN) {
    return txt::str_ctl_no_key;
  }
  // The keys are labelled in English: other languages use their SDL names
  if (txt::language != txt::Language::Es) {
    return SDL_GetScancodeName(key);
  }
  switch (key) {
    case SDL_SCANCODE_SPACE: return "Espacio";
    case SDL_SCANCODE_RETURN: return "Enter";
    case SDL_SCANCODE_KP_ENTER: return "Enter num.";
    case SDL_SCANCODE_LEFT: return "Flecha izq.";
    case SDL_SCANCODE_RIGHT: return "Flecha der.";
    case SDL_SCANCODE_UP: return "Flecha arriba";
    case SDL_SCANCODE_DOWN: return "Flecha abajo";
    case SDL_SCANCODE_LSHIFT: return "Mayús izq.";
    case SDL_SCANCODE_RSHIFT: return "Mayús der.";
    case SDL_SCANCODE_LCTRL: return "Ctrl izq.";
    case SDL_SCANCODE_RCTRL: return "Ctrl der.";
    case SDL_SCANCODE_LALT: return "Alt";
    case SDL_SCANCODE_RALT: return "Alt Gr";
    case SDL_SCANCODE_TAB: return "Tabulador";
    default: return SDL_GetScancodeName(key);
  }
}

bool save_key_bindings(const KeyBindings& bindings) {
  const std::string path = controls_path();
  if (path.empty()) {
    return false;
  }
  const std::string text = controls_file_text(bindings);
  if (!SDL_SaveFile(path.c_str(), text.data(), text.size())) {
    SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "Could not write the controls file %s: %s", path.c_str(), SDL_GetError());
    return false;
  }
  SDL_LogInfo(SDL_LOG_CATEGORY_APPLICATION, "Saved the controls to %s", path.c_str());
  return true;
}

std::string side_hint_text(const KeyBindings& bindings) {
  const std::string left = side_hint(txt::str_hint_left.c_str(), bindings.left);
  const std::string right = side_hint(txt::str_hint_right.c_str(), bindings.right);
  if (left.empty() || right.empty()) {
    return left + right;
  }
  return left + "  —  " + right;
}

std::string controls_file_text(const KeyBindings& bindings) {
  std::string text =
    "# Keyboard controls of PIK-ACHOO Volley.\n"
    "# Change a key by writing its name after the '=': letters (A, B...), digits, Space, Return, Tab,\n"
    "# Left, Right, Up, Down, Left Shift, Right Ctrl, Keypad 0-9, Keypad Enter... (SDL key names).\n"
    "# Write 'none' to leave an action without a key. Delete this file to get the default keys back.\n"
    "# Esc (pause), F3 (stats), F11 (fullscreen) and Backspace are fixed. Gamepads don't use this file.\n"
    "# p1 is the left player, p2 the right one. The keys of both players also move through the menus.\n";
  bool left_player = true;
  for (const Action& action : actions) {
    if (action.left_player != left_player || &action == actions.data()) {
      text += '\n';
      left_player = action.left_player;
    }
    text += std::string(action.name) + " = " + key_name(key_of(bindings, action)) + "\n";
  }
  return text;
}

KeyBindings load_key_bindings() {
  const std::string path = controls_path();
  if (path.empty()) {
    return {};
  }
  std::size_t size = 0;
  const std::unique_ptr<char, decltype(&SDL_free)> data {
    static_cast<char*>(SDL_LoadFile(path.c_str(), &size)), SDL_free};
  if (!data) {
    // First run (or the file was deleted): write the defaults, so the player can find and edit them
    const KeyBindings defaults {};
    const std::string text = controls_file_text(defaults);
    if (SDL_SaveFile(path.c_str(), text.data(), text.size())) {
      SDL_LogInfo(SDL_LOG_CATEGORY_APPLICATION, "Created the controls file %s", path.c_str());
    } else {
      SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "Could not write the controls file %s: %s",
                  path.c_str(), SDL_GetError());
    }
    return defaults;
  }
  SDL_LogInfo(SDL_LOG_CATEGORY_APPLICATION, "Reading the controls from %s", path.c_str());
  return apply_config(parse_config(std::string_view(data.get(), size)), path);
}

} // namespace pika
