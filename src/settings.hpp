#ifndef PIKA_SETTINGS_HPP
#define PIKA_SETTINGS_HPP

#include <array>
#include <cstddef>
#include <optional>

#include "pikaball/common.hpp"

namespace pika {

/**
 * Settings kept between runs, in settings.ini (next to controls.ini, in the user's preferences directory).
 * The keys are in controls.ini (see key_bindings.hpp).
 */
struct Settings {
  // Start in fullscreen (the default), or in a window: Config > Pantalla, or F11 during the game
  bool fullscreen {true};
  // Language of the texts (Config > Idioma). None: the system's (see system_language).
  std::optional<txt::Language> language {};
  // The last skin (look) chosen for each side's player, left and right: indexes of pika::skins
  std::array<std::size_t, 2> skins {};
};

/** @return The system's language if the game has it (Spanish, English, Japanese, Korean), or else Spanish */
txt::Language system_language();

/**
 * Read settings.ini. It never fails: a missing file, a bad line or an unknown setting logs a warning (if it's not
 * just a missing file) and keeps the defaults.
 */
Settings load_settings();

/**
 * Write settings.ini
 * @return False if the file can't be written (the reason is logged)
 */
bool save_settings(const Settings& settings);

} // namespace pika

#endif // PIKA_SETTINGS_HPP
