/***************************************************************************//**
 * @file board.c
 * @brief Hardver absztrakcios reteg (HAL) az EFM32 (Giant Gecko) perifériakhoz.
 *
 * @details
 *   Elvalasztja a hardver-specifikus regiszterbeallitasokat (GPIO, UART,
 *   nyomogombok, SysTick) a jatek logikajatol. Kezeli az aszinkron soros
 *   kommunikaciot es a globalis, nem-blokkolo idoalapot.
 *
 *   A UART es az idoalap resze a tanszeki mintabol szarmazik; a ket
 *   nyomogomb (PB0, PB1) kezelese az Arkanoidhoz lett hozzaadva.
 ******************************************************************************/

#include "board.h"

/* Silicon Labs EMLIB driver konyvtarak */
#include "em_cmu.h"
#include "em_core.h"
#include "em_device.h"
#include "em_gpio.h"
#include "em_usart.h"

/*******************************************************************************
 *******************************   DEFINES   ***********************************
 ******************************************************************************/

/** @brief USB virtualis COM port engedelyezo lab */
#define VCOM_ENABLE_PORT gpioPortF
#define VCOM_ENABLE_PIN 7

/** @brief UART0 TX lab (Location 1) */
#define UART_TX_PORT gpioPortE
#define UART_TX_PIN 0

/** @brief UART0 RX lab (Location 1) */
#define UART_RX_PORT gpioPortE
#define UART_RX_PIN 1

/** @brief PB0 nyomogomb (STK3700: PortB 9. lab) */
#define BTN0_PORT gpioPortB
#define BTN0_PIN 9

/** @brief PB1 nyomogomb (STK3700: PortB 10. lab) */
#define BTN1_PORT gpioPortB
#define BTN1_PIN 10

/** @brief 32 byte-os korpuffer merete a UART0 RX szamara */
#define RX_BUFFER_SIZE 32

/** @brief A szoftveres TX korpuffer merete (hosszabb uzenetekhez is eleg) */
#define TX_BUFFER_SIZE 128

/*******************************************************************************
 ***************************  LOCAL VARIABLES   ********************************
 ******************************************************************************/

/** @brief Globalis idoalap, a SysTick 1 ms-enkent novel. */
static volatile uint32_t msTicks;

/** @brief Korpuffer a UART0 RX szamara */
static volatile uint8_t rx_buffer[RX_BUFFER_SIZE];
static volatile uint16_t rx_head = 0;
static volatile uint16_t rx_tail = 0;

/** @brief Korpuffer a UART0 TX szamara */
static volatile uint8_t tx_buffer[TX_BUFFER_SIZE];
static volatile uint16_t tx_head = 0;
static volatile uint16_t tx_tail = 0;

/*******************************************************************************
 **************************   INTERRUPT HANDLERS   *****************************
 ******************************************************************************/

/***************************************************************************//**
 * @brief UART0 vetel (RX) megszakitas-kezelo.
 * @details A beerkezo byte-ot a korpufferbe teszi; ha a puffer tele van,
 *          eldobja az uj byte-ot a legregebbi olvasatlan adat megorzesere.
 ******************************************************************************/
void UART0_RX_IRQHandler(void)
{
  uint8_t incoming_byte = USART_RxDataGet(UART0);
  USART_IntClear(UART0, _USART_IFC_MASK);

  uint16_t next_head = (rx_head + 1) % RX_BUFFER_SIZE;

  if (next_head != rx_tail) {
    rx_buffer[rx_head] = incoming_byte;
    rx_head = next_head;
  }
}

/***************************************************************************//**
 * @brief UART0 adas (TX) megszakitas-kezelo.
 * @details Amikor a hardver TX puffere ures (TXBL), a szoftveres
 *          korpufferbol tolti fel. Ha nincs tobb adat, letiltja a TXBL
 *          megszakitast.
 ******************************************************************************/
void UART0_TX_IRQHandler(void)
{
  if (tx_head != tx_tail) { /* van olvasatlan adat */
    UART0->TXDATA = tx_buffer[tx_tail];
    tx_tail = (tx_tail + 1) % TX_BUFFER_SIZE;
  } else {
    USART_IntDisable(UART0, USART_IEN_TXBL); /* a puffer ures */
  }
}

/***************************************************************************//**
 * @brief SysTick idozito megszakitas-kezelo (1 ms-enkent).
 ******************************************************************************/
void SysTick_Handler(void)
{
  msTicks++;
}

/*******************************************************************************
 **************************   LOCAL FUNCTIONS   ********************************
 ******************************************************************************/

