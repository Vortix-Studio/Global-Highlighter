// evidenziatore-globale.cpp — C++17 · GTK3 · X11 · XTest · AT-SPI
// Spazio + ←/→  : seleziona parole nella finestra attiva (qualsiasi app)
// Backspace     : cancella la selezione (comportamento normale dell'app)
// Ctrl+Alt+1..8 : colora (sfondo + riquadro) l'ultima selezione fatta
// Ctrl+Alt+0    : rimuove tutte le evidenziazioni

#include <gtk/gtk.h>
#include <atspi/atspi.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <gdk/gdkx.h>
#include <X11/Xatom.h>
#include <X11/extensions/XTest.h>

#include <vector>
#include <algorithm>
#include <cstdlib>
#include <string>

static constexpr double PI = 3.14159265358979323846;
static unsigned int g_hk_mod = ControlMask | Mod1Mask;
static unsigned int g_clear_mod = ShiftMask;
static KeyCode g_clear_kc = 0;
static Display *g_x11_dpy = nullptr;
static GtkWidget *g_color_items[8] = {nullptr};
static GtkWidget *g_clear_item = nullptr;
static std::string g_clear_label = "Shift+BackSpace";
static const char *COLOR_NAMES[8] = {
    "Giallo", "Verde", "Turchese", "Arancione",
    "Rosa", "Viola", "Rosso", "Azzurro"
};
static const unsigned int LOCK_MASKS[4] = {
    0u, (unsigned)LockMask, (unsigned)Mod2Mask, (unsigned)(LockMask | Mod2Mask)
};

struct Mark {
    std::vector<GdkRectangle> rects;
    GdkRGBA bg, border;
    Window win = 0;
    AtspiAccessible *target = nullptr;
    int start = 0, end = 0;
};
struct App  { GtkWidget *overlay = nullptr; std::vector<Mark> marks; Window active_win = 0; };
static App *g_app = nullptr;

struct Pal { const char *bg; const char *border; };
static const Pal PALETTE[8] = {
    {"#fff3a3", "#c9a227"}, {"#c8f7c5", "#2f9e44"}, {"#c5eff7", "#0c8599"},
    {"#ffd9a0", "#e8590c"}, {"#ffc9de", "#d6336c"}, {"#dcd0ff", "#6741d9"},
    {"#ffb3b3", "#c92a2a"}, {"#c9dcff", "#1c7ed6"},
};

struct KbdState { bool pending = false; bool moved = false; };
static KbdState g_kbd;
static KeyCode g_space_kc = 0, g_left_kc = 0, g_right_kc = 0, g_bsp_kc = 0, g_digit_kc[9] = {0};

static int ignore_xerror(Display *, XErrorEvent *) { return 0; }

static Window get_active_x11_window(Display *d) {
    if (!d) return 0;
    Atom prop = XInternAtom(d, "_NET_ACTIVE_WINDOW", True);
    if (prop == None) return 0;
    Atom actual_type = None;
    int actual_format = 0;
    unsigned long nitems = 0, bytes_after = 0;
    unsigned char *data = nullptr;
    Window res = 0;
    if (XGetWindowProperty(d, DefaultRootWindow(d), prop, 0, 1, False, XA_WINDOW,
                           &actual_type, &actual_format, &nitems, &bytes_after, &data) == Success && data) {
        if (nitems > 0) res = *(Window *)data;
        XFree(data);
    }
    return res;
}

// ---------------------------------------------------------------- AT-SPI

static AtspiAccessible *find_focused_text(AtspiAccessible *acc, int depth) {
    if (!acc || depth > 12) return nullptr;

    AtspiStateSet *ss = atspi_accessible_get_state_set(acc);
    gboolean focused = ss && atspi_state_set_contains(ss, ATSPI_STATE_FOCUSED);
    if (ss) g_object_unref(ss);

    if (focused) {
        AtspiText *t = atspi_accessible_get_text_iface(acc);
        if (t && atspi_text_get_n_selections(t, nullptr) > 0) return acc;
    }

    gint n = atspi_accessible_get_child_count(acc, nullptr);
    if (n > 200) n = 200;
    for (gint i = 0; i < n; i++) {
        AtspiAccessible *ch = atspi_accessible_get_child_at_index(acc, i, nullptr);
        if (!ch) continue;
        AtspiAccessible *found = find_focused_text(ch, depth + 1);
        if (found) return found;
    }
    return nullptr;
}

