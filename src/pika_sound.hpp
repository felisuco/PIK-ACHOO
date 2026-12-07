#ifndef PIKA_SOUND_HPP
#define PIKA_SOUND_HPP

#include "SDL3/SDL_audio.h"
#include "SDL3_mixer/SDL_mixer.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <memory>
#include <random>
#include <string>

#include "resources.hpp"
#include "sdl_error.hpp"
#include <pikaball/physics/physics_common.hpp>  // For FieldSide

namespace pika {

/**
 * Game audio: owns the SDL_mixer mixer (on the default playback device),
 * the loaded sounds and music, and the tracks that play them.
 * It is responsible for calling MIX_Init and MIX_Quit.
 */
class PikaSound {
public:
  PikaSound(PikaSound const&) = delete;
  PikaSound(PikaSound &&) = delete;
  PikaSound &operator=(PikaSound const&) = delete;
  PikaSound &operator=(PikaSound &&) = delete;

  /**
   * Initialize SDL_mixer, open the default audio device and load all sounds.
   * Throws if any step fails.
   */
  PikaSound() {
    if (!MIX_Init()) {
      throw sdl_error("Failed to init SDL_mixer");
    }
    // The destructor doesn't run if the constructor throws, so clean up manually
    try {
      init();
    } catch (...) {
      shutdown();
      throw;
    }
  }

  ~PikaSound() {
    shutdown();
  }

  /** Play the "Pi" sound used in the main menu */
  void pi() const {
    MIX_SetTrackAudio(general_track_, sound_pi_.get());
    MIX_PlayTrack(general_track_, {});
  }

  /** Play the "Pika!" sound (when a player power-hits)
   * @param side The side of the player that triggered the sound.
   *             Used to select the appropriate sound channel.
   * @param pan Stereo position of the player: -1 (left edge), 0 (net) to 1 (right edge). See pan_for().
   */
  void pika(const FieldSide& side, const float pan) const {
    play_panned(player_track(side), sound_pika_.get(), pan);
  }

  /** Play the "Chu" sound (when a player jumps or dives)
   * @param side The side of the player that triggered the sound.
   *             Used to select the appropriate sound channel.
   * @param pan Stereo position of the player: -1 (left edge), 0 (net) to 1 (right edge). See pan_for().
   */
  void chu(const FieldSide& side, const float pan) const {
    play_panned(player_track(side), sound_chu_.get(), pan);
  }

  /** Play the "Pikachu" sound (when a game starts) */
  void pikachu() const {
    MIX_SetTrackAudio(general_track_, sound_pikachu_.get());
    MIX_PlayTrack(general_track_, {});
  }

  /** Play the "PiPikachu" sound (when a game ends)
   * TODO: Add FieldSide??
   */
  void pipikachu() const {
    MIX_SetTrackAudio(general_track_, sound_pipikachu_.get());
    MIX_PlayTrack(general_track_, {});
  }

  /** Play the "Ball hit" sound (when a player power-hits the ball)
   * @param pan Stereo position of the ball: -1 (left edge), 0 (net) to 1 (right edge). See pan_for().
   */
  void ball_hit(const float pan) const {
    play_panned(ball_track_, sound_ball_hit_.get(), pan);
  }

  /** Play the sound when the ball touches the ground
   * @param pan Stereo position of the ball: -1 (left edge), 0 (net) to 1 (right edge). See pan_for().
   */
  void ball_ground(const float pan) const {
    play_panned(ball_track_, sound_ball_ground_.get(), pan);
  }

  /**
   * Stereo position of something at a horizontal position of the field
   * @param x Horizontal position, in screen pixels (0 is the left edge, the net is in the middle)
   * @param width Width of the field, in screen pixels
   * @return -1 at the left edge, 0 at the net, 1 at the right edge (clamped)
   */
  [[nodiscard]] static constexpr float pan_for(const int x, const int width) {
    const float half = static_cast<float>(width) / 2.0f;
    return std::clamp((static_cast<float>(x) - half) / half, -1.0f, 1.0f);
  }

