/*
 * Kingdom Defense: programma voor het PSoC 6-bord (CY8CKIT-062-WIFI-BT).
 *
 * Vereiste 59: 59. project that communicates (e.g. UART, BT) with hardware
 * Dit programma draait op het bord en praat via UART (over de USB-kabel, 115200 baud) met het spel. Het bord stuurt wat de
 * speler aanraakt: de slider bepaalt waar de Smid gaat staan, knop 1 is de hamerslag en knop 2 start de volgende wave. Het
 * spel stuurt terug hoe het met de Smid gaat en het bord toont dat met de RGB-led. De andere kant staat in ControlBoard.h.
 *
 * Elk bericht is een regel tekst, zodat je het ook in een seriële monitor kunt volgen:
 *   bord -> spel:  "SLIDER 0" tot "SLIDER 100", "BUTTON 1", "BUTTON 2"
 *   spel -> bord:  "LED G" (hamerslag klaar), "LED R" (herladen), "LED B" (Smid gesneuveld), "LED O" (geen spel bezig)
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cy_pdl.h"
#include "cyhal.h"
#include "cybsp.h"
#include "cycfg_capsense.h"

#define BAUD_RATE             (115200u)
#define CAPSENSE_PRIORITY     (7u)
#define LOOP_DELAY_MS         (10u)
#define SLIDER_STEP           (3)       /* pas bij zoveel procent verschil een nieuw bericht: je vinger trilt altijd wat */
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

/* ---------- CapSense: de slider en de twee aanraakknoppen ---------- */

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

/* Stuurt een bericht op het moment dat de knop aangeraakt wordt, niet zolang de vinger erop blijft. */
static void check_button(uint32_t widget, bool* was_touched, const char* message)
{
    const bool touched = Cy_CapSense_IsWidgetActive(widget, &cy_capsense_context) != 0u;
    if (touched && !*was_touched)
    {
        send_line(message);
    }
    *was_touched = touched;
}

static void check_slider(void)
{
    static int sent = -100;      /* de laatst verstuurde plaats, in procent */
    const cy_stc_capsense_touch_t* touch = Cy_CapSense_GetTouchInfo(CY_CAPSENSE_LINEARSLIDER0_WDGT_ID, &cy_capsense_context);

    if (touch->numPosition == 0u)
    {
        sent = -100;             /* vinger weg: de volgende aanraking telt altijd */
        return;
    }
    const int resolution = cy_capsense_context.ptrWdConfig[CY_CAPSENSE_LINEARSLIDER0_WDGT_ID].xResolution;
    const int place = (touch->ptrPosition->x * 100) / resolution;
    if (abs(place - sent) >= SLIDER_STEP)
    {
        char message[LINE_SIZE];
        snprintf(message, sizeof(message), "SLIDER %d", place);
        send_line(message);
        sent = place;
    }
}

int main(void)
{
    bool button1 = false;
    bool button2 = false;
    uint32_t silent_loops = 0;

    stop_on_error(cybsp_init());
    __enable_irq();

    init_led();
    init_uart();
    init_capsense();
    set_led(true, true, true);   /* even wit: het programma draait. Zonder spel gaat de led na 3 s uit. */
    Cy_CapSense_ScanAllWidgets(&cy_capsense_context);

    for (;;)
    {
        if (Cy_CapSense_IsBusy(&cy_capsense_context) == CY_CAPSENSE_NOT_BUSY)
        {
            Cy_CapSense_ProcessAllWidgets(&cy_capsense_context);
            check_slider();
            check_button(CY_CAPSENSE_BUTTON0_WDGT_ID, &button1, "BUTTON 1");
            check_button(CY_CAPSENSE_BUTTON1_WDGT_ID, &button2, "BUTTON 2");
            Cy_CapSense_ScanAllWidgets(&cy_capsense_context);
        }

        silent_loops = read_uart() ? 0u : silent_loops + 1u;
        if (silent_loops == SILENCE_LOOPS)
        {
            set_led(false, false, false);
        }
        cyhal_system_delay_ms(LOOP_DELAY_MS);
    }
}
