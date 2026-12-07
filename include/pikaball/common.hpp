#ifndef PIKA_COMMON_HPP
#define PIKA_COMMON_HPP

#include <cstdint>
#include <string>

namespace pika {

// Screen dimensions
// TODO: Take this from config file?
static constexpr int screen_width = 432;
static constexpr int screen_height = 304;
static constexpr int screen_h_width = screen_width / 2;
static constexpr int screen_h_height = screen_height / 2;
static constexpr char window_name [] = "PIK-ACHOO Volley";

static constexpr std::uint64_t ns_per_second = 1000000000;


// Texts of the game, in Spanish, English and Japanese
namespace txt {

/** Languages of the texts. The game starts in the system's language (Spanish if it isn't one of these). */
enum class Language {
  Es,
  En,
  Ja,
};

/** The language the texts are shown in (only the screen: it doesn't change the game or a network match) */
inline Language language {Language::Es};

/** A text in every language. It becomes a std::string in the current one. */
struct Text {
  const char* es;
  const char* en;
  const char* ja;

  [[nodiscard]] const char* c_str() const {
    switch (language) {
      case Language::En: return en;
      case Language::Ja: return ja;
      case Language::Es: break;
    }
    return es;
  }
  // NOLINTNEXTLINE(google-explicit-constructor): used where a std::string is expected, like the old char arrays
  operator std::string() const {
    return c_str();
  }
};

// Main menu title, and the line above it
inline constexpr Text str_title_top {"PIK-ACHOO", "PIK-ACHOO", "PIK-ACHOO"};
inline constexpr Text str_title_bottom {"Volley", "Volley", "Volley"};
inline constexpr Text str_tournament_top {"Torneo de", "PIK-ACHOO Volley", "PIK-ACHOO Volley"};
inline constexpr Text str_tournament_bottom {"PIK-ACHOO Volley", "Tournament", "トーナメント"};

// Main menu rows (one per MenuPlayerSelection, in its order)
inline constexpr Text str_menu_1p {"1 Jugador", "1 Player", "1人プレイ"};
inline constexpr Text str_menu_2p {"2 Jugadores", "2 Players", "2人プレイ"};
inline constexpr Text str_menu_network {"En red", "Network", "ネット対戦"};
inline constexpr Text str_menu_config {"Config", "Config", "設定"};
inline constexpr Text str_menu_credits {"Créditos", "Credits", "クレジット"};
inline constexpr Text str_menu_exit {"Salir", "Exit", "終了"};

// Credits screen: the title, then the lines
inline constexpr Text str_credits_title {"Créditos", "Credits", "クレジット"};
inline constexpr Text str_credits_original {"(C) 1997 SACHISOFT / SAWAYAKAN Programmers", "(C) 1997 SACHISOFT / SAWAYAKAN Programmers", "(C) 1997 SACHISOFT / SAWAYAKAN Programmers"};
inline constexpr Text str_credits_revamped {"(C) 2025 BUTAKUS / MurciaLanParty", "(C) 2025 BUTAKUS / MurciaLanParty", "(C) 2025 BUTAKUS / MurciaLanParty"};
inline constexpr Text str_credits_pikachoo {"(C) 2026 JUSTGAMES.ES / FELISUCO", "(C) 2026 JUSTGAMES.ES / FELISUCO", "(C) 2026 JUSTGAMES.ES / FELISUCO"};

// Options menu
inline constexpr Text str_options {"Opciones", "Options", "オプション"};
inline constexpr Text str_opt_music {"Música", "Music", "音楽"};
inline constexpr Text str_opt_speed {"Velocidad", "Speed", "スピード"};
inline constexpr Text str_opt_points {"Puntos", "Points", "ポイント"};
inline constexpr Text str_on {"ON", "ON", "ON"};
inline constexpr Text str_off {"OFF", "OFF", "OFF"};
inline constexpr Text str_slow {"Lento", "Slow", "おそい"};
inline constexpr Text str_medium {"Medio", "Medium", "ふつう"};
inline constexpr Text str_fast {"Rápido", "Fast", "はやい"};
inline constexpr Text str_5_pts {"5", "5", "5"};
inline constexpr Text str_10_pts {"10", "10", "10"};
inline constexpr Text str_15_pts {"15", "15", "15"};
inline constexpr Text str_opt_leave {"Salir", "Leave", "やめる"};
inline constexpr Text str_opt_controls {"Controles", "Controls", "操作設定"};
inline constexpr Text str_opt_screen {"Pantalla", "Screen", "画面"};
inline constexpr Text str_window {"Ventana", "Window", "ウィンドウ"};
inline constexpr Text str_fullscreen {"Completa", "Full", "フル"};
inline constexpr Text str_opt_language {"Idioma", "Language", "言語"};
inline constexpr Text str_lang_es {"Español", "Español", "Español"};
inline constexpr Text str_lang_en {"English", "English", "English"};
inline constexpr Text str_lang_ja {"日本語", "日本語", "日本語"};

// Controls menu
inline constexpr Text str_ctl_title {"Controles", "Controls", "操作設定"};
inline constexpr Text str_ctl_player {"Jugador", "Player", "プレイヤー"};
inline constexpr Text str_ctl_left_player {"Izquierdo", "Left", "左"};
inline constexpr Text str_ctl_right_player {"Derecho", "Right", "右"};
inline constexpr Text str_ctl_left {"Izquierda", "Left", "左"};
inline constexpr Text str_ctl_right {"Derecha", "Right", "右"};
inline constexpr Text str_ctl_up {"Arriba", "Up", "上"};
inline constexpr Text str_ctl_down {"Abajo", "Down", "下"};
inline constexpr Text str_ctl_hit {"Golpe", "Hit", "打つ"};
inline constexpr Text str_ctl_hit_alt {"Golpe 2", "Hit 2", "打つ 2"};
inline constexpr Text str_ctl_reset {"Restablecer", "Reset", "リセット"};
inline constexpr Text str_ctl_press_key {"Pulsa una tecla", "Press a key", "キーを押して"};
inline constexpr Text str_ctl_no_key {"Ninguna", "None", "なし"};
inline constexpr Text str_ctl_help {"Enter: cambiar   Esc: volver", "Enter: change   Esc: back", "Enter: 変更   Esc: 戻る"};
inline constexpr Text str_ctl_help_capture {"Pulsa la tecla nueva   Esc: cancelar", "Press the new key   Esc: cancel", "新しいキーを押して   Esc: キャンセル"};

// Side hint of the main menu (with the hit keys of each side)
inline constexpr Text str_hint_left {"Izquierda", "Left", "左"};
inline constexpr Text str_hint_right {"Derecha", "Right", "右"};

// Network game
inline constexpr Text str_net_waiting {"Esperando a otro jugador", "Waiting for another player", "対戦相手を待っています"};
inline constexpr Text str_net_address {"Dirección", "Address", "アドレス"};
inline constexpr Text str_net_port {"Puerto UDP", "UDP port", "UDPポート"};
inline constexpr Text str_net_connecting {"Conectando con", "Connecting to", "接続中:"};
inline constexpr Text str_net_peer_left {"El otro jugador se ha ido", "The other player left", "相手が退出しました"};
inline constexpr Text str_net_connection_lost {"Se ha perdido la conexión", "Connection lost", "接続が切れました"};
inline constexpr Text str_net_rematch {"Enter: revancha", "Enter: rematch", "Enter: 再戦"};
inline constexpr Text str_net_rematch_waiting {"Esperando al rival", "Waiting for the rival", "相手を待っています"};
inline constexpr Text str_net_peer_wants_rematch {"El rival pide revancha", "The rival wants a rematch", "相手が再戦を希望しています"};
inline constexpr Text str_net_match_differs {"Error de sincronización", "Sync error", "同期エラー"};
inline constexpr Text str_net_options {"Esc: opciones", "Esc: options", "Esc: オプション"};
inline constexpr Text str_net_leave {"Esc: salir", "Esc: leave", "Esc: 退出"};

// Menu of the network game
inline constexpr Text str_net_menu {"En red", "Network", "ネット対戦"};
inline constexpr Text str_net_role {"Partida", "Game", "ゲーム"};
inline constexpr Text str_net_host {"Crear", "Host", "作成"};
inline constexpr Text str_net_join {"Unirse", "Join", "参加"};
inline constexpr Text str_net_side {"Lado", "Side", "サイド"};
inline constexpr Text str_net_left {"Izquierda", "Left", "左"};
inline constexpr Text str_net_right {"Derecha", "Right", "右"};
inline constexpr Text str_net_start {"Empezar", "Start", "開始"};
inline constexpr Text str_net_bad_address {"Dirección no válida", "Invalid address", "無効なアドレス"};
inline constexpr Text str_net_host_failed {"No se pudo crear", "Could not host", "作成できませんでした"};
inline constexpr Text str_net_join_failed {"No se pudo conectar", "Could not connect", "接続できませんでした"};
inline constexpr Text str_net_back {"Enter: volver", "Enter: back", "Enter: 戻る"};

} // namespace pika::txt

} // namespace pika

#endif // PIKA_COMMON_HPP
