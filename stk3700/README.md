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
   - **Simple Button** komponens, **két példánnyal**: `btn0` és `btn1`
     (a Project Configurator → Software Components → Simple Button). Ezek adják a
     `sl_button_btn0` / `sl_button_btn1` instance-eket és hívják a mi
     `sl_button_on_change()` callbackünket.
4. Fordítsd és flasheld a kártyára.

A `segmentlcd.c` / `segmentlcd.h` és a Silicon Labs rendszerfájlok
(`sl_system_*`, `em_*`) a Simplicity Studio projekt részei; ezeket **nem**
másoltuk ide, mert a BSP adja őket.

## Hardver / komponens-feltételezések

- **UART0**, Location 1 (TX: PE0, RX: PE1), **115200 baud, 8N1** — a VCOM-on
  keresztül jelenik meg Linux oldalon (pl. `/dev/ttyACM0`).
- **Nyomógombok a "Simple Button" komponensen keresztül** (nem közvetlen GPIO):
  - `sl_button_btn0` = **BTN0 (PB0)** → ütő **balra** (`L`)
  - `sl_button_btn1` = **BTN1 (PB1)** → ütő **jobbra** (`R`)
  - A gomb-GPIO-k konfigurálását és a lekérdezést a komponens végzi; mi csak a
    `sl_button_on_change()` callbackben jegyezzük fel a lenyomást.

A játék / labda **indítását és a szünetet a Linux oldalról** (szóköz, `p`)
kezeljük; a kártya két gombja csak az ütő balra/jobbra mozgatására szolgál.
(A protokoll a `G`/`P` parancsokat is tartalmazza, de a kártya nem küldi őket.)

## Soros (UART) protokoll

Lásd `protocol.h`. Röviden:

**Kártya → Linux** (1 byte/parancs): `L` balra, `R` jobbra.
(A protokoll `G` indítás / `P` szünet parancsait a kártya nem küldi — azokat a
Linux oldalról kezeljük.)

**Linux → Kártya** (`\n`-nel zárt sorok):
`S<pontszám>`, `V<életek>`, `T<szint>`, `M<állapot>` (R/P/W/O).

## Megjelenítés a kijelzőn

- **Alsó, numerikus kijelző:** aktuális pontszám (`S` üzenetből).
- **Felső, alfanumerikus kijelző:** az állapottól függően
  `LIFE <n>` (futás közben), `PAUSE`, `WIN` vagy `GAMEOVER`.

## Kapcsolat a tanszéki mintákkal

A `board.c` UART- és időalap-rétege a "Banánfa" mintából származik; kiegészítve
egy egy-byte-os küldő segédfüggvénnyel (`board_write_byte`). A nyomógombokat a
Snake-minta megoldása szerint a **Simple Button** komponens kezeli
(`sl_button_on_change` callback, `sl_button_btn0` / `sl_button_btn1`
instance-ek), a `board.c` ezt csomagolja a `board_button_take_press()` mögé.
A `main.c` / `app.c` szerkezete a Banánfa-minta super loopját követi.
