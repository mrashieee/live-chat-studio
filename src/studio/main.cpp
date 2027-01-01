// Copyright (c) 2026 Muhammad Rashid K
#include "studio.hpp"
#include "updater.hpp"
#include "../common/winenv.hpp"
#include "../common/logfile.hpp"

static void on_activate(GApplication* app, gpointer)
{
    GList* existing = gtk_application_get_windows(GTK_APPLICATION(app));
    if (existing) {
        gtk_window_present(GTK_WINDOW(existing->data));
        if (g_auto_history >= 0) {
            open_history_window(g_auto_history != 0);
            g_auto_history = -1;
        }
        if (!g_initial_page.empty())
            show_page(g_initial_page);
        return;
    }
    build_main_window(app);
}

static void load_studio_css()
{
    GtkCssProvider* provider = gtk_css_provider_new();
    gtk_css_provider_load_from_string(provider,
        ".pill { border-radius: 999px; padding: 2px 10px; font-size: 0.82em; font-weight: 600; }\n"
        ".pill-on { background-color: alpha(@accent_bg_color, 0.20); color: @accent_color; }\n"
        ".pill-off { background-color: alpha(@window_fg_color, 0.08); color: alpha(@window_fg_color, 0.62); }\n"
        ".studio-sidebar { border-right: 1px solid alpha(@window_fg_color, 0.10); }\n"
        ".recent-card { padding: 12px 16px; border-radius: 12px;"
        " background-color: @card_bg_color; color: @card_fg_color; }\n"
        ".recent-line { font-size: 0.95em; }\n"
        "button.state-on { background-color: #ffffff; color: #202020; }\n"
        "button.state-on label { color: #202020; }\n"
        "button.state-on image { color: #202020; }\n");
    gtk_style_context_add_provider_for_display(gdk_display_get_default(),
                                               GTK_STYLE_PROVIDER(provider),
                                               GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    g_object_unref(provider);
}

static void setup_gsettings_env()
{
    // The studio runs directly from the project build directory, so add the
    // project-local GTK/libadwaita schema and data directories explicitly.
#ifdef _WIN32
    std::string root = project_root();
    std::string share = (fs::path(root) / "share").string();
    std::string data_dirs = share;
    if (const char* existing = g_getenv("XDG_DATA_DIRS"); existing && *existing) {
        data_dirs += G_SEARCHPATH_SEPARATOR_S;
        data_dirs += existing;
    }
    g_setenv("XDG_DATA_DIRS", data_dirs.c_str(), TRUE);
    std::string schemas = (fs::path(share) / "glib-2.0" / "schemas").string();
    g_setenv("GSETTINGS_SCHEMA_DIR", schemas.c_str(), TRUE);
    std::string loaders = (fs::path(root) / "lib" / "gdk-pixbuf-2.0" / "2.10.0" / "loaders.cache").string();
    if (fs::exists(loaders))
        g_setenv("GDK_PIXBUF_MODULE_FILE", loaders.c_str(), TRUE);
    std::string fonts = (fs::path(root) / "etc" / "fonts" / "fonts.conf").string();
    if (fs::exists(fonts) && !g_getenv("FONTCONFIG_FILE"))
        g_setenv("FONTCONFIG_FILE", fonts.c_str(), TRUE);
#else
    const char* existing = g_getenv("XDG_DATA_DIRS");
    std::string data_dirs = std::string(GTK4_PREFIX "/share:") + ADW_PREFIX "/share:" +
                            GSETTINGS_PREFIX "/share";
    if (existing && *existing)
        data_dirs += std::string(":") + existing;
    g_setenv("XDG_DATA_DIRS", data_dirs.c_str(), TRUE);

    std::string schemas = std::string(GTK4_PREFIX "/share/gsettings-schemas/gtk4-" GTK4_VERSION
                                      "/glib-2.0/schemas:") +
                          GSETTINGS_PREFIX "/share/gsettings-schemas/gsettings-desktop-schemas-" GSETTINGS_VERSION
                          "/glib-2.0/schemas";
    g_setenv("GSETTINGS_SCHEMA_DIR", schemas.c_str(), TRUE);
#endif
}

int main(int argc, char** argv)
{
#ifdef _WIN32
    setup_windows_runtime_env();
#endif
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--check-updates") == 0)
            return updates_cli_check();
    }
    lc_log::redirect_stderr("studio");
    // The default GTK GL/NGL renderer leaves tiny white speckle artifacts when
    // switching pages inside the preferences stack on some Wayland/Mesa
    // setups. Studio is a light settings UI, so prefer the Cairo renderer
    // unless the user explicitly selected another renderer.
    g_setenv("GSK_RENDERER", "cairo", FALSE);
    int out_argc = 1;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--history") == 0 && i + 1 < argc) {
            g_auto_history = std::strcmp(argv[++i], "alerts") == 0 ? 1 : 0;
        } else if (std::strcmp(argv[i], "--page") == 0 && i + 1 < argc) {
            g_initial_page = argv[++i];
        } else {
            argv[out_argc++] = argv[i];
        }
    }
    for (int i = out_argc; i <= argc; ++i)
        argv[i] = nullptr;
    argc = out_argc;
    setup_gsettings_env();
    gtk_window_set_default_icon_name("dev.rashix.LiveChatStudio");
    AdwApplication* app =
        adw_application_new("dev.rashix.LiveChatStudio", G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(app, "startup", G_CALLBACK(+[](GApplication*, gpointer) {
        load_studio_css();
    }), nullptr);
    g_signal_connect(app, "activate", G_CALLBACK(on_activate), nullptr);
    int status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);
    return status;
}
