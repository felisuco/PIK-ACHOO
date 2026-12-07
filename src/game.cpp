#include "game.hpp"
#include "pikaball/skins.hpp"
#include "SDL3/SDL.h"

#include <algorithm>
#include <chrono>
#include <exception>
#include <format>
#include <random>
#include <utility>

#include <pikaball/controller/computer_controller.hpp>
#include <pikaball/controller/keyboard_controller.hpp>

namespace pika {

namespace keys {
/**
 * Fixed keyboard keys. The players' keys are configurable: see key_bindings.hpp (controls.ini).
 */

constexpr SDL_Scancode menu_toggle = SDL_SCANCODE_ESCAPE;
constexpr SDL_Scancode fps_toggle = SDL_SCANCODE_F3;
constexpr SDL_Scancode fullscreen_toggle = SDL_SCANCODE_F11;
// Deletes the last character of a typed text (it repeats while held)
constexpr SDL_Scancode erase = SDL_SCANCODE_BACKSPACE;

} // namespace pika::keys

namespace pad {
/**
 * Gamepad bindings. The face buttons hit / confirm, Start pauses, and the D-pad navigates the menus.
 * The D-pad and the left stick move the player (merged with the keyboard).
 */

// Power hit, and confirm in the menus (the two bottom face buttons, so it's the same on any layout)
constexpr SDL_GamepadButton hit = SDL_GAMEPAD_BUTTON_SOUTH;
constexpr SDL_GamepadButton hit_alt = SDL_GAMEPAD_BUTTON_EAST;
// Pause / open the options menu
constexpr SDL_GamepadButton pause = SDL_GAMEPAD_BUTTON_START;

// Magnitude past which the left stick counts as a held direction (SDL axes range [-32768, 32767]).
// Half travel: firm enough that a resting stick never drifts into an input.
constexpr int stick_deadzone = 16000;

} // namespace pika::pad

namespace {

/*
 * Helpers for the options menu enums (game_state.hpp).
 */

/** Move an option value by delta, stopping at the first and last values */
template <typename E>
constexpr E step_option(const E value, const int delta) {
  static_assert(option_count<E> > 0, "Not an options menu enum");
  return static_cast<E>(std::clamp(std::to_underlying(value) + delta, 0, option_count<E> - 1));
}

/** @return One direction from two inputs: the one that isn't None, or None if they disagree */
template <typename D>
constexpr D merge_direction(const D a, const D b) {
  if (a == D::None) {
    return b;
  }
  return (b == D::None || b == a) ? a : D::None;
}

/** @return The input of a player that uses both sides' keys (and gamepads) at once */
constexpr PlayerInput merge_inputs(const PlayerInput& a, const PlayerInput& b) {
  return {
    .direction_x = merge_direction(a.direction_x, b.direction_x),
    .direction_y = merge_direction(a.direction_y, b.direction_y),
    .power_hit = a.power_hit || b.power_hit,
  };
}

// Longest address the guest can type ("255.255.255.255:65535")
constexpr std::size_t max_address_length {21};

/** @return True if the character can be part of a typed address */
constexpr bool is_address_char(const char c) {
  return (c >= '0' && c <= '9') || c == '.' || c == ':';
}

} // namespace


Game::Game(const std::optional<net::NetConfig>& net_config, const bool fullscreen) {
  if (fullscreen || settings_.fullscreen) {
    sdl_sys_.set_fullscreen(true);
  }
  txt::language = settings_.language.value_or(system_language());
  sdl_sys_.set_chinese_font_first(txt::language == txt::Language::Zh);
  intro_view_ = std::make_unique<view::IntroView>(sdl_sys_.get_renderer(), sdl_sys_.get_sprite_sheet(),
    sdl_sys_.get_font(), sdl_sys_.get_justgames_logo(), sdl_sys_.get_ctm_logo());
  volley_view_ = std::make_unique<view::VolleyView>(
    sdl_sys_.get_renderer(), sdl_sys_.get_sprite_sheet(), sdl_sys_.get_font());
  create_text_views();

  // By default, both players are controlled by the keyboard
  controller_right_ = std::make_unique<KeyboardController>(FieldSide::Right);
  controller_left_ = std::make_unique<KeyboardController>(FieldSide::Left);

  // Initialize frame time and FPS
  last_frame_timestamp_ = SDL_GetTicksNS();

  // A network game from the command line skips the intro and menus
  if (net_config) {
    start_network_game(*net_config);
  }
}

Game::~Game() {
  if (connection_) {
    connection_->send_bye();
  }
}

void Game::step() {
  // Update network connection state
  update_network();

  // Compile and process events
  const TickInput tick = compile_events();
  // In a network match, the simulation input comes from both machines
  waiting_for_peer_ = false;
  if (state_ == GameState::VolleyGame && network_match_ && rematch_ready_) {
    // After a rematch starts, the other machine may not have it yet (the Ready messages can be lost):
    // keep asking until its first input of this match arrives
    if (network_match_->heard_from_peer()) {
      rematch_ready_.reset();
    } else if (SDL_GetTicks() - last_ready_sent_ms_ >= ready_interval_ms_) {
      connection_->send(net::encode_ready(*rematch_ready_));
      last_ready_sent_ms_ = SDL_GetTicks();
    }
  }
  if (state_ == GameState::VolleyGame && network_match_ && network_match_->state_mismatch()) {
    end_differing_match();
  }
  if (state_ == GameState::VolleyGame && network_match_ && !exchange_network_input(tick)) {
    // The other machine's input for this tick hasn't arrived yet: don't simulate or draw, retry at once
    waiting_for_peer_ = true;
    return;
  }
  // Then apply the simulation input of this frame
  apply_tick_input(tick);

  // Start the frame black over the whole window: the bars beside the game (on wider screens) are not drawn by any
  // view, and must not keep old contents
  SDL_SetRenderDrawColor(sdl_sys_.get_renderer(), 0x00, 0x00, 0x00, 0xFF);
  SDL_RenderClear(sdl_sys_.get_renderer());

  switch (state_) {
  case GameState::Intro:
    intro_state();
    break;
  case GameState::Menu:
    menu_state();
    break;
  case GameState::VolleyGame:
    volley_state(tick);
    break;
  case GameState::NetworkWaiting:
    network_waiting_state(tick);
    break;
  case GameState::NetworkRematch:
    network_rematch_state();
    break;
  case GameState::NetworkNotice:
    network_notice_state();
    break;
  case GameState::NetworkMenu:
    network_menu_state(tick);
    break;
  case GameState::Credits:
    credits_state(tick);
    break;
  case GameState::SideSelect:
    side_select_state(tick);
    break;
  case GameState::SkinSelect:
    skin_select_state(tick);
    break;
  }

  // Always enter the menu state. If the game is not paused, it will return immediately.
  menu_options_state();
  // The intro and main menus have their own music
  update_menu_music();
  // The menus have seen this frame's keys
  menu_input_ = {};

  // Estimate and display FPS
  display_stats();

  SDL_RenderPresent(sdl_sys_.get_renderer());
}

void Game::handle_event(const SDL_Event * event) {
  // SDL_EVENT_QUIT is handled by SDL callbacks in SDL_AppEvent
  if (event->type == SDL_EVENT_KEY_DOWN && (!event->key.repeat || event->key.scancode == keys::erase)) {
    // Possibly meaningful event. Store it and process it later
    std::lock_guard lock(events_mutex_);
    events_queue_.push_back(*event);
  } else if (event->type == SDL_EVENT_TEXT_INPUT && event->text.text != nullptr) {
    std::lock_guard lock(events_mutex_);
    text_queue_ += event->text.text;
  } else if (event->type == SDL_EVENT_GAMEPAD_ADDED
          || event->type == SDL_EVENT_GAMEPAD_REMOVED
          || event->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
    // Gamepads are opened, closed and read on the step thread, so their events go through the queue too.
    std::lock_guard lock(events_mutex_);
    events_queue_.push_back(*event);
  }
}

TickInput Game::compile_events() {
  // Enter / power-hit and pause keys are handled by events to avoid repetitions.
  // Same applies to menu input. It's only cleared once the menus have used it (at the end of step()),
  // so the keys pressed during a step that waits for the other machine and gives up are not lost.
  TickInput tick {};

  // Process all events in the queue
  {
    std::lock_guard lock(events_mutex_);
    for (const auto& event : events_queue_) {
      if (event.type == SDL_EVENT_GAMEPAD_ADDED) {
        add_gamepad(event.gdevice.which);
      }
      else if (event.type == SDL_EVENT_GAMEPAD_REMOVED) {
        remove_gamepad(event.gdevice.which);
      }
      else if (event.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
        // The controller's side gets the hit; an unassigned one can still confirm the menus
        const std::optional<FieldSide> side = gamepad_side(event.gbutton.which);
        switch (event.gbutton.button) {
          case pad::hit:
          case pad::hit_alt:
            if (side == FieldSide::Right) {
              tick.right.power_hit = true;
              menu_input_.enter_right = true;
            }
            else if (side == FieldSide::Left) {
              tick.left.power_hit = true;
              menu_input_.enter_left = true;
            }
            else {
              menu_input_.enter_left = true;
            }
            break;
          case pad::pause:
            // In the controls menu, Start goes back (to the options menu), like Esc
            if (controls_menu_open_) {
              menu_input_.back = true;
            } else {
              tick.pause_toggle = true;
            }
            break;
          case SDL_GAMEPAD_BUTTON_DPAD_UP:
            menu_input_.up = true;
            break;
          case SDL_GAMEPAD_BUTTON_DPAD_DOWN:
            menu_input_.down = true;
            break;
          case SDL_GAMEPAD_BUTTON_DPAD_LEFT:
            menu_input_.left = true;
            menu_input_.side_left[side == FieldSide::Right ? 1 : 0] = true;
            break;
          case SDL_GAMEPAD_BUTTON_DPAD_RIGHT:
            menu_input_.right = true;
            menu_input_.side_right[side == FieldSide::Right ? 1 : 0] = true;
            break;
          default:
            break;
        }
      }
      else if (event.type == SDL_EVENT_KEY_DOWN) {
        if (event.key.repeat) {
          // Only the erase key repeats
          menu_input_.erase = menu_input_.erase || event.key.scancode == keys::erase;
          continue;
        }
        const SDL_Scancode key = event.key.scancode;
        // In the controls menu, Esc goes back (or cancels the new key), and a new key is taken as it is
        if (controls_menu_open_ && key == keys::menu_toggle) {
          menu_input_.back = true;
          continue;
        }
        if (capturing_key_) {
          captured_key_ = key;
          continue;
        }
        if (key == keys::menu_toggle) {
          // When ESC is pressed, the game is paused / unpaused
          tick.pause_toggle = true;
          continue;
        }
        if (key == keys::fps_toggle) {
          enable_stats_ = !enable_stats_;
          continue;
        }
        if (key == keys::fullscreen_toggle) {
          // Local only, like the stats: it's not part of the simulation input
          set_fullscreen(!sdl_sys_.is_fullscreen());
          continue;
        }
        if (key == keys::erase) {
          menu_input_.erase = true;
          continue;
        }
        // The players' keys (configurable): a key may have more than one action if the player bound it so
        const PlayerKeys& p1 = key_bindings_.left;
        const PlayerKeys& p2 = key_bindings_.right;
        if (is_key(p1.hit, key) || is_key(p1.hit_alt, key)) {
          tick.left.power_hit = true;
          menu_input_.enter_left = true;
        }
        if (is_key(p2.hit, key) || is_key(p2.hit_alt, key)) {
          tick.right.power_hit = true;
          menu_input_.enter_right = true;
        }
        menu_input_.up = menu_input_.up || is_key(p1.up, key) || is_key(p2.up, key);
        menu_input_.down = menu_input_.down || is_key(p1.down, key) || is_key(p2.down, key);
        menu_input_.side_left[0] = menu_input_.side_left[0] || is_key(p1.left, key);
        menu_input_.side_left[1] = menu_input_.side_left[1] || is_key(p2.left, key);
        menu_input_.side_right[0] = menu_input_.side_right[0] || is_key(p1.right, key);
        menu_input_.side_right[1] = menu_input_.side_right[1] || is_key(p2.right, key);
        menu_input_.left = menu_input_.left || is_key(p1.left, key) || is_key(p2.left, key);
        menu_input_.right = menu_input_.right || is_key(p1.right, key) || is_key(p2.right, key);
      }
    }
    // Clear the event queue for the next update
    events_queue_.clear();
    menu_input_.text += text_queue_;
    text_queue_.clear();
  }

  // Forget about events and just grab a snapshot of the current keyboard and gamepad state
  const bool* key_state = SDL_GetKeyboardState(nullptr);
  const PadDirections pad_left = gamepad_directions(FieldSide::Left);
  const PadDirections pad_right = gamepad_directions(FieldSide::Right);

  // Convert keys / gamepad from bool to a DirX/DirY object and set the player input directions.
  // Either device moves a player, so the keyboard and gamepad directions are merged.
  const PlayerKeys& p1 = key_bindings_.left;
  const PlayerKeys& p2 = key_bindings_.right;
  tick.left.direction_x = get_input_direction_x(
    is_held(key_state, p1.left) || pad_left.left, is_held(key_state, p1.right) || pad_left.right);
  tick.left.direction_y = get_input_direction_y(
    is_held(key_state, p1.up) || pad_left.up, is_held(key_state, p1.down) || pad_left.down);
  tick.right.direction_x = get_input_direction_x(
    is_held(key_state, p2.left) || pad_right.left, is_held(key_state, p2.right) || pad_right.right);
  tick.right.direction_y = get_input_direction_y(
    is_held(key_state, p2.up) || pad_right.up, is_held(key_state, p2.down) || pad_right.down);

  menu_input_.enter = menu_input_.enter_left || menu_input_.enter_right;
  return tick;
}

Game::PadDirections Game::gamepad_directions(const FieldSide side) const {
  PadDirections dirs {};
  for (const auto& gamepad : gamepads_) {
    if (gamepad.side != side) {
      continue;
    }
    SDL_Gamepad* handle = gamepad.handle.get();
    // D-pad
    dirs.left  = dirs.left  || SDL_GetGamepadButton(handle, SDL_GAMEPAD_BUTTON_DPAD_LEFT);
    dirs.right = dirs.right || SDL_GetGamepadButton(handle, SDL_GAMEPAD_BUTTON_DPAD_RIGHT);
    dirs.up    = dirs.up    || SDL_GetGamepadButton(handle, SDL_GAMEPAD_BUTTON_DPAD_UP);
    dirs.down  = dirs.down  || SDL_GetGamepadButton(handle, SDL_GAMEPAD_BUTTON_DPAD_DOWN);
    // Left stick, past the deadzone
    const int stick_x = SDL_GetGamepadAxis(handle, SDL_GAMEPAD_AXIS_LEFTX);
    const int stick_y = SDL_GetGamepadAxis(handle, SDL_GAMEPAD_AXIS_LEFTY);
    dirs.left  = dirs.left  || stick_x < -pad::stick_deadzone;
    dirs.right = dirs.right || stick_x >  pad::stick_deadzone;
    dirs.up    = dirs.up    || stick_y < -pad::stick_deadzone;
    dirs.down  = dirs.down  || stick_y >  pad::stick_deadzone;
  }
  return dirs;
}

void Game::add_gamepad(const SDL_JoystickID id) {
  // Ignore a controller that's already open (e.g. a duplicate ADDED event)
  if (std::ranges::any_of(gamepads_, [id](const Gamepad& g) { return g.id == id; })) {
    return;
  }
  SDL_Gamepad* handle = SDL_OpenGamepad(id);
  if (handle == nullptr) {
    SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "Could not open gamepad %u: %s",
                static_cast<unsigned>(id), SDL_GetError());
    return;
  }
  // Assign the first free side: the first controller plays left, the second right
  const bool left_taken =
    std::ranges::any_of(gamepads_, [](const Gamepad& g) { return g.side == FieldSide::Left; });
  const bool right_taken =
    std::ranges::any_of(gamepads_, [](const Gamepad& g) { return g.side == FieldSide::Right; });
  std::optional<FieldSide> side;
  if (!left_taken) {
    side = FieldSide::Left;
  }
  else if (!right_taken) {
    side = FieldSide::Right;
  }

