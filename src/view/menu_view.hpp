#ifndef PIKA_MENU_VIEW_HPP
#define PIKA_MENU_VIEW_HPP

#include <algorithm>
#include <array>
#include <cstddef>
#include <string>
#include <utility>

#include "SDL3_ttf/SDL_ttf.h"
#include "pikaball/common.hpp"
#include "view.hpp"
#include "game_state.hpp"
#include "sprites.hpp"
#include "text_texture.hpp"

namespace pika::view {

class MenuView final : public View {
public:
  // Number of frames at the start to block the input
  constexpr static unsigned int start_frames = 71;
  // Number of frames for the final fade out effect
  constexpr static unsigned int fade_out_frames = 30;

  ~MenuView() override = default;
  MenuView(MenuView const&) = delete;
  MenuView(MenuView &&) = delete;
  MenuView &operator=(MenuView const&) = delete;
  MenuView &operator=(MenuView &&) = delete;

  /**
   * @param side_hint Line shown under the rows while "1 Jugador" is selected: which key picks each side
   */
  explicit MenuView(SDL_Renderer* renderer, SDL_Texture* sprite_sheet, TTF_Font* text_font,
                    const std::string& side_hint, SDL_Texture* lemon_tile = nullptr) :
    View(renderer, sprite_sheet),
    lemon_tile_(lemon_tile)
  {
    if (renderer_ == nullptr || text_font == nullptr) {
      return;
    }
    // The game mode rows are text, in the style of the original messages (yellow, red outline)
    const std::array labels {txt::str_menu_1p, txt::str_menu_2p, txt::str_menu_network, txt::str_menu_config, txt::str_menu_credits,
                            txt::str_menu_exit};
    for (std::size_t row = 0; row < labels.size(); ++row) {
      row_textures_[row] = load_outlined_text_texture(
        renderer_, text_font, labels[row], text_color_menu, text_color_menu_outline, row_outline_px);
    }
    title_top_ = load_outlined_text_texture(
      renderer_, text_font, txt::str_title_top, text_color_menu, text_color_menu_outline, row_outline_px);
    title_bottom_ = load_outlined_text_texture(
      renderer_, text_font, txt::str_title_bottom, text_color_menu, text_color_menu_outline, row_outline_px);
    tournament_top_ = load_outlined_text_texture(renderer_, text_font, txt::str_tournament_top,
      text_color_tournament, text_color_tournament_outline, row_outline_px);
    tournament_bottom_ = load_outlined_text_texture(renderer_, text_font, txt::str_tournament_bottom,
      text_color_tournament, text_color_tournament_outline, row_outline_px);
    text_font_ = text_font;
    set_side_hint(side_hint);
  }

  /** Change the line shown under the rows while "1 Jugador" is selected (after the keys change) */
  void set_side_hint(const std::string& side_hint) {
    side_hint_.reset();
    if (!side_hint.empty() && renderer_ != nullptr && text_font_ != nullptr) {
      side_hint_ = render_outlined_text_texture(
        renderer_, text_font_, side_hint, text_color_hint, text_color_hint_outline, row_outline_px);
    }
  }

  /**
   * Start the view
   * Set the frame counter to zero and the player selection to 1P.
   */
  void start() override {
    state_ = MenuState::Menu;
    black_fade_alpha_ = 0.0;
    // TODO: Warning: This may be different from game
    selection_ = MenuPlayerSelection::SinglePlayer;
    background_offset_ = 0;
    pika_background_alpha_ = 0.0;
    selection_size_ = 2;
    if (!background_texture_) {
      preload_background();
    }
  }

  /**
   * Render the new frame
   * @param frame_counter The current frame counter (used for animations)
   */
  void render(const unsigned int frame_counter) {
    if (renderer_ == nullptr || sprite_sheet_ == nullptr) {
      return;
    }

    // Fill the background black
    SDL_SetRenderDrawColor(renderer_, 0x00, 0x00, 0x00, 0xFF);
    SDL_RenderClear(renderer_);

    // Render the background and messages
    render_background(frame_counter);
    render_fight_msg(frame_counter);
    render_title_msgs(frame_counter);
    render_player_selection_msg(frame_counter);

    if (state_ == MenuState::FadeOut) {
      fade_out(1.0f / fade_out_frames);
    }
  }

