#ifndef PIKA_INTRO_VIEW_HPP
#define PIKA_INTRO_VIEW_HPP

#include <algorithm>
#include <array>

#include "SDL3_ttf/SDL_ttf.h"
#include "pikaball/common.hpp"
#include "pikaball/input.hpp"
#include "sprites.hpp"
#include "text_texture.hpp"
#include "view.hpp"

namespace pika::view {

class IntroView final : public View {

public:
// The intro runs at the game's normal speed, 25 frames per second: each logo lasts 55 frames (2.2 seconds) and the
// original screen 83 (3.3 seconds), with fades in and out of 12 frames (0.5 seconds)
// Frames of each fade (in and out) of the intro screens
constexpr static unsigned int fade_frames = 12;
// Each logo screen (fade in, shown, fade out): JustGames, then CTM
constexpr static unsigned int logo_frames = 55;
constexpr static unsigned int logo_count = 2;
// Last screen: the original one (Sachisoft and MLP)
constexpr static unsigned int original_frames = 83;
// Total number of frames to render the intro: the logo, then the original screen
constexpr static unsigned int max_frames = logo_count * logo_frames + original_frames;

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

  explicit IntroView(SDL_Renderer* renderer, SDL_Texture* sprite_sheet, TTF_Font* text_font,
                     SDL_Texture* justgames_logo, SDL_Texture* ctm_logo) :
    View(renderer, sprite_sheet),
    logos_ {justgames_logo, ctm_logo}
  {
    // The web address under the JustGames logo, in its neon colors
    if (renderer_ != nullptr && text_font != nullptr && justgames_logo != nullptr) {
      web_texture_ = render_outlined_text_texture(
        renderer_, text_font, "JUSTGAMES.ES", SDL_Color {0, 230, 255, 255}, SDL_Color {120, 0, 110, 255}, 6);
    }
  }

  /** Render the intro messages and the fade in/out effects */
  void render(const unsigned int frame_counter) {
    if (renderer_ == nullptr || sprite_sheet_ == nullptr) {
      return;
    }

    // Fill the background black
    SDL_SetRenderDrawColor(renderer_, 0x00, 0x00, 0x00, 0xFF);
    SDL_RenderClear(renderer_);

    // First, the logos: one screen each
    if (frame_counter < logo_count * logo_frames) {
      const unsigned int logo = frame_counter / logo_frames;
      const unsigned int frame = frame_counter % logo_frames;
      if (logo == 0) {
        render_justgames();
      } else {
        render_logo(logos_[logo], 230);
      }
      if (frame <= fade_frames) {
        fade_in(1.0f / fade_frames);
      } else if (frame > logo_frames - fade_frames) {
        fade_out(1.0f / fade_frames);
      }
      return;
    }
    // Then the original screen, with its own timing
    const unsigned int frame = frame_counter - logo_count * logo_frames;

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
  // The logos, in order: JustGames, CTM. Not owned (the SDL system owns them). Null if one couldn't be loaded.
  std::array<SDL_Texture*, logo_count> logos_ {};
  SDL_Texture_ptr web_texture_ {nullptr, SDL_DestroyTexture};

  /**
   * Draw a logo in the middle of the screen
   * @param max_h Its height (less if it would be wider than 300 pixels)
   * @param center_y Where its middle goes
   * @return Where it was drawn
   */
  SDL_FRect render_logo(SDL_Texture* logo, const float max_h, const float center_y = screen_h_height) const {
    if (logo == nullptr) {
      return {};
    }
    const float aspect = static_cast<float>(logo->w) / static_cast<float>(logo->h);
    const float h = std::min(max_h, 300 / aspect);
    const SDL_FRect dst {
      .x = screen_h_width - h * aspect / 2,
      .y = center_y - h / 2,
      .w = h * aspect,
      .h = h,
    };
    SDL_RenderTexture(renderer_, logo, nullptr, &dst);
    return dst;
  }

  /** The JustGames logo, with its web address below */
  void render_justgames() const {
    constexpr float text_h = 18;
    constexpr float gap = 8;
    // The logo and the text, centered together
    const SDL_FRect logo = render_logo(logos_[0], 150, screen_h_height - (text_h + gap) / 2);
    if (!web_texture_ || logo.h == 0) {
      return;
    }
    const float w = static_cast<float>(web_texture_->w) * text_h / static_cast<float>(web_texture_->h);
    const SDL_FRect dst {
      .x = screen_h_width - w / 2,
      .y = logo.y + logo.h + gap,
      .w = w,
      .h = text_h,
    };
    SDL_RenderTexture(renderer_, web_texture_.get(), nullptr, &dst);
  }
};

} // namespace pika::view

#endif // PIKA_INTRO_VIEW_HPP
