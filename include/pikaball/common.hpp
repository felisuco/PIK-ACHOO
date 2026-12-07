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


// Texts of the game, in Spanish, English, Japanese and Korean
// The game's version (from CMake), shown in the main menu
#ifdef PIKA_VERSION
inline constexpr char version[] = "v" PIKA_VERSION;
#else
inline constexpr char version[] = "dev";
#endif

namespace txt {

/** Languages of the texts. The game starts in the system's language (Spanish if it isn't one of these). */
enum class Language {
  Es,
  En,
  Ja,
  Ko,
};

/** The language the texts are shown in (only the screen: it doesn't change the game or a network match) */
inline Language language {Language::Es};

/** A text in every language. It becomes a std::string in the current one. */
struct Text {
  const char* es;
  const char* en;
  const char* ja;
  const char* ko;

  [[nodiscard]] const char* c_str() const {
    switch (language) {
      case Language::En: return en;
      case Language::Ja: return ja;
      case Language::Ko: return ko;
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
inline constexpr Text str_title_top {"PIK-ACHOO", "PIK-ACHOO", "PIK-ACHOO", "PIK-ACHOO"};
inline constexpr Text str_title_bottom {"Volley", "Volley", "Volley", "Volley"};
inline constexpr Text str_tournament_top {"Torneo de", "PIK-ACHOO Volley", "PIK-ACHOO Volley", "PIK-ACHOO Volley"};
inline constexpr Text str_tournament_bottom {"PIK-ACHOO Volley", "Tournament", "トーナメント", "토너먼트"};

// Main menu rows (one per MenuPlayerSelection, in its order)
inline constexpr Text str_menu_1p {"1 Jugador", "1 Player", "1人プレイ", "1인 플레이"};
inline constexpr Text str_menu_2p {"2 Jugadores", "2 Players", "2人プレイ", "2인 플레이"};
inline constexpr Text str_menu_network {"En red", "Network", "ネット対戦", "네트워크 대전"};
inline constexpr Text str_menu_config {"Config", "Config", "設定", "설정"};
inline constexpr Text str_menu_credits {"Créditos", "Credits", "クレジット", "크레딧"};
inline constexpr Text str_menu_exit {"Salir", "Exit", "終了", "종료"};

// Credits screen: the title, then the lines
inline constexpr Text str_credits_title {"Créditos", "Credits", "クレジット", "크레딧"};
inline constexpr Text str_credits_original {"(C) 1997 SACHISOFT / SAWAYAKAN Programmers", "(C) 1997 SACHISOFT / SAWAYAKAN Programmers", "(C) 1997 SACHISOFT / SAWAYAKAN Programmers", "(C) 1997 SACHISOFT / SAWAYAKAN Programmers"};
inline constexpr Text str_credits_revamped {"(C) 2025 BUTAKUS / MurciaLanParty", "(C) 2025 BUTAKUS / MurciaLanParty", "(C) 2025 BUTAKUS / MurciaLanParty", "(C) 2025 BUTAKUS / MurciaLanParty"};
inline constexpr Text str_credits_pikachoo {"(C) 2026 JUSTGAMES.ES / FELISUCO", "(C) 2026 JUSTGAMES.ES / FELISUCO", "(C) 2026 JUSTGAMES.ES / FELISUCO", "(C) 2026 JUSTGAMES.ES / FELISUCO"};

// Options menu
inline constexpr Text str_options {"Opciones", "Options", "オプション", "옵션"};
inline constexpr Text str_opt_music {"Música", "Music", "音楽", "음악"};
inline constexpr Text str_opt_speed {"Velocidad", "Speed", "スピード", "속도"};
inline constexpr Text str_opt_points {"Puntos", "Points", "ポイント", "점수"};
inline constexpr Text str_on {"ON", "ON", "ON", "ON"};
inline constexpr Text str_off {"OFF", "OFF", "OFF", "OFF"};
inline constexpr Text str_slow {"Lento", "Slow", "おそい", "느리게"};
inline constexpr Text str_medium {"Medio", "Medium", "ふつう", "보통"};
inline constexpr Text str_fast {"Rápido", "Fast", "はやい", "빠르게"};
inline constexpr Text str_5_pts {"5", "5", "5", "5"};
inline constexpr Text str_10_pts {"10", "10", "10", "10"};
inline constexpr Text str_15_pts {"15", "15", "15", "15"};
inline constexpr Text str_opt_leave {"Salir", "Leave", "やめる", "나가기"};
inline constexpr Text str_opt_controls {"Controles", "Controls", "操作設定", "조작 설정"};
inline constexpr Text str_opt_screen {"Pantalla", "Screen", "画面", "화면"};
inline constexpr Text str_window {"Ventana", "Window", "ウィンドウ", "창"};
inline constexpr Text str_fullscreen {"Completa", "Full", "フル", "전체"};
inline constexpr Text str_opt_language {"Idioma", "Language", "言語", "언어"};
inline constexpr Text str_lang_es {"ES", "ES", "ES", "ES"};
inline constexpr Text str_lang_en {"EN", "EN", "EN", "EN"};
inline constexpr Text str_lang_ja {"JP", "JP", "JP", "JP"};
inline constexpr Text str_lang_ko {"KR", "KR", "KR", "KR"};

// Controls menu
inline constexpr Text str_ctl_title {"Controles", "Controls", "操作設定", "조작 설정"};
inline constexpr Text str_ctl_player {"Jugador", "Player", "プレイヤー", "플레이어"};
inline constexpr Text str_ctl_left_player {"Izquierdo", "Left", "左", "왼쪽"};
inline constexpr Text str_ctl_right_player {"Derecho", "Right", "右", "오른쪽"};
inline constexpr Text str_ctl_left {"Izquierda", "Left", "左", "왼쪽"};
inline constexpr Text str_ctl_right {"Derecha", "Right", "右", "오른쪽"};
inline constexpr Text str_ctl_up {"Arriba", "Up", "上", "위"};
inline constexpr Text str_ctl_down {"Abajo", "Down", "下", "아래"};
inline constexpr Text str_ctl_hit {"Golpe", "Hit", "打つ", "치기"};
inline constexpr Text str_ctl_hit_alt {"Golpe 2", "Hit 2", "打つ 2", "치기 2"};
inline constexpr Text str_ctl_reset {"Restablecer", "Reset", "リセット", "초기화"};
inline constexpr Text str_ctl_press_key {"Pulsa una tecla", "Press a key", "キーを押して", "키를 누르세요"};
inline constexpr Text str_ctl_no_key {"Ninguna", "None", "なし", "없음"};
inline constexpr Text str_ctl_help {"Enter: cambiar   Esc: volver", "Enter: change   Esc: back", "Enter: 変更   Esc: 戻る", "Enter: 변경   Esc: 뒤로"};
inline constexpr Text str_ctl_help_capture {"Pulsa la tecla nueva   Esc: cancelar", "Press the new key   Esc: cancel", "新しいキーを押して   Esc: キャンセル", "새 키를 누르세요   Esc: 취소"};

// Messages of a match: the start (it grows), the start of each round (it blinks) and the end
inline constexpr Text str_match_start {"¡Empezamos!", "Start!", "スタート!", "시작!"};
inline constexpr Text str_match_ready {"¿Listos?", "Ready?", "Ready?", "Ready?"};
inline constexpr Text str_match_end {"¡Fin del partido!", "Game set!", "ゲームセット!", "게임 셋!"};

// Skins of the players (only their colors change) and their menu
inline constexpr Text str_skin_classic {"Clásico", "Classic", "クラシック", "클래식"};
inline constexpr Text str_skin_orange {"Naranja", "Orange", "オレンジ", "오렌지"};
inline constexpr Text str_skin_ice {"Hielo", "Ice", "アイス", "아이스"};
inline constexpr Text str_skin_lime {"Lima", "Lime", "ライム", "라임"};
inline constexpr Text str_skin_pink {"Rosa", "Pink", "ピンク", "핑크"};
inline constexpr Text str_skin_shadow {"Sombra", "Shadow", "シャドウ", "섀도"};
inline constexpr Text str_skin_fire {"Fuego", "Fire", "ファイア", "파이어"};
inline constexpr Text str_skin_title {"Elige tu Pikachu", "Choose your Pikachu", "ピカチュウをえらぼう", "피카츄를 고르세요"};
inline constexpr Text str_skin_ready {"¡Listo!", "Ready!", "OK!", "준비 완료!"};
inline constexpr Text str_skin_cpu {"CPU", "CPU", "CPU", "CPU"};
inline constexpr Text str_skin_help {"Izq./Der.: cambiar   Golpe: listo   Esc: volver",
                                     "Left/Right: change   Hit: ready   Esc: back",
                                     "左右: かえる   打つ: OK   Esc: もどる",
                                     "좌우: 변경   치기: 준비   Esc: 뒤로"};

// Side of the field in a single player game (its values are str_net_left and str_net_right)
inline constexpr Text str_side_title {"¿En qué lado juegas?", "Which side do you play on?", "どちらのサイドでプレイ?",
                                      "어느 쪽에서 플레이할까요?"};
inline constexpr Text str_side_help {"Enter: jugar   Esc: volver", "Enter: play   Esc: back", "Enter: プレイ   Esc: 戻る",
                                     "Enter: 플레이   Esc: 뒤로"};

// Network game
inline constexpr Text str_net_waiting {"Esperando a otro jugador", "Waiting for another player", "対戦相手を待っています", "상대를 기다리는 중"};
inline constexpr Text str_net_address {"Dirección", "Address", "アドレス", "주소"};
inline constexpr Text str_net_port {"Puerto UDP", "UDP port", "UDPポート", "UDP 포트"};
inline constexpr Text str_net_connecting {"Conectando con", "Connecting to", "接続中:", "연결 중:"};
inline constexpr Text str_net_peer_left {"El otro jugador se ha ido", "The other player left", "相手が退出しました", "상대가 나갔습니다"};
inline constexpr Text str_net_connection_lost {"Se ha perdido la conexión", "Connection lost", "接続が切れました", "연결이 끊어졌습니다"};
inline constexpr Text str_net_rematch {"Enter: revancha", "Enter: rematch", "Enter: 再戦", "Enter: 재대결"};
inline constexpr Text str_net_rematch_waiting {"Esperando al rival", "Waiting for the rival", "相手を待っています", "상대를 기다리는 중"};
inline constexpr Text str_net_peer_wants_rematch {"El rival pide revancha", "The rival wants a rematch", "相手が再戦を希望しています", "상대가 재대결을 원합니다"};
inline constexpr Text str_net_match_differs {"Error de sincronización", "Sync error", "同期エラー", "동기화 오류"};
inline constexpr Text str_net_options {"Esc: opciones", "Esc: options", "Esc: オプション", "Esc: 옵션"};
inline constexpr Text str_net_leave {"Esc: salir", "Esc: leave", "Esc: 退出", "Esc: 나가기"};

// Menu of the network game
inline constexpr Text str_net_menu {"En red", "Network", "ネット対戦", "네트워크 대전"};
inline constexpr Text str_net_role {"Partida", "Game", "ゲーム", "게임"};
inline constexpr Text str_net_host {"Crear", "Host", "作成", "만들기"};
inline constexpr Text str_net_join {"Unirse", "Join", "参加", "참가"};
inline constexpr Text str_net_side {"Lado", "Side", "サイド", "진영"};
inline constexpr Text str_net_left {"Izquierda", "Left", "左", "왼쪽"};
inline constexpr Text str_net_right {"Derecha", "Right", "右", "오른쪽"};
inline constexpr Text str_net_start {"Empezar", "Start", "開始", "시작"};
inline constexpr Text str_net_bad_address {"Dirección no válida", "Invalid address", "無効なアドレス", "잘못된 주소"};
inline constexpr Text str_net_host_failed {"No se pudo crear", "Could not host", "作成できませんでした", "만들 수 없습니다"};
inline constexpr Text str_net_join_failed {"No se pudo conectar", "Could not connect", "接続できませんでした", "연결할 수 없습니다"};
inline constexpr Text str_net_back {"Enter: volver", "Enter: back", "Enter: 戻る", "Enter: 뒤로"};

} // namespace pika::txt

} // namespace pika

#endif // PIKA_COMMON_HPP
