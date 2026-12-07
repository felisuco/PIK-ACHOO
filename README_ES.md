# PIK-ACHOO Volley
[English](./README.md) | **Español (Spanish)**

---

Una reimplementación moderna en C++ del clásico juego *Pikachu Volleyball* usando SDL3.

Este es el sucesor espiritual del "Pikachu Volley - Murcia LAN Party special edition".

**PIK-ACHOO Volley** es un fork de [Pikachu Volley - Revamped Edition](https://github.com/butakus/pikaball-revamped)
hecho por JUSTGAMES.ES / FELISUCO. Añade soporte de mando, sonido estéreo, teclas configurables, gráficos Full HD
nítidos, música nueva en el menú, menús dibujados con una fuente (en lugar de imágenes) y una pantalla de créditos.

## Acerca de

El juego original fue creado por "SACHI SOFT / SAWAYAKAN Programmers" y "Satoshi Takenouchi" en 1997.
Hace unos años, Kyutae Lee ([gorisanson](https://github.com/gorisanson)) hizo un trabajo increíble aplicando ingeniería inversa al juego y portando el código original a Javascript: [Pikachu Volleyball game](https://github.com/gorisanson/pikachu-volleyball).
¡Incluso puedes [jugarlo online](https://gorisanson.github.io/pikachu-volleyball/en/)!

Este proyecto es una adaptación en C++ del juego original usando SDL3, fuertemente inspirado en la versión de Javascript.

Esta versión "Revamped" incluye:
* **Soporte multiplataforma** usando SDL3. Compilado y probado en Windows y Linux.
* **Dos opciones de compilación**: una build portable con recursos integrados en el ejecutable (fácil de mover, igual que el juego original) y la versión por defecto con los recursos en un directorio aparte (permite modificar sprites y sonidos).
* **Sprites especiales** modificados por el equipo de la Murcia LAN Party en 2009.

## Descarga

Puedes descargar el juego para Windows y Linux desde la página de [Releases](https://github.com/butakus/pikaball-revamped/releases).

### Windows:

¡Descarga el archivo `pikaball_revamped.exe` y ejecútalo!

### Linux:

Hay un archivo Flatpak disponible para Linux. Después de descargarlo, puedes instalarlo con este comando:

```bash
flatpak --user install pikaball.flatpak
```

El flatpak creará una entrada `.desktop`.
Puedes iniciar el juego haciendo clic en el icono o ejecutando esto en la terminal:

```bash
flatpak run io.github.butakus.pikaball
```

*Nota: Debes tener flatpak instalado con el repositorio Flathub configurado [[Guía](https://flathub.org/en/setup)].*

## Características

* Jugabilidad clásica del *Pikachu Volleyball*.
* Control de los jugadores por teclado.
* Soporte de mando / gamepad, con conexión en caliente (juega con teclado o mando, o mezcla ambos).
* Modo de un solo jugador contra oponente IA.
* Partidas en red contra otro ordenador (**En red** en el menú principal): un jugador crea la partida y el otro se une
  con la dirección que aparece en la pantalla del anfitrión. Ver [docs/NETWORKING.md](docs/NETWORKING.md).
* Efectos de sonido y música originales, y música nueva en el menú principal.
* Menús dibujados con una fuente pixelada (Raster Forge de GGBotNet, CC0,
  con las tildes añadidas por `tools/add_font_accents.py`), nítidos a cualquier resolución.
* Pantalla de créditos (**Créditos** en el menú principal): Enter o Esc para volver.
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
* La entrada de un mando se combina con el teclado de su lado, así que puedes jugar con cualquiera de los dos (útil para elegir lado en un jugador: golpea con el mando para jugar en su lado).

**Otros:**

* Los controles de ambos jugadores (teclado o mando) se pueden usar para navegar por los menús.
* La tecla **Esc** pausa el juego y abre un menú para cambiar las opciones del juego (velocidad, puntos y música).
* La tecla **F3** alterna un pequeño panel que muestra los FPS actuales, y el ping en una partida en red.
* La tecla **F11** cambia entre ventana y pantalla completa. Ejecuta el juego con `--fullscreen` para empezar en pantalla completa.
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