  Gamepad gamepad;
  gamepad.handle.reset(handle);
  gamepad.id = id;
  gamepad.side = side;
  gamepads_.push_back(std::move(gamepad));

  SDL_LogInfo(SDL_LOG_CATEGORY_APPLICATION, "Gamepad connected (%s): %s",
              side ? (*side == FieldSide::Left ? "left" : "right") : "unassigned",
              SDL_GetGamepadName(handle));
}

void Game::remove_gamepad(const SDL_JoystickID id) {
  const auto it = std::ranges::find(gamepads_, id, &Gamepad::id);
  if (it == gamepads_.end()) {
    return;
  }
  gamepads_.erase(it);  // Closes the SDL handle (the unique_ptr's deleter)
  SDL_LogInfo(SDL_LOG_CATEGORY_APPLICATION, "Gamepad disconnected");
}

std::optional<FieldSide> Game::gamepad_side(const SDL_JoystickID id) const {
  const auto it = std::ranges::find(gamepads_, id, &Gamepad::id);
  return it != gamepads_.end() ? it->side : std::nullopt;
}

void Game::apply_tick_input(const TickInput& tick) {
  // The game can't be paused during the intro, or while waiting for the other machine.
  // In a volley game, the pause is part of the match (see volley_state).
  // After a network match, the pause only shows the options menu (to leave).
  if (tick.pause_toggle && (state_ == GameState::Menu || state_ == GameState::NetworkRematch)) {
    pause_ = !pause_;
  }
  // Pass the player inputs to the controllers.
  // In a single player match the human plays with either side's keys (or gamepad), on the side they chose: both
  // inputs go to both controllers (the computer's ignores them).
  if (single_player_ && state_ == GameState::VolleyGame && !network_match_) {
    const PlayerInput both = merge_inputs(tick.left, tick.right);
    controller_left_->on_local_input(both);
    controller_right_->on_local_input(both);
    return;
  }
  controller_left_->on_local_input(tick.left);
  controller_right_->on_local_input(tick.right);
}

