/*
 * File:   FontStuff.c
 *
 * All-caps replacement font for the 4-module MAX7219 dot-matrix display.
 * Drop-in replacement for the original FontStuff.c (same getFontLine()
 * interface).
 *
 * Created by Claude (Anthropic's AI assistant, Claude Sonnet 5.5) at the
 * request of the project author, November 16, 2026. The glyph designs in
 * this file are original and are not derived from the previous font file.
 *
 * Format
 *   Each character cell is 4 columns wide x 8 rows tall:
 *     - glyph is 3 pixels wide  (cell bits 3..1; bit 3 = left pixel)
 *     - bit 0 is always blank   (1-pixel gap between characters)
 *     - glyph is 7 rows tall    (rows 0..6; row 7 is used only by
 *                                underscore, comma and semicolon)
 *   Each glyph is stored as 8 bytes, one per row, top to bottom, using the
 *   3 low bits of each byte. Written in binary so the table can be edited
 *   visually, e.g.  0b101  =  X . X
 *
 *   Lower-case letters are displayed as upper-case.
 *   Characters with no glyph (below 32 or above 127) are blank.
 */
#include <xc.h>
#include <stdint.h>
#include "FontStuff.h"

#define FONT_HEIGHT 8

// ASCII 32 (space) through 95 ('_')
static const uint8_t fontMain[64][FONT_HEIGHT] = {
 {0b000,0b000,0b000,0b000,0b000,0b000,0b000,0b000}, /* ' ' */
 {0b010,0b010,0b010,0b010,0b010,0b000,0b010,0b000}, /* '!' */
 {0b101,0b101,0b000,0b000,0b000,0b000,0b000,0b000}, /* '"' */
 {0b000,0b101,0b111,0b101,0b111,0b101,0b000,0b000}, /* '#' */
 {0b010,0b011,0b110,0b010,0b011,0b110,0b010,0b000}, /* '$' */
 {0b101,0b001,0b001,0b010,0b100,0b100,0b101,0b000}, /* '%' */
 {0b010,0b101,0b010,0b110,0b101,0b101,0b011,0b000}, /* '&' */
 {0b010,0b010,0b000,0b000,0b000,0b000,0b000,0b000}, /* ''' */
 {0b001,0b010,0b010,0b010,0b010,0b010,0b001,0b000}, /* '(' */
 {0b100,0b010,0b010,0b010,0b010,0b010,0b100,0b000}, /* ')' */
 {0b000,0b101,0b010,0b111,0b010,0b101,0b000,0b000}, /* '*' */
 {0b000,0b000,0b010,0b111,0b010,0b000,0b000,0b000}, /* '+' */
 {0b000,0b000,0b000,0b000,0b000,0b000,0b010,0b100}, /* ',' */
 {0b000,0b000,0b000,0b111,0b000,0b000,0b000,0b000}, /* '-' */
 {0b000,0b000,0b000,0b000,0b000,0b000,0b010,0b000}, /* '.' */
 {0b001,0b001,0b001,0b010,0b100,0b100,0b100,0b000}, /* '/' */
 {0b111,0b101,0b101,0b101,0b101,0b101,0b111,0b000}, /* '0' */
 {0b010,0b110,0b010,0b010,0b010,0b010,0b111,0b000}, /* '1' */
 {0b010,0b101,0b001,0b010,0b100,0b100,0b111,0b000}, /* '2' */
 {0b110,0b001,0b001,0b010,0b001,0b001,0b110,0b000}, /* '3' */
 {0b101,0b101,0b101,0b111,0b001,0b001,0b001,0b000}, /* '4' */
 {0b111,0b100,0b100,0b110,0b001,0b001,0b110,0b000}, /* '5' */
 {0b011,0b100,0b100,0b110,0b101,0b101,0b010,0b000}, /* '6' */
 {0b111,0b001,0b001,0b010,0b010,0b010,0b010,0b000}, /* '7' */
 {0b010,0b101,0b101,0b010,0b101,0b101,0b010,0b000}, /* '8' */
 {0b010,0b101,0b101,0b011,0b001,0b001,0b110,0b000}, /* '9' */
 {0b000,0b000,0b010,0b000,0b000,0b010,0b000,0b000}, /* ':' */
 {0b000,0b000,0b010,0b000,0b000,0b010,0b010,0b100}, /* ';' */
 {0b000,0b001,0b010,0b100,0b010,0b001,0b000,0b000}, /* '<' */
 {0b000,0b000,0b111,0b000,0b111,0b000,0b000,0b000}, /* '=' */
 {0b000,0b100,0b010,0b001,0b010,0b100,0b000,0b000}, /* '>' */
 {0b010,0b101,0b001,0b010,0b010,0b000,0b010,0b000}, /* '?' */
 {0b010,0b101,0b101,0b111,0b111,0b100,0b011,0b000}, /* '@' */
 {0b010,0b101,0b101,0b101,0b111,0b101,0b101,0b000}, /* 'A' */
 {0b110,0b101,0b101,0b110,0b101,0b101,0b110,0b000}, /* 'B' */
 {0b011,0b100,0b100,0b100,0b100,0b100,0b011,0b000}, /* 'C' */
 {0b110,0b101,0b101,0b101,0b101,0b101,0b110,0b000}, /* 'D' */
 {0b111,0b100,0b100,0b110,0b100,0b100,0b111,0b000}, /* 'E' */
 {0b111,0b100,0b100,0b110,0b100,0b100,0b100,0b000}, /* 'F' */
 {0b011,0b100,0b100,0b101,0b101,0b101,0b011,0b000}, /* 'G' */
 {0b101,0b101,0b101,0b111,0b101,0b101,0b101,0b000}, /* 'H' */
 {0b111,0b010,0b010,0b010,0b010,0b010,0b111,0b000}, /* 'I' */
 {0b001,0b001,0b001,0b001,0b001,0b101,0b010,0b000}, /* 'J' */
 {0b101,0b101,0b110,0b100,0b110,0b101,0b101,0b000}, /* 'K' */
 {0b100,0b100,0b100,0b100,0b100,0b100,0b111,0b000}, /* 'L' */
 {0b101,0b111,0b111,0b101,0b101,0b101,0b101,0b000}, /* 'M' */
 {0b111,0b101,0b101,0b101,0b101,0b101,0b101,0b000}, /* 'N' */
 {0b010,0b101,0b101,0b101,0b101,0b101,0b010,0b000}, /* 'O' */
 {0b110,0b101,0b101,0b110,0b100,0b100,0b100,0b000}, /* 'P' */
 {0b010,0b101,0b101,0b101,0b101,0b110,0b011,0b000}, /* 'Q' */
 {0b110,0b101,0b101,0b110,0b110,0b101,0b101,0b000}, /* 'R' */
 {0b011,0b100,0b100,0b010,0b001,0b001,0b110,0b000}, /* 'S' */
 {0b111,0b010,0b010,0b010,0b010,0b010,0b010,0b000}, /* 'T' */
 {0b101,0b101,0b101,0b101,0b101,0b101,0b010,0b000}, /* 'U' */
 {0b101,0b101,0b101,0b101,0b101,0b010,0b010,0b000}, /* 'V' */
 {0b101,0b101,0b101,0b101,0b111,0b111,0b101,0b000}, /* 'W' */
 {0b101,0b101,0b101,0b010,0b101,0b101,0b101,0b000}, /* 'X' */
 {0b101,0b101,0b101,0b010,0b010,0b010,0b010,0b000}, /* 'Y' */
 {0b111,0b001,0b001,0b010,0b100,0b100,0b111,0b000}, /* 'Z' */
 {0b011,0b010,0b010,0b010,0b010,0b010,0b011,0b000}, /* '[' */
 {0b100,0b100,0b100,0b010,0b001,0b001,0b001,0b000}, /* '\' */
 {0b110,0b010,0b010,0b010,0b010,0b010,0b110,0b000}, /* ']' */
 {0b010,0b101,0b000,0b000,0b000,0b000,0b000,0b000}, /* '^' */
 {0b000,0b000,0b000,0b000,0b000,0b000,0b000,0b111}  /* '_' */
};

