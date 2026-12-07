#ifndef PIKA_SETTINGS_HPP
#define PIKA_SETTINGS_HPP

namespace pika {

/**
 * Settings kept between runs, in settings.ini (next to controls.ini, in the user's preferences directory).
 * The keys are in controls.ini (see key_bindings.hpp).
 */
struct Settings {
  // Start in fullscreen (Config > Pantalla, or F11 during the game). --fullscreen also starts in fullscreen.
  bool fullscreen {false};
};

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
