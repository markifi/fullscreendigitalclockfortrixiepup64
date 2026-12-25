// justabigclock - GTK3 port for TrixiePup64 Wayland (labwc)
// Build: g++ -std=c++17 -O2 justabigclock.cpp -o justabigclock $(pkg-config --cflags --libs gtk+-3.0)
#include <gtk/gtk.h>
#include <cstdio>
#include <ctime>
#include <fstream>
#include <string>

struct Config {
    std::string fontName = "Atkinson Hyperlegible Mono Light";
    int fontSize = 115;
    std::string color = "FF0000";
    std::string bgColor = "000000";
    std::string alignH = "center";
    std::string alignV = "middle";
    std::string timeFormat = "%H:%M:%S";
    int padRight = 25;
    int padVertical = 25;
};

static Config g_config;
static std::string g_lastText;
static GtkWidget* g_window = nullptr;
static GtkWidget* g_area = nullptr;
static bool g_fullscreen = true;

static std::string GetConfigPath() {
    std::string dir = std::string(g_get_user_config_dir()) + "/justabigclock";
    g_mkdir_with_parents(dir.c_str(), 0755);
    return dir + "/justabigclock.conf";
}

static void CreateDefaultConfigIfNotExists(const std::string& path) {
    if (g_file_test(path.c_str(), G_FILE_TEST_EXISTS)) return;
    std::ofstream out(path);
    out << "# justabigclock configuration file\n"
           "#\n"
           "# format also accepts ISO8601 if you want that\n"
           "#\n"
           "font-name=Atkinson Hyperlegible Mono Light\n"
           "font-size=115\n"
           "color=FF0000\n"
           "bg-color=000000\n"
           "alignment-horizontal=center\n"
           "alignment-vertical=middle\n"
           "format=%H:%M:%S\n"
           "pad-right=25\n"
           "pad-vertical=25\n";
}

