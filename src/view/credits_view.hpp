#ifndef PIKA_CREDITS_VIEW_HPP
#define PIKA_CREDITS_VIEW_HPP

#include <algorithm>
#include <array>
#include <vector>

#include "SDL3_ttf/SDL_ttf.h"
#include "pikaball/common.hpp"
#include "text_texture.hpp"
#include "view.hpp"

namespace pika::view {

/**
 * The credits, in a panel over the main menu (like the network menu): the copyright lines of the original game,
 * of the Revamped edition and of PIK-ACHOO.
 */
class CreditsView final : public View {

constexpr static SDL_FRect background_dst {
  .x = screen_h_width - 200,
  .y = screen_h_height - 110,
  .w = 400,
  .h = 220,
};
// Text height on screen, scaled from the rendered text (the font's line is 40 pixels high)
constexpr static float title_h {25};
constexpr static float line_h {13};
constexpr static float hint_h {11};
constexpr static float rendered_h {40};
// Space between the panel's sides and the longest lines (they are scaled down to fit)
constexpr static float margin {14};

public:
  ~CreditsView() override = default;
  CreditsView(CreditsView const&) = delete;
  CreditsView(CreditsView &&) = delete;
  CreditsView &operator=(CreditsView const&) = delete;
  CreditsView &operator=(CreditsView &&) = delete;

  explicit CreditsView(SDL_Renderer* renderer, SDL_Texture* sprite_sheet, TTF_Font* text_font) :
    View(renderer, sprite_sheet)
  {
    if (renderer_ == nullptr || text_font == nullptr) {
      return;
    }
    title_texture_ = load_text_texture(renderer_, text_font, txt::str_credits_title);
    for (const txt::Text& line : {txt::str_credits_original, txt::str_credits_revamped, txt::str_credits_pikachoo}) {
      line_textures_.push_back(load_text_texture(renderer_, text_font, line));
    }
    hint_texture_ = load_text_texture(renderer_, text_font, txt::str_net_back);
  }

  void start() override {}

  void render() const {
    if (renderer_ == nullptr || !title_texture_) {
      return;
    }
    render_black_rect(0.92f, &background_dst);

    render_centered(title_texture_.get(), background_dst.y + 20, title_h);
    float y = background_dst.y + 75;
    for (const SDL_Texture_ptr& line : line_textures_) {
      render_centered(line.get(), y, line_h);
      y += 32;
    }
    render_centered(hint_texture_.get(), background_dst.y + background_dst.h - 28, hint_h);
  }

private:
  SDL_Texture_ptr title_texture_ {nullptr, SDL_DestroyTexture};
  std::vector<SDL_Texture_ptr> line_textures_;
  SDL_Texture_ptr hint_texture_ {nullptr, SDL_DestroyTexture};

  /**
   * Draw a text centered in the panel, at a height (scaled down further if it's wider than the panel)
   * @param texture The rendered text
   * @param y Top of the text
   * @param h Height of the text on the screen
   */
  void render_centered(SDL_Texture* texture, const float y, const float h) const {
    if (texture == nullptr) {
      return;
    }
    const float max_w = background_dst.w - 2 * margin;
    const float scale = std::min(h / rendered_h, max_w / static_cast<float>(texture->w));
    const float w = static_cast<float>(texture->w) * scale;
    const SDL_FRect dst {
      .x = screen_h_width - w / 2,
      .y = y,
      .w = w,
      .h = static_cast<float>(texture->h) * scale,
    };
    SDL_RenderTexture(renderer_, texture, nullptr, &dst);
  }
};

} // namespace pika::view

#endif // PIKA_CREDITS_VIEW_HPP
