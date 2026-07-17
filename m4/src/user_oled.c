/*
 * user_oled.c
 * Adapted from E:\code\adi\OLED2\user_oled.c
 */

#include <stdio.h>
#include <string.h>
#include "mxc_delay.h"
#include "mxc_device.h"
#include "i2c.h"
#include "user_fonts.h"
#include "user_oled.h"

#define I2C_MASTER MXC_I2C1
#define I2C_FREQ  100000

mxc_i2c_req_t req;

/* OLED GDDRAM: 8 pages × 128 columns = 1024 bytes
 * Flash_OLED_Buffer[0] = 0x40 control byte (DAT prefix)
 * OLED_buffer points to Flash_OLED_Buffer+1 = 1024 bytes of actual data */
uint8_t Flash_OLED_Buffer[1025] = {0};
uint8_t *OLED_buffer = Flash_OLED_Buffer + 1;

/* Write one command byte to OLED */
int WriteCmd(unsigned char I2C_Command)
{
    uint8_t buffer[2];
    buffer[0] = COM;   /* 0x00 = command */
    buffer[1] = I2C_Command;

    req.tx_buf  = buffer;
    req.i2c     = I2C_MASTER;
    req.addr    = SSD1306_ADDR;
    req.tx_len  = 2;
    req.rx_buf  = NULL;
    req.rx_len  = 0;
    req.restart = 0;
    req.callback = NULL;

    int ret = MXC_I2C_MasterTransaction(&req);
    if (ret != 0) {
        printf("[OLED] WriteCmd 0x%02X failed: %d\n", I2C_Command, ret);
    }
    MXC_Delay(MXC_DELAY_MSEC(5));
    return ret;
}

/* Write one data byte to OLED */
int WriteDat(unsigned char I2C_Data)
{
    uint8_t buffer[2];
    buffer[0] = DAT;   /* 0x40 = data */
    buffer[1] = I2C_Data;

    req.tx_buf  = buffer;
    req.i2c     = I2C_MASTER;
    req.addr    = SSD1306_ADDR;
    req.tx_len  = 2;
    req.rx_buf  = NULL;
    req.rx_len  = 0;
    req.restart = 0;
    req.callback = NULL;

    int ret = MXC_I2C_MasterTransaction(&req);
    if (ret != 0) {
        printf("[OLED] WriteDat 0x%02X failed: %d\n", I2C_Data, ret);
    }
    MXC_Delay(MXC_DELAY_MSEC(5));
    return ret;
}

/* Scan I2C bus (used during init to verify OLED is present) */
static void I2C_Scan(void)
{
    req.i2c     = I2C_MASTER;
    req.addr    = 0;
    req.tx_buf  = NULL;
    req.tx_len  = 0;
    req.rx_buf  = NULL;
    req.rx_len  = 0;
    req.restart = 0;
    req.callback = NULL;

    printf("-->Scanning I2C bus...\n");
    uint8_t counter = 0;
    for (uint8_t address = 8; address < 120; address++) {
        req.addr = address;
        if (MXC_I2C_MasterTransaction(&req) == 0) {
            printf("Found device at 0x%02X%s\n", address,
                   address == SSD1306_ADDR ? " <-- OLED" : "");
            counter++;
        }
        MXC_Delay(MXC_DELAY_MSEC(10));
    }
    printf("-->Scan finished. %d device(s) found\n", counter);
}

/* Initialize OLED display */
void OLED_Init(void)
{
    /* Setup I2C request structure */
    req.i2c     = I2C_MASTER;
    req.addr    = 0;
    req.tx_buf  = NULL;
    req.tx_len  = 0;
    req.rx_buf  = NULL;
    req.rx_len  = 0;
    req.restart = 0;
    req.callback = NULL;

    printf("-->I2C Master Initialization\n");
    MXC_I2C_SetFrequency(I2C_MASTER, I2C_FREQ);

    I2C_Scan();

    /* SSD1316 initialization sequence */
    WriteCmd(0xAE);   /* Display OFF */
    WriteCmd(0x20);   /* Set memory addressing mode */
    WriteCmd(0x00);   /* Horizontal addressing mode */
    WriteCmd(0xB0);   /* Set page address */
    WriteCmd(0xC8);   /* Com scan direction */
    WriteCmd(0x00);   /* Set column address low nibble */
    WriteCmd(0x10);   /* Set column address high nibble */
    WriteCmd(0x40);   /* Set display start line */
    WriteCmd(0x81);   /* Set contrast */
    WriteCmd(0xFF);   /* Max contrast */
    WriteCmd(0xA1);   /* Segment remap (col127 = SEG0) */
    WriteCmd(0xA6);   /* Normal display */
    WriteCmd(0xA8);   /* Set multiplex ratio */
    WriteCmd(0x3F);   /* 1/64 duty */
    WriteCmd(0xA4);   /* Output follows RAM */
    WriteCmd(0xD3);   /* Display offset */
    WriteCmd(0x00);   /* No offset */
    WriteCmd(0xD5);   /* Clock divide */
    WriteCmd(0xF0);   /* Divider = 0, Fosc = 8 */
    WriteCmd(0xD9);   /* Pre-charge period */
    WriteCmd(0x22);   /* Phase2 = 2, Phase1 = 2 */
    WriteCmd(0xDA);   /* COM pin config */
    WriteCmd(0x12);   /* Alternative config */
    WriteCmd(0xDB);   /* VCOMH */
    WriteCmd(0x20);   /* VCOMH = 0.69 × VCC */
    WriteCmd(0x8D);   /* Charge pump */
    WriteCmd(0x14);   /* Enable charge pump */
    WriteCmd(0xAF);   /* Display ON */

    printf("OLED_Init done\n");
}

