/*
 * main.c
 * MAX78000 I2C SSD1316 OLED demo
 */

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "board.h"
#include "mxc_device.h"
#include "mxc_delay.h"
#include "user_oled.h"

/******************************************************************************/
int main(void)
{
    OLED_Init();              /* Initialize I2C + scan + OLED init sequence */
    OLED_CLear(0);            /* Clear screen (fill 0x00) */
    OLED_Display();           /* Push to OLED */

    MXC_Delay(MXC_DELAY_MSEC(200));

    /* Draw "HELLO EEPW" at center of screen using 16pt font */
    GUI_ShowString(16, 24, (uint8_t *)"ADI CODEFUSION", 16, 1);
    OLED_Display();

    printf("\nOLED demo complete.\n");
    return 0;
}
