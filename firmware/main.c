/*
 * Kingdom Defense: programma voor het PSoC 6-bord (CY8CKIT-062-WIFI-BT).
 *
 * Vereiste 59: 59. project that communicates (e.g. UART, BT) with hardware
 * Dit programma draait op het bord en praat via UART (over de USB-kabel, 115200 baud) met het spel. Het bord stuurt wat de
 * speler doet: zolang aanraakknop BTN0 of BTN1 ingedrukt is, loopt de Smid terug of vooruit over de weg, en drukknop SW2
 * (naast de reset) is zijn hamerslag. Het spel stuurt terug hoe het met de Smid gaat en het bord toont dat met de RGB-led.
 * De andere kant staat in ControlBoard.h.
 *
 * Elk bericht is een regel tekst, zodat je het ook in een seriële monitor kunt volgen:
 *   bord -> spel:  "WALK -1" (terug), "WALK 1" (vooruit), "WALK 0" (stop), "SLAM"
 *   spel -> bord:  "LED G" (hamerslag klaar), "LED R" (herladen), "LED B" (Smid gesneuveld), "LED O" (geen spel bezig)
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "cy_pdl.h"
#include "cyhal.h"
#include "cybsp.h"
#include "cycfg_capsense.h"

#define BAUD_RATE             (115200u)
#define CAPSENSE_PRIORITY     (7u)
#define LOOP_DELAY_MS         (10u)
#define REPEAT_LOOPS          (15u)     /* ca. 0,15 s: zo dikwijls herhalen we "WALK" zolang een knop ingedrukt is */
#define SILENCE_LOOPS         (300u)    /* ca. 3 s niets gehoord: het spel is weg, dus de led gaat uit */
#define LINE_SIZE             (16u)

static cyhal_uart_t uart;

static void stop_on_error(cy_rslt_t result)
{
    if (result != CY_RSLT_SUCCESS)
    {
        CY_ASSERT(0);
    }
}

/* ---------- Led ---------- */

static void set_led(bool red, bool green, bool blue)
{
    cyhal_gpio_write(CYBSP_LED_RGB_RED, red ? CYBSP_LED_STATE_ON : CYBSP_LED_STATE_OFF);
    cyhal_gpio_write(CYBSP_LED_RGB_GREEN, green ? CYBSP_LED_STATE_ON : CYBSP_LED_STATE_OFF);
    cyhal_gpio_write(CYBSP_LED_RGB_BLUE, blue ? CYBSP_LED_STATE_ON : CYBSP_LED_STATE_OFF);
}

static void init_led(void)
{
    stop_on_error(cyhal_gpio_init(CYBSP_LED_RGB_RED, CYHAL_GPIO_DIR_OUTPUT, CYHAL_GPIO_DRIVE_STRONG, CYBSP_LED_STATE_OFF));
    stop_on_error(cyhal_gpio_init(CYBSP_LED_RGB_GREEN, CYHAL_GPIO_DIR_OUTPUT, CYHAL_GPIO_DRIVE_STRONG, CYBSP_LED_STATE_OFF));
    stop_on_error(cyhal_gpio_init(CYBSP_LED_RGB_BLUE, CYHAL_GPIO_DIR_OUTPUT, CYHAL_GPIO_DRIVE_STRONG, CYBSP_LED_STATE_OFF));
}

/* ---------- UART: praten met het spel ---------- */

static void init_uart(void)
{
    const cyhal_uart_cfg_t config =
    {
        .data_bits = 8,
        .stop_bits = 1,
        .parity = CYHAL_UART_PARITY_NONE,
        .rx_buffer = NULL,
        .rx_buffer_size = 0
    };
    stop_on_error(cyhal_uart_init(&uart, CYBSP_DEBUG_UART_TX, CYBSP_DEBUG_UART_RX, NC, NC, NULL, &config));
    stop_on_error(cyhal_uart_set_baud(&uart, BAUD_RATE, NULL));
}

static void send_line(const char* text)
{
    for (const char* c = text; *c != '\0'; ++c)
    {
        cyhal_uart_putc(&uart, (uint8_t)*c);
    }
    cyhal_uart_putc(&uart, '\n');
}

/* Voert één regel van het spel uit. Geeft false als het geen geldig bericht is. */
static bool handle_line(const char* line)
{
    if (strncmp(line, "LED ", 4) != 0 || strlen(line) != 5u || strchr("RGBO", line[4]) == NULL)
    {
        return false;
    }
    set_led(line[4] == 'R', line[4] == 'G', line[4] == 'B');
    return true;
}

