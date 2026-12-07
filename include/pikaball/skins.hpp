#ifndef PIKA_SKINS_HPP
#define PIKA_SKINS_HPP

#include <array>
#include <cstddef>
#include <cstdint>

#include "pikaball/common.hpp"

namespace pika {

/** A color of the sprites */
struct Rgb {
  std::uint8_t r {0};
  std::uint8_t g {0};
  std::uint8_t b {0};

  constexpr bool operator==(const Rgb&) const = default;
};

/**
 * A look of the Pikachu players: only their colors change (the sprites, their size and the game are the same).
 * The body, the stripes of the back and tail, and the cheeks are recolored.
 */
struct Skin {
  // Its name in settings.ini
  const char* code;
  txt::Text name;
  Rgb body;
  Rgb stripes;
  Rgb cheeks;
};

// The colors of the original sprites
inline constexpr Rgb sprite_body {255, 255, 0};
inline constexpr Rgb sprite_stripes {159, 0, 0};
inline constexpr Rgb sprite_stripes_dark {127, 0, 0};
inline constexpr Rgb sprite_cheeks {255, 0, 0};

inline constexpr std::array skins {
  Skin {"classic", txt::str_skin_classic, sprite_body, sprite_stripes, sprite_cheeks},
  Skin {"orange", txt::str_skin_orange, {255, 160, 40}, {140, 50, 0}, {255, 40, 40}},
  Skin {"ice", txt::str_skin_ice, {140, 220, 255}, {20, 80, 170}, {255, 110, 170}},
  Skin {"lime", txt::str_skin_lime, {160, 235, 60}, {40, 120, 0}, {255, 60, 60}},
  Skin {"pink", txt::str_skin_pink, {255, 160, 210}, {190, 40, 120}, {255, 60, 90}},
  Skin {"shadow", txt::str_skin_shadow, {120, 90, 170}, {45, 25, 80}, {230, 40, 60}},
  Skin {"fire", txt::str_skin_fire, {255, 90, 50}, {150, 20, 0}, {255, 230, 0}},
};
inline constexpr std::size_t skin_count {skins.size()};

/**
 * @param color A color of the original player sprites
 * @return Its color in a skin (the colors that aren't the body, the stripes or the cheeks don't change)
 */
constexpr Rgb skin_color(const Skin& skin, const Rgb color) {
  if (color == sprite_body) {
    return skin.body;
  }
  if (color == sprite_stripes || color == sprite_stripes_dark) {
    return skin.stripes;
  }
  if (color == sprite_cheeks) {
    return skin.cheeks;
  }
  return color;
}

} // namespace pika

#endif // PIKA_SKINS_HPP
