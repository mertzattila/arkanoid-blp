/// @file
/// @brief STK3700 firmware-modul.

/// ***********************************************************************/**
 * @file main.c
 * @brief main() belepesi pont (Silicon Labs super loop).
 *******************************************************************************
 * A tanszeki minta main.c-jevel megegyezo szerkezet: a Silicon Labs
 * rendszer inicializalasa, majd az alkalmazas super loopja.
 ******************************************************************************/
#include "sl_component_catalog.h"
#include "sl_system_init.h"
#include "app.h"
#if defined(SL_CATALOG_POWER_MANAGER_PRESENT)
#include "sl_power_manager.h"
#endif
#if defined(SL_CATALOG_KERNEL_PRESENT)
#include "sl_system_kernel.h"
#else // SL_CATALOG_KERNEL_PRESENT
#include "sl_system_process_action.h"
#endif // SL_CATALOG_KERNEL_PRESENT

/// @brief Inicializalja az alkalmazast es futtatja a fo ciklust.
int main(void)
{
  // A Silicon Labs eszkoz, rendszer es szolgaltatasok inicializalasa.
  sl_system_init();

  // Az alkalmazas inicializalasa.
  app_init();

#if defined(SL_CATALOG_KERNEL_PRESENT)
  // A kernel inditasa (ha jelen van).
  sl_system_kernel_start();
#else // SL_CATALOG_KERNEL_PRESENT
  while (1) {
    // A Silicon Labs komponensek feldolgozo rutinja - ne tavolitsd el!
    sl_system_process_action();

    // Az alkalmazas feldolgozasa.
    app_process_action();

#if defined(SL_CATALOG_POWER_MANAGER_PRESENT)
    // Ha a rendszer engedi, a CPU alvo modba lephet.
    sl_power_manager_sleep();
#endif
  }
#endif // SL_CATALOG_KERNEL_PRESENT
}
