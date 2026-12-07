#include "sdl_system.hpp"
#include "pikaball/skins.hpp"
#include "view/sprites.hpp"
#include "resources.hpp"
#include "sdl_error.hpp"
#include "view/text_texture.hpp"

#include <array>
#include <memory>
#include <vector>
#include <string>
#include <cstddef>
#include <cstdint>
#include <algorithm>
#include <utility>

namespace pika {

constexpr uint32_t sdl_init_flags = SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMEPAD;
// High pixel density: on scaled (HiDPI) displays the game is drawn at the display's real resolution
constexpr uint64_t sdl_window_flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;

namespace {

/**
 * @return The size of the window at start, as a whole multiple of the game's size (432x304): the largest one that
 *         fits in 90% of the primary display's usable area (3x, 1296x912, on a 1920x1080 display). At least 1x.
 */
int initial_window_scale() {
  SDL_Rect bounds {};
  const SDL_DisplayID display = SDL_GetPrimaryDisplay();
  if (display == 0 || !SDL_GetDisplayUsableBounds(display, &bounds)) {
    return 2;
  }
  const int scale = std::min(bounds.w * 9 / 10 / screen_width, bounds.h * 9 / 10 / screen_height);
  return std::max(scale, 1);
}

} // namespace

SDLSystem::SDLSystem() {
  if (!SDL_Init(sdl_init_flags)) {
    throw sdl_error("Failed to init SDL");
  }
  // The destructor doesn't run if the constructor throws, so clean up manually
  try {
    init();
  } catch (...) {
    shutdown();
    throw;
  }
}

SDLSystem::~SDLSystem() {
  shutdown();
}

void SDLSystem::init() {
  if (!TTF_Init()) {
    throw sdl_error("Failed to init SDL_ttf");
  }

  SDL_Window* temp_window;
  SDL_Renderer* temp_renderer;
  const int scale = initial_window_scale();
  if (!SDL_CreateWindowAndRenderer(
        window_name,
        screen_width * scale,
        screen_height * scale,
        sdl_window_flags,
        &temp_window,
        &temp_renderer)
  ) {
    throw sdl_error("Failed to create window/renderer");
  }
  window_.reset(temp_window);
  renderer_.reset(temp_renderer);

  // Set a fixed logical size, so rendering can use fixed pixel coordinates. SDL scales it to the window as it
  // draws (so the text, rendered big, stays sharp), keeping the game's aspect ratio: on a wider screen (16:9) the
  // sides are bars of the clear color (black).
  if (!SDL_SetRenderLogicalPresentation(
    renderer_.get(),
    screen_width,
    screen_height,
    SDL_LOGICAL_PRESENTATION_LETTERBOX
  )) {
    throw sdl_error("Failed to set the renderer logical presentation");
  }

  // Initialize sound subsystem
  sound_ = std::make_unique<PikaSound>();

  // Load the TTF font
  text_font_.reset(TTF_OpenFontIO(load_resource(text_font_filename), true, text_font_size));
  if(!text_font_)
  {
    throw sdl_error(std::string("Failed to load TTF font '") + text_font_filename + "'");
  }
  // The Japanese, Korean and Chinese characters come from two more fonts. Without them, those texts show empty boxes.
  text_font_cjk_.reset(TTF_OpenFontIO(load_resource(text_font_cjk_filename), true, text_font_cjk_size));
  if (!text_font_cjk_) {
    SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "No Japanese/Korean font '%s': %s", text_font_cjk_filename,
                SDL_GetError());
  }
  text_font_cjk_sc_.reset(TTF_OpenFontIO(load_resource(text_font_cjk_sc_filename), true, text_font_cjk_size));
  if (!text_font_cjk_sc_) {
    SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "No Chinese font '%s': %s", text_font_cjk_sc_filename, SDL_GetError());
  }
  set_chinese_font_first(false);

  // Load sprites and build the static background
  load_sprite_sheet();
}

void SDLSystem::set_fullscreen(const bool fullscreen) {
  // Fullscreen at the desktop resolution (borderless): no video mode change, quick to toggle
  if (!SDL_SetWindowFullscreen(window_.get(), fullscreen)) {
    SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "Could not change the fullscreen mode: %s", SDL_GetError());
    return;
  }
  // The game doesn't use the mouse: hide the pointer over a fullscreen game
  if (fullscreen) {
    SDL_HideCursor();
  } else {
    SDL_ShowCursor();
  }
}

bool SDLSystem::is_fullscreen() const {
  return (SDL_GetWindowFlags(window_.get()) & SDL_WINDOW_FULLSCREEN) != 0;
}

