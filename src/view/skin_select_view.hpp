#ifndef PIKA_SKIN_SELECT_VIEW_HPP
#define PIKA_SKIN_SELECT_VIEW_HPP

#include <algorithm>
#include <array>
#include <cstddef>

#include "SDL3_ttf/SDL_ttf.h"
#include "pikaball/common.hpp"
#include "pikaball/skins.hpp"
#include "sprites.hpp"
#include "text_texture.hpp"
#include "view.hpp"

namespace pika::view {

/**
 * The choice of the players' look (skin), after the game mode: a panel over the main menu, with the look of the
 * other menus. One column for each side, with its Pikachu (moving, in the chosen skin), the skin's name, and
 * whether the player is ready. The computer's column says CPU.
 */
class SkinSelectView final : public View {

constexpr static SDL_FRect background_dst {
  .x = screen_h_width - 190,
  .y = screen_h_height - 125,
  .w = 380,
  .h = 250,
};
// Middle of each column
constexpr static std::array<float, 2> column_x {screen_h_width - 95, screen_h_width + 95};
// Text height on screen (texts are rendered 40 pixels high)
constexpr static float title_h {20};
constexpr static float name_h {14};
constexpr static float status_h {12};
constexpr static float help_h {9};
constexpr static float rendered_h {40};
// The Pikachus, bigger than in the game
constexpr static float preview_scale {1.5f};

public:
  ~SkinSelectView() override = default;
  SkinSelectView(SkinSelectView const&) = delete;
  SkinSelectView(SkinSelectView &&) = delete;
  SkinSelectView &operator=(SkinSelectView const&) = delete;
  SkinSelectView &operator=(SkinSelectView &&) = delete;

  explicit SkinSelectView(SDL_Renderer* renderer, SDL_Texture* sprite_sheet, TTF_Font* text_font) :
    View(renderer, sprite_sheet)
  {
    if (renderer_ == nullptr || text_font == nullptr) {
      return;
    }
    title_texture_ = load_text_texture(renderer_, text_font, txt::str_skin_title);
    help_texture_ = load_text_texture(renderer_, text_font, txt::str_skin_help);
    ready_texture_ = load_outlined_text_texture(
      renderer_, text_font, txt::str_skin_ready, text_color_menu, text_color_menu_outline, 6);
    cpu_texture_ = load_text_texture(renderer_, text_font, txt::str_skin_cpu, text_color_tournament);
    left_arrow_texture_ = load_text_texture(renderer_, text_font, "<", text_color_selected);
    right_arrow_texture_ = load_text_texture(renderer_, text_font, ">", text_color_selected);
    for (std::size_t skin = 0; skin < skin_count; ++skin) {
      name_textures_[skin] = load_text_texture(renderer_, text_font, skins[skin].name);
    }
  }

  void start() override {}

  /**
   * Set what the menu shows
   * @param skin The skin of each side (indexes of pika::skins)
   * @param ready Whether each side has chosen
   * @param cpu Whether each side is the computer's
   * @param skin_textures The player sprites of each side's skin (see SDLSystem::get_skin_texture), or null
   */
  void set_state(const std::array<std::size_t, 2>& skin, const std::array<bool, 2>& ready,
                 const std::array<bool, 2>& cpu, const std::array<SDL_Texture*, 2>& skin_textures) {
    skin_ = skin;
    ready_ = ready;
    cpu_ = cpu;
    skin_textures_ = skin_textures;
  }

  /** @param frame A counter of frames, to move the Pikachus */
  void render(const unsigned int frame) const {
    if (renderer_ == nullptr || !title_texture_) {
      return;
    }
    render_black_rect(0.92f, &background_dst);
    render_centered(title_texture_.get(), screen_h_width, background_dst.y + 14, title_h);

    for (std::size_t side = 0; side < 2; ++side) {
      const float x = column_x[side];
      render_pikachu(side, frame, x, background_dst.y + 50);
      const float name_y = background_dst.y + 160;
      const SDL_FRect name = render_centered(name_textures_[skin_[side]].get(), x, name_y, name_h);
      // The arrows while the player chooses
      if (!ready_[side]) {
        render_centered(left_arrow_texture_.get(), name.x - 12, name_y, name_h);
        render_centered(right_arrow_texture_.get(), name.x + name.w + 12, name_y, name_h);
      }
      if (cpu_[side]) {
        render_centered(cpu_texture_.get(), x, background_dst.y + 184, status_h);
      } else if (ready_[side]) {
        render_centered(ready_texture_.get(), x, background_dst.y + 182, status_h + 4);
      }
    }
    render_centered(help_texture_.get(), screen_h_width, background_dst.y + background_dst.h - 22, help_h);
  }

private:
  SDL_Texture_ptr title_texture_ {nullptr, SDL_DestroyTexture};
  SDL_Texture_ptr help_texture_ {nullptr, SDL_DestroyTexture};
  SDL_Texture_ptr ready_texture_ {nullptr, SDL_DestroyTexture};
  SDL_Texture_ptr cpu_texture_ {nullptr, SDL_DestroyTexture};
  SDL_Texture_ptr left_arrow_texture_ {nullptr, SDL_DestroyTexture};
  SDL_Texture_ptr right_arrow_texture_ {nullptr, SDL_DestroyTexture};
  std::array<SDL_Texture_ptr, skin_count> name_textures_ {make_textures(std::make_index_sequence<skin_count> {})};
  std::array<std::size_t, 2> skin_ {};
  std::array<bool, 2> ready_ {};
  std::array<bool, 2> cpu_ {};
  std::array<SDL_Texture*, 2> skin_textures_ {};

  template <std::size_t... I>
  static std::array<SDL_Texture_ptr, sizeof...(I)> make_textures(std::index_sequence<I...>) {
    return {((void)I, SDL_Texture_ptr {nullptr, SDL_DestroyTexture})...};
  }

  /** A side's Pikachu, standing (like at the start of a point) and facing the net */
  void render_pikachu(const std::size_t side, const unsigned int frame, const float center_x, const float y) const {
    SDL_FRect src = sprite::pikachu_normal_animation[(frame / 3) % sprite::pikachu_normal_animation.size()];
    SDL_Texture* texture = sprite_sheet_;
    if (skin_textures_[side] != nullptr) {
      texture = skin_textures_[side];
      src.x -= sprite::skin_region.x;
      src.y -= sprite::skin_region.y;
    }
    if (texture == nullptr) {
      return;
    }
    const SDL_FRect dst {
      .x = center_x - src.w * preview_scale / 2,
      .y = y,
      .w = src.w * preview_scale,
      .h = src.h * preview_scale,
    };
    SDL_RenderTextureRotated(renderer_, texture, &src, &dst, 0.0, nullptr,
                             side == 0 ? SDL_FLIP_NONE : SDL_FLIP_HORIZONTAL);
  }

  /**
   * Draw a text centered at x, at a height (narrower if it's wider than a column)
   * @return Where it was drawn
   */
  SDL_FRect render_centered(SDL_Texture* texture, const float x, const float y, const float h) const {
    if (texture == nullptr) {
      return {};
    }
    const float scale = std::min(h / rendered_h, (background_dst.w - 20) / static_cast<float>(texture->w));
    const float w = static_cast<float>(texture->w) * scale;
    const SDL_FRect dst {
      .x = x - w / 2,
      .y = y,
      .w = w,
      .h = static_cast<float>(texture->h) * scale,
    };
    SDL_RenderTexture(renderer_, texture, nullptr, &dst);
    return dst;
  }
};

} // namespace pika::view

#endif // PIKA_SKIN_SELECT_VIEW_HPP
