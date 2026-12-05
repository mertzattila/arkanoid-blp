# Arkanoid – Beágyazott Linux és platformjai

Készítő:    **Simon-Fiala Máté**
            **Mertz Attila**
            **Prohászka Domonkos**

A cél az összes tégla kiütése. Az ütő a Linux termináljából és az STK3700 két gombjával is mozgatható. A játék színes pályát rajzol, a kártya a pontszámot és a játékállást mutatja. A téglasorok száma, a kezdő életek száma és a játékos neve a terminálos menüben állítható be.

## Fordítás és indítás Linuxon

A repó gyökérmappájából:

```sh
cmake -S . -B build
cmake --build build
./build/arkanoid -m
```

A `-m` nyitja meg a terminálos beállításokat. Enterrel elfogadható a felkínált érték. A program közvetlenül is indítható beállításokkal.

```sh
./build/arkanoid -r 4 -u Domonkos
./build/arkanoid -H
./build/arkanoid -h
```

A program a `/dev/ttyACM0` eszközön próbál csatlakozni az STK3700 kártyához. Ha a port nem nyitható meg, a játék billentyűzettel továbbra is használható. A `-H` az eredménytáblát, a `-h` a teljes súgót írja ki.

| Művelet | Terminál | STK3700 |
|---|---|---|
| Ütő balra / jobbra | `a` / `d` | PB0 / PB1 |
| Indítás / új menet előkészítése | szóköz | |
| Szünet / folytatás | `p` | |
| Kilépés | `q` | |

Téglánként 10 pont jár. A nyert és elvesztett menetek bekerülnek a `scoreboard.txt` fájlba. A `-H` a tíz legjobb eredményt mutatja csökkenő pontsorrendben.

## Felépítés

- **main.c** – a `poll()` egyszerre vár a billentyűzetre és a soros portra. A következő labdalépés ideje adja a várakozás időkorlátját.
- **game.c** – kezeli az ütőt, a labdát, az ütközéseket és a játékmenet állapotát.
- **render.c** – a terminál beállítása, színes kirajzolás és kilépéskor visszaállítás.
- **config.c**, **scoreboard.c** – a kapcsolók és a terminálos beállítások feldolgozása, valamint az eredményfájl írása és olvasása.
- **serial.c** – a Linuxos soros eszköz beállítása (alapból 115200, 8N1). A kártya `L` és `R` bájttal mozgatja az ütőt. A Linux `S` pontszámot, `V` életszámot, `T1` pályaszámot és `M` állapotot küld, újsorral lezárt sorokban. A kártyaoldali forrás és a telepítés leírása a [stk3700](stk3700/README.md) mappában van.
