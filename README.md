# Arkanoid – Beágyazott Linux és platformjai

**Készítők**

- **Simon-Fiala Máté**
- **Mertz Attila**
- **Prohászka Domonkos**

A cél az összes tégla kiütése. Az ütő a Linux termináljából és az STK3700 két gombjával is mozgatható. A játék színes pályát rajzol, a kártya a pontszámot és a játékállást mutatja. A téglasorok száma, a játék sebessége, a kezdő életek száma, a soros port és a játékos neve a terminálos menüben és parancssori kapcsolókkal is beállítható.

## Fordítás és indítás Linuxon

A fordításhoz Linux, C11-et támogató C-fordító és CMake 3.22 vagy újabb verzió szükséges. A következő parancsokat a repó gyökérmappájából, interaktív terminálban futtasd.

```sh
cmake -S . -B build
cmake --build build
./build/arkanoid -m
```

A `-m` nyitja meg a terminálos beállításokat. Enterrel elfogadható a felkínált érték. A program közvetlenül is indítható beállításokkal.

```sh
./build/arkanoid -r 4 -s 90 -d /dev/ttyACM0 -u Jatekos
./build/arkanoid -H
./build/arkanoid -h
```

A `-r 4` négy téglasort, a `-s 90` 90 ms-os labdalépési időközt (kisebb = gyorsabb), a `-d /dev/ttyACM0` a soros eszközt (opcionálisan `-b <baud>` a sebességet), a `-u Jatekos` pedig a játékos nevét adja meg. A `-h` a súgót írja ki.

## Vezérlés és pontszám

| Művelet | Terminál | STK3700 |
|---|---|---|
| Ütő balra / jobbra | `a` / `d` vagy `←` / `→` | PB0 / PB1 |
| Indítás / új menet előkészítése | szóköz | |
| Szünet / folytatás | `p` | |
| Kilépés | `q` | |

Téglánként 10 pont jár. A játék a befejezett menetek pontszámát és a játékos nevét az aktuális munkamappában lévő `scoreboard.txt` fájlba menti. A `-H` a tíz legjobb eredményt mutatja csökkenő pontsorrendben.

## STK3700 csatlakoztatása

A program alapértelmezetten a `/dev/ttyACM0` eszközön próbál csatlakozni az STK3700 kártyához (115200 baud, 8N1), ami a `-d <eszköz>` és `-b <baud>` kapcsolókkal vagy a `-m` menüben módosítható. Ha a port nem nyitható meg, a játék billentyűzettel továbbra is használható. A kártya programozásának lépéseit az [STK3700 útmutató](stk3700/README.md) írja le.

## Felépítés

- **main.c** – a `poll()` egyszerre vár a billentyűzetre és a soros portra. A következő labdalépés ideje adja a várakozás időkorlátját.
- **game.c** – kezeli az ütőt, a labdát, az ütközéseket és a játékmenet állapotát.
- **render.c** – a terminál beállítása, színes kirajzolás és kilépéskor visszaállítás.
- **config.c** – a parancssori kapcsolók és a terminálos menü kezelése.
- **scoreboard.c** – az eredmények mentése, beolvasása és rendezése.
- **serial.c** – a soros port beállítása és a játékállapot küldése. A kártya `L` és `R` bájttal mozgatja az ütőt. A Linux pontszámot (`S`), életszámot (`V`), pályaszámot (`T1`) és állapotot (`M`) küld, újsorral lezárt üzenetekben.
