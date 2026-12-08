/*
 * Retail XAPI stubs for debug-only USB mouse/keyboard hooks in RXDK-SDL3.
 */
#include "SDL_internal.h"

#ifdef SDL_VIDEO_DRIVER_XBOXOG

void XBOXOG_InitMouse(void) {}
void XBOXOG_PollMouse(void) {}
void XBOXOG_QuitMouse(void) {}

void XBOXOG_InitKeyboard(void) {}
void XBOXOG_PollKeyboard(void) {}
void XBOXOG_QuitKeyboard(void) {}

#endif
