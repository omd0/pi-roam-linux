#include "roam.h"

// StatusNotifier is optional. Its context action opens the same GTK menu
// as the window, without loading a second UI toolkit into this process.
#define WATCHER "org.kde.StatusNotifierWatcher"
#define ITEM_PATH "/StatusNotifierItem"

static const char item_xml[] =
    "<node><interface name='org.kde.StatusNotifierItem'>"
    "<property name='Category' type='s' access='read'/>"
    "<property name='Id' type='s' access='read'/>"
    "<property name='Title' type='s' access='read'/>"
    "<property name='Status' type='s' access='read'/>"
    "<property name='IconName' type='s' access='read'/>"
    "<property name='ItemIsMenu' type='b' access='read'/>"
    "<method name='Activate'><arg type='i'/><arg type='i'/></method>"
    "<method name='SecondaryActivate'><arg type='i'/><arg type='i'/></method>"
    "<method name='ContextMenu'><arg type='i'/><arg type='i'/></method>"
    "</interface></node>";

static GVariant *property(GDBusConnection *bus G_GNUC_UNUSED, const char *sender G_GNUC_UNUSED,
                          const char *path G_GNUC_UNUSED, const char *iface G_GNUC_UNUSED,
                          const char *key, GError **error G_GNUC_UNUSED, gpointer data)
{
    Roam *r = data;
    if (g_str_equal(key, "Category")) return g_variant_new_string("ApplicationStatus");
    if (g_str_equal(key, "Id")) return g_variant_new_string(g_application_get_application_id(G_APPLICATION(r->app)));
    if (g_str_equal(key, "Title")) return g_variant_new_string("Pi Roam");
    if (g_str_equal(key, "Status")) return g_variant_new_string("Active");
    if (g_str_equal(key, "IconName")) return g_variant_new_string("pi-roam");
    return g_variant_new_boolean(FALSE);
}

static void clicked(GDBusConnection *bus G_GNUC_UNUSED, const char *sender G_GNUC_UNUSED,
                    const char *path G_GNUC_UNUSED, const char *iface G_GNUC_UNUSED,
                    const char *method, GVariant *args G_GNUC_UNUSED,
                    GDBusMethodInvocation *invocation, gpointer data)
{
    Roam *r = data;
    gtk_window_present(r->window);
    if (g_str_equal(method, "ContextMenu")) gtk_menu_button_popup(r->menu);
    g_dbus_method_invocation_return_value(invocation, NULL);
}

static void appeared(GDBusConnection *bus, const char *name, const char *owner G_GNUC_UNUSED,
                     gpointer data G_GNUC_UNUSED)
{
    g_dbus_connection_call(bus, name, "/StatusNotifierWatcher", WATCHER, "RegisterStatusNotifierItem",
                           g_variant_new("(s)", ITEM_PATH), NULL, G_DBUS_CALL_FLAGS_NONE, 5000, NULL, NULL, NULL);
}

void roam_tray(Roam *r)
{
    GDBusConnection *bus = g_application_get_dbus_connection(G_APPLICATION(r->app));
    if (!bus) return;
    static const GDBusInterfaceVTable handler = {.get_property = property, .method_call = clicked};
    g_autoptr(GDBusNodeInfo) info = g_dbus_node_info_new_for_xml(item_xml, NULL);
    if (info && g_dbus_connection_register_object(bus, ITEM_PATH, info->interfaces[0],
                                                   &handler, r, NULL, NULL))
        r->tray_watch = g_bus_watch_name_on_connection(bus, WATCHER, G_BUS_NAME_WATCHER_FLAGS_NONE,
                                                       appeared, NULL, NULL, NULL);
}
