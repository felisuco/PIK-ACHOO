#ifndef PIKA_VOLLEY_VIEW_HPP
#define PIKA_VOLLEY_VIEW_HPP

#include <algorithm>
#include <utility>

#include "SDL3_ttf/SDL_ttf.h"
#include "pikaball/common.hpp"
#include "text_texture.hpp"
#include "view.hpp"
#include "cloud.hpp"
#include "wave.hpp"
#include "ball_view.hpp"
#include "background_effects.hpp"
#include "player_view.hpp"
#include "pikaball/match.hpp"

namespace pika::view {

/**
 * Draws a volley game. It keeps no game state: each frame is drawn from the MatchFrame alone
 * (only the clouds and waves move on their own), so it can draw any state of the match.
 */
class VolleyView final : public View {
public:
  ~VolleyView() override = default;
  VolleyView(VolleyView const&) = delete;
  VolleyView(VolleyView &&) = delete;
  VolleyView &operator=(VolleyView const&) = delete;
  VolleyView &operator=(VolleyView &&) = delete;

  explicit VolleyView(SDL_Renderer* renderer, SDL_Texture* sprite_sheet, TTF_Font* text_font) :
    View(renderer, sprite_sheet),
    text_font_(text_font),
    ball_view_(renderer, sprite_sheet),
    player_view_left_(renderer, sprite_sheet),
    player_view_right_(renderer, sprite_sheet),
    effects_(renderer, text_font)
  {
    load_texts();}


  /**
   * Set the background of the matches, and start its effects
   * @param background A whole image for the field and its effect (not owned). Without an image, the classic
   *                   background is built from the sprite sheet.
   * @param effects_sheet The sprites of the effects (see BackgroundEffects), or null
   */
  void set_background(const Background& background, SDL_Texture* effects_sheet) {
    background_ = background;
    effects_.start(background, effects_sheet);
  }

  /**
   * Set the look of the players (see PlayerView::set_skin)
   * @param left The left player's skin texture, or null for the classic one
   * @param right The right player's
   */
  void set_skins(SDL_Texture* left, SDL_Texture* right) {
    player_view_left_.set_skin(left);
    player_view_right_.set_skin(right);
  }

  /** Start the view for a new game */
  void start() override {
    if (!background_texture_) {
      preload_background();
    }
  }

  /**
   * Render a frame of the game.
   * @param frame The state to draw (see Match::frame())
   */
  void render(const MatchFrame& frame) {
    if (renderer_ == nullptr || sprite_sheet_ == nullptr) {
      return;
    }

    // Always render the background, clouds and waves
    render_background();
    // Same with the ball and players
    render_physics(frame.physics);
    // And same with the scoreboard
    render_score(frame.score_left, frame.score_right);

    // The black cover of the fades, below the messages
    render_black_rect(fade_alpha(frame.state, frame.frame_counter));

    // Render the remainder objects based on the state
    switch (frame.state) {
      case VolleyGameState::NewGame:
        render_game_start(frame.frame_counter);
      break;
      case VolleyGameState::StartRound:
        // Display blinking "Ready" message
        render_ready_msg(frame.frame_counter);
      break;
      case VolleyGameState::PlayRound:
      case VolleyGameState::EndRound:
      break;
      case VolleyGameState::GameEnd:
        // Draw the "Game end" message
        render_game_end(frame.frame_counter);
      break;
    }
  }

  /**
   * Opacity of the black cover of the fades for a frame of the game:
   * fade in at the start of the game and of each round, and fade out at the end of each round.
   * @param state The state of the frame
   * @param frame_counter The frame counter of the frame
   * @return The alpha of the black cover, in [0.0, 1.0]
   */
  [[nodiscard]] static float fade_alpha(const VolleyGameState state, const unsigned int frame_counter) {
    switch (state) {
    case VolleyGameState::NewGame:
      // Fade in over the first 17 frames
      return std::max(0.0f, 1.0f - static_cast<float>(frame_counter + 1) / 17.0f);
    case VolleyGameState::StartRound:
      // Fade in over the first 16 frames
      return std::max(0.0f, 1.0f - static_cast<float>(frame_counter + 1) / 16.0f);
    case VolleyGameState::EndRound:
      if (frame_counter + 1 >= Match::end_round_frames) {
        // The last frame of the round is all black: the next round starts with a fade in
        return 1.0f;
      }
      // Fade out from the 6th frame
      return frame_counter >= 6 ? std::min(1.0f, static_cast<float>(frame_counter - 5) / 16.0f) : 0.0f;
    case VolleyGameState::PlayRound:
    case VolleyGameState::GameEnd:
      break;
    }
    return 0.0f;
  }

