#ifndef PIKA_TEXT_TEXTURE_HPP
#define PIKA_TEXT_TEXTURE_HPP

#include <string>

#include "SDL3/SDL_render.h"
#include "SDL3_ttf/SDL_ttf.h"
#include "sdl_error.hpp"
#include "view.hpp"

namespace pika::view {

// Text colours
constexpr SDL_Color text_color_white {255, 255, 255, 255};
// Selected option values in the options menu (red)
constexpr SDL_Color text_color_selected {255, 0, 0, 255};
// Main menu rows, like the original messages: yellow with a red outline
constexpr SDL_Color text_color_menu {255, 255, 0, 255};
constexpr SDL_Color text_color_menu_outline {255, 0, 0, 255};
// Help line in the main menu: white with a black outline
constexpr SDL_Color text_color_hint {255, 255, 255, 255};
constexpr SDL_Color text_color_hint_outline {0, 0, 0, 255};
// "Ready?" of each round: red with a yellow outline, like the original message
constexpr SDL_Color text_color_ready {255, 0, 0, 255};
constexpr SDL_Color text_color_ready_outline {255, 255, 0, 255};
// Line above the main menu title: cyan with a dark blue outline
constexpr SDL_Color text_color_tournament {0, 255, 255, 255};
constexpr SDL_Color text_color_tournament_outline {0, 0, 140, 255};

/**
 * Render a text into a new texture. Does not throw: safe to call every frame.
 * @return The texture, or an empty pointer on failure (details in SDL_GetError())
 */
[[nodiscard]] inline View::SDL_Texture_ptr render_text_texture(
  SDL_Renderer* renderer,
  TTF_Font* text_font,
  const std::string& text,
  const SDL_Color& text_color = text_color_white)
{
  View::SDL_Texture_ptr text_texture {nullptr, SDL_DestroyTexture};
  // Load the text into a temporary surface. Blended: antialiased edges, so the big text stays smooth when it's
  // scaled to the screen (sharp at Full HD, not blocky)
  SDL_Surface* text_surface = TTF_RenderText_Blended(text_font, text.c_str(), 0, text_color);
  if (text_surface == nullptr) {
    return text_texture;
  }
  // Generate the texture
  text_texture.reset(SDL_CreateTextureFromSurface(renderer, text_surface));
  // Release the temporary surface object
  SDL_DestroySurface(text_surface);

  return text_texture;
}

/**
 * The fallback font of the text font (the Japanese and Korean characters), set by the SDL system. SDL_ttf draws the outline of
 * a font's fallback only if the fallback has it too, so render_outlined_text_texture sets it on both.
 */
inline TTF_Font* text_fallback_font {nullptr};

/**
 * Render a text with an outline (like the original menu messages: yellow letters with a red border) into a new
 * texture. Does not throw.
 * @param outline_px Width of the outline, in pixels of the rendered text (the font's pixel is size / 8)
 * @return The texture (the outline makes it 2 * outline_px bigger than the plain text), or an empty pointer on
 *         failure (details in SDL_GetError())
 */
[[nodiscard]] inline View::SDL_Texture_ptr render_outlined_text_texture(
  SDL_Renderer* renderer,
  TTF_Font* text_font,
  const std::string& text,
  const SDL_Color& fill_color,
  const SDL_Color& outline_color,
  const int outline_px)
{
  View::SDL_Texture_ptr text_texture {nullptr, SDL_DestroyTexture};
  // The outline is the text rendered with a thicker stroke, behind the plain text. The font is shared: put its
  // outline setting back afterwards.
  const int previous_outline = TTF_GetFontOutline(text_font);
  TTF_SetFontOutline(text_font, outline_px);
  if (text_fallback_font != nullptr) {
    TTF_SetFontOutline(text_fallback_font, outline_px);
  }
  SDL_Surface* back = TTF_RenderText_Blended(text_font, text.c_str(), 0, outline_color);
  TTF_SetFontOutline(text_font, previous_outline);
  if (text_fallback_font != nullptr) {
    TTF_SetFontOutline(text_fallback_font, previous_outline);
  }
  SDL_Surface* front = TTF_RenderText_Blended(text_font, text.c_str(), 0, fill_color);
  if (back != nullptr && front != nullptr) {
    SDL_Rect at {outline_px, outline_px, front->w, front->h};
    if (SDL_BlitSurface(front, nullptr, back, &at)) {
      text_texture.reset(SDL_CreateTextureFromSurface(renderer, back));
    }
  }
  SDL_DestroySurface(front);
  SDL_DestroySurface(back);
  return text_texture;
}

/**
 * Render an outlined text into a new texture, for textures created at startup.
 * @throw std::runtime_error if the text cannot be rendered
 */
[[nodiscard]] inline View::SDL_Texture_ptr load_outlined_text_texture(
  SDL_Renderer* renderer,
  TTF_Font* text_font,
  const std::string& text,
  const SDL_Color& fill_color,
  const SDL_Color& outline_color,
  const int outline_px)
{
  auto text_texture = render_outlined_text_texture(renderer, text_font, text, fill_color, outline_color, outline_px);
  if (!text_texture) {
    throw sdl_error("Failed to render text '" + text + "'");
  }
  return text_texture;
}

/**
 * Render a text into a new texture, for textures created at startup.
 * @throw std::runtime_error if the text cannot be rendered
 */
[[nodiscard]] inline View::SDL_Texture_ptr load_text_texture(
  SDL_Renderer* renderer,
  TTF_Font* text_font,
  const std::string& text,
  const SDL_Color& text_color = text_color_white)
{
  auto text_texture = render_text_texture(renderer, text_font, text, text_color);
  if (!text_texture) {
    throw sdl_error("Failed to render text '" + text + "'");
  }
  return text_texture;
}

} // namespace pika::view

#endif // PIKA_TEXT_TEXTURE_HPP
