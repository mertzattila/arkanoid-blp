# Arkanoid – STK3700 (Giant Gecko) kártya-oldal

Ez a mikrokontroller-oldali kód az Arkanoid játékhoz. A **tényleges játék a
Linux oldalon fut**; a kártya feladata kettős:

1. **Vezérlés:** a két nyomógomb (PB0, PB1) lenyomásakor vezérlő parancsot küld
   a Linux programnak soros porton (UART).
2. **Kijelzés:** a Linuxtól érkező játékállást (pontszám, életek, állapot) a
   szegmenses LCD-n megjeleníti.

Így a kártyának nem kell ismernie a játékszabályokat, csak a protokollt.

## Fájlok

| Fájl | Szerep |
|------|--------|
| `main.c` | belépési pont (Silicon Labs super loop) |
| `app.c` / `app.h` | `app_init()` + `app_process_action()`: a két feladat összekötése |
| `board.c` / `board.h` | HAL: UART (115200 8N1), SysTick (ms), PB0/PB1 gombok |
| `display.c` / `display.h` | szegmenses LCD: pontszám (numerikus), állapot/életek (szöveges) |
| `game.c` / `game.h` | protokoll-kliens: UART→kijelző, gombok→UART |
| `protocol.h` | a soros protokoll (**szó szerint azonos** a Linux oldaléval) |

## Beillesztés Simplicity Studio projektbe

1. Hozz létre egy üres **"Empty C Project"**-et az STK3700-hoz
   (vagy indulj a tanszéki mintaprojektből).
2. Add a projekthez a `board.c`, `display.c`, `game.c`, `app.c`, `main.c`
   fájlokat és a `.h` fejléceket (felülírva a minta `app.c`/`main.c`-jét).
3. Telepítsd a szükséges szoftverkomponenseket (Software Components):
   - **GPIO**, **USART/UART** (EMLIB: `em_gpio`, `em_usart`, `em_cmu`, `em_core`)
   - **Segment LCD** driver (a `segmentlcd.h` / `segmentlcd.c` ehhez tartozik,
     ezt a minta/BSP biztosítja — ezért nincs itt külön `segmentlcd.c`)
4. Fordítsd és flasheld a kártyára.

A `segmentlcd.c` / `segmentlcd.h` és a Silicon Labs rendszerfájlok
(`sl_system_*`, `em_*`) a Simplicity Studio projekt részei; ezeket **nem**
másoltuk ide, mert a BSP adja őket.

## Hardver-feltételezések

- **UART0**, Location 1 (TX: PE0, RX: PE1), **115200 baud, 8N1** — a VCOM-on
  keresztül jelenik meg Linux oldalon (pl. `/dev/ttyACM0`).
- **PB0** nyomógomb: PortB 9. láb — ütő **balra** (`L`).
- **PB1** nyomógomb: PortB 10. láb — ütő **jobbra** (`R`).
- **PB0 + PB1 együtt:** labda / játék **indítása** (`G`).

A gombok aktív alacsonyak (lenyomva `0`), belső felhúzással.

## Soros (UART) protokoll

Lásd `protocol.h`. Röviden:

**Kártya → Linux** (1 byte/parancs): `L` balra, `R` jobbra, `G` indítás, `P` szünet.

**Linux → Kártya** (`\n`-nel zárt sorok):
`S<pontszám>`, `V<életek>`, `T<szint>`, `M<állapot>` (R/P/W/O).

## Megjelenítés a kijelzőn

- **Alsó, numerikus kijelző:** aktuális pontszám (`S` üzenetből).
- **Felső, alfanumerikus kijelző:** az állapottól függően
  `LIFE <n>` (futás közben, `V`/`M` alapján), `PAUSE`, `WIN` vagy `GAMEOVER`.

## Kapcsolat a tanszéki mintával

A `board.c` UART- és időalap-rétege a tanszéki "Banánfa" mintából származik;
kiegészítettük a két nyomógomb kezelésével (`board_button_pressed`) és egy
egy-byte-os küldő segédfüggvénnyel (`board_write_byte`). A `main.c`/`app.c`
szerkezete a minta super loopját követi.