  /**
   * Precompute the static background texture from the sprite sheet.
   * If this is not called at initialization, it will be computed at first start()
   */
  void preload_background() {
    if (sprite_sheet_ == nullptr || renderer_ == nullptr) {
      return;
    }
    // Create a target texture to render all the background elements to
    background_texture_.reset(SDL_CreateTexture(
      renderer_,
      SDL_PIXELFORMAT_ARGB8888,
      SDL_TEXTUREACCESS_TARGET,
      screen_width,
      screen_height
    ));
    // Set the texture scaling mode to nearest interpolation
    SDL_SetTextureScaleMode(background_texture_.get(), SDL_SCALEMODE_NEAREST);

    // Focus the renderer on the target texture
    SDL_SetRenderTarget(renderer_, background_texture_.get());

    // Fill the background white
    SDL_SetRenderDrawColor(renderer_, 0xFF, 0xFF, 0xFF, 0xFF);
    SDL_RenderClear(renderer_);

    // Build the sky
    SDL_FRect f_dst;
    SDL_Rect dst = {
      // Preset width and height of sky texture
      .w = 16,
      .h = 16,
    };
    for (int i = 0; i < screen_width / 16; i++) {
      for (int j = 0; j < 12; j++) {
        // Set position and render texture
        dst.x = i * 16;
        dst.y = j * 16;
        SDL_RectToFRect(&dst, &f_dst);
        SDL_RenderTexture(
          renderer_, sprite_sheet_, &sprite::objects_sky_blue, &f_dst);
      }
    }
    // Render the mountain sprite
    dst.x = 0;
    dst.y = 188;
    dst.w = 432;
    dst.h = 64;
    SDL_RectToFRect(&dst, &f_dst);
    SDL_RenderTexture(
      renderer_, sprite_sheet_, &sprite::objects_mountain, &f_dst);

    // Render the red ground
    dst.y = 248;
    dst.w = 16;
    dst.h = 16;
    for (int i = 0; i < screen_width / 16; i++) {
      dst.x = i * 16;
      SDL_RectToFRect(&dst, &f_dst);
      SDL_RenderTexture(
        renderer_, sprite_sheet_, &sprite::objects_ground_red, &f_dst);
    }

    // Render the ground line (the field delimiters)
    dst.x = 0;
    dst.y = 264;
    SDL_RectToFRect(&dst, &f_dst);
    SDL_RenderTexture(
      renderer_, sprite_sheet_, &sprite::objects_ground_line_leftmost, &f_dst);
    for (int i = 1; i < screen_width / 16 - 1; i++) {
      dst.x = i * 16;
      SDL_RectToFRect(&dst, &f_dst);
      SDL_RenderTexture(
        renderer_, sprite_sheet_, &sprite::objects_ground_line, &f_dst);
    }
    dst.x = screen_width - 16;
    dst.y = 264;
    SDL_RectToFRect(&dst, &f_dst);
    SDL_RenderTexture(
      renderer_, sprite_sheet_, &sprite::objects_ground_line_rightmost, &f_dst);

    // Render the yellow ground
    for (int i = 0; i < screen_width / 16; i++) {
      for (int j = 0; j < 2; j++) {
        dst.x = i * 16;
        dst.y = 280 + j * 16;
        SDL_RectToFRect(&dst, &f_dst);
        SDL_RenderTexture(
          renderer_, sprite_sheet_, &sprite::objects_ground_yellow, &f_dst);
      }
    }

    // Set the render target back to the main window
    SDL_SetRenderTarget(renderer_, nullptr);
  }

private:
  // Outline of the match messages, in rendered pixels (about one pixel of the font)
  static constexpr int outline_px {6};
  TTF_Font* text_font_ {nullptr};
  SDL_Texture_ptr start_texture_ {nullptr, SDL_DestroyTexture};
  SDL_Texture_ptr ready_texture_ {nullptr, SDL_DestroyTexture};
  SDL_Texture_ptr end_texture_ {nullptr, SDL_DestroyTexture};

