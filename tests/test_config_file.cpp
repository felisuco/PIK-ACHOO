#include <doctest/doctest.h>

#include <pikaball/config_file.hpp>

using namespace pika;

TEST_CASE("Config file: name = value lines, in order") {
  const ConfigFile config = parse_config("p1_left = D\np1_hit=Space\n");
  REQUIRE(config.errors.empty());
  REQUIRE(config.entries.size() == 2);
  CHECK(config.entries[0] == ConfigEntry{"p1_left", "D", 1});
  CHECK(config.entries[1] == ConfigEntry{"p1_hit", "Space", 2});
}

TEST_CASE("Config file: comments, blank lines, spaces and CRLF") {
  const ConfigFile config = parse_config(
    "# Controls\r\n"
    "; another comment\r\n"
    "\r\n"
    "   \t\r\n"
    "  p2_hit_alt   =   Keypad Enter  \r\n");
  REQUIRE(config.errors.empty());
  REQUIRE(config.entries.size() == 1);
  CHECK(config.entries[0] == ConfigEntry{"p2_hit_alt", "Keypad Enter", 5});
}

TEST_CASE("Config file: bad lines are reported and skipped") {
  const ConfigFile config = parse_config("p1_up R\n= F\np1_down = F\n");
  REQUIRE(config.entries.size() == 1);
  CHECK(config.entries[0] == ConfigEntry{"p1_down", "F", 3});
  REQUIRE(config.errors.size() == 2);
  CHECK(config.errors[0].starts_with("line 1:"));
  CHECK(config.errors[1].starts_with("line 2:"));
}

TEST_CASE("Config file: empty value, '=' in the value, no final newline") {
  const ConfigFile config = parse_config("a =\nb = x=y\nc = z");
  REQUIRE(config.errors.empty());
  REQUIRE(config.entries.size() == 3);
  CHECK(config.entries[0] == ConfigEntry{"a", "", 1});
  CHECK(config.entries[1] == ConfigEntry{"b", "x=y", 2});
  CHECK(config.entries[2] == ConfigEntry{"c", "z", 3});
}

TEST_CASE("Config file: empty text") {
  const ConfigFile config = parse_config("");
  CHECK(config.entries.empty());
  CHECK(config.errors.empty());
}
