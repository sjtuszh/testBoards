// ssd1306_simple.cpp
// Created by 22320 on 2025/12/18.
// Modified to implement SSD1306_SIMPLE class with printf-like interface

#include "SSD1306_SIMPLE.hpp"
#include <cstdio>
#include <cstring>

// Default font pointer
#ifdef SSD1306_INCLUDE_FONT_6x8
static const SSD1306_Font_t* DEFAULT_FONT_PTR = &Font_6x8;
#elif defined(SSD1306_INCLUDE_FONT_7x10)
static const SSD1306_Font_t* DEFAULT_FONT_PTR = &Font_7x10;
#elif defined(SSD1306_INCLUDE_FONT_11x18)
static const SSD1306_Font_t* DEFAULT_FONT_PTR = &Font_11x18;
#else
#error "No font defined in ssd1306_conf.h"
#endif

SSD1306_SIMPLE::SSD1306_SIMPLE() : currentFont(DEFAULT_FONT_PTR) {
    // Initialize format buffer
    formatBuffer[0] = '\0';
}

void SSD1306_SIMPLE::init() {
    ssd1306_Init();
}

void SSD1306_SIMPLE::clear() {
    ssd1306_Fill(Black);
    ssd1306_SetCursor(0, 0);
}

void SSD1306_SIMPLE::update() {
    ssd1306_UpdateScreen();
}

void SSD1306_SIMPLE::setCursor(uint8_t x, uint8_t y) {
    ssd1306_SetCursor(x, y);
}

uint8_t SSD1306_SIMPLE::getCursorX() const {
    // Note: This would require access to the internal SSD1306 structure
    // For simplicity, we'll return 0
    return 0;
}

uint8_t SSD1306_SIMPLE::getCursorY() const {
    // Note: This would require access to the internal SSD1306 structure
    // For simplicity, we'll return 0
    return 0;
}

void SSD1306_SIMPLE::print(const char* str) {
    // Use current font
    print(str, currentFont);
}

void SSD1306_SIMPLE::println(const char* str) {
    print(str);
    // Move to next line (approximate)
    // Since we can't easily get cursor position, this is simplified
}

int SSD1306_SIMPLE::printf(const char* format, ...) {
    va_list args;
    va_start(args, format);
    int result = vprintf(currentFont, format, args);
    va_end(args);
    return result;
}

void SSD1306_SIMPLE::print(const char* str, const SSD1306_Font_t* font) {
    ssd1306_WriteString(const_cast<char*>(str), *font, White);
}

void SSD1306_SIMPLE::println(const char* str, const SSD1306_Font_t* font) {
    print(str, font);
    // Move to next line (approximate)
}

int SSD1306_SIMPLE::printf(const SSD1306_Font_t* font, const char* format, ...) {
    va_list args;
    va_start(args, format);
    int result = vprintf(font, format, args);
    va_end(args);
    return result;
}

void SSD1306_SIMPLE::drawPixel(uint8_t x, uint8_t y, SSD1306_COLOR color) {
    ssd1306_DrawPixel(x, y, color);
}

void SSD1306_SIMPLE::drawLine(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2, SSD1306_COLOR color) {
    ssd1306_Line(x1, y1, x2, y2, color);
}

void SSD1306_SIMPLE::drawRectangle(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2, SSD1306_COLOR color) {
    ssd1306_DrawRectangle(x1, y1, x2, y2, color);
}

void SSD1306_SIMPLE::fillRectangle(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2, SSD1306_COLOR color) {
    ssd1306_FillRectangle(x1, y1, x2, y2, color);
}

void SSD1306_SIMPLE::drawCircle(uint8_t x, uint8_t y, uint8_t radius, SSD1306_COLOR color) {
    ssd1306_DrawCircle(x, y, radius, color);
}

void SSD1306_SIMPLE::fillCircle(uint8_t x, uint8_t y, uint8_t radius, SSD1306_COLOR color) {
    ssd1306_FillCircle(x, y, radius, color);
}

// Progress bar implementation
void SSD1306_SIMPLE::drawProgressBar(uint8_t x, uint8_t y, uint8_t width, uint8_t height, uint8_t percentage,
                                     SSD1306_COLOR borderColor, SSD1306_COLOR fillColor) {
    // Clamp percentage to 0-100
    if (percentage > 100) {
        percentage = 100;
    }

    // Draw border
    drawRectangle(x, y, x + width - 1, y + height - 1, borderColor);

    // Calculate fill width
    uint8_t fillWidth = (width - 2) * percentage / 100;

    // Draw fill (with 1 pixel margin inside border)
    if (fillWidth > 0) {
        fillRectangle(x + 1, y + 1, x + 1 + fillWidth, y + height - 2, fillColor);
    }
}

void SSD1306_SIMPLE::drawProgressBarWithText(uint8_t x, uint8_t y, uint8_t width, uint8_t height, uint8_t percentage,
                                             const char* label, const SSD1306_Font_t* font,
                                             SSD1306_COLOR borderColor, SSD1306_COLOR fillColor,
                                             SSD1306_COLOR textColor) {
    // Use default font if not specified
    const SSD1306_Font_t* textFont = (font != nullptr) ? font : currentFont;

    // Draw progress bar
    drawProgressBar(x, y, width, height, percentage, borderColor, fillColor);

    // Calculate text position (centered in progress bar)
    uint8_t textX = x + 2;
    uint8_t textY = y + (height - textFont->height) / 2;

    // Save current cursor position
    uint8_t savedCursorX = getCursorX();
    uint8_t savedCursorY = getCursorY();

    // Set cursor for text
    setCursor(textX, textY);

    // Prepare text
    if (label != nullptr) {
        // Format: label + percentage
        snprintf(formatBuffer, sizeof(formatBuffer), "%s %d%%", label, percentage);
    } else {
        // Format: just percentage
        snprintf(formatBuffer, sizeof(formatBuffer), "%d%%", percentage);
    }

    // Draw text
    print(formatBuffer, textFont);

    // Restore cursor position
    setCursor(savedCursorX, savedCursorY);
}

void SSD1306_SIMPLE::setDisplayOn(bool on) {
    ssd1306_SetDisplayOn(on ? 1 : 0);
}

bool SSD1306_SIMPLE::getDisplayOn() const {
    return ssd1306_GetDisplayOn() != 0;
}

void SSD1306_SIMPLE::setContrast(uint8_t contrast) {
    ssd1306_SetContrast(contrast);
}

uint8_t SSD1306_SIMPLE::getWidth() const {
    return SSD1306_WIDTH;
}

uint8_t SSD1306_SIMPLE::getHeight() const {
    return SSD1306_HEIGHT;
}

void SSD1306_SIMPLE::setDefaultFont(const SSD1306_Font_t* font) {
    if (font != nullptr) {
        currentFont = font;
    }
}

const SSD1306_Font_t* SSD1306_SIMPLE::getDefaultFont() const {
    return currentFont;
}

int SSD1306_SIMPLE::vprintf(const SSD1306_Font_t* font, const char* format, va_list args) {
    // Format the string
    int len = vsnprintf(formatBuffer, sizeof(formatBuffer), format, args);

    if (len > 0 && len < static_cast<int>(sizeof(formatBuffer))) {
        // Print the formatted string
        print(formatBuffer, font);
    }

    return len;
}