  /**
   * Start the music of a match: one of the songs, at random, but not the one that played last.
   * Uses its own random numbers: the game's ones must stay the same on both machines of a network game.
   */
  void start_music() {
    std::size_t song = std::uniform_int_distribution<std::size_t>(0, music_game_.size() - 1)(music_random_);
    if (music_game_.size() > 1 && song == last_song_) {
      song = (song + 1) % music_game_.size();
    }
    last_song_ = song;
    MIX_SetTrackAudio(music_track_, music_game_[song].get());
    const SDL_PropertiesID play_properties = SDL_CreateProperties();
    SDL_SetNumberProperty(play_properties, MIX_PROP_PLAY_LOOPS_NUMBER, -1);
    MIX_PlayTrack(music_track_, play_properties);
    SDL_DestroyProperties(play_properties);
  }

  void pause_music() const {
    MIX_PauseTrack(music_track_);
  }
  void resume_music() const {
    MIX_ResumeTrack(music_track_);
  }

  void stop_music() const {
    MIX_StopTrack(music_track_, MIX_TrackMSToFrames(music_track_, 200));
  }

  /** Start the menus music, looping, with a short fade in */
  void start_menu_music() const {
    const SDL_PropertiesID play_properties = SDL_CreateProperties();
    SDL_SetNumberProperty(play_properties, MIX_PROP_PLAY_LOOPS_NUMBER, -1);
    SDL_SetNumberProperty(play_properties, MIX_PROP_PLAY_FADE_IN_MILLISECONDS_NUMBER, 400);
    MIX_PlayTrack(menu_music_track_, play_properties);
    SDL_DestroyProperties(play_properties);
  }

  /** Stop the menus music, with a short fade out */
  void stop_menu_music() const {
    MIX_StopTrack(menu_music_track_, MIX_TrackMSToFrames(menu_music_track_, 300));
  }

private:
  using MIX_Mixer_ptr = std::unique_ptr<MIX_Mixer, decltype(&MIX_DestroyMixer)>;
  using MIX_Audio_ptr = std::unique_ptr<MIX_Audio, decltype(&MIX_DestroyAudio)>;

  static constexpr SDL_AudioSpec audio_spec_ {
    .format = SDL_AUDIO_F32,
    .channels = 2,
    .freq = 44100,
  };

  MIX_Mixer_ptr mixer_ {nullptr, MIX_DestroyMixer};

  // Sound chunks
  MIX_Audio_ptr sound_pi_ {nullptr, MIX_DestroyAudio};
  MIX_Audio_ptr sound_pika_ {nullptr, MIX_DestroyAudio};
  MIX_Audio_ptr sound_chu_ {nullptr, MIX_DestroyAudio};
  MIX_Audio_ptr sound_pikachu_ {nullptr, MIX_DestroyAudio};
  MIX_Audio_ptr sound_pipikachu_ {nullptr, MIX_DestroyAudio};
  MIX_Audio_ptr sound_ball_hit_ {nullptr, MIX_DestroyAudio};
  MIX_Audio_ptr sound_ball_ground_ {nullptr, MIX_DestroyAudio};
  // The songs of the matches (see start_music)
  std::array<MIX_Audio_ptr, 3> music_game_ {
    MIX_Audio_ptr{nullptr, MIX_DestroyAudio}, MIX_Audio_ptr{nullptr, MIX_DestroyAudio},
    MIX_Audio_ptr{nullptr, MIX_DestroyAudio}};
  std::mt19937 music_random_ {std::random_device{}()};
  // The song that played last (none yet: out of range)
  std::size_t last_song_ {music_game_.size()};
  MIX_Audio_ptr music_menu_ {nullptr, MIX_DestroyAudio};

  // Gain of the far channel when a sound is at an edge of the field (the near channel stays at 1).
  // Not a hard pan: the far ear still hears it, which sounds natural on headphones.
  static constexpr float min_side_gain_ {0.4f};

  // Audio tracks. Non-owning: they are owned (and destroyed) by the mixer.
  MIX_Track* general_track_ {nullptr};
  MIX_Track* pika_left_track_ {nullptr};
  MIX_Track* pika_right_track_ {nullptr};
  MIX_Track* ball_track_ {nullptr};
  MIX_Track* music_track_ {nullptr};
  MIX_Track* menu_music_track_ {nullptr};