void SDLSystem::make_skin_textures(SDL_Surface* sprites_surface) {
  // The player sprites, in 8-bit RGBA to read and change their colors
  const SDL_Rect region {
    .x = static_cast<int>(sprite::skin_region.x),
    .y = static_cast<int>(sprite::skin_region.y),
    .w = static_cast<int>(sprite::skin_region.w),
    .h = static_cast<int>(sprite::skin_region.h),
  };
  for (const Skin& skin : skins) {
    SDL_Surface* surface = SDL_CreateSurface(region.w, region.h, SDL_PIXELFORMAT_RGBA32);
    if (surface == nullptr || !SDL_SetSurfaceBlendMode(sprites_surface, SDL_BLENDMODE_NONE) ||
        !SDL_BlitSurface(sprites_surface, &region, surface, nullptr)) {
      SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "Could not make the player skins: %s", SDL_GetError());
      SDL_DestroySurface(surface);
      skin_textures_.clear();
      return;
    }
    // RGBA32 is R, G, B, A in memory: change the colors of the opaque pixels
    for (int y = 0; y < surface->h; ++y) {
      auto* pixel = static_cast<std::uint8_t*>(surface->pixels) + static_cast<std::ptrdiff_t>(y) * surface->pitch;
      for (int x = 0; x < surface->w; ++x, pixel += 4) {
        if (pixel[3] == 255) {
          const Rgb color = skin_color(skin, Rgb {pixel[0], pixel[1], pixel[2]});
          pixel[0] = color.r;
          pixel[1] = color.g;
          pixel[2] = color.b;
        }
      }
    }
    SDL_Texture_ptr texture {SDL_CreateTextureFromSurface(renderer_.get(), surface), SDL_DestroyTexture};
    SDL_DestroySurface(surface);
    if (!texture) {
      SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "Could not make the player skins: %s", SDL_GetError());
      skin_textures_.clear();
      return;
    }
    SDL_SetTextureScaleMode(texture.get(), SDL_SCALEMODE_NEAREST);
    skin_textures_.push_back(std::move(texture));
  }
}

namespace {

/** @return A texture from a PNG image, scaled for its size: sharp pixels if it's the field's size, smooth if bigger */
SDL_Texture* load_background(SDL_Renderer* renderer, SDL_IOStream* image, const std::string& name) {
  SDL_Surface* surface = SDL_LoadPNG_IO(image, true);
  if (surface == nullptr) {
    SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "Could not load the background '%s': %s", name.c_str(), SDL_GetError());
    return nullptr;
  }
  if (surface->w * screen_height != surface->h * screen_width) {
    SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "The background '%s' is %dx%d: it will look stretched (best: %dx%d, "
                "or bigger with that shape)", name.c_str(), surface->w, surface->h, screen_width, screen_height);
  }
  SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, surface);
  if (texture != nullptr) {
    SDL_SetTextureScaleMode(texture, surface->w <= screen_width ? SDL_SCALEMODE_NEAREST : SDL_SCALEMODE_LINEAR);
  }
  SDL_DestroySurface(surface);
  return texture;
}

} // namespace

void SDLSystem::load_backgrounds() {
  // The game's: a background without its image is left out; a missing light layer only loses that light
  const auto load = [this](const char* filename) -> SDL_Texture* {
    if (filename == nullptr) {
      return nullptr;
    }
    SDL_Texture* texture = load_background(renderer_.get(), load_resource(filename), filename);
    if (texture != nullptr) {
      background_textures_.emplace_back(texture, SDL_DestroyTexture);
    }
    return texture;
  };
  struct GameBackground {
    const char* image;
    view::BackgroundEffect effect;
    std::array<const char*, 2> lights;
  };
  for (const GameBackground& background : {
         GameBackground {background_classic_filename, view::BackgroundEffect::Clouds, {}},
         GameBackground {background_karaoke_filename, view::BackgroundEffect::Karaoke,
                         {background_karaoke_neon_filename, nullptr}},
         GameBackground {background_lan_party_filename, view::BackgroundEffect::LanParty,
                         {background_lan_party_leds_filename, background_lan_party_screens_filename}}}) {
    if (SDL_Texture* image = load(background.image)) {
      game_backgrounds_.push_back({
        .image = image,
        .effect = background.effect,
        .lights = {load(background.lights[0]), load(background.lights[1])},
      });
    }
  }
  if (SDL_Surface* surface = SDL_LoadPNG_IO(load_resource(background_effects_filename), true)) {
    effects_sheet_.reset(SDL_CreateTextureFromSurface(renderer_.get(), surface));
    SDL_DestroySurface(surface);
  } else {
    SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "Could not load '%s': %s", background_effects_filename, SDL_GetError());
  }

  const std::unique_ptr<char, decltype(&SDL_free)> pref {SDL_GetPrefPath("butakus", "pikaball"), SDL_free};
  if (!pref) {
    return;
  }
  const std::string folder = std::string(pref.get()) + "backgrounds";
  SDL_CreateDirectory(folder.c_str());
  int count = 0;
  const std::unique_ptr<char*, decltype(&SDL_free)> files {
    SDL_GlobDirectory(folder.c_str(), "*.png", SDL_GLOB_CASEINSENSITIVE, &count), SDL_free};
  if (!files) {
    return;
  }
  // In the order of their names, so the list is the same on every run
  std::vector<std::string> names(files.get(), files.get() + count);
  std::ranges::sort(names);
  for (const std::string& name : names) {
    const std::string path = folder + "/" + name;
    if (SDL_Texture* texture = load_background(renderer_.get(), SDL_IOFromFile(path.c_str(), "rb"), path)) {
      player_backgrounds_.emplace_back(texture, SDL_DestroyTexture);
      SDL_Log("Background: %s", path.c_str());
    }
  }
}