/* Send all framebuffer data to OLED in one I2C transaction */
void OLED_Display(void)
{
    /* Set column range 0..127 and page range 0..7 */
    WriteCmd(0x21);               /* Set column address */
    WriteCmd(0x00);               /* Start column = 0 */
    WriteCmd(SSD1306_WIDTH - 1);  /* End column = 127 */
    WriteCmd(0x22);               /* Set page address */
    WriteCmd(0x00);               /* Start page = 0 */
    WriteCmd(OLED_PAGE_SIZE - 1); /* End page = 7 */

    /* Send all 1025 bytes: [0x40 control][1024 data bytes] */
    Flash_OLED_Buffer[0] = DAT;  /* 0x40 = data prefix */
    req.tx_buf  = Flash_OLED_Buffer;
    req.i2c     = I2C_MASTER;
    req.addr    = SSD1306_ADDR;
    req.tx_len  = 1025;  /* 1 control + 1024 data */
    req.rx_buf  = NULL;
    req.rx_len  = 0;
    req.restart = 0;
    req.callback = NULL;

    int ret = MXC_I2C_MasterTransaction(&req);
    if (ret != 0) {
        printf("[OLED] Display failed: %d\n", ret);
    }
}

/* Clear framebuffer */
void OLED_CLear(unsigned char clear_data)
{
    if (clear_data) {
        memset(OLED_buffer, 0xFF, SSD1306_WIDTH * OLED_PAGE_SIZE);
    } else {
        memset(OLED_buffer, 0x00, SSD1306_WIDTH * OLED_PAGE_SIZE);
    }
}

/* Set a single pixel in the framebuffer */
void OLED_Set_Pixel(unsigned char x, unsigned char y, unsigned char color)
{
    if (x >= SSD1306_WIDTH || y >= SSD1306_HEIGHT) return;

    unsigned int index = (y / OLED_PAGE_SIZE) * SSD1306_WIDTH + x;

    if (color) {
        OLED_buffer[index] |=  (1 << (y % OLED_PAGE_SIZE));
    } else {
        OLED_buffer[index] &= ~(1 << (y % OLED_PAGE_SIZE));
    }
}

/* Draw one ASCII character at position (x, y) */
void OLED_ShowChar(uint8_t x, uint8_t y, uint8_t chr, uint8_t Char_Size, uint8_t mode)
{
    unsigned char c = 0, i = 0, tmp, j = 0;
    c = chr - ' ';  /* Offset into font table */

    if (x > SSD1306_WIDTH - 1) {
        x = 0;
        y += 2;
    }

    if (Char_Size == 16) {
        for (i = 0; i < 16; i++) {
            if (mode) {
                tmp = Font8X16[c * 16 + i];
            } else {
                tmp = ~Font8X16[c * 16 + i];
            }
            for (j = 0; j < 8; j++) {
                if (tmp & (0x80 >> j)) {
                    OLED_Set_Pixel(x + j, y + i, 1);
                } else {
                    OLED_Set_Pixel(x + j, y + i, 0);
                }
            }
        }
    } else if (Char_Size == 8) {
        for (i = 0; i < 8; i++) {
            if (mode) {
                tmp = Font6x8[c][i];
            } else {
                tmp = ~Font6x8[c][i];
            }
            for (j = 0; j < 8; j++) {
                if (tmp & (0x80 >> j)) {
                    OLED_Set_Pixel(x + j, y + i, 1);
                } else {
                    OLED_Set_Pixel(x + j, y + i, 0);
                }
            }
        }
    }
}

/* Write a null-terminated string starting at (x, y) */
void GUI_ShowString(uint8_t x, uint8_t y, uint8_t *chr, uint8_t Char_Size, uint8_t mode)
{
    unsigned char j = 0;
    unsigned char csize;

    if (Char_Size == 16) {
        csize = Char_Size / 2;
    } else if (Char_Size == 8) {
        csize = Char_Size / 2 + 2;
    } else {
        return;
    }

    while (chr[j] != '\0') {
        OLED_ShowChar(x, y, chr[j], Char_Size, mode);
        x += csize;
        if (x > 120) {
            x = 0;
            y += Char_Size;
        }
        j++;
    }
}