bool Game::paused() const {
  if (state_ == GameState::VolleyGame) {
    return current_match().paused();
  }
  return pause_;
}

const Match& Game::current_match() const {
  return network_match_ ? network_match_->match() : *match_;
}

void Game::update_network() {
  if (!connection_) {
    return;
  }
  const net::ConnectionState previous_state = connection_->state();
  connection_->update(std::chrono::nanoseconds(SDL_GetTicksNS()));
  const net::ConnectionState state = connection_->state();

  if (state != previous_state) {
    switch (state) {
    case net::ConnectionState::Connected: {
      const net::MatchSetup& setup = connection_->setup();
      SDL_Log("Connected to %s. Match setup: seed %u, input delay %u, speed %u, %u points to win. Playing on the %s",
        connection_->peer_name().c_str(), setup.seed, setup.input_delay, setup.settings.speed,
        setup.settings.win_score,
        connection_->local_side() == FieldSide::Left ? "left" : "right");
      if (state_ == GameState::NetworkWaiting) {
        start_network_match();
      }
      break;
    }
    case net::ConnectionState::Waiting:
      SDL_Log("The guest %s. Waiting for a new guest on UDP port %u",
        connection_->disconnect_reason() == net::DisconnectReason::PeerLeft ? "left" : "stopped answering",
        connection_->local_port());
      end_network_match();
      break;
    case net::ConnectionState::Disconnected:
      SDL_Log("The host %s",
        connection_->disconnect_reason() == net::DisconnectReason::PeerLeft ? "left" : "stopped answering");
      end_network_match();
      break;
    case net::ConnectionState::Connecting:
      break;
    }
  }

  // Pass the other machine's inputs to the match (outside a match, they're not needed).
  // The connection may have been closed above (the guest leaves when the host is gone).
  if (connection_) {
    for (const auto& message : connection_->take_input_messages()) {
      if (network_match_) {
        network_match_->receive_message(message);
      }
      // After a match, inputs of the next one mean that the other machine started it
      if (state_ == GameState::NetworkRematch) {
        const auto input = net::decode_input(message);
        if (input && input->match == static_cast<std::uint8_t>(match_number_ + 1)) {
          peer_started_next_match_ = true;
        }
      }
    }
  }
}

bool Game::exchange_network_input(const TickInput& keyboard) {
  // Either key set controls this machine's player
  const SideInput local {
    .player = {
      .direction_x = keyboard.left.direction_x != DirX::None ? keyboard.left.direction_x : keyboard.right.direction_x,
      .direction_y = keyboard.left.direction_y != DirY::None ? keyboard.left.direction_y : keyboard.right.direction_y,
      .power_hit = keyboard.left.power_hit || keyboard.right.power_hit,
    },
    .pause_toggle = keyboard.pause_toggle,
    // The host's inputs carry its settings: both machines apply a change on the same tick
    .settings = connection_->is_host() ? std::optional {selected_settings()} : std::nullopt,
  };

  bool send_now = network_match_->add_local_input(local);

  // Wait for the other machine's input of this tick, but only for a short time.
  // A short wait is part of the step, so main counts it in the frame time: the next frame starts on time.
  // - The tick can run with a prediction, but it waits a little first (max_wait_before_predicting_):
  //   on a good network the input arrives within that time, and nothing needs to be predicted.
  // - When the tick can't run without the input (max_prediction_ ticks predicted already), the step gives up after
  //   a short wait and main retries at once (to avoid freezing the window). The step that finally runs the tick
  //   starts the frame schedule again, a bit later: that keeps this machine in step with the other one,
  //   without running late frames in a burst.
  const std::uint64_t step_start = SDL_GetTicksNS();
  while (true) {
    const std::uint64_t now = SDL_GetTicksNS();
    // Send a message for each new local input, and re-send now and then while waiting (in case it was lost)
    if (send_now || now - last_input_sent_ >= network_resend_interval_) {
      connection_->send(network_match_->make_message());
      last_input_sent_ = now;
      send_now = false;
    }
    const std::uint64_t waited = now - step_start;
    if (network_match_->ready() && (network_match_->has_remote_input() || waited >= max_wait_before_predicting_)) {
      // The wait tells the fine time sync whether this machine runs too early
      network_match_->record_wait(std::chrono::nanoseconds(waited));
      return true;
    }
    if (!wait_start_) {
      wait_start_ = now;
    }
    const std::uint64_t max_wait = network_match_->ready() ? max_wait_before_predicting_ : max_peer_wait_in_step_;
    if (waited >= max_wait) {
      gave_up_waiting_ = true;
      return false;
    }
    // Wake up as soon as a datagram arrives
    connection_->wait_for_datagram(std::chrono::nanoseconds(max_wait - waited));
    update_network();
    if (!network_match_) {
      return false;  // The match ended while waiting (the other machine left)
    }
  }
}

void Game::record_network_tick(const std::uint64_t now) {
  NetworkWaitStats& stats = wait_stats_;
  if (wait_start_) {
    const std::uint64_t wait = now - *wait_start_;
    ++stats.waits;
    stats.total_wait += wait;
    stats.max_wait = std::max(stats.max_wait, wait);
    if (gave_up_waiting_) {
      ++stats.long_waits;
    }
    wait_start_.reset();
    gave_up_waiting_ = false;
  }
  ++stats.ticks;
  stats.max_predicted = std::max(stats.max_predicted, network_match_->predicted_ticks());

  const std::uint64_t elapsed = now - stats.period_start;
  if (elapsed >= ns_per_second) {
    constexpr double ns_per_ms = 1e6;
    // The tick rate without the slow motion ticks (after a point), which are slow on purpose
    const std::uint64_t normal_time = elapsed > stats.slow_time ? elapsed - stats.slow_time : 0;
    const double rate = normal_time > 0
      ? (stats.ticks - stats.slow_ticks) * static_cast<double>(ns_per_second) / static_cast<double>(normal_time)
      : 0.0;
    const auto ping = connection_->ping();
    SDL_Log("Network: ping %.1f ms, %.1f ticks/s (+%u slow motion), waited %u of %u (total %.1f ms, max %.1f ms, "
            "%u long), %llu rollbacks (%llu ticks again, up to %u predicted), %.2f ticks ahead (slowed %.1f ms), "
            "%u checks matched",
      ping ? std::chrono::duration<double, std::milli>(*ping).count() : 0.0,
      rate, stats.slow_ticks, stats.waits, stats.ticks,
      static_cast<double>(stats.total_wait) / ns_per_ms, static_cast<double>(stats.max_wait) / ns_per_ms,
      stats.long_waits,
      static_cast<unsigned long long>(network_match_->rollbacks() - stats.rollbacks_at_start),
      static_cast<unsigned long long>(network_match_->resimulated_ticks() - stats.resimulated_at_start),
      stats.max_predicted,
      network_match_->ticks_ahead(), static_cast<double>(stats.slowed_down) / ns_per_ms,
      network_match_->matched_checks());
    stats = {
      .period_start = now,
      .rollbacks_at_start = network_match_->rollbacks(),
      .resimulated_at_start = network_match_->resimulated_ticks(),
    };
  }
}

