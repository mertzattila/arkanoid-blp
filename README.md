# Arkanoid – Beágyazott Linux házi feladat (Linux oldal)

Egyszerűsített Arkanoid játék, amelyet **Linux alól (terminálból) és STK3700
(Giant Gecko) fejlesztőkártyáról egyaránt lehet irányítani**. A két eszköz
soros porton (UART) keresztül kommunikál. Ez a repó a **Linux oldali
szoftvert** tartalmazza; a mikrokontroller programja külön készül (lásd lentebb
a protokoll-specifikációt).

## A játék

A terminálban egy színes játéktér jelenik meg: felül téglasorok, alul egy ütő
(paddle), és egy pattogó labda. A cél az összes tégla kiütése. A labdát az ütő
mozgatásával tartjuk játékban; ha leesik, egy életet veszítünk.

- A **játéktér, a téglák, az ütő és a labda** megjelenik a Linux programban.
- A **játékstatisztikák** (pontszám, életek, szint, állapot) láthatók a Linux
  oldalon **és** a kártya kijelzőjén is.
- A játék **mindkét oldalról** irányítható egyszerre.
- A megjelenítés **színes** (ANSI escape szekvenciák).

## Fordítás

A projekt a tanszéki laborkörnyezethez igazodik (CMake + Ninja/Make, GCC).

```sh
cmake -S . -B build
cmake --build build
./build/arkanoid --help
```

## Irányítás

| Billentyű (Linux) | STK3700 | Hatás                      |
|-------------------|---------|----------------------------|
| `a`               | PB0     | ütő balra                  |
| `d`               | PB1     | ütő jobbra                 |
| `szóköz`          | PB0+PB1 | labda / játék indítása     |
| `p`               | –       | szünet                     |
| `q` vagy `~`      | –       | kilépés                    |

## Parancssori kapcsolók

A konfiguráció három szintről állítható be, növekvő precedenciával:
**alapértelmezés → konfigurációs fájl (`-f`) → parancssori kapcsolók**.

| Kapcsoló | Jelentés |
|----------|----------|
| `-d`, `--serial <dev=ESZK,speed=BPS>` | soros port alopciókkal |
| `-d <eszköz>` | soros porti eszköz (pl. `/dev/ttyACM0`) |
| `-s <bps>` | soros port sebessége |
| `-v <ms>` | játék sebessége (egy lépés ideje ms-ben) |
| `-r <szám>` | kiütheto téglasorok száma |
| `-c <szám>` | téglák oszlopainak száma |
| `-L <szám>` | kezdeti életek száma |
| `-u <név>` | játékos neve (scoreboardhoz) |
| `-f <fájl>` | konfigurációs állomány útvonala |
| `-l <szint>` | naplózási szint (0..7) |
| `-N` | csak Linux mód (nincs soros port) |
| `-H` | eredménytábla kiírása és kilépés |
| `-h`, `--help` | súgó |

Környezeti változó: `ARKANOID_PLAYER` – a játékos alapértelmezett neve.

Példák:

```sh
# alapértelmezett kártyával
./build/arkanoid -d /dev/ttyACM0 -s 115200

# alopciós formában, gyorsabb játék, több tégla
./build/arkanoid -d dev=/dev/ttyACM0,speed=115200 -v 80 -r 7 -c 9

# soros port nélkül, csak billentyűzettel kipróbálni
./build/arkanoid -N

# eredménytábla megtekintése
./build/arkanoid -H
```

## Soros (UART) protokoll – Linux ↔ STK3700

A kommunikáció szándékosan egyszerű, hogy a mikrokontroller oldalán is triviális
legyen a feldolgozás. A pontos definíció: `include/protocol.h`.

### STK3700 → Linux (vezérlés a kártyáról)

Egy-egy ASCII karakter:

| Byte | Jelentés |
|------|----------|
| `L`  | ütő balra (PB0) |
| `R`  | ütő jobbra (PB1) |
| `G`  | labda / játék indítása |
| `P`  | szünet |

### Linux → STK3700 (állapot a kártya kijelzőjére)

Sorvége (`\n`) karakterrel zárt, egy prefix-betű + szám/betű:

| Formátum | Jelentés |
|----------|----------|
| `S<pontszám>\n` | aktuális pontszám |
| `V<életek>\n`   | hátralévő életek |
| `T<szint>\n`    | aktuális szint |
| `M<állapot>\n`  | `R` fut, `P` szünet, `W` győzelem, `O` game over |

Így a kártyának **nem kell ismernie a játékszabályokat**, csak megjelenítenie az
állapotot; a játéklogika teljes egészében a Linux oldalon fut.

## A szoftver felépítése

| Fájl | Szerep |
|------|--------|
| `src/main.c` | belépési pont, `poll()`-alapú eseményhurok, jelzéskezelés, syslog |
| `src/config.c` | konfiguráció: alapértékek, config fájl, `getopt_long`/`getsubopt` |
| `src/game.c` | játéklogika (labda, ütő, téglák, ütközések) |
| `src/render.c` | színes terminálos megjelenítés (ANSI), raw mód |
| `src/serial.c` | soros port (`termios2` + `ioctl`), protokoll küldés/fogadás |
| `src/scoreboard.c` | eredménytábla fájlba írása/olvasása, rendezett kiírás |

## A követelmények teljesítése

- **(pszeudo-)párhuzamos működés**: egyszálú `poll()` eseményhurok, amely
  egyszerre figyeli a billentyűzetet, a soros portot és a játékóra időzítőjét
  (`src/main.c`).
- **Legalább három rövid paraméter, köztük értéket váró**: pl. `-d <eszköz>`,
  `-s <bps>`, `-v <ms>`, `-r`, `-c`, `-L`, `-u`, `-l` (`src/config.c`).
- **Reguláris fájl írása és olvasása**: eredménytábla (`src/scoreboard.c`) és a
  konfigurációs állomány olvasása (`src/config.c`).
- **Felhasználói bemenetet kezelő beágyazott rendszerrel való kommunikáció
  soros porton**: STK3700 az UART-protokollon keresztül (`src/serial.c`).
- **Interakcióra alkalmas felület, ahol a paraméterek beállíthatók**: parancssori
  kapcsolók + konfigurációs fájl + terminálos játékmenü/állapotsor.
- **Strukturált adatmegjelenítés**: rendezett, keretezett eredménytábla
  (`scoreboard_print`).
- **Rövid használati útmutató**: `-h`/`--help`.
- **Kellő mennyiségű komment**: minden modul magyar nyelvű kommentekkel.
- **Verziókezelés**: a projekt Gitben tárolandó.