std::vector<view::Background> SDLSystem::get_backgrounds() const {
  std::vector<view::Background> backgrounds = game_backgrounds_;
  for (const SDL_Texture_ptr& texture : player_backgrounds_) {
    backgrounds.push_back({.image = texture.get(), .effect = view::BackgroundEffect::None, .lights = {}});
  }
  return backgrounds;
}

void SDLSystem::set_chinese_font_first(const bool chinese) {
  if (!text_font_) {
    return;
  }
  TTF_ClearFallbackFonts(text_font_.get());
  view::text_fallback_fonts = {};
  std::array<TTF_Font*, 2> order {text_font_cjk_.get(), text_font_cjk_sc_.get()};
  if (chinese) {
    std::swap(order[0], order[1]);
  }
  std::size_t added = 0;
  for (TTF_Font* fallback : order) {
    if (fallback != nullptr && TTF_AddFallbackFont(text_font_.get(), fallback)) {
      view::text_fallback_fonts[added++] = fallback;
    }
  }
}

void SDLSystem::load_sprite_sheet() {
  // Load PNG from embedded data or from files. Throw if error.
  // SDL_Surface* sprites_surface = SDL_LoadPNG_IO(load_resource(sprite_sheet_filename), true);
  SDL_Surface* sprites_surface =
    SDL_LoadPNG_IO(load_resource(sprite_sheet_filename), true);

  if (sprites_surface == nullptr) {
    throw sdl_error(std::string("Failed to load sprite sheet '") + sprite_sheet_filename + "'");
  }
  // Generate the texture and save it
  sprite_sheet_.reset(SDL_CreateTextureFromSurface(renderer_.get(), sprites_surface));
  SDL_SetTextureScaleMode(sprite_sheet_.get(), SDL_SCALEMODE_NEAREST);
  make_skin_textures(sprites_surface);
  load_backgrounds();
  // Release the temporary surface object
  SDL_DestroySurface(sprites_surface);

  // The lemon of the menu background, pixel art like the sprites. Without it, the background is all pikachus.
  if (SDL_Surface* lemon_surface = SDL_LoadPNG_IO(load_resource(lemon_tile_filename), true)) {
    lemon_tile_.reset(SDL_CreateTextureFromSurface(renderer_.get(), lemon_surface));
    SDL_SetTextureScaleMode(lemon_tile_.get(), SDL_SCALEMODE_NEAREST);
    SDL_DestroySurface(lemon_surface);
  } else {
    SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "Could not load '%s': %s", lemon_tile_filename, SDL_GetError());
  }

  // The logos of the intro: if one can't be loaded, the intro goes without it
  for (auto [texture, filename] : {std::pair{&justgames_logo_, justgames_logo_filename},
                                   std::pair{&ctm_logo_, ctm_logo_filename}}) {
    if (SDL_Surface* logo_surface = SDL_LoadPNG_IO(load_resource(filename), true)) {
      texture->reset(SDL_CreateTextureFromSurface(renderer_.get(), logo_surface));
      SDL_DestroySurface(logo_surface);
    } else {
      SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "Could not load '%s': %s", filename, SDL_GetError());
    }
  }
}

void SDLSystem::shutdown() noexcept {
  // Reverse creation order
  lemon_tile_.reset();
  effects_sheet_.reset();
  player_backgrounds_.clear();
  game_backgrounds_.clear();
  background_textures_.clear();
  skin_textures_.clear();
  ctm_logo_.reset();
  justgames_logo_.reset();
  sprite_sheet_.reset();
  text_font_.reset();
  view::text_fallback_fonts = {};
  text_font_cjk_.reset();
  text_font_cjk_sc_.reset();
  sound_.reset();
  renderer_.reset();
  window_.reset();
  TTF_Quit();
  SDL_Quit();
}

} // namespace pika