void Game::start_network_game(const net::NetConfig& config) {
  choose_background();
  // The skins aren't sent to the other machine: in a network match, both players look classic on both screens
  volley_view_->set_skins(nullptr, nullptr);
  if (config.role == net::NetConfig::Role::Host) {
    const net::MatchSetup setup {
      .seed = std::random_device{}(),
      .input_delay = config.input_delay,
      .settings = selected_settings(),
      .host_side = config.host_side,
    };
    connection_ = net::Connection::host(config.port, setup);
    host_address_.clear();
    if (const auto ip = net::find_local_address()) {
      const net::PeerAddress address {.ip = *ip, .port = connection_->local_port()};
      SDL_Log("Hosting a network game at %s", address.to_string().c_str());
      // The guest's address row uses the default port when none is typed: show it only if it's another one
      host_address_ = address.to_string();
      if (address.port == net::default_port) {
        host_address_ = host_address_.substr(0, host_address_.rfind(':'));
      }
    } else {
      SDL_Log("Hosting a network game on UDP port %u (local address not found)", connection_->local_port());
    }
  } else {
    connection_ = net::Connection::join(config.address, config.port);
    SDL_Log("Joining the network game at %s:%u", config.address.c_str(), config.port);
  }
  // Wait for the other machine
  pause_ = false;
  frame_counter_ = 0;
  state_ = GameState::NetworkWaiting;
  // The options menu has the row to leave, and the guest can't change the host's settings
  options_view_->set_settings_locked(!connection_->is_host());
}

void Game::start_network_match() {
  const net::MatchSetup& setup = connection_->setup();
  match_number_ = 0;
  start_network_match(setup.seed, setup.settings);
}

void Game::start_network_match(const std::uint32_t seed, const MatchSettings& settings) {
  wait_stats_ = {.period_start = SDL_GetTicksNS()};
  wait_start_.reset();
  gave_up_waiting_ = false;
  match_differs_ = false;
  pause_ = false;
  network_notice_.reset();

  // Both machines must start from exactly the same state: a new match with the shared seed and settings
  network_match_.emplace(connection_->local_side(), connection_->setup().input_delay, max_prediction_,
                         match_number_, seed, settings);
  apply_network_settings(settings);
  enter_volley_game();
}

void Game::enter_network_rematch() {
  state_ = GameState::NetworkRematch;
  rematch_ready_.reset();
  peer_started_next_match_ = false;
  pause_ = false;
  target_frame_duration_ = ns_per_second / target_fps_;
}

void Game::end_differing_match() {
  // Each player would see a different game. It's checked at the start of every step, so a machine that stalls
  // (waiting for inputs that don't come) ends the match too.
  SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,
    "The two machines' matches differ! Found by the state check after tick %u (checked every %u ticks). "
    "The match ends.", *network_match_->state_mismatch() - 1, net::NetworkSession::check_interval_ticks);
  match_differs_ = true;
  sdl_sys_.get_sound()->stop_music();
  enter_network_rematch();
}

void Game::end_network_match() {
  network_match_.reset();
  rematch_ready_.reset();
  sdl_sys_.get_sound()->stop_music();
  pause_ = false;
  frame_counter_ = 0;
  option_menu_select_ = OptionMenuSelection::Speed;
  target_frame_duration_ = ns_per_second / target_fps_;
  network_notice_ = connection_->disconnect_reason();

  if (connection_->is_host()) {
    // Wait for the next guest, with the current settings
    connection_->set_setup_settings(selected_settings());
    state_ = GameState::NetworkWaiting;
  } else {
    // The guest is done with this host: show why, then go back to the local game
    connection_.reset();
    options_view_->set_settings_locked(false);
    notice_end_ms_ = SDL_GetTicks() + notice_duration_ms_;
    state_ = GameState::NetworkNotice;
  }
}

void Game::leave_network_game() {
  SDL_Log("Leaving the network game");
  connection_->send_bye();
  connection_.reset();
  network_match_.reset();
  rematch_ready_.reset();
  network_notice_.reset();
  options_view_->set_settings_locked(false);
  sdl_sys_.get_sound()->stop_music();
  pause_ = false;
  option_menu_select_ = OptionMenuSelection::Speed;
  target_frame_duration_ = ns_per_second / target_fps_;
  frame_counter_ = 0;
  // Back to where it was started from
  if (network_from_menu_) {
    enter_network_menu();
  } else {
    state_ = GameState::Intro;
    intro_view_->start();
  }
}

void Game::leave_local_match() {
  SDL_Log("Leaving the match");
  match_.reset();
  sdl_sys_.get_sound()->stop_music();
  pause_ = false;
  option_menu_select_ = OptionMenuSelection::Speed;
  target_frame_duration_ = ns_per_second / target_fps_;
  // Back to the main menu without intro
  state_ = GameState::Menu;
  menu_view_->start();
  menu_state_ = MenuState::Menu;
  menu_view_->change_selection(player_selection_);
  frame_counter_ = view::MenuView::start_frames + 1;
}

void Game::side_select_state(const TickInput& tick) {
  menu_view_->render(frame_counter_);
  // Esc goes back to the main menu
  if (tick.pause_toggle) {
    state_ = GameState::Menu;
    sdl_sys_.get_sound()->pi();
    return;
  }
  if (menu_input_.left) {
    side_select_ = FieldSide::Left;
  } else if (menu_input_.right) {
    side_select_ = FieldSide::Right;
  }
  side_select_view_->select_side(side_select_ == FieldSide::Left);
  side_select_view_->render();

  // Enter: the human on the chosen side, the computer on the other one, and the main menu fades out to the match
  if (menu_input_.enter) {
    const bool left = side_select_ == FieldSide::Left;
    controller_left_ = left ? std::unique_ptr<PlayerController>(std::make_unique<KeyboardController>(FieldSide::Left))
                            : std::make_unique<ComputerController>(FieldSide::Left);
    controller_right_ = left ? std::unique_ptr<PlayerController>(std::make_unique<ComputerController>(FieldSide::Right))
                             : std::make_unique<KeyboardController>(FieldSide::Right);
    single_player_ = true;
    open_skin_select();
  }
}

void Game::open_skin_select() {
  // The last skins chosen; the computer, a random one that isn't the player's (only the look: local, like the music)
  skin_select_ = settings_.skins;
  for (std::size_t side = 0; side < 2; ++side) {
    skin_cpu_[side] = single_player_ && (side == 0) != (side_select_ == FieldSide::Left);
  }
  for (std::size_t side = 0; side < 2; ++side) {
    if (skin_cpu_[side]) {
      const std::size_t human = skin_select_[1 - side];
      std::uniform_int_distribution<std::size_t> other(1, skin_count - 1);
      skin_select_[side] = (human + other(skin_random_)) % skin_count;
    }
  }
  skin_ready_ = skin_cpu_;
  state_ = GameState::SkinSelect;
  sdl_sys_.get_sound()->pi();
}

