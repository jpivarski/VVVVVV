#ifndef TOUCHCONTROLS_H
#define TOUCHCONTROLS_H

#include <SDL3/SDL.h>

/* On-screen touch buttons drawn in the letterbox bars beside the game.
 *
 * Always enabled on Android. On desktop, set the environment variable
 * VVVVVV_TOUCH=1 to enable them (the left mouse button acts as a finger),
 * which is handy for testing the layout. */

void TOUCH_init(void);

bool TOUCH_enabled(void);

/* Call at the start of each input poll (once per logic frame). */
void TOUCH_new_frame(void);

/* Feed every SDL event through here. Returns true if the event was a touch
 * event that hit (or released) one of the buttons. */
bool TOUCH_handle_event(const SDL_Event* evt);

/* Is any finger currently holding the button that emulates this key? */
bool TOUCH_key_down(SDL_Keycode key);

/* Width (in output pixels) to reserve on each side of the game screen. */
int TOUCH_min_bar_width(int screen_w, int screen_h);

/* Draw the buttons onto the current (window) render target. */
void TOUCH_render(SDL_Renderer* renderer);

#endif /* TOUCHCONTROLS_H */
