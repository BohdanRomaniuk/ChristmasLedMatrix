<div align="center">

<img src="docs/logo.svg" width="112" alt="Frostlight logo">

# Frostlight

**Christmas stories for your windows.**

ESP32 firmware for a 45 × 10 LED matrix hung behind six windows. A dragon pulls Santa's sleigh,
a ginger cat knocks the tree over, gingerbread men run from a glass of milk: 24 short animated
scenes play one after another, all evening long, for everyone passing by.

[![ESP32](https://img.shields.io/badge/ESP32-DOIT%20DevKit%20V1-3a9ad9?logo=espressif&logoColor=white)](#hardware)
[![Arduino](https://img.shields.io/badge/build-Arduino%20IDE-3a9ad9?logo=arduino&logoColor=white)](#getting-started)
[![FastLED](https://img.shields.io/badge/driver-FastLED%203.10-3a9ad9)](https://github.com/FastLED/FastLED)
[![LEDs](https://img.shields.io/badge/LEDs-450%20%C3%97%20WS2812B-3a9ad9)](#hardware)
[![Scenes](https://img.shields.io/badge/scenes-24-3a9ad9)](#the-scenes)
[![Simulator](https://img.shields.io/badge/simulator-in%20the%20browser-3a9ad9)](simulator/README.md)

[Scenes](#the-scenes) •
[How it works](#how-it-works) •
[Hardware](#hardware) •
[Getting started](#getting-started) •
[Simulator](#simulator) •
[Repository](#repository-layout)

</div>

<br>

<p align="center">
  <img src="docs/preview.gif" width="560" alt="The matrix playing moments from seven scenes: the dragon pulls Santa's sleigh, boots in the fireplace, two snow globes, the gingerbread men, Christmas fireworks, a village on Christmas Eve and the cat in the tree">
  <br>
  <sub>Moments from seven scenes, on the two sections of three windows with the wall between them.<br>
  Each scene is a little story with a beginning and an end, 10 to 20 seconds long.</sub>
</p>

## Features

- **Stories, not patterns.** Every scene has characters who do something. The boots in the
  fireplace get their heels toasted and shoot back up the chimney; the bang sets the bells
  ringing next door.
- **Christmas at a glance.** A tree, a present, Santa or a star is in the window at almost any
  moment, so even a quick look from the street says Christmas.
- **Made for a real window.** The matrix hangs in two sections of three windows with a wall
  between them. Figures walk behind the wall and come out on the other side at the same speed,
  and nothing that stands still is ever cut in half by it.
- **Plays by itself.** Autoplay waits for each scene to finish, fades into the next one and
  starts over after about six minutes.
- **Within the power supply.** FastLED keeps the current under the limit you set. All 24
  scenes average 2.8 A and peak at 5.3 A at full brightness, a quarter of a 20 A supply.
- **Keeps going.** A watchdog restarts the board if the loop ever hangs, and every 10 seconds
  it reports its state over USB.
- **One file per scene.** Figures are drawn as letters, one line per row of LEDs, so a new
  character is a few lines of text.
- **Watch it without the hardware.** The [simulator](#simulator) runs the real sketch in a
  browser, and the [scene gallery](docs/scenes/index.html) shows every scene frame by frame.

## The scenes

<p align="center">
  <img src="docs/scenes.png" alt="All 24 scenes, each shown at one moment on the two sections of the matrix">
</p>

| # | Scene | What happens |
|---|---|---|
| 0 | The dragon pulls the sleigh | The reindeer have a day off. The dragon tows Santa across the sky, then comes back breathing fire while Santa holds on. |
| 1 | Too many presents | Presents drop in and stack up until both sections are full. Something stirs underneath: it is Santa, and one more present lands on his head. |
| 2 | The Christmas truck | A long red truck covered in running lights rolls in through the snow. The picture on its side changes from a tree to Santa to a deer. |
| 3 | One dead bulb | One bulb pops and the whole garland goes dark. An elf climbs on a present, screws in a new one and jumps for joy as every bulb lights up. |
| 4 | The cat and the tree | A ginger cat bats at a bauble, then leaps into the tree, which sways and crashes down. The cat pops up wearing the star. |
| 5 | Boots in the fireplace | Two big boots come down the chimney, get their heels toasted and shoot back up in a puff of smoke. The bang sets three bells ringing. |
| 6 | Cookies for Santa | A big arm in a red sleeve takes the cookies one by one and drinks the milk, then leaves a present on the empty plate and gives a thumbs-up. |
| 7 | Bringing the tree home | A little red car with a fir tree on its roof drives past a snowman and a deer. At home the tree hops down, shakes off the snow and lights up. |
| 8 | The gingerbread men run away | Icing bags give two gingerbread men buttons, eyes and smiles, and they dance. Then a giant glass of milk slides in, and they run for their lives. |
| 9 | The Advent calendar | Doors 21 to 24 open one by one: a bell, a candle, a gingerbread man and Santa, who leans out and throws stars across the window. |
| 10 | The Christmas sweater | Santa knits a sweater as wide as the window, and its reindeer start to trot. Then Rudolph pulls the thread until it unravels and he is wearing it himself. |
| 11 | Three kings follow the star | Three kings on camels cross the desert behind a star with a golden tail. It stops above a stable, and they kneel with their gifts. |
| 12 | An angel lights the candles | A small angel flies in and lights four Advent candles with the star on her wand. The whole window turns gold. |
| 13 | Baubles that knock | Five glass baubles swing and knock each other, and the knock goes right through the wall. The last one shakes the snow off the branch. |
| 14 | Two snow globes | Each gets a shake, and a snowman and a tree wake up. When the snow settles, the tree is wearing the snowman's hat and he has its star. |
| 15 | Christmas fireworks | Rockets burst into a star, a snowflake, a tree, a bell and a present. The finale fills both sections. |
| 16 | Four presents, one year | The lids fly off one after another and out jump 2, 0, 2 and 7. Each gets a Santa hat and they dance. |
| 17 | Christmas Eve in the village | Windows light up one by one, then the garlands under the roofs and the big tree. A hare stops to look at it. |
| 18 | Bells ring Shchedryk | Bells ring «Щедрик», the Carol of the Bells, in its own rhythm, and the biggest one joins in. |
| 19 | The snowmen build themselves | A snowball rolls in and grows, a second hops on top, the hat drops. A twin does the same in the other section, then they wave and dance. |
| 20 | Santa and the tree | Santa brings the sack, three presents fly under the tree and its lights come on. |
| 21 | Who's at the window? | Santa, a deer and a snowman pop up in turn, look around and blink. |
| 22 | Snowball fight | The snowman throws, Santa throws back, and the last snowball buries Santa. |
| 23 | The Grinch | A Santa hat rises in one section, but the face under it is green. The Grinch grins from ear to ear, and his long arm reaches round the wall for the presents under the tree. Then the tree sings, his heart grows three times and the presents come back. |

The number is the mode in [`Effects.ino`](src/Frostlight/Effects.ino), and the scenes play in
this order.

## How it works

The matrix is a single strip of 450 LEDs, but the window is not a single pane of glass. It is two
sections of three windows, and the right section is a little wider:

```
      left section: 3 × 7 columns                         right section: 3 × 8 columns
  ┌─────────┬─────────┬─────────┐                 ┌──────────┬──────────┬──────────┐
  │  0 – 6  │  7 – 13 │ 14 – 20 │ ░░░ wall ░░░░░  │ 21 – 28  │ 29 – 36  │ 37 – 44  │  10 rows
  └─────────┴─────────┴─────────┘                 └──────────┴──────────┴──────────┘
```

The scenes are drawn for this window, with the helpers in [`Figures.ino`](src/Frostlight/Figures.ino):

- **Behind the wall.** Anything that crosses the window, the sleigh, the truck, the car, passes
  4 hidden columns between the sections, so from the street it keeps its speed instead of
  jumping the gap.
- **One section each.** Figures that stand still stay inside one section, never across the wall.
- **Twins.** Some scenes play their story in the left section and mirror it into the right one,
  so both halves of the window tell it.

### Anatomy of a scene

A scene is a plain function, called every 50 ms, that draws one step of its story. Figures are
text, one line per row of LEDs, each letter a colour:

```cpp
#define SNOWMAN_W 11
const char SNOWMAN_REST[] PROGMEM =
  "....HHH...."     // H  hat
  "...HHHHH..."
  "...WWWWW..."     // W  snow
  "...WKWKW..."     // K  LED off: the eyes
  "...WWOOW..."     // O  carrot
  "b..RRRRR..b"     // R  scarf, b  arms
  ".bWWWWWRWb."
  "..WWWKWWW.."
  "..WWWKWWW.."
  "...WWWWW...";
```

Each scene lives in its own file, such as
[`SceneSnowman.ino`](src/Frostlight/SceneSnowman.ino). To add one:

1. Write `void myScene()` that calls `startScene()`, draws with `dot()`, `drawFigure()` and the
   other helpers depending on `sceneTime`, and ends with `endScene(<steps>)`.
2. Add it to the `switch` in `customModes()` in [`Effects.ino`](src/Frostlight/Effects.ino) and
   raise `MODES_AMOUNT`.

`endScene()` tells autoplay when the story is over, so it never cuts a scene off in the middle.

## Hardware

| Part | |
|---|---|
| Board | ESP32 DOIT DevKit V1 (classic ESP32) |
| LEDs | WS2812B, 45 × 10 = 450 LEDs, data on **GPIO 16** |
| Wiring | Zigzag, starting at the bottom left with the first column going up |
| Power supply | 5 V, 20 A |

Wired another way? Set `MATRIX_TYPE`, `CONNECTION_ANGLE`, `STRIP_DIRECTION` and `LED_PIN` at the
top of [`Frostlight.ino`](src/Frostlight/Frostlight.ino). The scenes are drawn for exactly
45 × 10, and the sketch refuses to compile for any other size.

## Getting started

1. Install the [Arduino IDE](https://www.arduino.cc/en/software), then:
   - in **Boards Manager**, *esp32* by Espressif, version **4.0.0**;
   - in **Library Manager**, *FastLED*, version **3.10.10**.

   Update these two together: ESP32 core 4.0.0 does not compile with older FastLED.
2. Clone the repository and open [`src/Frostlight/Frostlight.ino`](src/Frostlight/Frostlight.ino).
3. Choose the board **DOIT ESP32 DEVKIT V1** and its port, and press **Upload**.

The settings, at the top of `Frostlight.ino` and `Effects.ino`:

| Setting | Default | |
|---|---|---|
| `BRIGHTNESS` | 255 | 0 to 255 |
| `CURRENT_LIMIT` | 20000 | Current limit in mA. Set it to what your power supply delivers |
| `AUTOPLAY` | 1 | 0 keeps playing the same scene |
| `AUTOPLAY_PERIOD` | 10 | Minimum seconds per scene. A scene always plays to its end; a higher value repeats the short ones |
| `EFFECT_SPEED` | 50 | Milliseconds per step. Lower plays every scene faster |
| `SMOOTH_CHANGE` | 1 | Fade between scenes |

## Simulator

The [simulator](simulator/README.md) compiles the real sketch and FastLED to WebAssembly and
plays it in the browser, with no ESP32 and no LEDs. It needs Node.js 22.18 or newer.

```sh
cd simulator
npm install
npm run dev        # then open http://localhost:5173
```

Frostlight opens first, and a tab at the top switches to the original sketch. Saving a scene
compiles it again, in about 5 seconds, and the page plays the new version.

The [scene gallery](docs/scenes/index.html) is a single page with every scene recorded frame by
frame, including 21 drafts that did not make it into the firmware. Clone the repository and open
it in a browser.

## Repository layout

| Folder | |
|---|---|
| [`src/Frostlight/`](src/Frostlight) | The firmware: 24 scenes, one file each, and the drawing helpers they share. |
| [`src/ChristmasLedMatrix/`](src/ChristmasLedMatrix) | The original sketch from 2019, kept as it was: 30 effects of noise, gradients, rainbows and scrolling text. |
| [`simulator/`](simulator/README.md) | Runs both sketches in the browser, a tab each. |
| [`docs/`](docs) | The logo and the [other options](docs/logo-options/index.html) it was picked from, the pictures in this README and the [scene gallery](docs/scenes/index.html). |

## Development

Check that the sketch compiles for the board, without the IDE:

```sh
arduino-cli compile --fqbn esp32:esp32:esp32doit-devkit-v1 src/Frostlight
```

The firmware takes about a third of the board's flash. On the board, the USB log
(115200 baud) shows the reset reason at start and the board's state every 10 seconds.

## Acknowledgements

- [FastLED](https://github.com/FastLED/FastLED) drives the LEDs, keeps them within the power
  limit and does the colour maths behind the fire, the frost and the fireworks.
- [Щедрик](https://en.wikipedia.org/wiki/Shchedryk_(song)) by Mykola Leontovych, the tune the
  bells ring in scene 18.