static void apply_selection_color(int idx) {
    AtspiAccessible *desk = atspi_get_desktop(0);
    if (!desk) { g_printerr("AT-SPI non disponibile\n"); return; }

    AtspiAccessible *target = nullptr;
    gint n = atspi_accessible_get_child_count(desk, nullptr);
    for (gint i = 0; i < n && !target; i++) {
        AtspiAccessible *app = atspi_accessible_get_child_at_index(desk, i, nullptr);
        if (!app) continue;
        target = find_focused_text(app, 0);
    }
    if (!target) {
        g_printerr("Nessuna selezione di testo accessibile nella finestra attiva\n");
        return;
    }

    AtspiText *t = atspi_accessible_get_text_iface(target);
    if (!t || atspi_text_get_n_selections(t, nullptr) <= 0) return;

    AtspiRange *rng = atspi_text_get_selection(t, 0, nullptr);
    if (!rng) return;
    int s = rng->start_offset, e = rng->end_offset;
    g_free(rng);
    if (e <= s) return;

    std::vector<GdkRectangle> rects;
    GdkRectangle cur{};
    bool have = false;
    for (int i = s; i < e; i++) {
        AtspiRect *r = atspi_text_get_character_extents(t, i, ATSPI_COORD_TYPE_SCREEN, nullptr);
        if (!r) continue;
        gint x = r->x, y = r->y, w = r->width, h = r->height;
        g_free(r);
        if (w <= 0 || h <= 0) continue;
        if (have && y == cur.y && x <= cur.x + cur.width + 10) {
            cur.width = std::max(cur.x + cur.width, x + w) - cur.x;
        } else {
            if (have) rects.push_back(cur);
            cur = {x, y, w, h};
            have = true;
        }
    }
    if (have) rects.push_back(cur);
    if (rects.empty()) return;

    Mark m;
    m.rects = rects;
    m.win = get_active_x11_window(GDK_DISPLAY_XDISPLAY(gdk_display_get_default()));
    m.target = (AtspiAccessible *)g_object_ref(target);
    m.start = s;
    m.end = e;
    g_app->active_win = m.win;
    gdk_rgba_parse(&m.bg, PALETTE[idx].bg);
    gdk_rgba_parse(&m.border, PALETTE[idx].border);
    g_app->marks.push_back(m);
    if (!gdk_screen_is_composited(gdk_screen_get_default())) {
        g_printerr("Compositore non attivo: impossibile mostrare l'overlay trasparente\n");
        return;
    }
    gtk_widget_show_all(g_app->overlay);
    if (GdkWindow *gw = gtk_widget_get_window(g_app->overlay)) {
        cairo_region_t *empty = cairo_region_create();
        gdk_window_input_shape_combine_region(gw, empty, 0, 0);
        cairo_region_destroy(empty);
    }
    gtk_widget_queue_draw(g_app->overlay);
}

static gboolean idle_apply_color(gpointer p) {
    apply_selection_color(GPOINTER_TO_INT(p));
    return G_SOURCE_REMOVE;
}
static gboolean idle_clear(gpointer) {
    for (Mark &m : g_app->marks) {
        if (m.target) g_object_unref(m.target);
    }
    g_app->marks.clear();
    gtk_widget_queue_draw(g_app->overlay);
    gtk_widget_hide(g_app->overlay);
    return G_SOURCE_REMOVE;
}

static gboolean idle_clear_and_delete(gpointer) {
    for (const Mark &m : g_app->marks) {
        if (m.win != 0 && m.win != g_app->active_win) continue;
        if (!m.target || m.end <= m.start) continue;
        AtspiEditableText *et = atspi_accessible_get_editable_text_iface(m.target);
        if (et) {
            atspi_editable_text_delete_text(et, m.start, m.end, nullptr);
        }
    }
    return idle_clear(nullptr);
}

// ---------------------------------------------------------------- overlay

