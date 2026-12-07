#ifndef PIKA_BACKGROUND_EFFECTS_HPP
#define PIKA_BACKGROUND_EFFECTS_HPP

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <vector>

#include "SDL3_ttf/SDL_ttf.h"
#include "pikaball/common.hpp"
#include "pikaball/random.hpp"
#include "text_texture.hpp"
#include "view.hpp"

namespace pika::view {

/** What moves over a background of the matches */
enum class BackgroundEffect {
  Clouds,    // The classic background: clouds and waves (drawn by VolleyView)
  Karaoke,   // Spotlights, music notes, the neon sign glowing, phone flashes
  LanParty,  // RGB lights changing colors, screens flickering, chat bubbles
  None,      // The player's backgrounds
};

/** A background of the matches: a whole image for the field, and its effect */
struct Background {
  SDL_Texture* image {nullptr};
  BackgroundEffect effect {BackgroundEffect::None};
  // Light layers of the image, drawn glowing (added light): the karaoke's neon sign; the LAN party's RGB lights
  // (in white, tinted by the game) and its screens
  std::array<SDL_Texture*, 2> lights {};
};

/** Red, green and blue (0-255) of a hue (0-1), fully saturated and bright */
inline SDL_Color hue_color(const float hue) {
  const float h = (hue - std::floor(hue)) * 6;
  const float x = 1 - std::abs(std::fmod(h, 2.0f) - 1);
  std::array<float, 3> rgb {};
  switch (static_cast<int>(h)) {
    case 0:  rgb = {1, x, 0}; break;
    case 1:  rgb = {x, 1, 0}; break;
    case 2:  rgb = {0, 1, x}; break;
    case 3:  rgb = {0, x, 1}; break;
    case 4:  rgb = {x, 0, 1}; break;
    default: rgb = {1, 0, x}; break;
  }
  return {static_cast<Uint8>(rgb[0] * 255), static_cast<Uint8>(rgb[1] * 255), static_cast<Uint8>(rgb[2] * 255), 255};
}

/**
 * The effects of the karaoke and LAN party backgrounds, drawn over the background image (under the players and the
 * ball). They are only decoration: they use the shared random numbers (rand_int), never the game's.
 */
class BackgroundEffects {
  // Cells of the effects sprite sheet (assets/images/backgrounds/effects.png)
  constexpr static std::array<SDL_FRect, 2> note_sprites {SDL_FRect {0, 0, 32, 32}, SDL_FRect {32, 0, 32, 32}};
  constexpr static SDL_FRect flash_sprite {64, 0, 32, 32};
  // What rises over the background: a music note or a chat bubble
  struct Floater {
    float x;
    float y;
    float speed;
    float sway_phase;
    unsigned int age;
    std::size_t kind;   // Which note, or which chat text
    SDL_Color color;
  };
  struct Flash {
    float x;
    float y;
    unsigned int age;
  };
  constexpr static unsigned int floater_life {170};
  constexpr static unsigned int flash_life {7};

public:
  BackgroundEffects(SDL_Renderer* renderer, TTF_Font* text_font) : renderer_(renderer) {
    if (renderer_ == nullptr || text_font == nullptr) {
      return;
    }
    constexpr std::array chat {"GG", "LOL", "PIK-ACHOO!", "WP", "LAG!!", "GG WP", "1v1?"};
    constexpr std::array<SDL_Color, 4> colors {
      SDL_Color {0, 255, 255, 255}, SDL_Color {255, 80, 255, 255}, SDL_Color {120, 255, 80, 255},
      SDL_Color {255, 230, 0, 255}};
    for (std::size_t i = 0; i < chat.size(); ++i) {
      chat_textures_.push_back(
        render_outlined_text_texture(renderer_, text_font, chat[i], colors[i % colors.size()], {0, 0, 0, 255}, 6));
    }
  }

  /** Start the effects of a background (from nothing) */
  void start(const Background& background, SDL_Texture* effects_sheet) {
    background_ = background;
    effects_sheet_ = effects_sheet;
    floaters_.clear();
    flashes_.clear();
    frame_ = 0;
  }

