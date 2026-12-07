# PIK-ACHOO Volley
[English](./README.md) | **Español (Spanish)**

---

**PIK-ACHOO Volley** es una versión moderna en C++/SDL3 del clásico *Pikachu Volleyball* (1997), hecha por
JUSTGAMES.ES / FELISUCO a partir de [Pikachu Volley - Revamped Edition](https://github.com/butakus/pikaball-revamped).

## Historia

* **1997, el juego original:** creado por "SACHI SOFT / SAWAYAKAN Programmers" y "Satoshi Takenouchi".
* **2009, edición especial Murcia LAN Party:** el equipo de la Murcia LAN Party modificó los sprites para su torneo.
* **La versión JavaScript:** Kyutae Lee ([gorisanson](https://github.com/gorisanson)) hizo un trabajo increíble
  aplicando ingeniería inversa al juego y portando el código original a Javascript:
  [Pikachu Volleyball game](https://github.com/gorisanson/pikachu-volleyball).
  ¡Incluso puedes [jugarlo online](https://gorisanson.github.io/pikachu-volleyball/en/)!
* **2025, Revamped Edition:** Butakus adaptó el juego original a C++ y SDL3, inspirándose en la versión de
  Javascript, como sucesor espiritual de la edición especial de la Murcia LAN Party.
* **2026, PIK-ACHOO Volley:** JUSTGAMES.ES / FELISUCO hizo un fork de la Revamped Edition para seguir mejorándola
  (ver [Qué añade PIK-ACHOO](#qué-añade-pik-achoo)).

## Qué añade PIK-ACHOO

* **Soporte de mando**, con conexión en caliente: el primer mando juega a la izquierda y el segundo a la derecha.
* **Sonido estéreo**: cada sonido sale del lado de la pista donde ocurre.
* **Teclas configurables**, dentro del juego (**Config → Controles**, con opción de restablecer las de serie) o en
  `controls.ini` (ver [Controles](#controles)).
* **Full HD nítido**: la ventana arranca tan grande como permite la pantalla, y **F11** (o `--fullscreen`) pasa a
  pantalla completa, manteniendo las proporciones originales.
* **Música nueva**: una canción nueva en el menú principal y tres canciones nuevas para las partidas ("Volleyball
  Arcade", en dos versiones, y "Volleyball Rally"), una de ellas elegida al azar al empezar cada partida.
* **Menús dibujados con una fuente** en lugar de imágenes, nítidos a cualquier resolución, con el nuevo título
  **PIK-ACHOO Volley**.
* **Config**, **Créditos** y **Salir** en el menú principal. Config abre el menú de opciones (velocidad, puntos,
  música, pantalla completa o ventana, idioma y controles), igual que **Esc**.
* **Español, inglés, japonés, coreano y chino** (simplificado): **Idioma** en el menú de opciones
  (ES / EN / JP / KR / CN). La primera vez el juego usa el idioma del sistema (español si no es ninguno de los cinco)
  y luego recuerda lo elegido (en `settings.ini`).
* **Intro nueva**: el juego arranca con el logo de [JustGames](https://www.justgames.es) (y su web) y el de CTM,
  nuestro clan de LAN parties (Chimuelos Taxidermistas en Motonieve), antes de la pantalla de inicio original.
* **Limones en el menú principal**: el fondo es un damero del pikachu sentado y un limón en pixel art.
* **Menú del lado en un jugador**: eliges el lado del campo (izquierda o derecha) antes de la partida, y juegas con
  cualquier teclado o mando.
* **Skins**: tras elegir el modo de juego, cada jugador elige el aspecto de su Pikachu: Clásico, Naranja, Hielo, Lima,
  Rosa, Sombra o Fuego. Solo cambian los colores: el juego es exactamente igual. Con dos jugadores, los dos eligen a la
  vez con sus propias teclas (izquierda/derecha y golpe cuando estén listos); la CPU lleva una al azar. El juego
  recuerda la elección de cada lado (en `settings.ini`). Las partidas en red usan el aspecto clásico.
* **Fondos**: el fondo de las partidas es una imagen completa (`assets/images/backgrounds/classic.png`, hecha con
  `tools/make_classic_background.py`), y puedes añadir los tuyos: copia imágenes PNG a la carpeta `backgrounds`, junto a
  `controls.ini` (la crea el juego; en Linux `~/.local/share/butakus/pikaball/backgrounds/`, en Windows
  `%APPDATA%\butakus\pikaball\backgrounds\`). Cada partida elige uno al azar. Tamaño: 432x304 para pixel art nítido,
  o más grande con esa forma (como 1728x1216) para una imagen suave. La red se dibuja siempre encima, y las nubes y las
  olas solo se mueven sobre el clásico.
* **Fondos con efectos**: además del clásico (con sus nubes y olas), el juego tiene dos fondos de la Murcia LAN Party,
  cada uno con sus efectos: el **karaoke** (focos de colores que barren el escenario, notas musicales que suben, el
  cartel de neón que brilla y parpadea, flashes de móviles en el público) y el pabellón de la **LAN party** (luces RGB
  que cambian de color, pantallas que parpadean, bocadillos de chat: "GG", "LOL", "PIK-ACHOO!"). Se hacen desde las
  imágenes de `assets/images/backgrounds/source/` con `tools/make_effect_backgrounds.py` (oscurecidas y con suelo).

La Revamped Edition en la que se basa incluye:
* **Soporte multiplataforma** usando SDL3. Compilado y probado en Windows y Linux.
* **Dos opciones de compilación**: una build portable con recursos integrados en el ejecutable (fácil de mover, igual que el juego original) y la versión por defecto con los recursos en un directorio aparte (permite modificar sprites y sonidos).
* **Sprites especiales** modificados por el equipo de la Murcia LAN Party en 2009.

## Descarga

Descarga PIK-ACHOO Volley para Windows y Linux (los enlaces dan siempre la [última versión](https://github.com/felisuco/PIK-ACHOO/releases/latest)). También tiene su página en [JustGames](https://www.justgames.es/juegos/pik-achoo-volley/).

| Sistema | Archivo |
|---|---|
| Windows | [`PIK-ACHOO-Volley-windows.exe`](https://github.com/felisuco/PIK-ACHOO/releases/latest/download/PIK-ACHOO-Volley-windows.exe): un solo archivo, sin instalar. ¡Descárgalo y ejecútalo! |
| Windows | [`PIK-ACHOO-Volley-windows.zip`](https://github.com/felisuco/PIK-ACHOO/releases/latest/download/PIK-ACHOO-Volley-windows.zip): el juego con sus archivos en carpetas |
| Linux (cualquier distribución) | [`PIK-ACHOO-Volley-linux-x86_64.flatpak`](https://github.com/felisuco/PIK-ACHOO/releases/latest/download/PIK-ACHOO-Volley-linux-x86_64.flatpak) |
| Linux (distribuciones recientes) | [`PIK-ACHOO-Volley-linux-x86_64`](https://github.com/felisuco/PIK-ACHOO/releases/latest/download/PIK-ACHOO-Volley-linux-x86_64): un solo archivo (necesita glibc 2.43 o posterior) |

Instala el Flatpak con este comando:

```bash
flatpak --user install PIK-ACHOO-Volley-linux-x86_64.flatpak
```

El flatpak creará una entrada `.desktop`.
Puedes iniciar el juego haciendo clic en el icono o ejecutando esto en la terminal:

```bash
flatpak run io.github.butakus.pikaball
```

*Nota: Debes tener flatpak instalado con el repositorio Flathub configurado [[Guía](https://flathub.org/en/setup)].*

También puedes compilarlo siguiendo [docs/BUILDING.md](docs/BUILDING.md). La Revamped Edition en la que se basa tiene sus
propias [releases](https://github.com/butakus/pikaball-revamped/releases).

## Características

* Jugabilidad clásica del *Pikachu Volleyball*.
* Control de los jugadores por teclado.
* Soporte de mando / gamepad, con conexión en caliente (juega con teclado o mando, o mezcla ambos).
* Modo de un solo jugador contra oponente IA. Tras **1 Jugador**, un menú pregunta en qué lado del campo juegas
  (izquierda o derecha); puedes jugar con las teclas de cualquiera de los dos jugadores o con un mando.
* Partidas en red contra otro ordenador (**En red** en el menú principal): un jugador crea la partida y el otro se une
  con la dirección que aparece en la pantalla del anfitrión. Ver [docs/NETWORKING.md](docs/NETWORKING.md).
* Efectos de sonido originales, en estéreo, y música nueva: una canción para el menú principal y tres para las partidas.
* Menús dibujados con una fuente pixelada (Raster Forge de GGBotNet, CC0,
  con las tildes añadidas por `tools/add_font_accents.py`), nítidos a cualquier resolución.
* Pantalla de créditos (**Créditos** en el menú principal): Enter o Esc para volver. **Salir** cierra el juego.
* Teclas configurables, y gráficos nítidos a cualquier tamaño de ventana o en pantalla completa (Full HD y más).
* Sprites personalizados de la Murcia LAN Party 2009 (además de algunos nuevos).
* Soporte multiplataforma (Windows, Linux).
* Dos opciones de build disponibles: Ejecutable portable con recursos integrados y la versión por defecto con los recursos en un directorio aparte para poder modificarlos.

## Controles

**Controles del jugador izquierdo:**

* Movimiento: Teclas **RDFG**
* Hit: **Z** o **Barra espaciadora**

**Controles del jugador derecho:**

* Movimiento: Flechas de dirección
* Hit: **Enter** o **Enter del teclado numérico**

**Cambiar las teclas:**
* Dentro del juego: **Config** (o **Esc**) → **Controles**. Elige el jugador (izquierdo o derecho) con izquierda/derecha,
  pulsa Enter sobre una acción y luego la tecla que quieras para ella. Si otra acción tenía esa tecla, se intercambian.
  **Restablecer** devuelve las teclas de serie de los dos jugadores. Los cambios se guardan al momento.

* Las teclas de los dos jugadores se pueden cambiar en `controls.ini`, que el juego crea la primera vez que se ejecuta:
  * Linux: `~/.local/share/butakus/pikaball/controls.ini` (Flatpak: `~/.var/app/io.github.butakus.pikaball/data/butakus/pikaball/controls.ini`)
  * Windows: `%APPDATA%\butakus\pikaball\controls.ini`
* Escribe el nombre de la tecla tras cada acción (`p1_hit = Left Shift`), o `none` para dejarla sin tecla. El propio fichero explica los nombres. Bórralo para recuperar las teclas por defecto.
* Un error nunca impide jugar: la línea incorrecta se avisa en el log y esa acción mantiene su tecla por defecto.

**Controles del mando:**

* Conecta un mando y funciona solo: el primero controla al jugador izquierdo y el segundo al derecho. Los mandos se pueden conectar o desconectar con el juego en marcha.
* Movimiento: **cruceta (D-pad)** o **stick izquierdo**
* Golpe / confirmar: botón inferior (**A** / **Cruz**) o botón derecho (**B** / **Círculo**)
* Pausa / menú de opciones: **Start**
* La entrada de un mando se combina con el teclado de su lado, así que puedes jugar con cualquiera de los dos.

**Otros:**

* Los controles de ambos jugadores (teclado o mando) se pueden usar para navegar por los menús.
* La tecla **Esc** pausa el juego y abre un menú para cambiar las opciones del juego (velocidad, puntos y música). En el menú principal también lo abre **Config**.
* La tecla **F3** alterna un pequeño panel que muestra los FPS actuales, y el ping en una partida en red.
* El juego arranca en pantalla completa. La tecla **F11** cambia entre ventana y pantalla completa, igual que
  **Pantalla** (Ventana / Completa) en el menú de opciones. El juego lo recuerda: la próxima vez arranca como lo dejaste (en `settings.ini`, junto a `controls.ini`).
  Ejecuta el juego con `--fullscreen` para empezar en pantalla completa de todos modos.
  El juego mantiene sus proporciones originales: en una pantalla panorámica (16:9) quedan bandas negras a los lados.

## Compilación (Build)
Si quieres compilar el juego desde fuente, sigue las instrucciones que aparecen en [docs/BUILDING.md](docs/BUILDING.md).

## Créditos

* **Juego Original**: (C) SACHI SOFT / SAWAYAKAN Programmers, 1997 (C) Satoshi Takenouchi
* **Versión JavaScript**: [gorisanson](https://github.com/gorisanson/pikachu-volleyball)
* **Sprites MLP**: Equipo de Murcia LAN Party (2009)
* **Versión "Revamped" en C++**: Butakus (2025)
* **PIK-ACHOO Volley**: (C) 2026 JUSTGAMES.ES / FELISUCO
* **Fuente**: Raster Forge, de GGBotNet (CC0)
* **Fuentes japonesa, coreana y china**: Noto Sans CJK JP y SC (SIL Open Font License 1.1), recortadas a los caracteres
  del juego con `tools/make_cjk_font.py`. Ver `assets/font_cjk_LICENSE.txt`.
