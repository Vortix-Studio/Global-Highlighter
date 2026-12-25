#pragma once

#include <gtk/gtk.h>
#include <gdk/gdkx.h>
#include <atspi/atspi.h>
#include <X11/Xlib.h>
#include <string>
#include <vector>

struct Mark {
    std::vector<GdkRectangle> rects;
    GdkRGBA bg, border;
    Window win = 0;
    AtspiAccessible *target = nullptr;
    int start = 0, end = 0;
};

struct App {
    GtkWidget *overlay = nullptr;
    std::vector<Mark> marks;
    Window active_win = 0;
};

struct Pal { const char *bg; const char *border; };

extern const Pal PALETTE[8];
extern const char *COLOR_NAMES[8];
extern const unsigned int LOCK_MASKS[4];

extern App *g_app;
extern unsigned int g_hk_mod;
extern unsigned int g_clear_mod;
extern KeyCode g_clear_kc;
extern Display *g_x11_dpy;
extern std::string g_clear_label;
extern bool g_dark_theme;

// atspi_text.cpp
std::vector<GdkRectangle> compute_text_rects(AtspiText *t, int s, int e);
void apply_selection_color(int idx);
gboolean idle_apply_color(gpointer p);
gboolean idle_clear(gpointer);
gboolean idle_clear_and_delete(gpointer);
Window get_active_x11_window(Display *d);

// overlay_ui.cpp
void create_overlay();
void create_tray_menu();
void update_tray_menu_labels();

// kbd_x11.cpp
void grab_hotkeys(Display *d, bool grab);
gpointer kbd_thread(gpointer);
