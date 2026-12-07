#ifndef PIKA_CONTROLS_VIEW_HPP
#define PIKA_CONTROLS_VIEW_HPP

#include <algorithm>
#include <array>
#include <cstddef>
#include <string>

#include "SDL3_ttf/SDL_ttf.h"
#include "pikaball/common.hpp"
#include "sprites.hpp"
#include "text_texture.hpp"
#include "view.hpp"

namespace pika::view {

/**
 * The controls menu, opened from the options menu, with its look: the keyboard keys of each player.
 * Rows: the player (left or right), their six actions with the key of each one, and the reset of all the keys.
 */
class ControlsView final : public View {
public:
  // Rows of the menu
  constexpr static std::size_t player_row {0};
  constexpr static std::size_t first_action_row {1};
  constexpr static std::size_t action_count {6};
  constexpr static std::size_t reset_row {first_action_row + action_count};
  constexpr static std::size_t row_count {reset_row + 1};

private:
  constexpr static SDL_FRect background_dst {
    .x = screen_h_width - 150,
    .y = screen_h_height - 145,
    .w = 300,
    .h = 290,
  };
  // Text height on screen (texts are rendered 40 pixels high)
  constexpr static float title_h {25};
  constexpr static float row_h {15};
  constexpr static float help_h {10};
  constexpr static float rendered_h {40};
  // Rows: names on the left (after the pokeball), values on the right
  constexpr static float name_x {background_dst.x + 40};
  constexpr static float value_right {background_dst.x + background_dst.w - 20};
  constexpr static float value_max_w {130};

  /** @return Top of a row */
  constexpr static float row_y(const std::size_t row) {
    if (row == player_row) {
      return background_dst.y + 62;
    }
    if (row == reset_row) {
      return background_dst.y + 246;
    }
    return background_dst.y + 92 + 25 * static_cast<float>(row - first_action_row);
  }

public:
  ~ControlsView() override = default;
  ControlsView(ControlsView const&) = delete;
  ControlsView(ControlsView &&) = delete;
  ControlsView &operator=(ControlsView const&) = delete;
  ControlsView &operator=(ControlsView &&) = delete;

  explicit ControlsView(SDL_Renderer* renderer, SDL_Texture* sprite_sheet, TTF_Font* text_font) :
    View(renderer, sprite_sheet),
    text_font_(text_font)
  {
    if (renderer_ == nullptr || text_font_ == nullptr) {
      return;
    }
    title_texture_ = load_text_texture(renderer_, text_font_, txt::str_ctl_title);
    const std::array<const char*, row_count> names {
      txt::str_ctl_player, txt::str_ctl_left, txt::str_ctl_right, txt::str_ctl_up, txt::str_ctl_down,
      txt::str_ctl_hit, txt::str_ctl_hit_alt, txt::str_ctl_reset};
    for (std::size_t row = 0; row < row_count; ++row) {
      name_textures_[row] = load_text_texture(renderer_, text_font_, names[row]);
    }
    help_texture_ = load_text_texture(renderer_, text_font_, txt::str_ctl_help);
    help_capture_texture_ = load_text_texture(renderer_, text_font_, txt::str_ctl_help_capture);
  }

  void start() override {}

  /**
   * Set what the menu shows
   * @param selected The selected row
   * @param left_player True if the keys shown are the left player's
   * @param key_names The names of the keys of the player's actions, in the order of the rows
   * @param capturing True while waiting for the new key of the selected action
   */
  void set_state(const std::size_t selected, const bool left_player,
                 const std::array<std::string, action_count>& key_names, const bool capturing) {
    selected_ = selected;
    capturing_ = capturing;
    set_value(player_row, left_player ? txt::str_ctl_left_player : txt::str_ctl_right_player);
    for (std::size_t action = 0; action < action_count; ++action) {
      const std::size_t row = first_action_row + action;
      set_value(row, capturing && row == selected ? std::string(txt::str_ctl_press_key) : key_names[action]);
    }
  }