/***************************************************************************//**
 * @brief GPIO labak inicializalasa (UART labak, nyomogombok, VCOM).
 ******************************************************************************/
static void gpio_init(void)
{
  CMU_ClockEnable(cmuClock_GPIO, 1);

  /* VCOM es UART labak */
  GPIO_PinModeSet(VCOM_ENABLE_PORT, VCOM_ENABLE_PIN, gpioModePushPull, 1);
  GPIO_PinModeSet(UART_TX_PORT, UART_TX_PIN, gpioModePushPull, 1);
  GPIO_PinModeSet(UART_RX_PORT, UART_RX_PIN, gpioModeInput, 0);

  /* nyomogombok bemenetkent, belso felhuzassal (a gombok fold fele kapcsolnak,
   * ezert lenyomva '0'-t, felengedve '1'-et olvasunk) */
  GPIO_PinModeSet(BTN0_PORT, BTN0_PIN, gpioModeInputPull, 1);
  GPIO_PinModeSet(BTN1_PORT, BTN1_PIN, gpioModeInputPull, 1);
}

/***************************************************************************//**
 * @brief UART0 inicializalasa 115200 baud, 8N1, RX megszakitassal.
 ******************************************************************************/
static void uart_init(void)
{
  USART_InitAsync_TypeDef init = USART_INITASYNC_DEFAULT;

  CMU_ClockEnable(cmuClock_UART0, 1);
  USART_InitAsync(UART0, &init);

  /* UART0 jelek a Location 1 hardver labakra */
  UART0->ROUTE |= USART_ROUTE_LOCATION_LOC1;
  UART0->ROUTE |= USART_ROUTE_RXPEN | USART_ROUTE_TXPEN;

  /* elavult megszakitasok torlese, RX Data Valid megszakitas engedelyezese */
  USART_IntClear(UART0, _USART_IFC_MASK);
  USART_IntEnable(UART0, USART_IEN_RXDATAV);
  NVIC_ClearPendingIRQ(UART0_RX_IRQn);
  NVIC_EnableIRQ(UART0_RX_IRQn);

  NVIC_ClearPendingIRQ(UART0_TX_IRQn);
  NVIC_EnableIRQ(UART0_TX_IRQn);
}

/*******************************************************************************
 **************************   GLOBAL FUNCTIONS   *******************************
 ******************************************************************************/

void board_init(void)
{
  gpio_init();
  uart_init();

  /* 1 ms-es SysTick az aktualis orajel alapjan */
  SysTick_Config(CMU_ClockFreqGet(cmuClock_CORE) / 1000U);
}

uint32_t board_millis(void)
{
  return msTicks;
}

bool board_read_char(uint8_t *character)
{
  bool received = false;

  CORE_CRITICAL_SECTION(
    if (rx_head != rx_tail) {
      *character = rx_buffer[rx_tail];
      rx_tail = (rx_tail + 1) % RX_BUFFER_SIZE;
      received = true;
    }
  );

  return received;
}

BoardStatus board_write(const char *message)
{
  if (*message == '\0') {
    return BOARD_OK;
  }

  /* a TX ISR kozben szabadithat fel helyet, ezert elol lementjuk a tail-t */
  const uint16_t tail = tx_tail;
  uint16_t write_index = tx_head;

  while (*message != '\0') {
    uint16_t next_index = (write_index + 1U) % TX_BUFFER_SIZE;
    if (next_index == tail) {
      return BOARD_TX_FULL;
    }

    tx_buffer[write_index] = (uint8_t)*message;
    write_index = next_index;
    message++;
  }

  /* az egesz uzenet publikalasa es a TX megszakitas engedelyezese egyben */
  CORE_CRITICAL_SECTION(
    tx_head = write_index;
    USART_IntEnable(UART0, USART_IEN_TXBL);
  );

  return BOARD_OK;
}

BoardStatus board_write_byte(uint8_t byte)
{
  /* egyetlen byte kuldese: egy 2 elemu, null-terminalt sztringkent */
  char buf[2];
  buf[0] = (char)byte;
  buf[1] = '\0';
  return board_write(buf);
}

bool board_button_pressed(BoardButton button)
{
  /* a gombok lenyomva '0'-t adnak (aktiv alacsony), ezert invertalunk */
  if (button == BOARD_BUTTON_LEFT) {
    return GPIO_PinInGet(BTN0_PORT, BTN0_PIN) == 0;
  } else {
    return GPIO_PinInGet(BTN1_PORT, BTN1_PIN) == 0;
  }
}