  /**
   * Change the selected game mode.
   * Reset the selection size after the change to do the resize animation
   * @param selection the new selected game mode
   */
  void change_selection(const MenuPlayerSelection selection) {
    selection_size_ = 2;
    selection_ = selection;
  }

  /**
   * Change the menu state (Menu / FadeOut)
   * @param state The new menu state
   */
  void set_state(const MenuState state) {
    state_ = state;
  }

private:
  MenuState state_ {MenuState::Menu};
  MenuPlayerSelection selection_ {MenuPlayerSelection::SinglePlayer};
  // Background with the repeating sitting pikachus
  SDL_Texture_ptr background_texture_{nullptr, SDL_DestroyTexture};
  // The title (two lines) and the line above it (two lines)
  SDL_Texture_ptr title_top_ {nullptr, SDL_DestroyTexture};
  SDL_Texture_ptr title_bottom_ {nullptr, SDL_DestroyTexture};
  SDL_Texture_ptr tournament_top_ {nullptr, SDL_DestroyTexture};
  SDL_Texture_ptr tournament_bottom_ {nullptr, SDL_DestroyTexture};
  TTF_Font* text_font_ {nullptr};
  // Lemon tile of the background (not owned; null: only pikachus)
  SDL_Texture* lemon_tile_ {nullptr};
  // Which key picks each side in single player (empty if no key is bound)
  SDL_Texture_ptr side_hint_ {nullptr, SDL_DestroyTexture};
  // The game mode rows (text), one per MenuPlayerSelection
  constexpr static std::size_t row_count {std::to_underlying(MenuPlayerSelection::Exit) + 1};
  // Outline of the rows' text, in rendered pixels: about one pixel of the font (text_font_size / 8)
  constexpr static int row_outline_px {6};
  std::array<SDL_Texture_ptr, row_count> row_textures_ {
    SDL_Texture_ptr{nullptr, SDL_DestroyTexture}, SDL_Texture_ptr{nullptr, SDL_DestroyTexture},
    SDL_Texture_ptr{nullptr, SDL_DestroyTexture}, SDL_Texture_ptr{nullptr, SDL_DestroyTexture},
    SDL_Texture_ptr{nullptr, SDL_DestroyTexture}, SDL_Texture_ptr{nullptr, SDL_DestroyTexture}};
  // Offset for the sitting pikachu background sprites
  int background_offset_ {0};
  float pika_background_alpha_ {0.0};
  unsigned int selection_size_ {2};

  /**** Private methods ****/

  /**
   * Render the background: Sitting pikachu moving diagonally.
   * @param frame_counter The current frame counter (used for animations)
   */
  void render_background(const unsigned int frame_counter) {
    constexpr int sprite_width = static_cast<int>(sprite::sitting_pikachu.w);
    background_offset_ = (background_offset_ + 2) % sprite_width;

    const SDL_FRect src_rect {
      .x = static_cast<float>(background_offset_),
      .y = static_cast<float>(background_offset_),
      .w = screen_width,
      .h = screen_height,
    };

    // Handle background alpha based on frame counter
    if (frame_counter >= start_frames) {
      pika_background_alpha_ = 1.0;
    }
    else if (frame_counter > 30) {
      pika_background_alpha_ = std::min(1.0f, pika_background_alpha_ + 0.04f);
    }
    SDL_SetTextureAlphaModFloat(background_texture_.get(), pika_background_alpha_);

    SDL_RenderTexture(
      renderer_, background_texture_.get(), &src_rect, nullptr);
  }

