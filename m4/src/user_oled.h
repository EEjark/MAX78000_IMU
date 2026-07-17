/*
 * user_oled.h
 */

#ifndef OLED_USER_OLED_H_
#define OLED_USER_OLED_H_

#include <stdint.h>

#define SSD1306_ADDR   0x3C
#define COM            0x00
#define DAT            0x40

#define OLED_PAGE_SIZE  8
#define SSD1306_WIDTH   128
#define SSD1306_HEIGHT  64

int  WriteCmd(unsigned char I2C_Command);
int  WriteDat(unsigned char I2C_Data);
void OLED_Init(void);
void OLED_Display(void);
void OLED_CLear(unsigned char clear_data);

void OLED_ShowChar(uint8_t x, uint8_t y, uint8_t chr, uint8_t Char_Size, uint8_t mode);
void GUI_ShowString(uint8_t x, uint8_t y, uint8_t *chr, uint8_t Char_Size, uint8_t mode);

#endif /* OLED_USER_OLED_H_ */
