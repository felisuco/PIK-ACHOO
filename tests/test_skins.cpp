#include <doctest/doctest.h>

#include "pikaball/skins.hpp"

using namespace pika;

TEST_CASE("The classic skin keeps the colors of the sprites") {
  for (const Rgb color : {sprite_body, sprite_stripes, sprite_cheeks, Rgb {0, 0, 0}, Rgb {255, 255, 255}}) {
    CHECK(skin_color(skins[0], color) == color);
  }
}

TEST_CASE("A skin recolors the body, the stripes and the cheeks, and nothing else") {
  const Skin& skin = skins[2];
  CHECK(skin_color(skin, sprite_body) == skin.body);
  CHECK(skin_color(skin, sprite_stripes) == skin.stripes);
  CHECK(skin_color(skin, sprite_stripes_dark) == skin.stripes);
  CHECK(skin_color(skin, sprite_cheeks) == skin.cheeks);
  // The outline and the eyes stay black, the eye shine white
  CHECK(skin_color(skin, Rgb {0, 0, 0}) == Rgb {0, 0, 0});
  CHECK(skin_color(skin, Rgb {255, 255, 255}) == Rgb {255, 255, 255});
}

TEST_CASE("Every skin but the classic one looks different") {
  for (std::size_t i = 1; i < skin_count; ++i) {
    CHECK(skins[i].body != sprite_body);
    for (std::size_t j = i + 1; j < skin_count; ++j) {
      CHECK(skins[i].body != skins[j].body);
    }
  }
}