static void rounded_rect(cairo_t *cr, double x, double y, double w, double h, double r) {
    cairo_new_sub_path(cr);
    cairo_arc(cr, x + w - r, y + r,     r, -PI / 2, 0);
    cairo_arc(cr, x + w - r, y + h - r, r, 0, PI / 2);
    cairo_arc(cr, x + r,     y + h - r, r, PI / 2, PI);
    cairo_arc(cr, x + r,     y + r,     r, PI, 3 * PI / 2);
    cairo_close_path(cr);
}

static gboolean on_overlay_draw(GtkWidget *, cairo_t *cr, gpointer) {
    for (const Mark &m : g_app->marks) {
        if (m.win != 0 && m.win != g_app->active_win) continue;
        for (const GdkRectangle &r : m.rects) {
            rounded_rect(cr, r.x + 0.5, r.y + 0.5, r.width - 1, r.height - 1, 4);
            cairo_set_source_rgba(cr, m.bg.red, m.bg.green, m.bg.blue, 0.38);
            cairo_fill_preserve(cr);
            cairo_set_source_rgba(cr, m.border.red, m.border.green, m.border.blue, 1.0);
            cairo_set_line_width(cr, 2.0);
            cairo_stroke(cr);
        }
    }
    return FALSE;
}

static gboolean poll_active_window(gpointer) {
    if (!g_app || !g_app->overlay || g_app->marks.empty()) return G_SOURCE_CONTINUE;
    Window w = get_active_x11_window(GDK_DISPLAY_XDISPLAY(gdk_display_get_default()));
    if (w != g_app->active_win) {
        g_app->active_win = w;
        gtk_widget_queue_draw(g_app->overlay);
    }
    return G_SOURCE_CONTINUE;
}

static void create_overlay() {
    GtkWidget *ov = gtk_window_new(GTK_WINDOW_POPUP);
    gtk_widget_set_app_paintable(ov, TRUE);
    GdkVisual *vis = gdk_screen_get_rgba_visual(gdk_screen_get_default());
    if (vis) gtk_widget_set_visual(ov, vis);
    gtk_window_set_default_size(GTK_WINDOW(ov), gdk_screen_width(), gdk_screen_height());
    gtk_window_move(GTK_WINDOW(ov), 0, 0);
    gtk_window_set_accept_focus(GTK_WINDOW(ov), FALSE);
    gtk_window_set_focus_on_map(GTK_WINDOW(ov), FALSE);
    gtk_window_set_keep_above(GTK_WINDOW(ov), TRUE);
    g_signal_connect(ov, "draw", G_CALLBACK(on_overlay_draw), nullptr);
    g_app->overlay = ov;
    g_timeout_add(150, poll_active_window, nullptr);
}

static void on_tray_popup(GtkStatusIcon *icon, guint button, guint activate_time, gpointer menu) {
    G_GNUC_BEGIN_IGNORE_DEPRECATIONS
    gtk_menu_popup(GTK_MENU(menu), nullptr, nullptr, gtk_status_icon_position_menu, icon, button, activate_time);
    G_GNUC_END_IGNORE_DEPRECATIONS
}

