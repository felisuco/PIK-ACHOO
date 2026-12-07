# PIK-ACHOO Volley
**English** | [Español (Spanish)](./README_ES.md)

---

**PIK-ACHOO Volley** is a modern C++/SDL3 version of the classic Pikachu Volleyball game (1997), made by
JUSTGAMES.ES / FELISUCO on top of [Pikachu Volley - Revamped Edition](https://github.com/butakus/pikaball-revamped).

## History

- **1997, the original game:** created by "SACHI SOFT / SAWAYAKAN Programmers" and "Satoshi Takenouchi".
- **2009, Murcia LAN Party special edition:** the Murcia LAN Party team modified the sprites for their tournament.
- **The JavaScript version:** Kyutae Lee ([gorisanson](https://github.com/gorisanson)) did some amazing work
  reverse-engineering the game and porting the original code to Javascript:
  [Pikachu Volleyball game](https://github.com/gorisanson/pikachu-volleyball).
  You can even [play it online](https://gorisanson.github.io/pikachu-volleyball/en/)!
- **2025, Revamped Edition:** Butakus adapted the original game to C++ and SDL3, heavily inspired by the
  Javascript version, as the spiritual successor of the Murcia LAN Party special edition.
- **2026, PIK-ACHOO Volley:** JUSTGAMES.ES / FELISUCO forked the Revamped Edition to keep improving it
  (see [What PIK-ACHOO adds](#what-pik-achoo-adds)).

## What PIK-ACHOO adds

- **Gamepad support**, with hot-plugging: the first controller plays on the left, the second on the right.
- **Stereo sound**: each sound comes from the side of the court where it happens.
- **Configurable keys**, in the game (**Config → Controles**, with a reset to the default keys) or in `controls.ini`
  (see [Controls](#controls)).
- **Sharp Full HD**: the window starts as big as the screen allows, and **F11** (or `--fullscreen`) switches to
  fullscreen, keeping the original proportions.
- **New music**: a new song in the main menu, and three new songs for the matches ("Volleyball Arcade", two
  versions, and "Volleyball Rally"), one of them chosen at random at the start of each match.
- **Menus drawn with a font** instead of pictures, sharp at any resolution, with the new **PIK-ACHOO Volley** title.
- **Config**, **Credits** (Créditos) and **Exit** (Salir) in the main menu. Config opens the options menu (speed,
  points, music, fullscreen or window, language, and controls), the same as **Esc**.
- **Spanish, English, Japanese, Korean and Chinese** (simplified): **Idioma** (Language) in the options menu
  (ES / EN / JP / KR / CN). The first time, the game uses the system's language (Spanish if it's none of these five),
  and then remembers the choice (in `settings.ini`).
- **New intro**: the game starts with the [JustGames](https://www.justgames.es) logo (and its web address) and the
  logo of CTM, our LAN party clan (Chimuelos Taxidermistas en Motonieve), before the original intro screen.
- **Lemons in the main menu**: the background is a checkerboard of the sitting pikachu and a pixel-art lemon.
- **Side menu in single player**: choose the side of the field (left or right) before the match, and play it with
  any keys or gamepad.
- **Skins**: after choosing the game mode, each player picks the look of their Pikachu: Classic, Orange, Ice, Lime,
  Pink, Shadow or Fire. Only the colors change: the game plays exactly the same. With two players, both choose at once
  with their own keys (left/right, then hit when ready); the computer gets a random one. The game remembers each
  side's choice (in `settings.ini`). Network matches use the classic look.
- **Backgrounds**: the background of the matches is a whole image (`assets/images/backgrounds/classic.png`, made by
  `tools/make_classic_background.py`), and you can add your own: copy PNG images to the `backgrounds` folder next to
  `controls.ini` (made by the game; on Linux `~/.local/share/butakus/pikaball/backgrounds/`, on Windows
  `%APPDATA%\butakus\pikaball\backgrounds\`). Each match picks one at random. Size: 432x304 for sharp pixel art,
  or bigger with that shape (such as 1728x1216) for a smooth picture. The net is always drawn on top, and the clouds
  and waves move only over the classic one.
- **Backgrounds with effects**: besides the classic one (with its clouds and waves), the game has two backgrounds of
  the Murcia LAN Party, each with its own effects: the **karaoke** (colored spotlights sweeping the stage, music
  notes rising, the neon sign glowing and flickering, phone flashes in the crowd) and the **LAN party** hall (RGB
  lights changing colors, screens flickering, chat bubbles: "GG", "LOL", "PIK-ACHOO!"). They are made from the
  pictures in `assets/images/backgrounds/source/` by `tools/make_effect_backgrounds.py` (darkened, with a floor).

The Revamped Edition it is based on features:
- **Cross-platform support** using SDL3. Built and tested on Windows and Linux.
- **Two build options**: a portable build with embedded assets (easy to move around, just like the original game) and the default build with assets in a directory (easier to mod and experiment with the game files).
- **Special sprites** modified by the Murcia LAN Party team in 2009.

## Download
Download PIK-ACHOO Volley for Windows and Linux (the links always give the [latest release](https://github.com/felisuco/PIK-ACHOO/releases/latest)). It also has its page on [JustGames](https://www.justgames.es/juegos/pik-achoo-volley/).

| System | File |
|---|---|
| Windows | [`PIK-ACHOO-Volley-windows.exe`](https://github.com/felisuco/PIK-ACHOO/releases/latest/download/PIK-ACHOO-Volley-windows.exe): a single file, nothing to install. Download it and run it! |
| Windows | [`PIK-ACHOO-Volley-windows.zip`](https://github.com/felisuco/PIK-ACHOO/releases/latest/download/PIK-ACHOO-Volley-windows.zip): the game with its files in folders |
| Linux (any distribution) | [`PIK-ACHOO-Volley-linux-x86_64.flatpak`](https://github.com/felisuco/PIK-ACHOO/releases/latest/download/PIK-ACHOO-Volley-linux-x86_64.flatpak) |
| Linux (recent distributions) | [`PIK-ACHOO-Volley-linux-x86_64`](https://github.com/felisuco/PIK-ACHOO/releases/latest/download/PIK-ACHOO-Volley-linux-x86_64): a single file (needs glibc 2.43 or newer) |

Install the Flatpak with this command:

```flatpak --user install PIK-ACHOO-Volley-linux-x86_64.flatpak```

The flatpak will create a `.desktop` entry for you.
You can launch the game by clicking on the icon, or by running this in the terminal:

```flatpak run io.github.butakus.pikaball```

*Note: You must have flatpak installed with the Flathub repository enabled [[Guide](https://flathub.org/en/setup)].*

You can also build it following [docs/BUILDING.md](docs/BUILDING.md). The Revamped Edition it is based on has its own
[releases](https://github.com/butakus/pikaball-revamped/releases).

## Features

- Classic Pikachu Volleyball gameplay
- Keyboard controls for player input
- Gamepad / controller support, with hot-plugging (play with a keyboard or a controller, or mix both)
- AI opponent for single-player mode. After **1 Jugador**, a menu asks which side of the field you play on (left or
  right); you can play with either player's keys or with a gamepad.
- Network play against another computer (**En red** in the main menu): one player creates the game, the other joins
  it with the address shown on the host's screen. See [docs/NETWORKING.md](docs/NETWORKING.md).
- Original sound effects, in stereo, and new music: one song for the main menu and three for the matches
- Menus drawn with a pixel font (Raster Forge by GGBotNet, CC0, with
  Spanish accents added by `tools/add_font_accents.py`), sharp at any resolution
- Credits screen (**Créditos** in the main menu): Enter or Esc goes back. **Salir** closes the game
- Configurable keys, and sharp graphics at any window size or in fullscreen (Full HD and beyond)
- Murcia LAN Party 2009 custom sprites (plus some new ones)
- Cross-platform support (Windows, Linux)
- Two build options available: portable embedded-assets builds and the default directory-based assets build for easier modding

## Controls

**Left player controls:**
- Movement: **RDFG** keys
- Hit: **Z** or **Space Bar**

**Right player controls:**
- Movement: Arrow keys
- Hit: **Enter** or **Numpad Enter**

**Changing the keys:**
- In the game: **Config** (or **Esc**) → **Controles**. Choose the player (left or right) with left/right, then press
  Enter on an action and the key you want for it. If another action had that key, they swap keys. **Restablecer**
  brings back the default keys of both players. Changes are saved at once.
- The keys of both players can be changed in `controls.ini`, which the game creates the first time it runs:
  - Linux: `~/.local/share/butakus/pikaball/controls.ini` (Flatpak: `~/.var/app/io.github.butakus.pikaball/data/butakus/pikaball/controls.ini`)
  - Windows: `%APPDATA%\butakus\pikaball\controls.ini`
- Write the key name after each action (`p1_hit = Left Shift`), or `none` to leave it without a key. The file explains the names. Delete it to get the default keys back.
- Mistakes never stop the game: a wrong line is reported in the log and that action keeps its default key.

**Gamepad controls:**
- Plug in a controller and it just works: the first one controls the left player, the second one the right player. Controllers can be connected or disconnected while the game is running.
- Movement: **D-pad** or **left stick**
- Hit / confirm: bottom face button (**A** / **Cross**) or right face button (**B** / **Circle**)
- Pause / options menu: **Start**
- A controller's input is merged with its side's keyboard, so you can play with either.

**Other:**
- Both left and right player controls (keyboard or gamepad) can be used to navigate the menus.
- The **Esc** key pauses the game and opens a menu to change the game options (speed, points, and music). In the main menu, **Config** opens it too.
- The **F3** key toggles a small panel that displays the current FPS, and the ping in a network game.
- The game starts in fullscreen. The **F11** key switches between a window and fullscreen, and so does **Pantalla**
  (Ventana / Completa) in the options menu. The game remembers it: it starts the next time as you left it (in
  `settings.ini`, next to `controls.ini`). Run the game with `--fullscreen` to start in fullscreen anyway.
  The game keeps its original proportions: on a wide (16:9) screen there are black bars at the sides.

## Build
If you want to build the game yourself, follow the instructions in [docs/BUILDING.md](docs/BUILDING.md).

## Credits

- **Original Game**: (C) SACHI SOFT / SAWAYAKAN Programmers, 1997 (C) Satoshi Takenouchi
- **JavaScript version, Reverse-Engineered**: [gorisanson](https://github.com/gorisanson/pikachu-volleyball)
- **MLP Sprites**:Murcia LAN Party team (2009)
- **C++ Revamped Version**: Butakus (2025)
- **PIK-ACHOO Volley**: (C) 2026 JUSTGAMES.ES / FELISUCO
- **Font**: Raster Forge, by GGBotNet (CC0)
- **Japanese, Korean and Chinese fonts**: Noto Sans CJK JP and SC (SIL Open Font License 1.1), cut down to the game's
  characters by `tools/make_cjk_font.py`. See `assets/font_cjk_LICENSE.txt`.