  /**
   * Render the "fight!" / "MLP powah!" sprite
   * @param frame_counter The current frame counter (used for animations)
   */
  void render_fight_msg(const unsigned int frame_counter) const {
    static constexpr std::array fight_msg_sizes = {20, 22, 25, 27, 30, 27, 25, 22, 20};
    constexpr int sprite_width = static_cast<int>(sprite::msg_fight.w);
    constexpr int sprite_height = static_cast<int>(sprite::msg_fight.h);

    // The sprite grows for the first 30 frames, then it resizes based on the frame counter
    const int size = frame_counter < 30 ? static_cast<int>(frame_counter)
                                        : fight_msg_sizes[(frame_counter + 1) % 9];
    const int h_width = size * sprite_width / 30 / 2;
    const int h_height = size * sprite_height / 30 / 2;
    const SDL_FRect dst_rect {
      .x = static_cast<float>(100 - h_width),
      .y = static_cast<float>(70 - h_height),
      .w = static_cast<float>(h_width * 2),
      .h = static_cast<float>(h_height * 2),
    };
    SDL_RenderTexture(
      renderer_, sprite_sheet_, &sprite::msg_fight, &dst_rect);
  }

  /**
   * Render the title (PIK-ACHOO Volley) and the line above it
   * @param frame_counter The current frame counter (used for animations)
   */
  void render_title_msgs(const unsigned int frame_counter) const {
    if (frame_counter < 30) {
      return;
    }
    // The title takes the place of the original title picture (276x79), with its animation: it comes in from the
    // right, then squeezes and stretches back
    constexpr float title_w = 276;
    constexpr float title_h = 79;
    SDL_FRect title_dst {.x = 140, .y = 80, .w = title_w, .h = title_h};
    if (frame_counter <= 44) {
      title_dst.x += static_cast<float>(195 - 15 * (static_cast<int>(frame_counter) - 30));
    }
    else if (frame_counter <= 55) {
      title_dst.w = static_cast<float>(200 - 15 * (static_cast<int>(frame_counter) - 44));
    }
    else if (frame_counter <= start_frames) {  // <= 71
      title_dst.w = static_cast<float>(40 + 15 * (static_cast<int>(frame_counter) - 55));
    }
    render_line_in(title_top_.get(), title_dst, title_w, title_h, 0, 44);
    render_line_in(title_bottom_.get(), title_dst, title_w, title_h, 44, 35);

    // The line above the title, once the title is in place
    if (frame_counter > start_frames) {
      constexpr SDL_FRect tournament_dst {.x = 170, .y = 40, .w = 200, .h = 32};
      render_line_in(tournament_top_.get(), tournament_dst, tournament_dst.w, tournament_dst.h, 0, 16);
      render_line_in(tournament_bottom_.get(), tournament_dst, tournament_dst.w, tournament_dst.h, 16, 16);
    }
  }

  /**
   * Draw a line of text, centered, in a block of lines that is drawn stretched into a rectangle
   * @param texture The rendered line
   * @param dst Where the block is drawn (it may be squeezed: the line is squeezed as well)
   * @param block_w Width of the block, unscaled
   * @param block_h Height of the block, unscaled
   * @param y Top of the line in the block, unscaled
   * @param h Height of the line, unscaled (narrowed if it would be wider than the block)
   */
  void render_line_in(SDL_Texture* texture, const SDL_FRect& dst, const float block_w, const float block_h,
                      const float y, const float h) const {
    if (texture == nullptr) {
      return;
    }
    const float w = std::min(block_w, static_cast<float>(texture->w) * h / static_cast<float>(texture->h));
    const float scale_x = dst.w / block_w;
    const float scale_y = dst.h / block_h;
    const SDL_FRect line_dst {
      .x = dst.x + (block_w - w) / 2 * scale_x,
      .y = dst.y + y * scale_y,
      .w = w * scale_x,
      .h = h * scale_y,
    };
    SDL_RenderTexture(renderer_, texture, nullptr, &line_dst);
  }