static void grab_hotkeys(Display *d, bool grab) {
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

struct CaptureState {
    bool capturing = false;
    bool mod_only = false;
    unsigned int mod = 0;
    KeyCode kc = 0;
    GtkWidget *btn = nullptr;
};

static unsigned int gdk_to_x11_mod(guint state) {
    unsigned int m = 0;
    if (state & GDK_CONTROL_MASK) m |= ControlMask;
    if (state & GDK_MOD1_MASK)    m |= Mod1Mask;
    if (state & GDK_SHIFT_MASK)   m |= ShiftMask;
    if (state & GDK_MOD4_MASK)    m |= Mod4Mask;
    return m;
}

static std::string format_mod(unsigned int m) {
    std::string s;
    if (m & ControlMask) s += "Ctrl+";
    if (m & Mod1Mask)    s += "Alt+";
    if (m & ShiftMask)   s += "Shift+";
    if (m & Mod4Mask)    s += "Super+";
    if (!s.empty() && s.back() == '+') s.pop_back();
    return s.empty() ? "Nessuno" : s;
}

static gboolean on_capture_key(GtkWidget *, GdkEventKey *ev, gpointer data) {
    CaptureState *st = (CaptureState *)data;
    if (!st->capturing) return FALSE;

    if (st->mod_only) {
        unsigned int m = gdk_to_x11_mod(ev->state);
        if (ev->keyval == GDK_KEY_Control_L || ev->keyval == GDK_KEY_Control_R) m |= ControlMask;
        if (ev->keyval == GDK_KEY_Alt_L     || ev->keyval == GDK_KEY_Alt_R)     m |= Mod1Mask;
        if (ev->keyval == GDK_KEY_Shift_L   || ev->keyval == GDK_KEY_Shift_R)   m |= ShiftMask;
        if (ev->keyval == GDK_KEY_Super_L   || ev->keyval == GDK_KEY_Super_R)   m |= Mod4Mask;
        if (m == 0) return TRUE;
        st->mod = m;
        st->capturing = false;
        gtk_button_set_label(GTK_BUTTON(st->btn), format_mod(m).c_str());
        return TRUE;
    }

    if (ev->is_modifier) return TRUE;
    st->mod = gdk_to_x11_mod(ev->state);
    st->kc  = ev->hardware_keycode;
    st->capturing = false;
    std::string lbl = format_mod(st->mod);
    const char *kn = gdk_keyval_name(ev->keyval);
    if (lbl == "Nessuno") lbl = kn ? kn : "?";
    else lbl += std::string("+") + (kn ? kn : "?");
    gtk_button_set_label(GTK_BUTTON(st->btn), lbl.c_str());
    return TRUE;
}

static void update_tray_menu_labels() {
    std::string mod_str = format_mod(g_hk_mod);
    for (int i = 0; i < 8; i++) {
        if (!g_color_items[i]) continue;
        std::string lbl = std::string(COLOR_NAMES[i]) + " (" + mod_str + "+" + std::to_string(i + 1) + ")";
        gtk_menu_item_set_label(GTK_MENU_ITEM(g_color_items[i]), lbl.c_str());
    }
    if (g_clear_item) {
        std::string lbl = "Pulisci evidenziazioni (" + g_clear_label + ")";
        gtk_menu_item_set_label(GTK_MENU_ITEM(g_clear_item), lbl.c_str());
    }
}

static void show_options_dialog(GtkMenuItem *, gpointer) {
    GtkWidget *dlg = gtk_dialog_new_with_buttons(
        "Opzioni — Global Highlighter", nullptr, GTK_DIALOG_MODAL,
        "Annulla", GTK_RESPONSE_CANCEL, "Applica", GTK_RESPONSE_OK, nullptr);
    GtkWidget *area = gtk_dialog_get_content_area(GTK_DIALOG(dlg));
    gtk_container_set_border_width(GTK_CONTAINER(area), 12);
    gtk_box_set_spacing(GTK_BOX(area), 8);

    CaptureState st_hk{false, true, g_hk_mod, 0, nullptr};
    gtk_box_pack_start(GTK_BOX(area), gtk_label_new("Modificatore colori (1…8 e 0):"), FALSE, FALSE, 0);
    st_hk.btn = gtk_button_new_with_label(format_mod(g_hk_mod).c_str());
    g_signal_connect(st_hk.btn, "clicked", G_CALLBACK(+[](GtkButton *b, gpointer p) {
        CaptureState *st = (CaptureState *)p;
        st->capturing = true;
        gtk_button_set_label(b, "Premi modificatori...");
    }), &st_hk);
    g_signal_connect(st_hk.btn, "key-press-event", G_CALLBACK(on_capture_key), &st_hk);
    gtk_box_pack_start(GTK_BOX(area), st_hk.btn, FALSE, FALSE, 0);

    CaptureState st_clr{false, false, g_clear_mod, g_clear_kc, nullptr};
    gtk_box_pack_start(GTK_BOX(area), gtk_label_new("Scorciatoia pulisci e cancella:"), FALSE, FALSE, 0);
    st_clr.btn = gtk_button_new_with_label(g_clear_label.c_str());
    g_signal_connect(st_clr.btn, "clicked", G_CALLBACK(+[](GtkButton *b, gpointer p) {
        CaptureState *st = (CaptureState *)p;
        st->capturing = true;
        gtk_button_set_label(b, "Premi una combinazione...");
    }), &st_clr);
    g_signal_connect(st_clr.btn, "key-press-event", G_CALLBACK(on_capture_key), &st_clr);
    gtk_box_pack_start(GTK_BOX(area), st_clr.btn, FALSE, FALSE, 0);

    gtk_widget_show_all(dlg);
    if (gtk_dialog_run(GTK_DIALOG(dlg)) == GTK_RESPONSE_OK) {
        grab_hotkeys(g_x11_dpy, false);
        g_hk_mod = st_hk.mod;
        g_clear_mod = st_clr.mod;
        if (st_clr.kc) g_clear_kc = st_clr.kc;
        g_clear_label = gtk_button_get_label(GTK_BUTTON(st_clr.btn));
        grab_hotkeys(g_x11_dpy, true);
        update_tray_menu_labels();
    }
    gtk_widget_destroy(dlg);
}

static void create_tray_menu() {
    GtkWidget *menu = gtk_menu_new();
    for (int i = 0; i < 8; i++) {
        GtkWidget *item = gtk_menu_item_new_with_label(COLOR_NAMES[i]);
        g_color_items[i] = item;
        g_signal_connect(item, "activate", G_CALLBACK(+[](GtkMenuItem *, gpointer p) {
            apply_selection_color(GPOINTER_TO_INT(p));
        }), GINT_TO_POINTER(i));
        gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);
    }
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), gtk_separator_menu_item_new());

    GtkWidget *clear_item = gtk_menu_item_new_with_label("Pulisci evidenziazioni");
    g_clear_item = clear_item;
    g_signal_connect(clear_item, "activate", G_CALLBACK(+[](GtkMenuItem *, gpointer) {
        idle_clear(nullptr);
    }), nullptr);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), clear_item);
    update_tray_menu_labels();

    GtkWidget *opt_item = gtk_menu_item_new_with_label("Opzioni");
    g_signal_connect(opt_item, "activate", G_CALLBACK(show_options_dialog), nullptr);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), opt_item);

    GtkWidget *quit_item = gtk_menu_item_new_with_label("Esci");
    g_signal_connect(quit_item, "activate", G_CALLBACK(+[](GtkMenuItem *, gpointer) {
        gtk_main_quit();
        std::exit(0);
    }), nullptr);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), quit_item);
    gtk_widget_show_all(menu);

    G_GNUC_BEGIN_IGNORE_DEPRECATIONS
    GtkStatusIcon *tray = gtk_status_icon_new_from_icon_name("edit-select-all");
    gtk_status_icon_set_tooltip_text(tray, "Global Highlighter");
    g_signal_connect(tray, "popup-menu", G_CALLBACK(on_tray_popup), menu);
    G_GNUC_END_IGNORE_DEPRECATIONS
}