// The few remaining printable characters: ` { | } ~ and DEL (127)
static const uint8_t fontExtra[6][FONT_HEIGHT] = {
 {0b100,0b010,0b000,0b000,0b000,0b000,0b000,0b000}, /* '`' */
 {0b011,0b010,0b010,0b110,0b010,0b010,0b011,0b000}, /* '{' */
 {0b010,0b010,0b010,0b010,0b010,0b010,0b010,0b000}, /* '|' */
 {0b110,0b010,0b010,0b011,0b010,0b010,0b110,0b000}, /* '}' */
 {0b000,0b000,0b011,0b110,0b000,0b000,0b000,0b000}, /* '~' */
 {0b111,0b111,0b111,0b111,0b111,0b111,0b111,0b000}  /* DEL: solid block */
};

/****************************************************************************
 Function
  getFontLine

 Description
  Returns one row of the requested character, left-aligned in a 4-column
  cell (bit 3 = left-most pixel, bit 0 = blank spacing column).
****************************************************************************/
uint8_t getFontLine(unsigned char data, int line_num)
{
    const uint8_t *glyph;

    if (line_num < 0 || line_num >= FONT_HEIGHT) return 0;

    // this is an all-caps font, so fold lower case up to upper case
    if (data >= 'a' && data <= 'z') data -= 32;

    if (data >= 32 && data <= 95)        glyph = fontMain[data - 32];
    else if (data == '`')                glyph = fontExtra[0];
    else if (data >= '{' && data <= '~') glyph = fontExtra[1 + (data - '{')];
    else if (data == 127)                glyph = fontExtra[5];
    else                                 return 0; // no glyph: blank

    return (uint8_t)(glyph[line_num] << 1); // 3 pixels -> bits 3..1
}