/* Leest alles wat binnengekomen is. Geeft true als er een geldig bericht bij was. */
static bool read_uart(void)
{
    static char line[LINE_SIZE];
    static size_t length = 0;
    bool heard = false;

    while (cyhal_uart_readable(&uart) > 0u)
    {
        uint8_t c = 0;
        if (cyhal_uart_getc(&uart, &c, 1u) != CY_RSLT_SUCCESS)
        {
            break;
        }
        if (c == '\n')
        {
            line[length] = '\0';
            heard = handle_line(line) || heard;
            length = 0;
        }
        else if (length < LINE_SIZE - 1u)
        {
            line[length++] = (char)c;
        }
    }
    return heard;
}

/* ---------- Knoppen: CapSense BTN0 en BTN1 om te lopen, drukknop SW2 voor de hamerslag ---------- */

static void capsense_isr(void)
{
    Cy_CapSense_InterruptHandler(CYBSP_CSD_HW, &cy_capsense_context);
}

static void init_capsense(void)
{
    const cy_stc_sysint_t interrupt = { .intrSrc = CYBSP_CSD_IRQ, .intrPriority = CAPSENSE_PRIORITY };

    stop_on_error(Cy_CapSense_Init(&cy_capsense_context));
    stop_on_error(Cy_SysInt_Init(&interrupt, capsense_isr));
    NVIC_ClearPendingIRQ(interrupt.intrSrc);
    NVIC_EnableIRQ(interrupt.intrSrc);
    stop_on_error(Cy_CapSense_Enable(&cy_capsense_context));
}

/* -1 = terug (BTN0), 1 = vooruit (BTN1), 0 = stilstaan: geen van beide of allebei tegelijk. */
static int touched_direction(void)
{
    const bool back = Cy_CapSense_IsWidgetActive(CY_CAPSENSE_BUTTON0_WDGT_ID, &cy_capsense_context) != 0u;
    const bool forward = Cy_CapSense_IsWidgetActive(CY_CAPSENSE_BUTTON1_WDGT_ID, &cy_capsense_context) != 0u;
    return (forward ? 1 : 0) - (back ? 1 : 0);
}

/* Meldt elke verandering meteen. Zolang een knop ingedrukt is herhalen we het bericht: hoort het spel niets meer (kabel
 * eruit, bord gereset), dan stopt de Smid. */
static void send_direction(int direction)
{
    static int sent = 0;
    static uint32_t loops = 0;

    ++loops;
    if (direction != sent || (direction != 0 && loops >= REPEAT_LOOPS))
    {
        char message[LINE_SIZE];
        snprintf(message, sizeof(message), "WALK %d", direction);
        send_line(message);
        sent = direction;
        loops = 0;
    }
}

/* Stuurt één bericht op het moment dat SW2 ingedrukt wordt, niet zolang hij ingedrukt blijft. */
static void check_slam_button(void)
{
    static bool was_pressed = false;
    const bool pressed = cyhal_gpio_read(CYBSP_SW2) == CYBSP_BTN_PRESSED;
    if (pressed && !was_pressed)
    {
        send_line("SLAM");
    }
    was_pressed = pressed;
}

int main(void)
{
    int direction = 0;
    uint32_t silent_loops = 0;

    stop_on_error(cybsp_init());
    __enable_irq();

    init_led();
    init_uart();
    init_capsense();
    stop_on_error(cyhal_gpio_init(CYBSP_SW2, CYHAL_GPIO_DIR_INPUT, CYHAL_GPIO_DRIVE_PULLUP, CYBSP_BTN_OFF));
    set_led(true, true, true);   /* even wit: het programma draait. Zonder spel gaat de led na 3 s uit. */
    Cy_CapSense_ScanAllWidgets(&cy_capsense_context);

    for (;;)
    {
        if (Cy_CapSense_IsBusy(&cy_capsense_context) == CY_CAPSENSE_NOT_BUSY)
        {
            Cy_CapSense_ProcessAllWidgets(&cy_capsense_context);
            direction = touched_direction();
            Cy_CapSense_ScanAllWidgets(&cy_capsense_context);
        }
        send_direction(direction);
        check_slam_button();

        silent_loops = read_uart() ? 0u : silent_loops + 1u;
        if (silent_loops == SILENCE_LOOPS)
        {
            set_led(false, false, false);
        }
        cyhal_system_delay_ms(LOOP_DELAY_MS);
    }
}