// ---------------------------------------------------------------- tastiera globale (X11)

static void fake_key(Display *d, KeySym sym, bool press) {
    KeyCode kc = XKeysymToKeycode(d, sym);
    if (kc) XTestFakeKeyEvent(d, kc, press ? True : False, CurrentTime);
}

// Inserisce uno spazio "vero" nell'app attiva, evitando che il nostro stesso
// grab passivo sullo Spazio intercetti l'evento sintetico.
static void send_space_key(Display *d) {
    Window root = DefaultRootWindow(d);
    KeyCode kc = XKeysymToKeycode(d, XK_space);
    XUngrabKeyboard(d, CurrentTime);
    for (unsigned int m : LOCK_MASKS) XUngrabKey(d, kc, m, root);
    XSync(d, False);

    XTestFakeKeyEvent(d, kc, True, CurrentTime);
    XTestFakeKeyEvent(d, kc, False, CurrentTime);
    XSync(d, False);

    for (unsigned int m : LOCK_MASKS)
        XGrabKey(d, kc, m, root, False, GrabModeAsync, GrabModeAsync);
    XSync(d, False);
}

// Estende la selezione nativa dell'app di una parola (Ctrl+Shift+freccia)
static void fake_word_select(Display *d, KeySym arrow) {
    XUngrabKeyboard(d, CurrentTime);
    XSync(d, False);

    fake_key(d, XK_Control_L, true);
    fake_key(d, XK_Shift_L, true);
    fake_key(d, arrow, true);
    fake_key(d, arrow, false);
    fake_key(d, XK_Shift_L, false);
    fake_key(d, XK_Control_L, false);
    XSync(d, False);

    XGrabKeyboard(d, DefaultRootWindow(d), False, GrabModeAsync, GrabModeAsync, CurrentTime);
    XSync(d, False);
}

