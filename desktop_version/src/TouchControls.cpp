#include "TouchControls.h"

#include "Constants.h"
#include "Graphics.h"
#include "Screen.h"

/* Layout (landscape):
 *
 *   +------+-----------------+------+
 *   | ESC  |                 |ENTER |   <- top strip
 *   +--+---+   game screen   +------+
 *   |< | > |                 | FLIP |
 *   +--+---+-----------------+------+
 */

enum TouchButton
{
    TOUCHBTN_NONE = -1,
    TOUCHBTN_ESC = 0,
    TOUCHBTN_LEFT,
    TOUCHBTN_RIGHT,
    TOUCHBTN_ENTER,
    TOUCHBTN_FLIP,
    NUM_TOUCHBTNS
};

static const SDL_Keycode button_keys[NUM_TOUCHBTNS] = {
    SDLK_ESCAPE,
    SDLK_LEFT,
    SDLK_RIGHT,
    SDLK_RETURN,
    SDLK_Z
};

static const char* button_labels[NUM_TOUCHBTNS] = {
    "ESC",
    NULL, /* drawn as a triangle */
    NULL, /* drawn as a triangle */
    "ENTER",
    "FLIP"
};

/* Fraction of the screen height used by the small ESC/ENTER strips */
#define TOP_STRIP_FRACTION 0.22f

/* How far (fraction of screen width) a held finger may stray into the game
 * area before it stops counting as pressing a button */
#define EDGE_SLOP_FRACTION 0.04f

#define MAX_FINGERS 10

/* The mouse is treated as a finger on desktop when testing */
#define MOUSE_FINGER_ID (~(SDL_FingerID) 0)

struct Finger
{
    bool active;
    SDL_FingerID id;
    int button;
};

static bool enabled = false;
static Finger fingers[MAX_FINGERS];

/* Buttons pressed since the last poll. A quick tap can go down and up
 * between two polls; this makes sure the game still sees it for a frame. */
static bool tapped[NUM_TOUCHBTNS];

void TOUCH_init(void)
{
#ifdef SDL_PLATFORM_ANDROID
    enabled = true;
#else
    const char* env = SDL_getenv("VVVVVV_TOUCH");
    enabled = env != NULL && SDL_strcmp(env, "0") != 0 && env[0] != '\0';
#endif
    SDL_zeroa(fingers);
    SDL_zeroa(tapped);
}

void TOUCH_new_frame(void)
{
    SDL_zeroa(tapped);
}

static void set_button(Finger* f, const int button)
{
    if (button != TOUCHBTN_NONE && f->button != button)
    {
        tapped[button] = true;
    }
    f->button = button;
}

bool TOUCH_enabled(void)
{
    return enabled;
}

int TOUCH_min_bar_width(int screen_w, int screen_h)
{
    if (!enabled)
    {
        return 0;
    }
    int bar = screen_h * 3 / 10;
    /* Never squeeze the game smaller than 1x */
    if (screen_w - 2 * bar < SCREEN_WIDTH_PIXELS)
    {
        bar = SDL_max(0, (screen_w - SCREEN_WIDTH_PIXELS) / 2);
    }
    return bar;
}

static void get_geometry(int* w, int* h, SDL_FRect* game)
{
    gameScreen.GetScreenSize(w, h);
    graphics.get_stretch_info(game);
}

/* Which button is at pixel (x, y)? */
static int hit_test(const float x, const float y)
{
    int w, h;
    SDL_FRect game;
    get_geometry(&w, &h, &game);

    const float slop = w * EDGE_SLOP_FRACTION;
    const float strip = h * TOP_STRIP_FRACTION;

    if (x < game.x + slop)
    {
        if (y < strip)
        {
            return TOUCHBTN_ESC;
        }
        return x < game.x / 2 ? TOUCHBTN_LEFT : TOUCHBTN_RIGHT;
    }
    if (x > game.x + game.w - slop)
    {
        if (y < strip)
        {
            return TOUCHBTN_ENTER;
        }
        return TOUCHBTN_FLIP;
    }
    return TOUCHBTN_NONE;
}

static Finger* find_finger(const SDL_FingerID id)
{
    for (int i = 0; i < MAX_FINGERS; i++)
    {
        if (fingers[i].active && fingers[i].id == id)
        {
            return &fingers[i];
        }
    }
    return NULL;
}

static void finger_down(const SDL_FingerID id, const float x, const float y)
{
    Finger* f = find_finger(id);
    if (f == NULL)
    {
        for (int i = 0; i < MAX_FINGERS; i++)
        {
            if (!fingers[i].active)
            {
                f = &fingers[i];
                break;
            }
        }
    }
    if (f == NULL)
    {
        return;
    }
    f->active = true;
    f->id = id;
    f->button = TOUCHBTN_NONE;
    set_button(f, hit_test(x, y));
}

