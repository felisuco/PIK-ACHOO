#ifndef PIKA_SIDE_SELECT_VIEW_HPP
#define PIKA_SIDE_SELECT_VIEW_HPP

#include <memory>
#include <string>

#include "SDL3_ttf/SDL_ttf.h"
#include "pikaball/common.hpp"
#include "options_view.hpp"
#include "text_texture.hpp"
#include "view.hpp"

namespace pika::view {

/**
 * The side of the field to play on in a single player game: a panel over the main menu, with the look of the
 * other menus (left or right; Enter plays, Esc goes back).
 */
class SideSelectView final : public View {

constexpr static SDL_FRect background_dst {
  .x = screen_h_width - 150,
  .y = screen_h_height - 70,
  .w = 300,
  .h = 140,
};
// Text height on screen (texts are rendered 40 pixels high)
constexpr static float title_h {20};
constexpr static float help_h {10};
constexpr static float rendered_h {40};

public:
  ~SideSelectView() override = default;
  SideSelectView(SideSelectView const&) = delete;
  SideSelectView(SideSelectView &&) = delete;
  SideSelectView &operator=(SideSelectView const&) = delete;
  SideSelectView &operator=(SideSelectView &&) = delete;

  explicit SideSelectView(SDL_Renderer* renderer, SDL_Texture* sprite_sheet, TTF_Font* text_font) :
    View(renderer, sprite_sheet)
  {
    if (renderer_ == nullptr || text_font == nullptr) {
      return;
    }
    title_texture_ = load_text_texture(renderer_, text_font, txt::str_side_title);
    help_texture_ = load_text_texture(renderer_, text_font, txt::str_side_help);
    side_option_ = std::make_unique<OptionItemList>(
      renderer_, text_font, txt::str_net_side, static_cast<int>(background_dst.y) + 55,
      std::initializer_list<std::string> {txt::str_net_left, txt::str_net_right});
  }

  void start() override {}

  /** @param left True if the left side is selected */
  void select_side(const bool left) {
    if (side_option_) {
      side_option_->select_opt_value(left ? 0 : 1);
    }
  }

  void render() const {
    if (renderer_ == nullptr || !title_texture_ || !side_option_) {
      return;
    }
    render_black_rect(0.92f, &background_dst);
    render_centered(title_texture_.get(), background_dst.y + 16, title_h);
    side_option_->render();
    render_centered(help_texture_.get(), background_dst.y + background_dst.h - 22, help_h);
  }

private:
  SDL_Texture_ptr title_texture_ {nullptr, SDL_DestroyTexture};
  SDL_Texture_ptr help_texture_ {nullptr, SDL_DestroyTexture};
  std::unique_ptr<OptionItemList> side_option_;

  /** Draw a text centered on the screen, at a height (narrower if it's wider than the panel) */
  void render_centered(SDL_Texture* texture, const float y, const float h) const {
    if (texture == nullptr) {
      return;
    }
    const float scale = std::min(h / rendered_h, (background_dst.w - 20) / static_cast<float>(texture->w));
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

#endif // PIKA_SIDE_SELECT_VIEW_HPP
