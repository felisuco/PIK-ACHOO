#ifndef PIKA_KEY_BINDINGS_HPP
#define PIKA_KEY_BINDINGS_HPP

#include "SDL3/SDL_scancode.h"

#include <array>
#include <string>

namespace pika {

/** The keyboard keys of one player. SDL_SCANCODE_UNKNOWN means "no key" (set with "none" in the file). */
struct PlayerKeys {
  SDL_Scancode left;
  SDL_Scancode right;
  SDL_Scancode up;
  SDL_Scancode down;
  SDL_Scancode hit;
  SDL_Scancode hit_alt;
};

/**
 * The keyboard keys of both players, read from the controls file (see load_key_bindings).
 * The defaults are the original ones: RDFG + Z/Space on the left, arrows + Enter/Numpad Enter on the right.
 * Esc (pause), F3 (stats), F11 (fullscreen) and Backspace (erase a typed character) are fixed: not in the file.
 */
struct KeyBindings {
  PlayerKeys left {
    .left = SDL_SCANCODE_D,
    .right = SDL_SCANCODE_G,
    .up = SDL_SCANCODE_R,
    .down = SDL_SCANCODE_F,
    .hit = SDL_SCANCODE_Z,
    .hit_alt = SDL_SCANCODE_SPACE,
  };
  PlayerKeys right {
    .left = SDL_SCANCODE_LEFT,
    .right = SDL_SCANCODE_RIGHT,
    .up = SDL_SCANCODE_UP,
    .down = SDL_SCANCODE_DOWN,
    .hit = SDL_SCANCODE_RETURN,
    .hit_alt = SDL_SCANCODE_KP_ENTER,
  };
};

/** A player's actions, in the order of the controls menu (left, right, up, down, hit, hit 2) */
constexpr std::array<SDL_Scancode PlayerKeys::*, 6> player_actions {
  &PlayerKeys::left, &PlayerKeys::right, &PlayerKeys::up, &PlayerKeys::down, &PlayerKeys::hit, &PlayerKeys::hit_alt};

/**
 * Give a key to an action. If another action (of either player) had that key, it gets the action's old key instead:
 * the two swap, so no key ends up doing two things.
 * @param bindings The keys to change
 * @param left_player True for the left player's action, false for the right one's
 * @param action The action (in player_actions)
 * @param key The new key
 */
constexpr void assign_key(KeyBindings& bindings, const bool left_player,
                          SDL_Scancode PlayerKeys::* const action, const SDL_Scancode key) {
  SDL_Scancode& target = (left_player ? bindings.left : bindings.right).*action;
  const SDL_Scancode old_key = target;
  for (PlayerKeys* player : {&bindings.left, &bindings.right}) {
    for (SDL_Scancode PlayerKeys::* const other : player_actions) {
      if (&(player->*other) != &target && player->*other == key) {
        player->*other = old_key;
      }
    }
  }
  target = key;
}

/** @return True if the key is bound (not "none") and is the given key */
[[nodiscard]] constexpr bool is_key(const SDL_Scancode bound, const SDL_Scancode key) {
  return bound != SDL_SCANCODE_UNKNOWN && bound == key;
}

/** @return True if the key is bound (not "none") and held down in the keyboard state */
[[nodiscard]] inline bool is_held(const bool* key_state, const SDL_Scancode bound) {
  return bound != SDL_SCANCODE_UNKNOWN && key_state[bound];
}

/**
 * Read the key bindings from controls.ini, in the user's preferences directory
 * (e.g. ~/.local/share/butakus/pikaball on Linux, %APPDATA%\butakus\pikaball on Windows).
 * If the file doesn't exist, it is created with the defaults, so it can be edited.
 * It never fails: a bad line, an unknown action or key name, or a missing file logs a warning,
 * and those actions keep their default keys.
 * @return The bindings to use
 */
KeyBindings load_key_bindings();

/**
 * Write the bindings to controls.ini (as load_key_bindings reads them)
 * @return False if the file can't be written (the reason is logged)
 */
bool save_key_bindings(const KeyBindings& bindings);

/** @return The name of a key to show in the game, in the current language (its SDL name, in Spanish for some keys) */
std::string key_display_name(SDL_Scancode key);

/**
 * @return The line under "1 Jugador" in the main menu, which tells the side each player's hit key chooses, with the
 *         current keys (e.g. "Izquierda: Z / Espacio  —  Derecha: Enter / Enter num."). A side whose hit keys are
 *         both unbound is left out.
 */
std::string side_hint_text(const KeyBindings& bindings);

/** @return The text of a controls.ini file with the given bindings (and comments that explain it) */
std::string controls_file_text(const KeyBindings& bindings);

} // namespace pika

#endif // PIKA_KEY_BINDINGS_HPP
