/***************************************************************************//**
 * @file display.c
 * @brief Az STK3700 szegmenses LCD kezelese az Arkanoid jatekallashoz.
 *
 * @details
 *   A felso, alfanumerikus kijelzore a jatekallapotot / eleteket irjuk
 *   (SegmentLCD_Write), az also, numerikus kijelzore pedig a pontszamot
 *   (SegmentLCD_Number). A jatek logikaja a Linux oldalon fut; ez a modul
 *   csak a Linuxtol kapott allast jeleniti meg.
 ******************************************************************************/

#include "display.h"

#include "segmentlcd.h"

void display_init(void)
{
  /* a kijelzo inicializalasa feszultseg-boost nelkul */
  SegmentLCD_Init(false);
  SegmentLCD_Write("ARKANOID");
  SegmentLCD_Number(0);
}

void display_score(uint32_t score)
{
  /* a numerikus kijelzo 4 jegyu, a tullo erteket korlatozzuk */
  if (score > 9999U) {
    score = 9999U;
  }
  SegmentLCD_Number((int)score);
}

void display_text(const char *text)
{
  /* a SegmentLCD_Write maga vagja le / szokozzel tolti a 7 karakteres mezot */
  SegmentLCD_Write(text);
}
