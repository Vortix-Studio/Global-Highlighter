#include "state.hpp"
#include <cmath>
#include <cstdlib>

static constexpr double PI = 3.14159265358979323846;

static GtkWidget *g_color_items[8] = {nullptr};
static GtkWidget *g_clear_item = nullptr;
static GtkCssProvider *g_dark_css = nullptr;

static void apply_app_theme(bool dark) {
    g_object_set(gtk_settings_get_default(), "gtk-application-prefer-dark-theme", dark, nullptr);
    GdkScreen *scr = gdk_screen_get_default();
    if (!scr) return;
    if (dark) {
        if (!g_dark_css) {
            g_dark_css = gtk_css_provider_new();
            gtk_css_provider_load_from_data(g_dark_css,
                "dialog, window:not(.popup), menu { background-color: #1e1e1e; color: #eeeeee; }"
                "menuitem:hover { background-color: #333333; }"
                "button, combobox button { background-image: none; background-color: #333333; color: #eeeeee; border-color: #555555; }",
                -1, nullptr);
        }
        gtk_style_context_add_provider_for_screen(scr, GTK_STYLE_PROVIDER(g_dark_css), GTK_STYLE_PROVIDER_PRIORITY_USER);
    } else if (g_dark_css) {
        gtk_style_context_remove_provider_for_screen(scr, GTK_STYLE_PROVIDER(g_dark_css));
    }
}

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

static bool rects_equal(const std::vector<GdkRectangle> &a, const std::vector<GdkRectangle> &b) {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); i++) {
        if (a[i].x != b[i].x || a[i].y != b[i].y || a[i].width != b[i].width || a[i].height != b[i].height)
            return false;
    }
    return true;
}

static gboolean poll_active_window(gpointer) {
    if (!g_app || !g_app->overlay || g_app->marks.empty()) return G_SOURCE_CONTINUE;
    Window w = get_active_x11_window(GDK_DISPLAY_XDISPLAY(gdk_display_get_default()));
    bool changed = (w != g_app->active_win);
    g_app->active_win = w;

    bool any_visible = false;
    for (Mark &m : g_app->marks) {
        if (m.win != 0 && m.win != w) continue;
        any_visible = true;
        if (m.target) {
            AtspiText *t = atspi_accessible_get_text_iface(m.target);
            if (t) {
                auto nr = compute_text_rects(t, m.start, m.end);
                if (!rects_equal(m.rects, nr)) {
                    m.rects = std::move(nr);
                    changed = true;
                }
            }
        }
    }
    if (!any_visible) {
        gtk_widget_hide(g_app->overlay);
    } else if (changed) {
        gtk_widget_show_all(g_app->overlay);
        gtk_widget_queue_draw(g_app->overlay);
    }
    return G_SOURCE_CONTINUE;
}

void create_overlay() {
    GtkWidget *ov = gtk_window_new(GTK_WINDOW_POPUP);
    gtk_widget_set_app_paintable(ov, TRUE);
    GdkVisual *vis = gdk_screen_get_rgba_visual(gdk_screen_get_default());
    if (vis) gtk_widget_set_visual(ov, vis);
    G_GNUC_BEGIN_IGNORE_DEPRECATIONS
    gtk_window_set_default_size(GTK_WINDOW(ov), gdk_screen_width(), gdk_screen_height());
    G_GNUC_END_IGNORE_DEPRECATIONS
    gtk_window_move(GTK_WINDOW(ov), 0, 0);
    gtk_window_set_accept_focus(GTK_WINDOW(ov), FALSE);
    gtk_window_set_focus_on_map(GTK_WINDOW(ov), FALSE);
    gtk_window_set_keep_above(GTK_WINDOW(ov), TRUE);
    g_signal_connect(ov, "draw", G_CALLBACK(on_overlay_draw), nullptr);
    g_app->overlay = ov;
    g_timeout_add(150, poll_active_window, nullptr);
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
    return s.empty() ? "None" : s;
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
    if (lbl == "None") lbl = kn ? kn : "?";
    else lbl += std::string("+") + (kn ? kn : "?");
    gtk_button_set_label(GTK_BUTTON(st->btn), lbl.c_str());
    return TRUE;
}

void update_tray_menu_labels() {
    std::string mod_str = format_mod(g_hk_mod);
    for (int i = 0; i < 8; i++) {
        if (!g_color_items[i]) continue;
        std::string lbl = std::string(COLOR_NAMES[i]) + " (" + mod_str + "+" + std::to_string(i + 1) + ")";
        gtk_menu_item_set_label(GTK_MENU_ITEM(g_color_items[i]), lbl.c_str());
    }
    if (g_clear_item) {
        std::string lbl = "Clear highlights (" + g_clear_label + ")";
        gtk_menu_item_set_label(GTK_MENU_ITEM(g_clear_item), lbl.c_str());
    }
}

