#ifndef PIKA_KEY_BINDINGS_HPP
#define PIKA_KEY_BINDINGS_HPP

#include "SDL3/SDL_scancode.h"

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
 * @return The line under "1 Jugador" in the main menu, which tells the side each player's hit key chooses, with the
 *         current keys (e.g. "Izquierda: Z / Espacio  —  Derecha: Enter / Enter num."). A side whose hit keys are
 *         both unbound is left out.
 */
std::string side_hint_text(const KeyBindings& bindings);

/** @return The text of a controls.ini file with the given bindings (and comments that explain it) */
std::string controls_file_text(const KeyBindings& bindings);

} // namespace pika

#endif // PIKA_KEY_BINDINGS_HPP