  /**
   * @return The normal size of a match message: 24 pixels high like the original pictures, or narrower to fit
   * @param max_w Widest it can be at its normal size (the animations make it bigger)
   */
  [[nodiscard]] static std::pair<float, float> message_size(SDL_Texture* texture, const float max_w) {
    const float scale = std::min(24.0f / static_cast<float>(texture->h), max_w / static_cast<float>(texture->w));
    return {static_cast<float>(texture->w) * scale, static_cast<float>(texture->h) * scale};
  }


  // View objects
  SDL_Texture_ptr background_texture_ {nullptr, SDL_DestroyTexture};
  Wave wave_;
  CloudSet clouds_;
  BallView ball_view_;
  PlayerView player_view_left_;
  PlayerView player_view_right_;
  Background background_ {.image = nullptr, .effect = BackgroundEffect::Clouds, .lights = {}};
  BackgroundEffects effects_;

  /** Render the whole background */
  void render_background() {
    if (background_.image != nullptr) {
      // A whole image, over the field
      SDL_RenderTexture(renderer_, background_.image, nullptr, nullptr);
    } else {
      // Without one, the classic background built from the sprite sheet
      if (!background_texture_) {
        preload_background();
      }
      SDL_RenderTexture(renderer_, background_texture_.get(), nullptr, nullptr);
    }
    // Waves and clouds move over the classic background; the others have their own effects
    if (background_.image == nullptr || background_.effect == BackgroundEffect::Clouds) {
      render_waves();
      render_clouds();
    } else {
      effects_.render();
    }
    // The net is part of the game, not of the background: it's always drawn
    render_net();
  }

  /** Render the net (pillar and top) */
  void render_net() const {
    if (sprite_sheet_ == nullptr) {
      return;
    }
    SDL_FRect dst {.x = 213, .y = 176, .w = 8, .h = 8};
    SDL_RenderTexture(renderer_, sprite_sheet_, &sprite::objects_net_pillar_top, &dst);
    for (int j = 0; j < 12; j++) {
      dst.y = static_cast<float>(184 + j * 8);
      SDL_RenderTexture(renderer_, sprite_sheet_, &sprite::objects_net_pillar, &dst);
    }
  }

  /** Update and render the waves */
  void render_waves() {
    if (sprite_sheet_ == nullptr) {
      return;
    }
    wave_.update();
    SDL_FRect f_dst;
    SDL_Rect dst = {
      .x = 0,
      .w = 16,
      .h = 32,
    };
    for (const auto& w : wave_.get_coords()) {
      dst.y = w;
      SDL_RectToFRect(&dst, &f_dst);
      SDL_RenderTexture(
        renderer_, sprite_sheet_, &sprite::objects_wave, &f_dst);
      dst.x += dst.w;
    }
  }

  /** Update and render the clouds */
  void render_clouds() {
    if (sprite_sheet_ == nullptr) {
      return;
    }
    clouds_.update();
    for (const auto& cloud : clouds_.get_clouds()) {
      const SDL_FRect dst = cloud.get_rect();
      const SDL_FRect* cloud_sprite =
        cloud.is_special() ? &sprite::objects_cloud_extra : &sprite::objects_cloud;
      SDL_RenderTexture(
        renderer_, sprite_sheet_, cloud_sprite, &dst);
    }
  }

  /** Render the ball and players */
  void render_physics(const Physics& physics) const {
    const Ball& ball = physics.ball();
    const Player& player_left = physics.player(FieldSide::Left);
    const Player& player_right = physics.player(FieldSide::Right);
    // First draw the shadows so they don't get on top of the players
    ball_view_.draw_shadow(ball);
    player_view_left_.draw_shadow(player_left);
    player_view_right_.draw_shadow(player_right);
    // Render ball and players
    player_view_left_.draw_player(player_left);
    player_view_right_.draw_player(player_right);
    ball_view_.draw_ball(ball);
  }

public:
  /**
   * Render the texts of the matches again, in the current language (after it changes)
   */
  void load_texts() {
    if (renderer_ == nullptr || text_font_ == nullptr) {
      return;
    }
    start_texture_ = render_outlined_text_texture(
      renderer_, text_font_, txt::str_match_start, text_color_menu, text_color_menu_outline, outline_px);
    ready_texture_ = render_outlined_text_texture(
      renderer_, text_font_, txt::str_match_ready, text_color_ready, text_color_ready_outline, outline_px);
    end_texture_ = render_outlined_text_texture(
      renderer_, text_font_, txt::str_match_end, text_color_menu, text_color_menu_outline, outline_px);
  }

private:

  /** Render the game start message in the NewGame state: it grows from the top */
  void render_game_start(const unsigned int frame_counter) const {
    if (!start_texture_) {
      return;
    }
    // Like the original message (96x24 at its normal size): it reaches twice that on frame 50
    const auto [w, h] = message_size(start_texture_.get(), 200);
    const float grow = static_cast<float>(frame_counter) / 50;
    const float half_width = w * grow;
    const float half_height = h * grow;
    const SDL_FRect dst = {
      .x = screen_h_width - half_width,
      .y = 50 + 2 * half_height,
      .w = 2 * half_width,
      .h = 2 * half_height,
    };
    SDL_RenderTexture(renderer_, start_texture_.get(), nullptr, &dst);
  }

  /**
   * Render the "Ready" message when starting a new round
   * The message is toggled every 5 frames
   */
  void render_ready_msg(const unsigned int frame_counter) const {
    // Only show the message every 5 frames (5 yes / 5 no)
    if (!ready_texture_ || frame_counter / 5 % 2 == 0) {
      return;
    }
    const auto [w, h] = message_size(ready_texture_.get(), 200);
    const SDL_FRect dst {
      .x = screen_h_width - w / 2,
      .y = 38,
      .w = w,
      .h = h,
    };
    SDL_RenderTexture(renderer_, ready_texture_.get(), nullptr, &dst);
  }

  /** Render the game start message in the NewGame state */
  void render_game_end(const unsigned int frame_counter) const {
    if (!end_texture_) {
      return;
    }
    const auto [w, h] = message_size(end_texture_.get(), 140);
    SDL_FRect dst = {
      .x = screen_h_width - w / 2,
      .y = 50,
      .w = w,
      .h = h,
    };
    if (frame_counter < 50) {
      // In the first frames, it shrinks (from 5 times its size) to its normal size
      const float shrink = static_cast<float>(50 - frame_counter) / 50;
      const float width_increment = 2 * w * shrink;
      const float height_increment = 2 * h * shrink;
      dst.x -= width_increment;
      dst.y -= height_increment;
      dst.w += 2 * width_increment;
      dst.h += 2 * height_increment;
    }
    SDL_RenderTexture(renderer_, end_texture_.get(), nullptr, &dst);
  }

  /** Render the players score */
  void render_score(const int score_left, const int score_right) const {
    if (sprite_sheet_ == nullptr) {
      return;
    }

    // Set score sprite positions
    static constexpr SDL_FRect dst_left_tens {
      .x = 14,
      .y = 10,
      .w = sprite::number_0.w,
      .h = sprite::number_0.h,
    };
    static constexpr SDL_FRect dst_left_units {
      .x = 14 + sprite::number_0.w,
      .y = 10,
      .w = sprite::number_0.w,
      .h = sprite::number_0.h,
    };
    static constexpr SDL_FRect dst_right_tens {
      .x = screen_width - 2 * sprite::number_0.w - 14,
      .y = 10,
      .w = sprite::number_0.w,
      .h = sprite::number_0.h,
    };
    static constexpr SDL_FRect dst_right_units {
      .x = screen_width - sprite::number_0.w - 14,
      .y = 10,
      .w = sprite::number_0.w,
      .h = sprite::number_0.h,
    };

    // Draw left score
    const int units_left = score_left % 10;
    SDL_RenderTexture(renderer_, sprite_sheet_, &sprite::numbers[units_left], &dst_left_units);
    if (score_left >= 10) {
      const int tens_left = score_left / 10 % 10;
      SDL_RenderTexture(renderer_, sprite_sheet_, &sprite::numbers[tens_left], &dst_left_tens);
    }

    // Draw right score
    const int units_right = score_right % 10;
    SDL_RenderTexture(renderer_, sprite_sheet_, &sprite::numbers[units_right], &dst_right_units);
    if (score_right >= 10) {
      const int tens_right = score_right / 10 % 10;
      SDL_RenderTexture(renderer_, sprite_sheet_, &sprite::numbers[tens_right], &dst_right_tens);
    }
  }

};

} // namespace pika::view

#endif // PIKA_VOLLEY_VIEW_HPP