static void finger_move(const SDL_FingerID id, const float x, const float y)
{
    Finger* f = find_finger(id);
    if (f != NULL)
    {
        /* Re-test so you can slide a thumb from LEFT to RIGHT */
        set_button(f, hit_test(x, y));
    }
}

static void finger_up(const SDL_FingerID id)
{
    Finger* f = find_finger(id);
    if (f != NULL)
    {
        f->active = false;
    }
}

static void release_all(void)
{
    SDL_zeroa(fingers);
    SDL_zeroa(tapped);
}

#ifndef SDL_PLATFORM_ANDROID
static void window_to_pixels(float* x, float* y)
{
    int pw, ph, ww, wh;
    SDL_GetWindowSizeInPixels(gameScreen.m_window, &pw, &ph);
    SDL_GetWindowSize(gameScreen.m_window, &ww, &wh);
    if (ww > 0 && wh > 0)
    {
        *x *= (float) pw / ww;
        *y *= (float) ph / wh;
    }
}
#endif

bool TOUCH_handle_event(const SDL_Event* evt)
{
    if (!enabled)
    {
        return false;
    }

    switch (evt->type)
    {
    case SDL_EVENT_FINGER_DOWN:
    case SDL_EVENT_FINGER_MOTION:
    case SDL_EVENT_FINGER_UP:
    case SDL_EVENT_FINGER_CANCELED:
    {
        /* Finger coordinates are normalized 0..1 over the window */
        int w, h;
        gameScreen.GetScreenSize(&w, &h);
        const float x = evt->tfinger.x * w;
        const float y = evt->tfinger.y * h;

        if (evt->type == SDL_EVENT_FINGER_DOWN)
        {
            finger_down(evt->tfinger.fingerID, x, y);
        }
        else if (evt->type == SDL_EVENT_FINGER_MOTION)
        {
            finger_move(evt->tfinger.fingerID, x, y);
        }
        else
        {
            finger_up(evt->tfinger.fingerID);
        }
        return true;
    }

#ifndef SDL_PLATFORM_ANDROID
    /* Desktop testing: left mouse button acts as a single finger */
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
        if (evt->button.button == SDL_BUTTON_LEFT && evt->button.which != SDL_TOUCH_MOUSEID)
        {
            float x = evt->button.x;
            float y = evt->button.y;
            window_to_pixels(&x, &y);
            finger_down(MOUSE_FINGER_ID, x, y);
        }
        break;
    case SDL_EVENT_MOUSE_MOTION:
        if (evt->motion.which != SDL_TOUCH_MOUSEID)
        {
            float x = evt->motion.x;
            float y = evt->motion.y;
            window_to_pixels(&x, &y);
            finger_move(MOUSE_FINGER_ID, x, y);
        }
        break;
    case SDL_EVENT_MOUSE_BUTTON_UP:
        if (evt->button.button == SDL_BUTTON_LEFT)
        {
            finger_up(MOUSE_FINGER_ID);
        }
        break;
#endif

    /* Don't leave buttons stuck down if we lose the window */
    case SDL_EVENT_WINDOW_FOCUS_LOST:
    case SDL_EVENT_WILL_ENTER_BACKGROUND:
    case SDL_EVENT_DID_ENTER_BACKGROUND:
        release_all();
        break;
    }

    return false;
}

static bool button_held(const int button)
{
    for (int i = 0; i < MAX_FINGERS; i++)
    {
        if (fingers[i].active && fingers[i].button == button)
        {
            return true;
        }
    }
    return false;
}

bool TOUCH_key_down(const SDL_Keycode key)
{
    if (!enabled)
    {
        return false;
    }
    for (int b = 0; b < NUM_TOUCHBTNS; b++)
    {
        if (button_keys[b] == key && (tapped[b] || button_held(b)))
        {
            return true;
        }
    }
    return false;
}