  void render() const {
    if (renderer_ == nullptr || sprite_sheet_ == nullptr || !title_texture_) {
      return;
    }
    render_black_rect(0.92f, &background_dst);

    // Title, like the options menu's
    const float title_w = static_cast<float>(title_texture_->w) * title_h / rendered_h;
    const SDL_FRect title_dst {
      .x = screen_h_width - title_w / 2,
      .y = background_dst.y + 20,
      .w = title_w,
      .h = title_h,
    };
    SDL_RenderTexture(renderer_, title_texture_.get(), nullptr, &title_dst);

    for (std::size_t row = 0; row < row_count; ++row) {
      const float y = row_y(row);
      render_scaled(name_textures_[row].get(), name_x, y, row_h, false);
      // The selected row's value is red, like the chosen values of the options menu
      const bool selected = row == selected_;
      render_scaled((selected ? value_selected_textures_ : value_textures_)[row].get(), value_right, y, row_h, true);
    }

    // Pokeball at the selected row
    constexpr float ball_size = 18;
    const SDL_FRect ball_dst {
      .x = background_dst.x + 14,
      .y = row_y(selected_) - 2,
      .w = ball_size,
      .h = ball_size,
    };
    SDL_RenderTexture(renderer_, sprite_sheet_, &sprite::ball_0, &ball_dst);

    // What the keys do now
    SDL_Texture* help = capturing_ ? help_capture_texture_.get() : help_texture_.get();
    if (help != nullptr) {
      const float help_w = static_cast<float>(help->w) * help_h / rendered_h;
      render_scaled(help, screen_h_width - help_w / 2, background_dst.y + background_dst.h - 20, help_h, false);
    }
  }

private:
  TTF_Font* text_font_ {nullptr};
  SDL_Texture_ptr title_texture_ {nullptr, SDL_DestroyTexture};
  std::array<SDL_Texture_ptr, row_count> name_textures_ {make_textures()};
  // The value of each row (the reset row has none), in white and in red, and the text they were rendered from
  std::array<SDL_Texture_ptr, row_count> value_textures_ {make_textures()};
  std::array<SDL_Texture_ptr, row_count> value_selected_textures_ {make_textures()};
  std::array<std::string, row_count> values_ {};
  SDL_Texture_ptr help_texture_ {nullptr, SDL_DestroyTexture};
  SDL_Texture_ptr help_capture_texture_ {nullptr, SDL_DestroyTexture};
  std::size_t selected_ {player_row};
  bool capturing_ {false};

  static std::array<SDL_Texture_ptr, row_count> make_textures() {
    return {
      SDL_Texture_ptr{nullptr, SDL_DestroyTexture}, SDL_Texture_ptr{nullptr, SDL_DestroyTexture},
      SDL_Texture_ptr{nullptr, SDL_DestroyTexture}, SDL_Texture_ptr{nullptr, SDL_DestroyTexture},
      SDL_Texture_ptr{nullptr, SDL_DestroyTexture}, SDL_Texture_ptr{nullptr, SDL_DestroyTexture},
      SDL_Texture_ptr{nullptr, SDL_DestroyTexture}, SDL_Texture_ptr{nullptr, SDL_DestroyTexture}};
  }

  /** Render the value of a row again, only if its text changed */
  void set_value(const std::size_t row, const std::string& value) {
    if (value == values_[row] || renderer_ == nullptr) {
      return;
    }
    values_[row] = value;
    value_textures_[row] = render_text_texture(renderer_, text_font_, value);
    value_selected_textures_[row] = render_text_texture(renderer_, text_font_, value, text_color_selected);
  }

  /**
   * Draw a text at a height (narrowed if it's wider than a value can be)
   * @param x Left side of the text, or its right side if right_aligned
   */
  void render_scaled(SDL_Texture* texture, const float x, const float y, const float h,
                     const bool right_aligned) const {
    if (texture == nullptr) {
      return;
    }
    float w = static_cast<float>(texture->w) * h / rendered_h;
    if (right_aligned) {
      w = std::min(w, value_max_w);
    }
    const SDL_FRect dst {
      .x = right_aligned ? x - w : x,
      .y = y,
      .w = w,
      .h = h,
    };
    SDL_RenderTexture(renderer_, texture, nullptr, &dst);
  }
};

} // namespace pika::view

#endif // PIKA_CONTROLS_VIEW_HPP
