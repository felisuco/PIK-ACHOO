#ifndef PIKA_GAME_STATE_HPP
#define PIKA_GAME_STATE_HPP

namespace pika {

/** Main game (outer) states */
enum class GameState {
  Intro,
  Menu,
  VolleyGame,
  NetworkWaiting,  // Network game: waiting for the other machine before the match starts
  NetworkRematch,  // Network game: after a match, waiting for both players to ask for a rematch
  NetworkNotice,   // Network game over: a message (the other machine left), then the intro
  NetworkMenu,     // Menu of the network game: host or join, and their options
  Credits,         // The credits, over the main menu
  SideSelect,      // Single player: the side of the field to play on, over the main menu
  SkinSelect,      // The look of the players (their skins), over the main menu
};

/** Menu sub-states */
enum class MenuState {
  Menu,
  FadeOut
};

/** Possible game modes (selection at menu state) */
enum class MenuPlayerSelection {
  SinglePlayer,
  MultiPlayer,
  Network,
  Config,
  Credits,
  Exit,
};

/*
 * Options menu enums.
 * Each one is numbered 0..N-1 in its on-screen order,
 * and declares its number of values in option_count below it.
 */

/** Number of values of an options menu enum (0: not an options menu enum) */
template <typename E>
inline constexpr int option_count = 0;

/** Option menu selection */
enum class OptionMenuSelection {
  Speed = 0,
  Points = 1,
  Music = 2,
  Screen = 3,  // Window or fullscreen
  Language = 4,
  Controls = 5,  // Opens the controls menu
  Leave = 6,  // In a match only
};
template <> inline constexpr int option_count<OptionMenuSelection> = 7;

// In the order of txt::Language
enum class LanguageOptionSelection {
  Es = 0,
  En = 1,
  Ja = 2,
  Ko = 3,
  Zh = 4,
};
template <> inline constexpr int option_count<LanguageOptionSelection> = 5;

enum class ScreenOptionSelection {
  Window = 0,
  Fullscreen = 1,
};
template <> inline constexpr int option_count<ScreenOptionSelection> = 2;

enum class SpeedOptionSelection {
  Slow = 0,
  Medium = 1,
  Fast = 2,
};
template <> inline constexpr int option_count<SpeedOptionSelection> = 3;

enum class PointsOptionSelection {
  Five = 0,
  Ten = 1,
  Fifteen = 2,
};
template <> inline constexpr int option_count<PointsOptionSelection> = 3;

enum class OnOffSelection {
  On = 0,
  Off = 1,
};
template <> inline constexpr int option_count<OnOffSelection> = 2;

/** Rows of the network menu. Some are only shown to the host or to the guest. */
enum class NetworkMenuSelection {
  Role = 0,
  Address = 1,  // Join only
  Side = 2,     // Host only
  Start = 3,
};

enum class NetworkRoleSelection {
  Host = 0,
  Join = 1,
};
template <> inline constexpr int option_count<NetworkRoleSelection> = 2;

enum class SideSelection {
  Left = 0,
  Right = 1,
};
template <> inline constexpr int option_count<SideSelection> = 2;

} // namespace pika

#endif // PIKA_GAME_STATE_HPP