void Game::skin_select_state(const TickInput& tick) {
  menu_view_->render(frame_counter_);
  // Esc goes back: to the side of the field in single player, to the main menu with two players
  if (tick.pause_toggle) {
    state_ = single_player_ ? GameState::SideSelect : GameState::Menu;
    sdl_sys_.get_sound()->pi();
    return;
  }
  for (std::size_t side = 0; side < 2; ++side) {
    if (skin_cpu_[side]) {
      continue;
    }
    // In single player, any keys choose; with two players, each one's own keys
    const bool left = single_player_ ? menu_input_.left : menu_input_.side_left[side];
    const bool right = single_player_ ? menu_input_.right : menu_input_.side_right[side];
    const bool hit = single_player_ ? menu_input_.enter : (side == 0 ? menu_input_.enter_left : menu_input_.enter_right);
    if (left != right) {
      skin_select_[side] = (skin_select_[side] + (right ? 1 : skin_count - 1)) % skin_count;
      skin_ready_[side] = false;
      sdl_sys_.get_sound()->pi();
    } else if (hit && !skin_ready_[side]) {
      skin_ready_[side] = true;
      sdl_sys_.get_sound()->pi();
    }
  }
  const std::array<SDL_Texture*, 2> textures {
    sdl_sys_.get_skin_texture(skin_select_[0]), sdl_sys_.get_skin_texture(skin_select_[1])};
  skin_select_view_->set_state(skin_select_, skin_ready_, skin_cpu_, textures);
  skin_select_view_->render(skin_frame_++);

  // Everybody is ready: remember the players' choice, and the main menu fades out to the match
  if (skin_ready_[0] && skin_ready_[1]) {
    for (std::size_t side = 0; side < 2; ++side) {
      if (!skin_cpu_[side]) {
        settings_.skins[side] = skin_select_[side];
      }
    }
    save_settings(settings_);
    volley_view_->set_skins(textures[0], textures[1]);
    state_ = GameState::Menu;
    menu_state_ = MenuState::FadeOut;
    menu_view_->set_state(menu_state_);
    sdl_sys_.get_sound()->pikachu();
  }
}

void Game::credits_state(const TickInput& tick) {
  menu_view_->render(frame_counter_);
  credits_view_->render();
  if (menu_input_.enter || tick.pause_toggle) {
    state_ = GameState::Menu;
    sdl_sys_.get_sound()->pi();
  }
}

void Game::enter_network_menu() {
  state_ = GameState::NetworkMenu;
  // The main menu is drawn below, already shown in full, with its network row selected
  menu_view_->start();
  menu_state_ = MenuState::Menu;
  player_selection_ = MenuPlayerSelection::Network;
  menu_view_->change_selection(player_selection_);
  frame_counter_ = view::MenuView::start_frames + 1;
  network_menu_error_.reset();
}

std::vector<NetworkMenuSelection> Game::network_menu_rows() const {
  if (network_role_select_ == NetworkRoleSelection::Host) {
    return {NetworkMenuSelection::Role, NetworkMenuSelection::Side, NetworkMenuSelection::Start};
  }
  return {NetworkMenuSelection::Role, NetworkMenuSelection::Address, NetworkMenuSelection::Start};
}

void Game::network_menu_state(const TickInput& tick) {
  menu_view_->render(frame_counter_);

  // A game that couldn't start: the message stays until Enter (or Esc)
  if (network_menu_error_) {
    set_text_input(false);
    network_menu_view_->render();
    message_view_->render({*network_menu_error_, txt::str_net_back});
    if (menu_input_.enter || tick.pause_toggle) {
      network_menu_error_.reset();
    }
    return;
  }
  // Esc goes back to the main menu
  if (tick.pause_toggle) {
    set_text_input(false);
    state_ = GameState::Menu;
    sdl_sys_.get_sound()->pi();
    return;
  }

  // Up/down moves to another row (cycling around), among the rows of the chosen role
  const std::vector<NetworkMenuSelection> rows = network_menu_rows();
  const int row_delta = static_cast<int>(menu_input_.down) - static_cast<int>(menu_input_.up);
  if (row_delta != 0) {
    const auto row = std::ranges::find(rows, network_menu_select_);
    const auto count = static_cast<int>(rows.size());
    const int index = row == rows.end() ? 0 : static_cast<int>(row - rows.begin());
    network_menu_select_ = rows[static_cast<std::size_t>(((index + row_delta) % count + count) % count)];
  }

  // Left/right changes the value of the selected row (without cycling)
  const int value_delta = static_cast<int>(menu_input_.right) - static_cast<int>(menu_input_.left);
  if (value_delta != 0) {
    switch (network_menu_select_) {
    case NetworkMenuSelection::Role:
      network_role_select_ = step_option(network_role_select_, value_delta);
      break;
    case NetworkMenuSelection::Side:
      side_opt_select_ = step_option(side_opt_select_, value_delta);
      break;
    case NetworkMenuSelection::Address:
    case NetworkMenuSelection::Start:
      break;
    }
  }

  // Typing the address
  const bool editing = network_role_select_ == NetworkRoleSelection::Join &&
                       network_menu_select_ == NetworkMenuSelection::Address;
  set_text_input(editing);
  if (editing) {
    if (menu_input_.erase && !address_text_.empty()) {
      address_text_.pop_back();
    }
    for (const char c : menu_input_.text) {
      if (is_address_char(c) && address_text_.size() < max_address_length) {
        address_text_.push_back(c);
      }
    }
  }

  network_menu_view_->set_role(network_role_select_);
  network_menu_view_->select_row(network_menu_select_);
  network_menu_view_->select_side(side_opt_select_);
  network_menu_view_->set_address(address_text_, editing);
  network_menu_view_->render();

  // Enter on the start row, or after typing the address, starts the game
  if (menu_input_.enter &&
      (network_menu_select_ == NetworkMenuSelection::Start || network_menu_select_ == NetworkMenuSelection::Address)) {
    start_network_game_from_menu();
  }
}

void Game::start_network_game_from_menu() {
  net::NetConfig config;
  const bool host = network_role_select_ == NetworkRoleSelection::Host;
  if (host) {
    config.role = net::NetConfig::Role::Host;
    config.port = net::default_port;
    // No input delay: rollback hides the latency. It may be chosen from the ping in the future.
    config.input_delay = 0;
    config.host_side = side_opt_select_ == SideSelection::Left ? FieldSide::Left : FieldSide::Right;
  } else {
    const auto address = net::parse_peer_address(address_text_, net::default_port);
    if (!address) {
      network_menu_error_ = txt::str_net_bad_address;
      return;
    }
    config.role = net::NetConfig::Role::Guest;
    const auto& ip = address->ip;
    config.address = std::format("{}.{}.{}.{}", ip[0], ip[1], ip[2], ip[3]);
    config.port = address->port;
  }
  try {
    start_network_game(config);
  } catch (const std::exception& error) {
    SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "The network game could not start: %s", error.what());
    connection_.reset();
    network_menu_error_ = host ? txt::str_net_host_failed : txt::str_net_join_failed;
    return;
  }
  set_text_input(false);
  network_from_menu_ = true;
  sdl_sys_.get_sound()->pikachu();
}

void Game::set_text_input(const bool on) {
  if (on == text_input_on_) {
    return;
  }
  const bool done = on ? SDL_StartTextInput(sdl_sys_.get_window()) : SDL_StopTextInput(sdl_sys_.get_window());
  if (!done) {
    SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "Failed to turn the text input %s: %s", on ? "on" : "off",
                SDL_GetError());
  }
  text_input_on_ = on;
  // Nothing typed before this counts
  std::lock_guard lock(events_mutex_);
  text_queue_.clear();
}

void Game::network_waiting_state(const TickInput& tick) {
  if (tick.pause_toggle) {
    leave_network_game();
    return;
  }
  SDL_SetRenderDrawColor(sdl_sys_.get_renderer(), 0x00, 0x00, 0x00, 0xFF);
  SDL_RenderClear(sdl_sys_.get_renderer());

  std::vector<std::string> lines;
  if (network_notice_) {
    lines.push_back(network_notice_text());
  }
  if (connection_->is_host()) {
    lines.emplace_back(txt::str_net_waiting);
    if (!host_address_.empty()) {
      lines.push_back(std::string(txt::str_net_address) + " " + host_address_);
    } else {
      lines.push_back(std::string(txt::str_net_port) + " " + std::to_string(connection_->local_port()));
    }
  } else {
    lines.push_back(std::string(txt::str_net_connecting) + " " + connection_->peer_name());
  }
  lines.emplace_back(txt::str_net_leave);
  message_view_->render(lines);
}