  /**
   * Render the game mode messages (1P / 2P / network), the selected one bigger
   * @param frame_counter The current frame counter (used for animations)
   */
  void render_player_selection_msg(const unsigned int frame_counter) {
    if (frame_counter < start_frames) {
      return;
    }
    // Rows are placed by their centre. They fit below the title, also with the selected one at its biggest.
    constexpr float first_row_center_y = 176;
    constexpr float row_space = 20;
    // Scale of the rendered text: capitals 13 pixels high (the font's are 28 at text_font_size)
    constexpr float text_scale = 13.0f / 28.0f;

    if (selection_size_ < 10) {
      selection_size_++;
    }

    for (std::size_t row = 0; row < row_count; ++row) {
      SDL_Texture* texture = row_textures_[row].get();
      if (texture == nullptr) {
        continue;
      }
      float h = static_cast<float>(texture->h) * text_scale;
      float w = static_cast<float>(texture->w) * text_scale;
      // The selected row grows (up to 20 pixels higher), keeping its proportions
      if (row == static_cast<std::size_t>(std::to_underlying(selection_))) {
        const float grown_h = h + 2.0f * static_cast<float>(selection_size_);
        w *= grown_h / h;
        h = grown_h;
      }
      const SDL_FRect dst {
        .x = screen_h_width - w / 2,
        .y = first_row_center_y + static_cast<float>(row) * row_space - h / 2,
        .w = w,
        .h = h,
      };
      SDL_RenderTexture(renderer_, texture, nullptr, &dst);
    }

    // In single player, the side is the one of the key that confirms: say which keys those are
    if (selection_ == MenuPlayerSelection::SinglePlayer && side_hint_) {
      constexpr float hint_h = 11;
      constexpr float max_w = screen_width - 16;
      const float scale = std::min(hint_h / static_cast<float>(side_hint_->h),
                                   max_w / static_cast<float>(side_hint_->w));
      const float w = static_cast<float>(side_hint_->w) * scale;
      const SDL_FRect dst {
        .x = screen_h_width - w / 2,
        .y = screen_height - 16,
        .w = w,
        .h = static_cast<float>(side_hint_->h) * scale,
      };
      SDL_RenderTexture(renderer_, side_hint_.get(), nullptr, &dst);
    }
  }

  /**
   * Preload the sitting pikachu background.
   * Build a new texture stitching / tiling the sprite
   */
  void preload_background() {
    if (sprite_sheet_ == nullptr || renderer_ == nullptr) {
      return;
    }

    // Compute the number of sprite rows and cols with some extra size to allow movement
    constexpr int sprite_width = static_cast<int>(sprite::sitting_pikachu.w);
    constexpr int sprite_height = static_cast<int>(sprite::sitting_pikachu.h);
    constexpr int num_cols = screen_width / sprite_width + 2;
    constexpr int num_rows = screen_height / sprite_height + 2;

    // Create a target texture to render all the background elements to
    background_texture_.reset(SDL_CreateTexture(
      renderer_,
      SDL_PIXELFORMAT_ARGB8888,
      SDL_TEXTUREACCESS_TARGET,
      num_cols * sprite_width,
      num_rows * sprite_height
    ));
    // Set the texture scaling mode to nearest interpolation
    SDL_SetTextureScaleMode(background_texture_.get(), SDL_SCALEMODE_NEAREST);

    // Focus the renderer on the target texture
    SDL_SetRenderTarget(renderer_, background_texture_.get());

    // Fill the background green
    SDL_SetRenderDrawColor(renderer_, 0x00, 0xFF, 0x00, 0xFF);
    SDL_RenderClear(renderer_);

    // Build the sitting pikachu green background
    SDL_FRect f_dst;
    SDL_Rect dst = {
      // Preset width and height with pikachu sprite size
      .w = sprite_width,
      .h = sprite_height,
    };
    for (int i = 0; i < num_cols; i++) {
      for (int j = 0; j < num_rows; j++) {
        // Set position and render texture
        dst.x = i * sprite_width;
        dst.y = j * sprite_height;
        SDL_RectToFRect(&dst, &f_dst);
        // A checkerboard of pikachus and lemons. Moving one tile diagonally keeps it the same, so the scroll
        // (diagonal, wrapping every tile) has no jumps.
        if (lemon_tile_ != nullptr && (i + j) % 2 == 1) {
          SDL_RenderTexture(renderer_, lemon_tile_, nullptr, &f_dst);
        } else {
          SDL_RenderTexture(
            renderer_, sprite_sheet_, &sprite::sitting_pikachu, &f_dst);
        }
      }
    }

    // Set the render target back to the main window
    SDL_SetRenderTarget(renderer_, nullptr);
  }
};

} // namespace pika::view


#endif // PIKA_MENU_VIEW_HPP
