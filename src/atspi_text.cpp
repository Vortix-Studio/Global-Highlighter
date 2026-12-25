#include "state.hpp"
#include <X11/Xatom.h>
#include <algorithm>

Window get_active_x11_window(Display *d) {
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

std::vector<GdkRectangle> compute_text_rects(AtspiText *t, int s, int e) {
    std::vector<GdkRectangle> rects;
    if (!t || e <= s) return rects;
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
    return rects;
}

void apply_selection_color(int idx) {
    AtspiAccessible *desk = atspi_get_desktop(0);
    if (!desk) { g_printerr("AT-SPI not available\n"); return; }

    AtspiAccessible *target = nullptr;
    gint n = atspi_accessible_get_child_count(desk, nullptr);
    for (gint i = 0; i < n && !target; i++) {
        AtspiAccessible *app = atspi_accessible_get_child_at_index(desk, i, nullptr);
        if (!app) continue;
        target = find_focused_text(app, 0);
    }
    if (!target) {
        g_printerr("No accessible text selection in active window\n");
        return;
    }

    AtspiText *t = atspi_accessible_get_text_iface(target);
    if (!t || atspi_text_get_n_selections(t, nullptr) <= 0) return;

    AtspiRange *rng = atspi_text_get_selection(t, 0, nullptr);
    if (!rng) return;
    int s = rng->start_offset, e = rng->end_offset;
    g_free(rng);
    if (e <= s) return;

    std::vector<GdkRectangle> rects = compute_text_rects(t, s, e);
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
        g_printerr("Compositor not active: cannot show transparent overlay\n");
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

gboolean idle_apply_color(gpointer p) {
    apply_selection_color(GPOINTER_TO_INT(p));
    return G_SOURCE_REMOVE;
}

gboolean idle_clear(gpointer) {
    for (Mark &m : g_app->marks) {
        if (m.target) g_object_unref(m.target);
    }
    g_app->marks.clear();
    gtk_widget_queue_draw(g_app->overlay);
    gtk_widget_hide(g_app->overlay);
    return G_SOURCE_REMOVE;
}

gboolean idle_clear_and_delete(gpointer) {
    for (int i = (int)g_app->marks.size() - 1; i >= 0; i--) {
        Mark &m = g_app->marks[i];
        if (m.win != 0 && m.win != g_app->active_win) continue;
        if (m.target && m.end > m.start) {
            AtspiEditableText *et = atspi_accessible_get_editable_text_iface(m.target);
            if (et) atspi_editable_text_delete_text(et, m.start, m.end, nullptr);
        }
        if (m.target) g_object_unref(m.target);
        g_app->marks.erase(g_app->marks.begin() + i);
        break;
    }
    gtk_widget_queue_draw(g_app->overlay);
    if (g_app->marks.empty()) gtk_widget_hide(g_app->overlay);
    return G_SOURCE_REMOVE;
}
