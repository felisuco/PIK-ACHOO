#ifndef PIKA_INTRO_VIEW_HPP
#define PIKA_INTRO_VIEW_HPP

#include "pikaball/common.hpp"
#include "pikaball/input.hpp"
#include "sprites.hpp"
#include "view.hpp"

namespace pika::view {

class IntroView final : public View {

public:
// Frames of each fade (in and out) of the intro screens
constexpr static unsigned int fade_frames = 12;
// First screen: the JustGames logo (fade in, shown, fade out)
constexpr static unsigned int logo_frames = 55;
// Second screen: the original one (half as long as in the original game)
constexpr static unsigned int original_frames = 83;
// Total number of frames to render the intro: the logo, then the original screen
constexpr static unsigned int max_frames = logo_frames + original_frames;

private:
// Fixed sprite positions
constexpr static SDL_FRect sachi_dst {
  .x = screen_h_width - sprite::msg_sachisoft.w - 15,
  .y = screen_h_height - sprite::msg_sachisoft.h / 2,
  .w = sprite::msg_sachisoft.w,
  .h = sprite::msg_sachisoft.h,
};
constexpr static SDL_FRect mlp_dst {
  .x = screen_h_width + 15,
  .y = screen_h_height - sprite::msg_init_mark_mlp.h / 2,
  .w = sprite::msg_init_mark_mlp.w,
  .h = sprite::msg_init_mark_mlp.h,
};

public:
  ~IntroView() override = default;
  IntroView(IntroView const&) = delete;
  IntroView(IntroView &&) = delete;
  IntroView &operator=(IntroView const&) = delete;
  IntroView &operator=(IntroView &&) = delete;

  explicit IntroView(SDL_Renderer* renderer, SDL_Texture* sprite_sheet, SDL_Texture* justgames_logo) :
    View(renderer, sprite_sheet),
    justgames_logo_(justgames_logo)
  {}

  /** Render the intro messages and the fade in/out effects */
  void render(const unsigned int frame_counter) {
    if (renderer_ == nullptr || sprite_sheet_ == nullptr) {
      return;
    }

    // Fill the background black
    SDL_SetRenderDrawColor(renderer_, 0x00, 0x00, 0x00, 0xFF);
    SDL_RenderClear(renderer_);

    // First, the JustGames logo (if it could be loaded)
    if (justgames_logo_ != nullptr && frame_counter < logo_frames) {
      constexpr float logo_w = 300;
      const float logo_h = logo_w * static_cast<float>(justgames_logo_->h) / static_cast<float>(justgames_logo_->w);
      const SDL_FRect logo_dst {
        .x = screen_h_width - logo_w / 2,
        .y = screen_h_height - logo_h / 2,
        .w = logo_w,
        .h = logo_h,
      };
      SDL_RenderTexture(renderer_, justgames_logo_, nullptr, &logo_dst);
      if (frame_counter <= fade_frames) {
        fade_in(1.0f / fade_frames);
      } else if (frame_counter > logo_frames - fade_frames) {
        fade_out(1.0f / fade_frames);
      }
      return;
    }
    // Then the original screen, with its own timing
    const unsigned int frame = justgames_logo_ != nullptr ? frame_counter - logo_frames : frame_counter;

    // Render intro sprites
    SDL_RenderTexture(
      renderer_, sprite_sheet_, &sprite::msg_sachisoft, &sachi_dst);
    SDL_RenderTexture(
      renderer_, sprite_sheet_, &sprite::msg_init_mark_mlp, &mlp_dst);

    // Apply fade-in and fade-out effects
    if (frame <= fade_frames) {
      fade_in(1.0f / fade_frames);
    }
    else if (frame > original_frames - 2 * fade_frames) {
      fade_out(1.0f / fade_frames);
    }
  }

private:
  // Not owned (the SDL system owns it). Null if it couldn't be loaded.
  SDL_Texture* justgames_logo_ {nullptr};
};

} // namespace pika::view

#endif // PIKA_INTRO_VIEW_HPP
