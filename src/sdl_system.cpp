#include "sdl_system.hpp"
#include "resources.hpp"
#include "sdl_error.hpp"
#include "view/text_texture.hpp"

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
  // The Japanese and Korean characters come from a second font. Without it, those texts show empty boxes.
  text_font_cjk_.reset(TTF_OpenFontIO(load_resource(text_font_cjk_filename), true, text_font_cjk_size));
  if (!text_font_cjk_ || !TTF_AddFallbackFont(text_font_.get(), text_font_cjk_.get())) {
    SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "No Japanese/Korean font '%s': %s", text_font_cjk_filename,
                SDL_GetError());
  } else {
    view::text_fallback_font = text_font_cjk_.get();
  }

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
  ctm_logo_.reset();
  justgames_logo_.reset();
  sprite_sheet_.reset();
  text_font_.reset();
  view::text_fallback_font = nullptr;
  text_font_cjk_.reset();
  sound_.reset();
  renderer_.reset();
  window_.reset();
  TTF_Quit();
  SDL_Quit();
}

} // namespace pika