void Game::network_rematch_state() {
  // The final frame of the match stays on the screen
  volley_view_->render(network_match_->match().frame());

  const auto next_match = static_cast<std::uint8_t>(match_number_ + 1);
  const std::uint64_t now_ms = SDL_GetTicks();
  // Enter asks for a rematch (not while the options menu is open: there, Enter is for the menu)
  if (!rematch_ready_ && menu_input_.enter && !paused()) {
    // The host chooses the seed and the settings of the next match (the guest's are ignored)
    rematch_ready_ = net::ReadyMessage {
      .match = next_match,
      .seed = connection_->is_host() ? std::random_device{}() : 0,
      .settings = selected_settings(),
    };
    last_ready_sent_ms_ = 0;
    sdl_sys_.get_sound()->pi();
  }
  if (rematch_ready_ && now_ms - last_ready_sent_ms_ >= ready_interval_ms_) {
    connection_->send(net::encode_ready(*rematch_ready_));
    last_ready_sent_ms_ = now_ms;
  }
  // Keep sending the inputs of the finished match: the other machine may still need them to finish it
  const std::uint64_t now = SDL_GetTicksNS();
  if (now - last_input_sent_ >= network_resend_interval_) {
    connection_->send(network_match_->make_message());
    last_input_sent_ = now;
  }

  // The other machine wants the rematch: its Ready message (the guest needs the host's: it has the seed
  // and the settings), or the inputs of the next match (it already started it)
  const auto& peer_ready = connection_->peer_ready();
  const bool peer_ready_now = peer_ready && peer_ready->match == next_match;
  const bool peer_wants_rematch = peer_ready_now || (connection_->is_host() && peer_started_next_match_);

  if (rematch_ready_ && peer_wants_rematch) {
    const net::ReadyMessage& start = connection_->is_host() ? *rematch_ready_ : *peer_ready;
    match_number_ = next_match;
    SDL_Log("Rematch: match %u", match_number_);
    start_network_match(start.seed, start.settings);
    return;
  }

  std::vector<std::string> lines;
  if (match_differs_) {
    lines.emplace_back(txt::str_net_match_differs);
  }
  if (rematch_ready_) {
    lines.emplace_back(txt::str_net_rematch_waiting);
  } else {
    if (peer_wants_rematch) {
      lines.emplace_back(txt::str_net_peer_wants_rematch);
    }
    lines.emplace_back(txt::str_net_rematch);
  }
  lines.emplace_back(txt::str_net_options);
  if (!paused()) {
    message_view_->render(lines);
  }
}

void Game::network_notice_state() {
  SDL_SetRenderDrawColor(sdl_sys_.get_renderer(), 0x00, 0x00, 0x00, 0xFF);
  SDL_RenderClear(sdl_sys_.get_renderer());
  message_view_->render({network_notice_text()});

  // Enter skips it
  if (SDL_GetTicks() >= notice_end_ms_ || menu_input_.enter) {
    network_notice_.reset();
    frame_counter_ = 0;
    // Back to where the network game was started from
    if (network_from_menu_) {
      enter_network_menu();
    } else {
      state_ = GameState::Intro;
      intro_view_->start();
    }
  }
}

std::string Game::network_notice_text() const {
  if (!network_notice_) {
    return {};
  }
  return *network_notice_ == net::DisconnectReason::PeerLeft ? txt::str_net_peer_left : txt::str_net_connection_lost;
}

MatchSettings Game::selected_settings() const {
  return {
    .speed = static_cast<std::uint8_t>(std::to_underlying(speed_opt_select_)),
    .win_score = static_cast<std::uint8_t>(win_score_for(points_opt_select_)),
  };
}

void Game::apply_network_settings(const MatchSettings& settings) {
  const auto speed = static_cast<SpeedOptionSelection>(
    std::min<int>(settings.speed, option_count<SpeedOptionSelection> - 1));
  target_fps_ = fps_for(speed);
  win_score_ = settings.win_score;
  if (!connection_->is_host()) {
    // The guest's options menu shows the host's settings (it can't change them)
    speed_opt_select_ = speed;
    points_opt_select_ = points_for(settings.win_score);
  }
}

void Game::choose_background() {
  // One at random for each match, like the music. Only the look: local, not the game's random numbers.
  const std::vector<view::Background> backgrounds = sdl_sys_.get_backgrounds();
  if (backgrounds.empty()) {
    volley_view_->set_background({.image = nullptr, .effect = view::BackgroundEffect::Clouds, .lights = {}}, nullptr);
    return;
  }
  std::uniform_int_distribution<std::size_t> pick(0, backgrounds.size() - 1);
  volley_view_->set_background(backgrounds[pick(skin_random_)], sdl_sys_.get_effects_sheet());
}

void Game::start_volley_game(const std::uint32_t seed) {
  choose_background();
  match_.emplace(seed, win_score_);
  // Initialize controllers
  controller_left_->on_game_start(match_->physics());
  controller_right_->on_game_start(match_->physics());
  enter_volley_game();
}

void Game::enter_volley_game() {
  state_ = GameState::VolleyGame;
  volley_view_->start();
  // Start the music (if enabled)
  if (music_opt_select_ == OnOffSelection::On) {
    sdl_sys_.get_sound()->start_music();
  }
}

void Game::play_player_sound(const PlayerSound sound, const FieldSide side, const float pan) const {
  switch (sound) {
  case PlayerSound::Pika:
    sdl_sys_.get_sound()->pika(side, pan);
    break;
  case PlayerSound::Chu:
    sdl_sys_.get_sound()->chu(side, pan);
    break;
  case PlayerSound::Pipikachu:
    sdl_sys_.get_sound()->pipikachu();
    break;
  default:
    break;
  }
}

void Game::play_sounds(const MatchEvents& events, const Physics& physics) const {
  // Each sound comes from where it happens on the field (stereo panning)
  const auto pan = [](const int x) { return PikaSound::pan_for(x, screen_width); };
  play_player_sound(events.sound_left, FieldSide::Left, pan(physics.player(FieldSide::Left).x()));
  play_player_sound(events.sound_right, FieldSide::Right, pan(physics.player(FieldSide::Right).x()));
  switch (events.ball_sound) {
  case BallSound::Hit:
    sdl_sys_.get_sound()->ball_hit(pan(physics.ball().x()));
    break;
  case BallSound::Ground:
    sdl_sys_.get_sound()->ball_ground(pan(physics.ball().x()));
    break;
  default:
    break;
  }
}

void Game::intro_state() {
  // Render the view and update frame counter
  intro_view_->render(frame_counter_);
  frame_counter_++;
  // Check if the state must change
  if (frame_counter_ >= view::IntroView::max_frames || menu_input_.enter) {
    // Setup stuff for next state
    state_ = GameState::Menu;
    menu_state_ = MenuState::Menu;
    player_selection_ = MenuPlayerSelection::SinglePlayer;
    frame_counter_ = 0;
    menu_view_->start();
  }
}

void Game::menu_state() {
  // Render the view
  menu_view_->render(frame_counter_);

  // If the game is paused (options are on the screen) just render and exit without an update
  if (pause_) {
    return;
  }

  // Update the frame counter
  frame_counter_++;

  // Update menu state
  switch (menu_state_) {
  case MenuState::Menu:
    if (frame_counter_ < view::MenuView::start_frames && menu_input_.enter) {
      // The animation is skipped by pressing enter
      frame_counter_ = view::MenuView::start_frames;
      return;
    }
    // On the first frames, just render the animation (skip input processing).
    if (frame_counter_ <= view::MenuView::start_frames) {
      return;
    }

    // Process input to update the game mode selection (without cycling)
    if (const int delta = static_cast<int>(menu_input_.down) - static_cast<int>(menu_input_.up); delta != 0) {
      constexpr int modes = std::to_underlying(MenuPlayerSelection::Exit) + 1;
      const auto selection = static_cast<MenuPlayerSelection>(
        std::clamp(std::to_underlying(player_selection_) + delta, 0, modes - 1));
      if (selection != player_selection_) {
        player_selection_ = selection;
        menu_view_->change_selection(player_selection_);
        sdl_sys_.get_sound()->pi();
      }
    }

    // Exit: the same as closing the window (main.cpp ends the app on SDL_EVENT_QUIT)
    if (menu_input_.enter && player_selection_ == MenuPlayerSelection::Exit) {
      SDL_Event quit {};
      quit.type = SDL_EVENT_QUIT;
      SDL_PushEvent(&quit);
      return;
    }

    // Config opens the options menu, the same as Esc (which closes it again)
    if (menu_input_.enter && player_selection_ == MenuPlayerSelection::Config) {
      pause_ = true;
      sdl_sys_.get_sound()->pi();
      return;
    }

    // The credits are shown over the main menu
    if (menu_input_.enter && player_selection_ == MenuPlayerSelection::Credits) {
      state_ = GameState::Credits;
      sdl_sys_.get_sound()->pi();
      return;
    }

    // The network game has its own menu
    if (menu_input_.enter && player_selection_ == MenuPlayerSelection::Network) {
      network_menu_select_ = NetworkMenuSelection::Role;
      state_ = GameState::NetworkMenu;
      network_menu_error_.reset();
      sdl_sys_.get_sound()->pi();
      return;
    }

    // Single player: first, the side of the field (the one of the key that confirmed, to start with)
    if (menu_input_.enter && player_selection_ == MenuPlayerSelection::SinglePlayer) {
      side_select_ = menu_input_.enter_right ? FieldSide::Right : FieldSide::Left;
      state_ = GameState::SideSelect;
      sdl_sys_.get_sound()->pi();
      return;
    }

    // Two players: the match starts
    if (menu_input_.enter && player_selection_ == MenuPlayerSelection::MultiPlayer) {
      controller_left_ = std::make_unique<KeyboardController>(FieldSide::Left);
      controller_right_ = std::make_unique<KeyboardController>(FieldSide::Right);
      single_player_ = false;
      open_skin_select();
      return;
    }
    break;
  case MenuState::FadeOut:
    // After fading out completely, change game state to start the game
    if (menu_view_->get_fade_alpha() >= 1.0) {
      // Trigger transition to VolleyGame state
      start_volley_game(std::random_device{}());
    }
    break;
  }
}

