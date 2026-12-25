#include "state.hpp"

const Pal PALETTE[8] = {
    {"#fff3a3", "#c9a227"}, {"#c8f7c5", "#2f9e44"}, {"#c5eff7", "#0c8599"},
    {"#ffd9a0", "#e8590c"}, {"#ffc9de", "#d6336c"}, {"#dcd0ff", "#6741d9"},
    {"#ffb3b3", "#c92a2a"}, {"#c9dcff", "#1c7ed6"},
};

const char *COLOR_NAMES[8] = {
    "Yellow", "Green", "Turquoise", "Orange",
    "Pink", "Purple", "Red", "Blue"
};

const unsigned int LOCK_MASKS[4] = {
    0u, (unsigned)LockMask, (unsigned)Mod2Mask, (unsigned)(LockMask | Mod2Mask)
};

App *g_app = nullptr;
unsigned int g_hk_mod = ControlMask | Mod1Mask;
unsigned int g_clear_mod = ShiftMask;
KeyCode g_clear_kc = 0;
Display *g_x11_dpy = nullptr;
std::string g_clear_label = "Shift+BackSpace";
bool g_dark_theme = false;

int main(int argc, char **argv) {
    gtk_init(&argc, &argv);
    if (!gdk_screen_is_composited(gdk_screen_get_default())) {
        g_spawn_command_line_async("picom -b", nullptr);
    }
    atspi_init();
    g_app = new App();

    create_overlay();
    create_tray_menu();

    g_thread_new("kbd", kbd_thread, nullptr);
    gtk_main();
    return 0;
}