  /**
   * Create the mixer, load all sounds and create the tracks (constructor body).
   * Throws on failure.
   */
  void init() {
    // Create the mixer. This opens the default playback device itself.
    mixer_.reset(MIX_CreateMixerDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &audio_spec_));
    if (!mixer_) {
      throw sdl_error("Failed to open audio device");
    }

    // Load sounds
    sound_pi_ = load_audio(sound_pi_filename);
    sound_pika_ = load_audio(sound_pika_filename);
    sound_chu_ = load_audio(sound_chu_filename);
    sound_pikachu_ = load_audio(sound_pikachu_filename);
    sound_pipikachu_ = load_audio(sound_pipikachu_filename);
    sound_ball_hit_ = load_audio(sound_ball_hit_filename);
    sound_ball_ground_ = load_audio(sound_ball_ground_filename);
    // Long songs: decoded as they play, not all at once in memory (each would take ~75 MB)
    music_game_[0] = load_audio(music_game_1_filename, false);
    music_game_[1] = load_audio(music_game_2_filename, false);
    music_game_[2] = load_audio(music_game_3_filename, false);
    music_menu_ = load_audio(music_menu_filename, false);

    // Initialize tracks
    general_track_ = create_track();
    pika_left_track_ = create_track();
    pika_right_track_ = create_track();
    ball_track_ = create_track();
    music_track_ = create_track();
    menu_music_track_ = create_track();

    // Setup music track and volume
    // The match music track gets its song on each start (start_music)
    MIX_SetTrackGain(music_track_, 0.8);
    MIX_SetTrackAudio(menu_music_track_, music_menu_.get());
    MIX_SetTrackGain(menu_music_track_, 0.8);

    // The player and ball tracks are panned on each play (play_panned). The rest stay centered.
  }

  /** @return The track of a player's sounds */
  [[nodiscard]] MIX_Track* player_track(const FieldSide side) const {
    return side == FieldSide::Left ? pika_left_track_ : pika_right_track_;
  }

  /**
   * Play a sound on a track, panned to a stereo position
   * @param track The track that plays it
   * @param audio The sound
   * @param pan -1 (left) to 1 (right). The far channel fades linearly down to min_side_gain_.
   */
  void play_panned(MIX_Track* track, MIX_Audio* audio, const float pan) const {
    const float fade = 1.0f - min_side_gain_;
    const MIX_StereoGains gains {
      .left = 1.0f - fade * std::max(pan, 0.0f),
      .right = 1.0f - fade * std::max(-pan, 0.0f),
    };
    MIX_SetTrackStereo(track, &gains);
    MIX_SetTrackAudio(track, audio);
    MIX_PlayTrack(track, {});
  }

  /** Release all resources in reverse creation order, then quit SDL_mixer. */
  void shutdown() noexcept {
    // Tracks are owned by the mixer: MIX_DestroyMixer destroys them
    general_track_ = nullptr;
    pika_left_track_ = nullptr;
    pika_right_track_ = nullptr;
    ball_track_ = nullptr;
    music_track_ = nullptr;
    menu_music_track_ = nullptr;

    music_menu_.reset();
    for (MIX_Audio_ptr& song : music_game_) {
      song.reset();
    }
    sound_ball_ground_.reset();
    sound_ball_hit_.reset();
    sound_pipikachu_.reset();
    sound_pikachu_.reset();
    sound_chu_.reset();
    sound_pika_.reset();
    sound_pi_.reset();
    mixer_.reset();
    MIX_Quit();
  }

  /**
   * @param predecode True: decode it all now (short sounds). False: decode it while it plays (long music).
   */
  [[nodiscard]] MIX_Audio_ptr load_audio(const char* filename, const bool predecode = true) const {
    MIX_Audio_ptr chunk {
      MIX_LoadAudio_IO(mixer_.get(), load_resource(filename), predecode, true),
      MIX_DestroyAudio
    };
    if (!chunk) {
      throw sdl_error(std::string("Failed to load sound '") + filename + "'");
    }
    return chunk;
  }

  [[nodiscard]] MIX_Track* create_track() const {
    MIX_Track* track = MIX_CreateTrack(mixer_.get());
    if (track == nullptr) {
      throw sdl_error("Failed to create audio track");
    }
    return track;
  }
};

} // namespace pika

#endif // PIKA_SOUND_HPP