  /** Update and draw the effects (once a frame) */
  void render() {
    ++frame_;
    if (renderer_ == nullptr) {
      return;
    }
    switch (background_.effect) {
      case BackgroundEffect::Karaoke:
        render_spotlights();
        render_neon();
        update_flashes();
        update_floaters(25, 1.0f);
        render_notes();
        render_flashes();
        break;
      case BackgroundEffect::LanParty:
        render_lan_lights();
        update_floaters(45, 0.6f);
        render_chat();
        break;
      case BackgroundEffect::Clouds:
      case BackgroundEffect::None:
        break;
    }
  }

private:
  SDL_Renderer* renderer_ {nullptr};
  Background background_ {};
  SDL_Texture* effects_sheet_ {nullptr};
  std::vector<View::SDL_Texture_ptr> chat_textures_;
  std::vector<Floater> floaters_;
  std::vector<Flash> flashes_;
  unsigned int frame_ {0};

  [[nodiscard]] float time() const { return static_cast<float>(frame_) / 25.0f; }

  /** Three beams of colored light from the ceiling, sweeping the stage */
  void render_spotlights() const {
    constexpr std::array<float, 3> origins {70, 216, 362};
    constexpr float length {340};
    constexpr float half_width {0.16f};  // Half the angle of a beam (radians)
    for (std::size_t i = 0; i < origins.size(); ++i) {
      const float phase = static_cast<float>(i) * 2.1f;
      const float angle = std::numbers::pi_v<float> / 2 + 0.55f * std::sin(time() * 0.9f + phase);
      SDL_Color color = hue_color(time() * 0.07f + static_cast<float>(i) / 3);
      const SDL_FColor apex {color.r / 255.0f, color.g / 255.0f, color.b / 255.0f, 0.32f};
      const SDL_FColor end {apex.r, apex.g, apex.b, 0.0f};
      const SDL_FPoint top {origins[i], -10};
      const std::array<SDL_Vertex, 3> beam {
        SDL_Vertex {top, apex, {}},
        SDL_Vertex {{top.x + length * std::cos(angle - half_width), top.y + length * std::sin(angle - half_width)},
                    end, {}},
        SDL_Vertex {{top.x + length * std::cos(angle + half_width), top.y + length * std::sin(angle + half_width)},
                    end, {}},
      };
      SDL_SetRenderDrawBlendMode(renderer_, SDL_BLENDMODE_ADD);
      SDL_RenderGeometry(renderer_, nullptr, beam.data(), static_cast<int>(beam.size()), nullptr, 0);
    }
    SDL_SetRenderDrawBlendMode(renderer_, SDL_BLENDMODE_BLEND);
  }

  /** The neon sign glows, beats, and now and then flickers */
  void render_neon() const {
    SDL_Texture* neon = background_.lights[0];
    if (neon == nullptr) {
      return;
    }
    float glow = 0.55f + 0.35f * std::sin(time() * 3.0f);
    // A flicker: a few frames off, now and then
    if (frame_ % 150 > 140 && (frame_ / 2) % 2 == 0) {
      glow = 0.0f;
    }
    SDL_SetTextureBlendMode(neon, SDL_BLENDMODE_ADD);
    SDL_SetTextureAlphaModFloat(neon, glow);
    SDL_RenderTexture(renderer_, neon, nullptr, nullptr);
  }

  /** The LAN party's RGB lights go round the colors, and its screens flicker a little */
  void render_lan_lights() const {
    if (SDL_Texture* leds = background_.lights[0]) {
      const SDL_Color color = hue_color(time() * 0.15f);
      SDL_SetTextureBlendMode(leds, SDL_BLENDMODE_ADD);
      SDL_SetTextureColorMod(leds, color.r, color.g, color.b);
      SDL_SetTextureAlphaModFloat(leds, 0.9f);
      SDL_RenderTexture(renderer_, leds, nullptr, nullptr);
    }
    if (SDL_Texture* screens = background_.lights[1]) {
      const float flicker = 0.35f + 0.15f * std::sin(time() * 7.0f) + 0.1f * std::sin(time() * 17.0f);
      SDL_SetTextureBlendMode(screens, SDL_BLENDMODE_ADD);
      SDL_SetTextureAlphaModFloat(screens, flicker);
      SDL_RenderTexture(renderer_, screens, nullptr, nullptr);
    }
  }

