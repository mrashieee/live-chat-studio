#include "studio.hpp"

static void on_activate(GApplication* app, gpointer)
{
    GList* existing = gtk_application_get_windows(GTK_APPLICATION(app));
    if (existing) {
        gtk_window_present(GTK_WINDOW(existing->data));
        if (g_auto_history >= 0) {
            open_history_window(g_auto_history != 0);
            g_auto_history = -1;
        }
        return;
    }
    build_main_window(app);
}

static void setup_gsettings_env()
{
    // The studio runs directly from the project build directory, so add the
    // project-local GTK/libadwaita schema and data directories explicitly.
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
}

int main(int argc, char** argv)
{
    for (int i = 1; i + 1 < argc; ++i) {
        if (std::strcmp(argv[i], "--history") == 0) {
            g_auto_history = std::strcmp(argv[i + 1], "alerts") == 0 ? 1 : 0;
            argc = i;
            break;
        }
    }
    setup_gsettings_env();
    AdwApplication* app =
        adw_application_new("dev.rashix.LiveChatStudio", G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(app, "activate", G_CALLBACK(on_activate), nullptr);
    int status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);
    return status;
}