void Game::update_menu_music() {
  // From the start of the game to the start of a match: the intro, the main menu and the network menus.
  // A match has the game's music (enter_volley_game); the screens after a network match have none, as before.
  const bool in_menus = state_ == GameState::Intro || state_ == GameState::Menu ||
                        state_ == GameState::NetworkMenu || state_ == GameState::NetworkWaiting ||
                        state_ == GameState::Credits || state_ == GameState::SideSelect ||
                        state_ == GameState::SkinSelect;
  const bool wanted = in_menus && music_opt_select_ == OnOffSelection::On;
  if (wanted == menu_music_on_) {
    return;
  }
  menu_music_on_ = wanted;
  if (wanted) {
    sdl_sys_.get_sound()->start_menu_music();
  } else {
    sdl_sys_.get_sound()->stop_menu_music();
  }
}

void Game::menu_options_state() {
  // The controls menu is part of the options menu: it closes with it
  if (!paused()) {
    controls_menu_open_ = false;
    capturing_key_ = false;
  }
  if (!paused() || state_ == GameState::Intro || state_ == GameState::NetworkWaiting ||
      state_ == GameState::NetworkNotice || state_ == GameState::NetworkMenu) {
    return;
  }
  if (controls_menu_open_) {
    controls_menu_state();
    return;
  }
  // In a network game, the host chooses the speed and points; the guest only sees them
  const bool network = connection_.has_value();
  const bool can_change_settings = !network || connection_->is_host();

  // Opposite keys on the same frame cancel each other
  const int row_delta = static_cast<int>(menu_input_.down) - static_cast<int>(menu_input_.up);
  const int value_delta = static_cast<int>(menu_input_.right) - static_cast<int>(menu_input_.left);

  // Left/right changes the value of the selected option (without cycling).
  // In a network match, the host's new speed and points go in its inputs, so both machines apply them on the
  // same tick (see exchange_network_input and volley_state). Between matches, they're for the next match.
  if (value_delta != 0 && can_change_settings) {
    switch (option_menu_select_) {
    case OptionMenuSelection::Speed:
      if (network) {
        speed_opt_select_ = step_option(speed_opt_select_, value_delta);
      } else {
        change_game_speed(step_option(speed_opt_select_, value_delta));
      }
      break;
    case OptionMenuSelection::Points:
      if (network) {
        points_opt_select_ = step_option(points_opt_select_, value_delta);
      } else {
        change_win_score(step_option(points_opt_select_, value_delta));
      }
      break;
    case OptionMenuSelection::Music:
    case OptionMenuSelection::Screen:
    case OptionMenuSelection::Language:
    case OptionMenuSelection::Controls:
    case OptionMenuSelection::Leave:
      break;
    }
  }
  if (value_delta != 0 && option_menu_select_ == OptionMenuSelection::Music) {
    change_music(step_option(music_opt_select_, value_delta));
  }
  // The screen is local: it can be changed in a network game too
  const ScreenOptionSelection screen =
    sdl_sys_.is_fullscreen() ? ScreenOptionSelection::Fullscreen : ScreenOptionSelection::Window;
  // The language too (only the texts change)
  if (value_delta != 0 && option_menu_select_ == OptionMenuSelection::Language) {
    const auto language = static_cast<LanguageOptionSelection>(std::to_underlying(txt::language));
    const LanguageOptionSelection new_language = step_option(language, value_delta);
    if (new_language != language) {
      change_language(static_cast<txt::Language>(std::to_underlying(new_language)));
    }
  }
  if (value_delta != 0 && option_menu_select_ == OptionMenuSelection::Screen) {
    const ScreenOptionSelection new_screen = step_option(screen, value_delta);
    if (new_screen != screen) {
      set_fullscreen(new_screen == ScreenOptionSelection::Fullscreen);
    }
  }
  // Enter on Controls opens the controls menu
  if (option_menu_select_ == OptionMenuSelection::Controls && menu_input_.enter) {
    controls_menu_open_ = true;
    controls_row_ = view::ControlsView::player_row;
    capturing_key_ = false;
    sdl_sys_.get_sound()->pi();
    // The Enter that opened it is used: the new menu starts without input
    menu_input_ = {};
    controls_menu_state();
    return;
  }
  // Enter on the last row leaves the game
  const bool local_match = !network && state_ == GameState::VolleyGame;
  const bool can_leave = network || local_match;
  if (can_leave && option_menu_select_ == OptionMenuSelection::Leave && menu_input_.enter) {
    if (network) {
      leave_network_game();
    } else {
      leave_local_match();
    }
    return;
  }
  // Up/down moves to another option (cycling around). The row to leave is not there in the main menu.
  const int rows = can_leave ? option_count<OptionMenuSelection> : option_count<OptionMenuSelection> - 1;
  option_menu_select_ = static_cast<OptionMenuSelection>(
    ((std::to_underlying(option_menu_select_) + row_delta) % rows + rows) % rows);

  options_view_->show_leave(can_leave);
  options_view_->select_option(option_menu_select_);
  options_view_->select_speed(speed_opt_select_);
  options_view_->select_points(points_opt_select_);
  options_view_->select_music(music_opt_select_);
  options_view_->select_screen(
    sdl_sys_.is_fullscreen() ? ScreenOptionSelection::Fullscreen : ScreenOptionSelection::Window);
  options_view_->select_language(static_cast<LanguageOptionSelection>(std::to_underlying(txt::language)));

  options_view_->render();
}

void Game::controls_menu_state() {
  using view::ControlsView;
  const auto row_count = static_cast<int>(ControlsView::row_count);
  const auto save = [this] {
    save_key_bindings(key_bindings_);
  };

  if (capturing_key_) {
    // Esc cancels. Esc, F3, F11 and Backspace are fixed: they can't be chosen (the menu keeps waiting).
    if (menu_input_.back) {
      capturing_key_ = false;
      captured_key_.reset();
    } else if (captured_key_) {
      const SDL_Scancode key = *captured_key_;
      captured_key_.reset();
      if (key != keys::fps_toggle && key != keys::fullscreen_toggle && key != keys::erase) {
        const std::size_t action = controls_row_ - ControlsView::first_action_row;
        assign_key(key_bindings_, controls_left_player_, player_actions[action], key);
        save();
        capturing_key_ = false;
        sdl_sys_.get_sound()->pi();
      }
    }
  } else if (menu_input_.back) {
    controls_menu_open_ = false;
    sdl_sys_.get_sound()->pi();
    return;
  } else {
    // Up/down moves to another row (cycling around)
    const int row_delta = static_cast<int>(menu_input_.down) - static_cast<int>(menu_input_.up);
    controls_row_ = static_cast<std::size_t>(
      ((static_cast<int>(controls_row_) + row_delta) % row_count + row_count) % row_count);

    if (controls_row_ == ControlsView::player_row) {
      // Left/right (or Enter) changes the player
      if (menu_input_.left || menu_input_.right || menu_input_.enter) {
        controls_left_player_ = menu_input_.left || (!menu_input_.right && !controls_left_player_);
      }
    } else if (controls_row_ == ControlsView::reset_row) {
      if (menu_input_.enter) {
        key_bindings_ = KeyBindings{};
        save();
        sdl_sys_.get_sound()->pikachu();
      }
    } else if (menu_input_.enter) {
      capturing_key_ = true;
      captured_key_.reset();
    }
  }

  const PlayerKeys& keys = controls_left_player_ ? key_bindings_.left : key_bindings_.right;
  std::array<std::string, ControlsView::action_count> key_names {};
  for (std::size_t action = 0; action < key_names.size(); ++action) {
    key_names[action] = key_display_name(keys.*player_actions[action]);
  }
  controls_view_->set_state(controls_row_, controls_left_player_, key_names, capturing_key_);
  controls_view_->render();
}

