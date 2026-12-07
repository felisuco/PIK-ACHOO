#ifndef PIKA_RESOURCES_HPP
#define PIKA_RESOURCES_HPP

#include <filesystem>
#include <cstddef>
#include <string>
#include "SDL3/SDL.h"
#include "sdl_error.hpp"

#ifdef PIKA_EMBED_ASSETS
#include <array>
#include "battery/pika_embed.hpp"
#endif

namespace pika {

// Game assets: Filenames are also used as resource keys
static constexpr char sprite_sheet_filename [] = "assets/images/sprite_sheet.png";
// Logo of JustGames (www.justgames.es), the first screen of the intro
static constexpr char justgames_logo_filename [] = "assets/images/justgames_logo.png";
// Logo of CTM (Chimuelos Taxidermistas en Motonieve), the LAN party clan: the second screen of the intro
static constexpr char ctm_logo_filename [] = "assets/images/ctm_logo.png";
// Background of the matches: the original one (made by tools/make_classic_background.py). More can be added in the
// "backgrounds" folder of the preferences directory (see SDLSystem::load_backgrounds).
static constexpr char background_classic_filename [] = "assets/images/backgrounds/classic.png";
// Backgrounds with effects, and their light layers (made by tools/make_effect_backgrounds.py)
static constexpr char background_karaoke_filename [] = "assets/images/backgrounds/karaoke.png";
static constexpr char background_karaoke_neon_filename [] = "assets/images/backgrounds/karaoke_neon.png";
static constexpr char background_lan_party_filename [] = "assets/images/backgrounds/lan_party.png";
static constexpr char background_lan_party_leds_filename [] = "assets/images/backgrounds/lan_party_leds.png";
static constexpr char background_lan_party_screens_filename [] = "assets/images/backgrounds/lan_party_screens.png";
// Sprites of the background effects (music notes, a flash)
static constexpr char background_effects_filename [] = "assets/images/backgrounds/effects.png";
// Lemon of the main menu background: alternates with the sitting pikachu (same size, 104x104, and background)
static constexpr char lemon_tile_filename [] = "assets/images/lemon_tile.png";
// Music of the matches: one of them, chosen at random, at the start of each match (made with Suno):
// "Volleyball Arcade" (two versions) and "Volleyball Rally"
static constexpr char music_game_1_filename [] = "assets/sounds/game_music_1.mp3";
static constexpr char music_game_2_filename [] = "assets/sounds/game_music_2.mp3";
static constexpr char music_game_3_filename [] = "assets/sounds/game_music_3.mp3";
// Music of the intro and main menus: "Arcade Rally" (made with Suno)
static constexpr char music_menu_filename [] = "assets/sounds/menu_music.mp3";
static constexpr char sound_pi_filename [] = "assets/sounds/pi.wav";
static constexpr char sound_pika_filename [] = "assets/sounds/pika.wav";
static constexpr char sound_chu_filename [] = "assets/sounds/chu.wav";
static constexpr char sound_pikachu_filename [] = "assets/sounds/pikachu.wav";
static constexpr char sound_pipikachu_filename [] = "assets/sounds/pipikachu.wav";
static constexpr char sound_ball_hit_filename [] = "assets/sounds/ball_hit.wav";
static constexpr char sound_ball_ground_filename [] = "assets/sounds/ball_ground.wav";
static constexpr char text_font_filename [] = "assets/font.ttf";
// Japanese and Korean characters, which the main font doesn't have (see tools/make_cjk_font.py)
static constexpr char text_font_cjk_filename [] = "assets/font_cjk.otf";
// Chinese characters (simplified), with their Chinese shapes (see tools/make_cjk_font.py)
static constexpr char text_font_cjk_sc_filename [] = "assets/font_cjk_sc.otf";

static constexpr unsigned int text_font_size = 45;
// The Japanese and Korean font, a bit smaller: its characters as high as the main font's capitals, within its line
static constexpr unsigned int text_font_cjk_size = 35;

#ifdef PIKA_EMBED_ASSETS
namespace embed {

static const std::array<pika::b::EmbedInternal::EmbeddedFile, 25> resource_list {
  {
    { pika::b::embed<"assets/images/sprite_sheet.png">() },
    { pika::b::embed<"assets/images/justgames_logo.png">() },
    { pika::b::embed<"assets/images/ctm_logo.png">() },
    { pika::b::embed<"assets/images/backgrounds/classic.png">() },
    { pika::b::embed<"assets/images/backgrounds/karaoke.png">() },
    { pika::b::embed<"assets/images/backgrounds/karaoke_neon.png">() },
    { pika::b::embed<"assets/images/backgrounds/lan_party.png">() },
    { pika::b::embed<"assets/images/backgrounds/lan_party_leds.png">() },
    { pika::b::embed<"assets/images/backgrounds/lan_party_screens.png">() },
    { pika::b::embed<"assets/images/backgrounds/effects.png">() },
    { pika::b::embed<"assets/images/lemon_tile.png">() },
    { pika::b::embed<"assets/sounds/game_music_1.mp3">() },
    { pika::b::embed<"assets/sounds/game_music_2.mp3">() },
    { pika::b::embed<"assets/sounds/game_music_3.mp3">() },
    { pika::b::embed<"assets/sounds/menu_music.mp3">() },
    { pika::b::embed<"assets/sounds/pi.wav">() },
    { pika::b::embed<"assets/sounds/pika.wav">() },
    { pika::b::embed<"assets/sounds/chu.wav">() },
    { pika::b::embed<"assets/sounds/pikachu.wav">() },
    { pika::b::embed<"assets/sounds/pipikachu.wav">() },
    { pika::b::embed<"assets/sounds/ball_hit.wav">() },
    { pika::b::embed<"assets/sounds/ball_ground.wav">() },
    { pika::b::embed<"assets/font.ttf">() },
    { pika::b::embed<"assets/font_cjk.otf">() },
    { pika::b::embed<"assets/font_cjk_sc.otf">() },
  }
};

} // namespace pika::embed
#endif

/**
 * Directory that contains the assets/ directory, found on first use:
 * 1. The executable's directory (build directory, or the portable install).
 * 2. The installed data directory relative to the executable, if built for the Unix install layout
 *    (PIKA_ASSETS_INSTALL_REL_DIR, e.g. "../share/pikaball_revamped").
 * If no candidate has an assets/ directory, the first one is used, so load errors show the expected path.
 */
inline const std::filesystem::path& assets_base_dir() {
  static const std::filesystem::path base_dir = [] {
    const char* exe_dir = SDL_GetBasePath();
    const std::filesystem::path exe_path = (exe_dir != nullptr) ? exe_dir : "";
    std::error_code error;  // Treat errors (e.g. no permission) as "not found"
    if (std::filesystem::exists(exe_path / "assets", error)) {
      return exe_path;
    }
#ifdef PIKA_ASSETS_INSTALL_REL_DIR
    const std::filesystem::path installed_path = (exe_path / PIKA_ASSETS_INSTALL_REL_DIR).lexically_normal();
    if (std::filesystem::exists(installed_path / "assets", error)) {
      return installed_path;
    }
#endif
    return exe_path;
  }();
  return base_dir;
}

/**
 * Full path of a resource file on disk
 * @param filename The resource filename (relative to the project root, e.g. "assets/font.ttf")
 */
inline std::string build_resource_path(const char* filename) {
  return (assets_base_dir() / filename).lexically_normal().string();
}

/**
 * Load a game resource. First try to load it from the binary embedded data.
 * If that fails, load it from disk.
 * If the resource cannot be loaded, an exception is thrown.
 *
 * NOTE: After usage, it is required to manually call SDL_CloseIO to free the memory.
 *   This is usually handled by SDL_LoadPNG(..., bool close_io) and similar functions.
 * @param filename The resource filename (relative to the project root)
 * @return A (owning) pointer to a SDL_IOStream
 */
inline SDL_IOStream* load_resource(const char* filename) {
  SDL_IOStream* resource_data = nullptr;

#ifdef PIKA_EMBED_ASSETS
  for (const auto & res : embed::resource_list) {
    if (res.filename() == filename) {
      SDL_Log("Loading embedded %s | %zu bytes", filename, res.size());
      resource_data = SDL_IOFromConstMem(res.data(), res.size());
      break;
    }
  }
#endif

  if (resource_data == nullptr) {
    const std::string resource_path = build_resource_path(filename);
    SDL_Log("Loading resource from file: %s", resource_path.c_str());
    resource_data = SDL_IOFromFile(resource_path.c_str(), "rb");
    if (resource_data == nullptr) {
      throw sdl_error(std::string("Failed to load resource '") + filename + "'");
    }
  }

  return resource_data;
}

} // namespace pika

#endif // PIKA_RESOURCES_HPP
