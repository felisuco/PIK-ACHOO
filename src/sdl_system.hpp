#ifndef PIKA_WINDOW_HPP
#define PIKA_WINDOW_HPP

#include <cstddef>
#include <vector>
#include <memory>
#include "view/background_effects.hpp"
#include "SDL3/SDL.h"
#include "SDL3_ttf/SDL_ttf.h"
#include "pika_sound.hpp"

namespace pika {

/**
 * A class to handle SDL resources (Window, Renderer, Audio, etc.)
 * Owns and manages the SDL objects.
 * It is responsible for calling SDL_Init and SDL_Quit.
 */
class SDLSystem {
public:
  using SDL_Window_ptr = std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)>;
  using SDL_Renderer_ptr = std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)>;
  using SDL_Texture_ptr = std::unique_ptr<SDL_Texture, decltype(&SDL_DestroyTexture)>;
  using TTF_Font_ptr = std::unique_ptr<TTF_Font, decltype(&TTF_CloseFont)>;

  SDLSystem();
  ~SDLSystem();
  SDLSystem(SDLSystem const&) = delete;
  SDLSystem(SDLSystem &&) = delete;
  SDLSystem &operator=(SDLSystem const&) = delete;
  SDLSystem &operator=(SDLSystem &&) = delete;

  /** @return a non-owning pointer to the window */
  [[nodiscard]] SDL_Window* get_window() const { return window_.get(); }

  /** Get a non-owning pointer to the renderer
   * @return a non-owning pointer to the SDL renderer for this window
   */
  [[nodiscard]] SDL_Renderer* get_renderer() const { return renderer_.get(); }

  /** Get a non-owning pointer to the sound system
   * @return a non-owning pointer to the sound system to play sounds
   */
  [[nodiscard]] PikaSound* get_sound() const { return sound_.get(); }

  /** Get a non-owning pointer to the TTF font for rendering text
   * @return a non-owning pointer to the TTF text font
   */
  [[nodiscard]] TTF_Font* get_font() const { return text_font_.get(); }

  /** Get a non-owning pointer to the sprite sheet texture
   * @return a non-owning pointer to the SDL texture with the sprite sheet
   */
  [[nodiscard]] SDL_Texture* get_sprite_sheet() const { return sprite_sheet_.get(); }
  [[nodiscard]] SDL_Texture* get_justgames_logo() const { return justgames_logo_.get(); }
  /**
   * Choose which fallback font draws the characters that the Japanese and the Chinese texts share (the same
   * characters have different shapes in each language)
   * @param chinese True to use the Chinese font first (for the Chinese texts), false for the Japanese one
   */
  void set_chinese_font_first(bool chinese);
  [[nodiscard]] SDL_Texture* get_ctm_logo() const { return ctm_logo_.get(); }

  /**
   * @return The backgrounds of the matches (whole images for the field, 432x304 or bigger with that shape): the
   *         game's (classic, karaoke, LAN party), then the player's. It may be empty.
   */
  [[nodiscard]] std::vector<view::Background> get_backgrounds() const;
  /** @return The sprites of the background effects (null if they couldn't be loaded) */
  [[nodiscard]] SDL_Texture* get_effects_sheet() const { return effects_sheet_.get(); }
  /**
   * @param skin An index of pika::skins
   * @return The player sprites in that skin's colors (the part of the sprite sheet from sprite::skin_region), or
   *         null if they couldn't be made: then the players are drawn from the sprite sheet
   */
  [[nodiscard]] SDL_Texture* get_skin_texture(const std::size_t skin) const {
    return skin < skin_textures_.size() ? skin_textures_[skin].get() : nullptr;
  }
  [[nodiscard]] SDL_Texture* get_lemon_tile() const { return lemon_tile_.get(); }

  /**
   * Switch between a window and fullscreen (at the desktop resolution). The mouse pointer is hidden in fullscreen.
   * Failures are only logged: the game keeps its current mode.
   */
  void set_fullscreen(bool fullscreen);
  /** @return True if the window is fullscreen */
  [[nodiscard]] bool is_fullscreen() const;

private:
  SDL_Window_ptr window_ {nullptr, SDL_DestroyWindow};
  SDL_Renderer_ptr renderer_ {nullptr, SDL_DestroyRenderer};
  std::unique_ptr<PikaSound> sound_ {nullptr};
  TTF_Font_ptr text_font_ {nullptr, TTF_CloseFont};
  // Fallback of text_font_ for the Japanese and Korean characters. Closed after it.
  TTF_Font_ptr text_font_cjk_ {nullptr, TTF_CloseFont};
  TTF_Font_ptr text_font_cjk_sc_ {nullptr, TTF_CloseFont};

  // Objects
  SDL_Texture_ptr sprite_sheet_ {nullptr, SDL_DestroyTexture};
  // A big picture, drawn smaller: scaled smoothly (not by nearest pixel like the sprites)
  SDL_Texture_ptr justgames_logo_ {nullptr, SDL_DestroyTexture};
  SDL_Texture_ptr ctm_logo_ {nullptr, SDL_DestroyTexture};
  std::vector<SDL_Texture_ptr> skin_textures_;
  // The game's backgrounds and their light layers, with their effects; the player's (from the backgrounds folder)
  std::vector<SDL_Texture_ptr> background_textures_;
  std::vector<view::Background> game_backgrounds_;
  std::vector<SDL_Texture_ptr> player_backgrounds_;
  SDL_Texture_ptr effects_sheet_ {nullptr, SDL_DestroyTexture};

  /**
   * Load the backgrounds: the classic one, and every PNG image in the "backgrounds" folder of the preferences
   * directory (next to controls.ini). The folder is made if it isn't there, for the player to find it.
   */
  void load_backgrounds();

  /** Make the skin textures from the sprite sheet (a warning, and none of them, if it fails) */
  void make_skin_textures(SDL_Surface* sprites_surface);
  SDL_Texture_ptr lemon_tile_ {nullptr, SDL_DestroyTexture};

  /**
   * Create everything after SDL_Init (must be called after SDL_Init).
   * Throws on failure.
   */
  void init();

  /** Load a new sprite sheet from disk and create a texture */
  void load_sprite_sheet();

  /** Release all resources in reverse creation order, then quit SDL_ttf and SDL. */
  void shutdown() noexcept;
};

} // namespace pika

#endif //PIKA_WINDOW_HPP