  /**
   * Start new rising things now and then, move them up, and forget the old ones
   * @param every Frames between two of them (on average)
   * @param speed How fast they rise
   */
  void update_floaters(const unsigned int every, const float speed) {
    const std::size_t kinds = background_.effect == BackgroundEffect::Karaoke ? note_sprites.size()
                                                                              : std::max<std::size_t>(chat_textures_.size(), 1);
    if (rand_int() % every == 0) {
      floaters_.push_back({
        .x = static_cast<float>(20 + rand_int() % 392),
        .y = 250,
        .speed = speed * (0.6f + static_cast<float>(rand_int() % 50) / 100),
        .sway_phase = static_cast<float>(rand_int() % 628) / 100,
        .age = 0,
        .kind = rand_int() % kinds,
        .color = hue_color(static_cast<float>(rand_int() % 100) / 100),
      });
    }
    for (Floater& floater : floaters_) {
      floater.y -= floater.speed;
      ++floater.age;
    }
    std::erase_if(floaters_, [](const Floater& floater) { return floater.age > floater_life; });
  }

  /** How visible a rising thing is: it appears, and fades away at the end */
  [[nodiscard]] static float floater_alpha(const Floater& floater) {
    const float in = std::min(1.0f, static_cast<float>(floater.age) / 15);
    const float out = std::min(1.0f, static_cast<float>(floater_life - floater.age) / 40);
    return std::min(in, out);
  }

  void render_notes() const {
    if (effects_sheet_ == nullptr) {
      return;
    }
    for (const Floater& note : floaters_) {
      const float sway = 8 * std::sin(static_cast<float>(note.age) / 12 + note.sway_phase);
      const SDL_FRect dst {note.x + sway - 8, note.y - 8, 16, 16};
      SDL_SetTextureColorMod(effects_sheet_, note.color.r, note.color.g, note.color.b);
      SDL_SetTextureAlphaModFloat(effects_sheet_, floater_alpha(note));
      SDL_RenderTexture(renderer_, effects_sheet_, &note_sprites[note.kind], &dst);
    }
    SDL_SetTextureColorMod(effects_sheet_, 255, 255, 255);
    SDL_SetTextureAlphaModFloat(effects_sheet_, 1.0f);
  }

  void render_chat() const {
    for (const Floater& bubble : floaters_) {
      SDL_Texture* text = bubble.kind < chat_textures_.size() ? chat_textures_[bubble.kind].get() : nullptr;
      if (text == nullptr) {
        continue;
      }
      constexpr float text_h {12};
      const float w = static_cast<float>(text->w) * text_h / static_cast<float>(text->h);
      const float alpha = floater_alpha(bubble);
      // A dark bubble behind the text
      const SDL_FRect box {bubble.x - w / 2 - 4, bubble.y - 3, w + 8, text_h + 6};
      SDL_SetRenderDrawBlendMode(renderer_, SDL_BLENDMODE_BLEND);
      SDL_SetRenderDrawColorFloat(renderer_, 0, 0, 0, 0.55f * alpha);
      SDL_RenderFillRect(renderer_, &box);
      const SDL_FRect dst {bubble.x - w / 2, bubble.y, w, text_h};
      SDL_SetTextureAlphaModFloat(text, alpha);
      SDL_RenderTexture(renderer_, text, nullptr, &dst);
    }
  }

  /** The audience's phones: a flash now and then, somewhere in the crowd */
  void update_flashes() {
    if (rand_int() % 40 == 0) {
      flashes_.push_back({
        .x = static_cast<float>(20 + rand_int() % 392),
        .y = static_cast<float>(90 + rand_int() % 140),
        .age = 0,
      });
    }
    for (Flash& flash : flashes_) {
      ++flash.age;
    }
    std::erase_if(flashes_, [](const Flash& flash) { return flash.age > flash_life; });
  }

  void render_flashes() const {
    if (effects_sheet_ == nullptr) {
      return;
    }
    SDL_SetTextureBlendMode(effects_sheet_, SDL_BLENDMODE_ADD);
    for (const Flash& flash : flashes_) {
      const float t = static_cast<float>(flash.age) / flash_life;
      const float size = 10 + 30 * (1 - t);
      const SDL_FRect dst {flash.x - size / 2, flash.y - size / 2, size, size};
      SDL_SetTextureAlphaModFloat(effects_sheet_, 1 - t);
      SDL_RenderTexture(renderer_, effects_sheet_, &flash_sprite, &dst);
    }
    SDL_SetTextureBlendMode(effects_sheet_, SDL_BLENDMODE_BLEND);
    SDL_SetTextureAlphaModFloat(effects_sheet_, 1.0f);
  }
};

} // namespace pika::view

#endif // PIKA_BACKGROUND_EFFECTS_HPP