void Game::volley_state(const TickInput& tick) {
  // A network match runs with the inputs of both machines (and rolls back if needed), a local one with this tick's
  MatchEvents events;
  if (network_match_) {
    events = network_match_->advance();
    record_network_tick(SDL_GetTicksNS());
  } else {
    events = match_->advance(tick, *controller_left_, *controller_right_);
  }
  const Match& match = current_match();
  volley_view_->render(match.frame());
  play_sounds(events, match.frame().physics);

  if (events.game_over) {
    sdl_sys_.get_sound()->stop_music();
  }
  if (events.finished) {
    if (network_match_) {
      // Both machines end the match after the same (confirmed) tick. Then each player asks for a rematch.
      enter_network_rematch();
      return;
    }
    match_.reset();
    frame_counter_ = 0;
    state_ = GameState::Intro;
    intro_view_->start();
    return;
  }

  // The speed of a network match comes with the host's inputs (the same tick on both machines)
  if (network_match_) {
    apply_network_settings(match.settings());
  }

  // Slow motion after a point. It's ignored while paused, so the options menu runs at normal speed.
  const bool slow_motion = match.slow_motion() && !match.paused();
  target_frame_duration_ = ns_per_second / (slow_motion ? slow_motion_fps_ : target_fps_);
  if (network_match_ && slow_motion) {
    // Left out of the logged tick rate: they're slow on purpose
    ++wait_stats_.slow_ticks;
    wait_stats_.slow_time += target_frame_duration_;
  }
  if (network_match_) {
    // A machine ahead of the other one makes its frames a bit longer (time sync)
    const auto extra = static_cast<std::uint64_t>(
      network_match_->take_frame_stretch(std::chrono::nanoseconds(target_frame_duration_)).count()
    );
    target_frame_duration_ += extra;
    wait_stats_.slowed_down += extra;
  }
}

void Game::display_stats() {
  // First, estimate the current FPS
  const std::uint64_t cur_frame_timestamp = SDL_GetTicksNS();
  const std::uint64_t frame_time = cur_frame_timestamp - last_frame_timestamp_;
  current_fps_ = 1000000000.0f / static_cast<float>(frame_time);
  last_frame_timestamp_ = cur_frame_timestamp;
  // SDL_Log("FPS: %.1f", current_fps_);

  // Only display if enabled. The ping only in a network game, once it's measured.
  if (enable_stats_) {
    stats_view_->render(current_fps_, connection_ ? connection_->ping() : std::nullopt);
  }
}

void Game::sleep(const std::uint64_t duration) {
  const std::uint64_t end = SDL_GetTicksNS() + duration;
  if (connection_) {
    // The Pong will come while this machine listens (on a LAN, well before the end of the sleep)
    connection_->send_ping(std::chrono::nanoseconds(SDL_GetTicksNS()));
  }
  while (connection_) {
    const std::uint64_t now = SDL_GetTicksNS();
    if (now + precise_sleep_margin_ >= end) {
      break;
    }
    if (!connection_->wait_for_datagram(std::chrono::nanoseconds(end - precise_sleep_margin_ - now))) {
      break;  // Nothing came (or the wait failed): sleep the rest
    }
    // The guest may leave the network game here (the host left): connection_ is then empty
    update_network();
  }
  const std::uint64_t now = SDL_GetTicksNS();
  if (now < end) {
    SDL_DelayPrecise(end - now);
  }
}

void Game::change_game_speed(const SpeedOptionSelection speed) {
  speed_opt_select_ = speed;
  target_fps_ = fps_for(speed);
  target_frame_duration_ = ns_per_second / target_fps_;
}

void Game::change_win_score(const PointsOptionSelection win_points) {
  points_opt_select_ = win_points;
  win_score_ = win_score_for(win_points);
  // Also for the game being played (options menu of a local game)
  if (match_) {
    match_->set_win_score(win_score_);
  }
}

void Game::create_text_views() {
  SDL_Renderer* renderer = sdl_sys_.get_renderer();
  SDL_Texture* sprites = sdl_sys_.get_sprite_sheet();
  TTF_Font* font = sdl_sys_.get_font();
  menu_view_ = std::make_unique<view::MenuView>(
    renderer, sprites, font, sdl_sys_.get_lemon_tile());
  controls_view_ = std::make_unique<view::ControlsView>(renderer, sprites, font);
  credits_view_ = std::make_unique<view::CreditsView>(renderer, sprites, font);
  side_select_view_ = std::make_unique<view::SideSelectView>(renderer, sprites, font);
  skin_select_view_ = std::make_unique<view::SkinSelectView>(renderer, sprites, font);
  options_view_ = std::make_unique<view::OptionsView>(renderer, sprites, font);
  stats_view_ = std::make_unique<view::StatsView>(renderer, sprites, font);
  message_view_ = std::make_unique<view::MessageView>(renderer, sprites, font);
  network_menu_view_ = std::make_unique<view::NetworkMenuView>(renderer, sprites, font);

  // The options shown (also set on every frame of the options menu)
  options_view_->select_option(option_menu_select_);
  options_view_->select_speed(speed_opt_select_);
  options_view_->select_points(points_opt_select_);
  options_view_->select_music(music_opt_select_);
  options_view_->select_language(static_cast<LanguageOptionSelection>(std::to_underlying(txt::language)));
  // The guest of a network game can't change the speed and points
  options_view_->set_settings_locked(connection_.has_value() && !connection_->is_host());
}

void Game::change_language(const txt::Language language) {
  txt::language = language;
  sdl_sys_.set_chinese_font_first(language == txt::Language::Zh);
  settings_.language = language;
  save_settings(settings_);
  create_text_views();
  volley_view_->load_texts();
  // The main menu, as it was: shown in full (the animation already played) with the same row selected
  menu_view_->start();
  menu_view_->change_selection(player_selection_);
}

void Game::set_fullscreen(const bool fullscreen) {
  sdl_sys_.set_fullscreen(fullscreen);
  // The one asked for: the window may take a moment to change (on Wayland, for one)
  settings_.fullscreen = fullscreen;
  save_settings(settings_);
}

void Game::change_music(const OnOffSelection music) {
  if (music == music_opt_select_) {
    return;
  }
  music_opt_select_ = music;
  switch (music) {
  case OnOffSelection::On:
    // Only start the music if inside a game
    if (state_ == GameState::VolleyGame) {
      sdl_sys_.get_sound()->start_music();
    }
    break;
  case OnOffSelection::Off:
    sdl_sys_.get_sound()->stop_music();
    break;
  }
}

unsigned int Game::fps_for(const SpeedOptionSelection speed) {
  switch (speed) {
  case SpeedOptionSelection::Slow:
    return 20;
  case SpeedOptionSelection::Medium:
    return 25;
  case SpeedOptionSelection::Fast:
    return 30;
  }
  return 25;
}

int Game::win_score_for(const PointsOptionSelection points) {
  switch (points) {
  case PointsOptionSelection::Five:
    return 5;
  case PointsOptionSelection::Ten:
    return 10;
  case PointsOptionSelection::Fifteen:
    return 15;
  }
  return 15;
}

PointsOptionSelection Game::points_for(const int win_score) {
  if (win_score <= 5) {
    return PointsOptionSelection::Five;
  }
  return win_score <= 10 ? PointsOptionSelection::Ten : PointsOptionSelection::Fifteen;
}

} // namespace pika