static void show_options_dialog(GtkMenuItem *, gpointer) {
    GtkWidget *dlg = gtk_dialog_new_with_buttons(
        "Options — Global Highlighter", nullptr, GTK_DIALOG_MODAL,
        "Cancel", GTK_RESPONSE_CANCEL, "Apply", GTK_RESPONSE_OK, nullptr);
    GtkWidget *area = gtk_dialog_get_content_area(GTK_DIALOG(dlg));
    gtk_container_set_border_width(GTK_CONTAINER(area), 12);
    gtk_box_set_spacing(GTK_BOX(area), 8);

    CaptureState st_hk{false, true, g_hk_mod, 0, nullptr};
    gtk_box_pack_start(GTK_BOX(area), gtk_label_new("Color modifier (1…8 and 0):"), FALSE, FALSE, 0);
    st_hk.btn = gtk_button_new_with_label(format_mod(g_hk_mod).c_str());
    g_signal_connect(st_hk.btn, "clicked", G_CALLBACK(+[](GtkButton *b, gpointer p) {
        CaptureState *st = (CaptureState *)p;
        st->capturing = true;
        gtk_button_set_label(b, "Press modifiers...");
    }), &st_hk);
    g_signal_connect(st_hk.btn, "key-press-event", G_CALLBACK(on_capture_key), &st_hk);
    gtk_box_pack_start(GTK_BOX(area), st_hk.btn, FALSE, FALSE, 0);

    CaptureState st_clr{false, false, g_clear_mod, g_clear_kc, nullptr};
    gtk_box_pack_start(GTK_BOX(area), gtk_label_new("Clear & delete shortcut:"), FALSE, FALSE, 0);
    st_clr.btn = gtk_button_new_with_label(g_clear_label.c_str());
    g_signal_connect(st_clr.btn, "clicked", G_CALLBACK(+[](GtkButton *b, gpointer p) {
        CaptureState *st = (CaptureState *)p;
        st->capturing = true;
        gtk_button_set_label(b, "Press a combination...");
    }), &st_clr);
    g_signal_connect(st_clr.btn, "key-press-event", G_CALLBACK(on_capture_key), &st_clr);
    gtk_box_pack_start(GTK_BOX(area), st_clr.btn, FALSE, FALSE, 0);

    gtk_box_pack_start(GTK_BOX(area), gtk_label_new("Theme:"), FALSE, FALSE, 0);
    GtkWidget *cb_theme = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(cb_theme), "Light");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(cb_theme), "Dark");
    gtk_combo_box_set_active(GTK_COMBO_BOX(cb_theme), g_dark_theme ? 1 : 0);
    gtk_box_pack_start(GTK_BOX(area), cb_theme, FALSE, FALSE, 0);

    gtk_widget_show_all(dlg);
    if (gtk_dialog_run(GTK_DIALOG(dlg)) == GTK_RESPONSE_OK) {
        grab_hotkeys(g_x11_dpy, false);
        g_hk_mod = st_hk.mod;
        g_clear_mod = st_clr.mod;
        if (st_clr.kc) g_clear_kc = st_clr.kc;
        g_clear_label = gtk_button_get_label(GTK_BUTTON(st_clr.btn));
        grab_hotkeys(g_x11_dpy, true);
        update_tray_menu_labels();
        g_dark_theme = (gtk_combo_box_get_active(GTK_COMBO_BOX(cb_theme)) == 1);
        apply_app_theme(g_dark_theme);
    }
    gtk_widget_destroy(dlg);
}

static void on_tray_popup(GtkStatusIcon *icon, guint button, guint activate_time, gpointer menu) {
    G_GNUC_BEGIN_IGNORE_DEPRECATIONS
    gtk_menu_popup(GTK_MENU(menu), nullptr, nullptr, gtk_status_icon_position_menu, icon, button, activate_time);
    G_GNUC_END_IGNORE_DEPRECATIONS
}

void create_tray_menu() {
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

    GtkWidget *clear_item = gtk_menu_item_new_with_label("Clear highlights");
    g_clear_item = clear_item;
    g_signal_connect(clear_item, "activate", G_CALLBACK(+[](GtkMenuItem *, gpointer) {
        idle_clear(nullptr);
    }), nullptr);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), clear_item);
    update_tray_menu_labels();

    GtkWidget *opt_item = gtk_menu_item_new_with_label("Options");
    g_signal_connect(opt_item, "activate", G_CALLBACK(show_options_dialog), nullptr);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), opt_item);

    GtkWidget *quit_item = gtk_menu_item_new_with_label("Quit");
    g_signal_connect(quit_item, "activate", G_CALLBACK(+[](GtkMenuItem *, gpointer) {
        gtk_main_quit();
        std::exit(0);
    }), nullptr);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), quit_item);
    gtk_widget_show_all(menu);

    G_GNUC_BEGIN_IGNORE_DEPRECATIONS
    GtkStatusIcon *tray = g_file_test("browser-extension/icons/icon-48.png", G_FILE_TEST_EXISTS)
        ? gtk_status_icon_new_from_file("browser-extension/icons/icon-48.png")
        : gtk_status_icon_new_from_icon_name("edit-select-all");
    gtk_status_icon_set_tooltip_text(tray, "Global Highlighter");
    g_signal_connect(tray, "popup-menu", G_CALLBACK(on_tray_popup), menu);
    G_GNUC_END_IGNORE_DEPRECATIONS
}
