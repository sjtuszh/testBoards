// ssd1306_simple.hpp
// Created by 22320 on 2025/12/18.
// Modified to add SSD1306_SIMPLE class with printf-like interface

#ifndef FREERTOSDEMO_SSD1306_SIMPLE_H
#define FREERTOSDEMO_SSD1306_SIMPLE_H

#include <cstdint>
#include <cstdarg>
#include "ssd1306.h"
#include "ssd1306_fonts.h"

class SSD1306_SIMPLE {
public:
    // Constructor
    SSD1306_SIMPLE();

    // Initialize the display
    void init();

    // Clear the screen
    void clear();

    // Update the screen with buffer contents
    void update();

    // Set cursor position
    void setCursor(uint8_t x, uint8_t y);

    // Get current cursor position
    uint8_t getCursorX() const;
    uint8_t getCursorY() const;

    // Print methods
    void print(const char* str);
    void println(const char* str);

    // Printf-like method
    int printf(const char* format, ...);

    // Print with specific font
    void print(const char* str, const SSD1306_Font_t* font);
    void println(const char* str, const SSD1306_Font_t* font);
    int printf(const SSD1306_Font_t* font, const char* format, ...);

    // Draw methods
    void drawPixel(uint8_t x, uint8_t y, SSD1306_COLOR color = White);
    void drawLine(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2, SSD1306_COLOR color = White);
    void drawRectangle(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2, SSD1306_COLOR color = White);
    void fillRectangle(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2, SSD1306_COLOR color = White);
    void drawCircle(uint8_t x, uint8_t y, uint8_t radius, SSD1306_COLOR color = White);
    void fillCircle(uint8_t x, uint8_t y, uint8_t radius, SSD1306_COLOR color = White);

    // Progress bar methods
    void drawProgressBar(uint8_t x, uint8_t y, uint8_t width, uint8_t height, uint8_t percentage,
                         SSD1306_COLOR borderColor = White, SSD1306_COLOR fillColor = White);
    void drawProgressBarWithText(uint8_t x, uint8_t y, uint8_t width, uint8_t height, uint8_t percentage,
                                 const char* label = nullptr, const SSD1306_Font_t* font = nullptr,
                                 SSD1306_COLOR borderColor = White, SSD1306_COLOR fillColor = White,
                                 SSD1306_COLOR textColor = White);

    // Display control
    void setDisplayOn(bool on);
    bool getDisplayOn() const;
    void setContrast(uint8_t contrast);

    // Get screen dimensions
    uint8_t getWidth() const;
    uint8_t getHeight() const;

    // Set default font (using pointer)
    void setDefaultFont(const SSD1306_Font_t* font);
    const SSD1306_Font_t* getDefaultFont() const;

private:
    // Internal buffer for formatted strings
    char formatBuffer[128];

    // Current font pointer
    const SSD1306_Font_t* currentFont;

    // Internal printf implementation
    int vprintf(const SSD1306_Font_t* font, const char* format, va_list args);
};

#endif // FREERTOSDEMO_SSD1306_SIMPLE_H