static void handle_press(Display *d, XKeyEvent *ke) {
    if ((ke->state & g_clear_mod) == g_clear_mod && ke->keycode == g_clear_kc) {
        g_idle_add(idle_clear_and_delete, nullptr);
        return;
    }

    // hotkey colori
    if ((ke->state & g_hk_mod) == g_hk_mod) {
        for (int i = 0; i < 9; i++) {
            if (ke->keycode == g_digit_kc[i]) {
                if (i < 8) g_idle_add(idle_apply_color, GINT_TO_POINTER(i));
                else       g_idle_add(idle_clear, nullptr);
                return;
            }
        }
    }

    if (ke->keycode == g_space_kc) {
        if (!g_kbd.pending) { g_kbd.pending = true; g_kbd.moved = false; }
        return;                       // lo spazio non passa ancora all'app
    }

    if (!g_kbd.pending) return;

    if (ke->keycode == g_left_kc || ke->keycode == g_right_kc) {
        g_kbd.moved = true;
        fake_word_select(d, ke->keycode == g_left_kc ? XK_Left : XK_Right);
        return;
    }

    // qualsiasi altro tasto chiude la modalità
    if (g_kbd.moved) {
        // niente spazio: il tasto (es. Backspace/Delete) agisce sulla selezione
        XUngrabKeyboard(d, CurrentTime);
        XSync(d, False);
        XTestFakeKeyEvent(d, ke->keycode, True, CurrentTime);
        XSync(d, False);
    } else {
        // era uno spazio normale: inseriscilo e poi inoltra il tasto
        send_space_key(d);
        XTestFakeKeyEvent(d, ke->keycode, True, CurrentTime);
        XSync(d, False);
    }
    g_kbd.pending = false;
    g_kbd.moved = false;
}

static void handle_release(Display *d, XKeyEvent *ke) {
    if (ke->keycode != g_space_kc || !g_kbd.pending) return;

    if (g_kbd.moved) {
        XUngrabKeyboard(d, CurrentTime);
        XSync(d, False);
        // la selezione resta attiva nell'app
    } else {
        send_space_key(d);            // Spazio rilasciato senza frecce: spazio normale
    }
    g_kbd.pending = false;
    g_kbd.moved = false;
}

static gpointer kbd_thread(gpointer) {
    Display *d = XOpenDisplay(nullptr);
    if (!d) { g_printerr("XOpenDisplay fallita: serve una sessione X11\n"); return nullptr; }
    XSetErrorHandler(ignore_xerror);

    Window root = DefaultRootWindow(d);
    g_space_kc = XKeysymToKeycode(d, XK_space);
    g_left_kc  = XKeysymToKeycode(d, XK_Left);
    g_right_kc = XKeysymToKeycode(d, XK_Right);
    g_bsp_kc   = XKeysymToKeycode(d, XK_BackSpace);
    g_clear_kc = g_bsp_kc;
    for (int i = 0; i < 8; i++) g_digit_kc[i] = XKeysymToKeycode(d, (KeySym)(XK_1 + i));
    g_digit_kc[8] = XKeysymToKeycode(d, XK_0);

    g_x11_dpy = d;
    for (unsigned int m : LOCK_MASKS) {
        XGrabKey(d, g_space_kc, m, root, False, GrabModeAsync, GrabModeAsync);
    }
    grab_hotkeys(d, true);

    for (;;) {
        XEvent ev;
        XNextEvent(d, &ev);
        if (ev.type == KeyPress)        handle_press(d, &ev.xkey);
        else if (ev.type == KeyRelease) handle_release(d, &ev.xkey);
    }
    return nullptr;
}

// ---------------------------------------------------------------- main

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
