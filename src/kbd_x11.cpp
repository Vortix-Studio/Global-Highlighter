#include "state.hpp"
#include <X11/keysym.h>

static KeyCode g_bsp_kc = 0, g_digit_kc[9] = {0};

static int ignore_xerror(Display *, XErrorEvent *) { return 0; }

void grab_hotkeys(Display *d, bool grab) {
    if (!d) return;
    Window root = DefaultRootWindow(d);
    for (unsigned int m : LOCK_MASKS) {
        if (grab) {
            if (g_clear_kc) XGrabKey(d, g_clear_kc, g_clear_mod | m, root, False, GrabModeAsync, GrabModeAsync);
            for (int i = 0; i < 9; i++)
                XGrabKey(d, g_digit_kc[i], g_hk_mod | m, root, False, GrabModeAsync, GrabModeAsync);
        } else {
            if (g_clear_kc) XUngrabKey(d, g_clear_kc, g_clear_mod | m, root);
            for (int i = 0; i < 9; i++)
                XUngrabKey(d, g_digit_kc[i], g_hk_mod | m, root);
        }
    }
    XSync(d, False);
}

static void handle_press(XKeyEvent *ke) {
    if ((ke->state & g_clear_mod) == g_clear_mod && ke->keycode == g_clear_kc) {
        g_idle_add(idle_clear_and_delete, nullptr);
        return;
    }

    if ((ke->state & g_hk_mod) == g_hk_mod) {
        for (int i = 0; i < 9; i++) {
            if (ke->keycode == g_digit_kc[i]) {
                if (i < 8) g_idle_add(idle_apply_color, GINT_TO_POINTER(i));
                else       g_idle_add(idle_clear, nullptr);
                return;
            }
        }
    }
}

gpointer kbd_thread(gpointer) {
    Display *d = XOpenDisplay(nullptr);
    if (!d) { g_printerr("Impossibile aprire il display X11\n"); return nullptr; }
    XSetErrorHandler(ignore_xerror);

    g_bsp_kc   = XKeysymToKeycode(d, XK_BackSpace);
    g_clear_kc = g_bsp_kc;
    for (int i = 0; i < 8; i++) g_digit_kc[i] = XKeysymToKeycode(d, (KeySym)(XK_1 + i));
    g_digit_kc[8] = XKeysymToKeycode(d, XK_0);

    g_x11_dpy = d;
    grab_hotkeys(d, true);

    for (;;) {
        XEvent ev;
        XNextEvent(d, &ev);
        if (ev.type == KeyPress) handle_press(&ev.xkey);
    }
    return nullptr;
}