static void LoadConfig() {
    std::string path = GetConfigPath();
    CreateDefaultConfigIfNotExists(path);

    std::ifstream file(path);
    std::string line;
    while (std::getline(file, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();

        size_t start = line.find_first_not_of(" \t");
        if (start == std::string::npos || line[start] == '#') continue;
        line = line.substr(start);

        size_t pos = line.find('=');
        if (pos == std::string::npos) continue;

        std::string k = line.substr(0, pos);
        std::string v = line.substr(pos + 1);
        k.erase(k.find_last_not_of(" \t") + 1);
        v.erase(0, v.find_first_not_of(" \t"));
        v.erase(v.find_last_not_of(" \t") + 1);

        try {
            if (k == "font-size") g_config.fontSize = std::stoi(v);
            else if (k == "pad-right") g_config.padRight = std::stoi(v);
            else if (k == "pad-vertical") g_config.padVertical = std::stoi(v);
        } catch (...) {
            // Ignore malformed numbers
        }

        if (k == "color") g_config.color = v;
        else if (k == "bg-color") g_config.bgColor = v;
        else if (k == "font-name") g_config.fontName = v;
        else if (k == "alignment-horizontal") g_config.alignH = v;
        else if (k == "alignment-vertical") g_config.alignV = v;
        else if (k == "format") g_config.timeFormat = v;
    }
}

static std::string GetTimeString() {
    time_t now = time(nullptr);
    tm local;
    localtime_r(&now, &local);

    std::string fmt = g_config.timeFormat == "ISO8601" ? "%Y-%m-%dT%H:%M:%S" : g_config.timeFormat;
    char buf[256];
    size_t n = strftime(buf, sizeof(buf), fmt.c_str(), &local);
    return std::string(buf, n);
}

static void SetColor(cairo_t* cr, const std::string& hex) {
    unsigned int r = 0, g = 0, b = 0;
    if (hex.length() >= 6) sscanf(hex.c_str(), "%02x%02x%02x", &r, &g, &b);
    cairo_set_source_rgb(cr, r / 255.0, g / 255.0, b / 255.0);
}

// GTK double-buffers drawing, so no memory bitmap is needed
static gboolean OnDraw(GtkWidget* widget, cairo_t* cr, gpointer) {
    int width = gtk_widget_get_allocated_width(widget);
    int height = gtk_widget_get_allocated_height(widget);

    SetColor(cr, g_config.bgColor);
    cairo_paint(cr);

    PangoLayout* layout = gtk_widget_create_pango_layout(widget, g_lastText.c_str());
    PangoFontDescription* font = pango_font_description_from_string(g_config.fontName.c_str());
    if (g_config.fontSize > 0)
        pango_font_description_set_size(font, g_config.fontSize * PANGO_SCALE);
    pango_layout_set_font_description(layout, font);

    int tw, th;
    pango_layout_get_pixel_size(layout, &tw, &th);

    double x = (width - tw) / 2.0;
    if (g_config.alignH == "left") x = g_config.padRight;  // same as the Windows version
    else if (g_config.alignH != "center") x = width - tw - g_config.padRight;

    double y = (height - th) / 2.0;
    if (g_config.alignV == "top") y = g_config.padVertical;
    else if (g_config.alignV == "bottom") y = height - th - g_config.padVertical;

    SetColor(cr, g_config.color);
    cairo_move_to(cr, x, y);
    pango_cairo_show_layout(cr, layout);

    pango_font_description_free(font);
    g_object_unref(layout);
    return TRUE;
}

static gboolean OnTick(gpointer) {
    std::string current = GetTimeString();
    if (current != g_lastText) {
        g_lastText = current;
        gtk_widget_queue_draw(g_area);
    }
    return G_SOURCE_CONTINUE;
}

// Reload whenever the config file is saved, by any editor
static void OnConfigChanged(GFileMonitor*, GFile*, GFile*, GFileMonitorEvent event, gpointer) {
    if (event != G_FILE_MONITOR_EVENT_CHANGES_DONE_HINT && event != G_FILE_MONITOR_EVENT_CREATED) return;
    LoadConfig();
    g_lastText = GetTimeString();
    gtk_widget_queue_draw(g_area);
}

static void OpenConfigInEditor() {
    std::string path = GetConfigPath();
    const char* editors[] = { "geany", "leafpad", "l3afpad", "mousepad", "xdg-open" };
    for (const char* editor : editors) {
        char* found = g_find_program_in_path(editor);
        if (!found) continue;
        char* argv[] = { found, const_cast<char*>(path.c_str()), nullptr };
        gboolean ok = g_spawn_async(nullptr, argv, nullptr, G_SPAWN_DEFAULT,
                                    nullptr, nullptr, nullptr, nullptr);
        g_free(found);
        if (ok) return;
    }
    g_warning("No editor found. Edit %s by hand.", path.c_str());
}

static gboolean OnKey(GtkWidget*, GdkEventKey* event, gpointer) {
    guint key = gdk_keyval_to_lower(event->keyval);
    if (key == GDK_KEY_Escape || key == GDK_KEY_q) gtk_widget_destroy(g_window);
    else if (key == GDK_KEY_e) OpenConfigInEditor();
    else if (key == GDK_KEY_f) {
        g_fullscreen = !g_fullscreen;
        if (g_fullscreen) gtk_window_fullscreen(GTK_WINDOW(g_window));
        else gtk_window_unfullscreen(GTK_WINDOW(g_window));
    }
    return TRUE;
}

// Wayland apps can't position themselves, so ask the compositor to drag the window
static gboolean OnButton(GtkWidget*, GdkEventButton* event, gpointer) {
    if (!g_fullscreen && event->button == 1)
        gtk_window_begin_move_drag(GTK_WINDOW(g_window), event->button,
                                   event->x_root, event->y_root, event->time);
    return TRUE;
}

int main(int argc, char** argv) {
    gtk_init(&argc, &argv);
    LoadConfig();
    g_lastText = GetTimeString();

    g_window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(g_window), "Clock");
    gtk_window_set_decorated(GTK_WINDOW(g_window), FALSE);
    gtk_window_set_default_size(GTK_WINDOW(g_window), 800, 300);

    g_area = gtk_drawing_area_new();
    gtk_container_add(GTK_CONTAINER(g_window), g_area);
    gtk_widget_add_events(g_window, GDK_BUTTON_PRESS_MASK);

    g_signal_connect(g_area, "draw", G_CALLBACK(OnDraw), nullptr);
    g_signal_connect(g_window, "key-press-event", G_CALLBACK(OnKey), nullptr);
    g_signal_connect(g_window, "button-press-event", G_CALLBACK(OnButton), nullptr);
    g_signal_connect(g_window, "destroy", G_CALLBACK(gtk_main_quit), nullptr);

    GFile* file = g_file_new_for_path(GetConfigPath().c_str());
    GFileMonitor* monitor = g_file_monitor_file(file, G_FILE_MONITOR_NONE, nullptr, nullptr);
    if (monitor) g_signal_connect(monitor, "changed", G_CALLBACK(OnConfigChanged), nullptr);

    g_timeout_add(50, OnTick, nullptr);
    gtk_window_fullscreen(GTK_WINDOW(g_window));
    gtk_widget_show_all(g_window);
    gtk_main();

    if (monitor) g_object_unref(monitor);
    g_object_unref(file);
    return 0;
}
