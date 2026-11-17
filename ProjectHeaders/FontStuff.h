/* 
 * File:   FontStuff.h
 *
 * Replacement font interface (all-caps, 3x7 glyphs in a 4-column cell).
 * Drop-in replacement for the original FontStuff.h: same function
 * signature, same usage from DM_Display.c.
 *
 * Created by Claude (Anthropic's AI assistant, Claude Sonnet 5.5) at the
 * request of the project author, November 16, 2026.
 */

#ifndef FONTSTUFF_H
#define	FONTSTUFF_H

#include <stdint.h>

#ifdef	__cplusplus
extern "C" {
#endif

/****************************************************************************
 Function
  getFontLine

 Parameters
  unsigned char data:  ASCII character to render
  int line_num:        display row within the character cell (0 = top row,
                       0..7 valid; anything else returns 0)

 Returns
  uint8_t: one row of the glyph in the low 4 bits. Bit 3 is the left-most
           column, bit 0 is the right-most (always blank = inter-character
           gap). Lower-case letters are shown as capitals.
****************************************************************************/
uint8_t getFontLine(unsigned char data, int line_num);


#ifdef	__cplusplus
}
#endif

#endif	/* FONTSTUFF_H */