static void get_button_rects(SDL_FRect rects[NUM_TOUCHBTNS])
{
    int w, h;
    SDL_FRect game;
    get_geometry(&w, &h, &game);

    const float strip = h * TOP_STRIP_FRACTION;
    const float pad = SDL_max(2.0f, h * 0.015f);

    const float left_w = game.x;
    const float right_x = game.x + game.w;
    const float right_w = w - right_x;

    rects[TOUCHBTN_ESC].x = pad;
    rects[TOUCHBTN_ESC].y = pad;
    rects[TOUCHBTN_ESC].w = left_w - 2 * pad;
    rects[TOUCHBTN_ESC].h = strip - 2 * pad;

    rects[TOUCHBTN_LEFT].x = pad;
    rects[TOUCHBTN_LEFT].y = strip + pad;
    rects[TOUCHBTN_LEFT].w = left_w / 2 - 1.5f * pad;
    rects[TOUCHBTN_LEFT].h = h - strip - 2 * pad;

    rects[TOUCHBTN_RIGHT].x = left_w / 2 + 0.5f * pad;
    rects[TOUCHBTN_RIGHT].y = strip + pad;
    rects[TOUCHBTN_RIGHT].w = left_w / 2 - 1.5f * pad;
    rects[TOUCHBTN_RIGHT].h = h - strip - 2 * pad;

    rects[TOUCHBTN_ENTER].x = right_x + pad;
    rects[TOUCHBTN_ENTER].y = pad;
    rects[TOUCHBTN_ENTER].w = right_w - 2 * pad;
    rects[TOUCHBTN_ENTER].h = strip - 2 * pad;

    rects[TOUCHBTN_FLIP].x = right_x + pad;
    rects[TOUCHBTN_FLIP].y = strip + pad;
    rects[TOUCHBTN_FLIP].w = right_w - 2 * pad;
    rects[TOUCHBTN_FLIP].h = h - strip - 2 * pad;
}

static void draw_triangle(SDL_Renderer* renderer, const SDL_FRect* r, const bool pointing_left, const SDL_FColor colour)
{
    const float cx = r->x + r->w / 2;
    const float cy = r->y + r->h / 2;
    const float half = SDL_min(r->w, r->h) * 0.25f;

    SDL_Vertex v[3];
    SDL_zeroa(v);
    for (int i = 0; i < 3; i++)
    {
        v[i].color = colour;
    }
    const float tip = pointing_left ? -half : half;
    v[0].position.x = cx + tip;
    v[0].position.y = cy;
    v[1].position.x = cx - tip;
    v[1].position.y = cy - half;
    v[2].position.x = cx - tip;
    v[2].position.y = cy + half;

    SDL_RenderGeometry(renderer, NULL, v, 3, NULL, 0);
}

static void draw_label(SDL_Renderer* renderer, const SDL_FRect* r, const char* text)
{
    const int len = (int) SDL_strlen(text);
    const int char_px = SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE;

    float scale = SDL_min(r->w * 0.7f / (len * char_px), r->h * 0.35f / char_px);
    scale = SDL_max(1.0f, SDL_floorf(scale));

    float old_sx, old_sy;
    SDL_GetRenderScale(renderer, &old_sx, &old_sy);
    SDL_SetRenderScale(renderer, scale, scale);

    const float tx = (r->x + (r->w - len * char_px * scale) / 2) / scale;
    const float ty = (r->y + (r->h - char_px * scale) / 2) / scale;
    SDL_RenderDebugText(renderer, tx, ty, text);

    SDL_SetRenderScale(renderer, old_sx, old_sy);
}

void TOUCH_render(SDL_Renderer* renderer)
{
    if (!enabled)
    {
        return;
    }

    SDL_FRect rects[NUM_TOUCHBTNS];
    get_button_rects(rects);

    SDL_BlendMode old_blend;
    SDL_GetRenderDrawBlendMode(renderer, &old_blend);
    Uint8 old_r, old_g, old_b, old_a;
    SDL_GetRenderDrawColor(renderer, &old_r, &old_g, &old_b, &old_a);

    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);

    for (int b = 0; b < NUM_TOUCHBTNS; b++)
    {
        const SDL_FRect* r = &rects[b];
        if (r->w < 4 || r->h < 4)
        {
            continue;
        }
        const bool held = button_held(b);

        /* Fill */
        SDL_SetRenderDrawColor(renderer, 164, 164, 255, held ? 110 : 28);
        SDL_RenderFillRect(renderer, r);

        /* Double-thickness outline */
        SDL_SetRenderDrawColor(renderer, 164, 164, 255, held ? 230 : 110);
        SDL_RenderRect(renderer, r);
        const SDL_FRect inner = {r->x + 1, r->y + 1, r->w - 2, r->h - 2};
        SDL_RenderRect(renderer, &inner);

        /* Icon / label */
        const Uint8 a = held ? 255 : 170;
        if (button_labels[b] == NULL)
        {
            const SDL_FColor c = {1.0f, 1.0f, 1.0f, a / 255.0f};
            draw_triangle(renderer, r, b == TOUCHBTN_LEFT, c);
        }
        else
        {
            SDL_SetRenderDrawColor(renderer, 255, 255, 255, a);
            draw_label(renderer, r, button_labels[b]);
        }
    }

    SDL_SetRenderDrawColor(renderer, old_r, old_g, old_b, old_a);
    SDL_SetRenderDrawBlendMode(renderer, old_blend);
}
