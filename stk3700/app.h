/// @file
/// @brief STK3700 firmware-modul.

/// ***********************************************************************/**
 * @file app.h
 * @brief Felso szintu alkalmazas-fuggvenyek (Silicon Labs super loop).
 ******************************************************************************/
#ifndef APP_H
#define APP_H

/// @brief Alkalmazas inicializalasa (egyszer, inditaskor).
void app_init(void);

/// @brief Az alkalmazas egy lepese (a super loopbol ismetelten hivodik).
void app_process_action(void);

#endif /* APP_H */
