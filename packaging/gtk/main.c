#include "roam.h"
#include "address.h"

static GtkWidget *button(GtkHeaderBar *bar, const char *name, const char *tip, const char *action)
{
    GtkWidget *item = gtk_button_new_from_icon_name(name);
    gtk_widget_add_css_class(item, "flat");
    gtk_widget_set_tooltip_text(item, tip);
    gtk_actionable_set_action_name(GTK_ACTIONABLE(item), action);
    gtk_header_bar_pack_start(bar, item);
    return item;
}

static GtkWidget *header(Roam *r)
{
    GtkWidget *widget = gtk_header_bar_new();
    GtkHeaderBar *bar = GTK_HEADER_BAR(widget);
    gtk_header_bar_set_decoration_layout(bar, "close,minimize,maximize:");
    r->back = button(bar, "go-previous-symbolic", "Back (Alt+Left)", "app.back");
    r->forward = button(bar, "go-next-symbolic", "Forward (Alt+Right)", "app.forward");
    r->home = button(bar, "go-home-symbolic", "Home (Alt+Home)", "app.home");

    g_autoptr(GMenu) menu = g_menu_new();
    g_menu_append(menu, "Reconnect", "app.reconnect");
    g_menu_append(menu, "Hide Window", "app.hide");
    g_menu_append(menu, "Quit Desktop", "app.quit");
    if (!r->remote) g_menu_append(menu, "Stop Server and Quit", "app.stop");
    GtkWidget *more = gtk_menu_button_new();
    r->menu = GTK_MENU_BUTTON(more);
    gtk_menu_button_set_has_frame(r->menu, FALSE);
    gtk_menu_button_set_icon_name(GTK_MENU_BUTTON(more), "open-menu-symbolic");
    gtk_menu_button_set_menu_model(GTK_MENU_BUTTON(more), G_MENU_MODEL(menu));
    gtk_widget_set_tooltip_text(more, "Pi Roam menu");
    gtk_header_bar_pack_end(bar, more);
    return widget;
}

void roam_status(Roam *r, const char *message, gboolean retry)
{
    g_clear_handle_id(&r->page_timer, g_source_remove);
    r->ready = FALSE;
    gtk_widget_set_sensitive(GTK_WIDGET(r->view), FALSE);
    gtk_widget_set_opacity(GTK_WIDGET(r->view), 0);
    gtk_label_set_text(GTK_LABEL(r->message), message);
    gtk_widget_set_visible(r->link, FALSE);
    gtk_button_set_label(GTK_BUTTON(r->retry), "Try Again");
    gtk_actionable_set_action_name(GTK_ACTIONABLE(r->retry), "app.reconnect");
    gtk_window_set_default_widget(r->window, NULL);
    gtk_widget_set_visible(r->retry, retry);
    gtk_widget_set_visible(r->spinner, !retry);
    gtk_spinner_set_spinning(GTK_SPINNER(r->spinner), !retry);
    gtk_widget_set_visible(r->cover, TRUE);
    roam_history(r);
}

// A status that waits for the person: a button of its own, and a field for a sign-in link.
void roam_ask(Roam *r, const char *message, const char *label, const char *action, gboolean link)
{
    roam_status(r, message, TRUE);
    gtk_button_set_label(GTK_BUTTON(r->retry), label);
    gtk_actionable_set_action_name(GTK_ACTIONABLE(r->retry), action);
    gtk_widget_set_visible(r->link, link);
    // Enter sends a link. Trusting a certificate takes a click or Tab: the window may open
    // while the person types elsewhere, and a stray Enter must not answer that question.
    gtk_window_set_default_widget(r->window, link ? r->retry : NULL);
    gtk_window_set_focus(r->window, link ? r->link : NULL);
}

void roam_reveal(Roam *r)
{
    if (r->stopping || r->ready) return;
    r->ready = TRUE;
    r->signing_in = FALSE;
    g_clear_pointer(&r->owner_link, g_free);
    g_clear_handle_id(&r->page_timer, g_source_remove);
    gtk_spinner_stop(GTK_SPINNER(r->spinner));
    gtk_widget_set_visible(r->cover, FALSE);
    gtk_widget_set_opacity(GTK_WIDGET(r->view), 1);
    gtk_widget_set_sensitive(GTK_WIDGET(r->view), TRUE);
    gtk_widget_grab_focus(GTK_WIDGET(r->view));
    roam_history(r);
}

static void make_content(Roam *r)
{
    GtkWidget *overlay = gtk_overlay_new();
    gtk_overlay_set_child(GTK_OVERLAY(overlay), GTK_WIDGET(r->view));
    r->cover = gtk_box_new(GTK_ORIENTATION_VERTICAL, 16);
    gtk_widget_set_halign(r->cover, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(r->cover, GTK_ALIGN_CENTER);
    GtkWidget *logo = gtk_image_new_from_icon_name("pi-roam");
    gtk_image_set_pixel_size(GTK_IMAGE(logo), 72);
    r->spinner = gtk_spinner_new();
    r->message = gtk_label_new(NULL);
    gtk_label_set_wrap(GTK_LABEL(r->message), TRUE);
    gtk_label_set_max_width_chars(GTK_LABEL(r->message), 48);
    gtk_label_set_justify(GTK_LABEL(r->message), GTK_JUSTIFY_CENTER);
    r->link = gtk_password_entry_new();
    gtk_password_entry_set_show_peek_icon(GTK_PASSWORD_ENTRY(r->link), TRUE);
    g_object_set(r->link, "placeholder-text", "Sign-in link", "activates-default", TRUE, NULL);
    r->retry = gtk_button_new();
    gtk_widget_set_halign(r->retry, GTK_ALIGN_CENTER);
    gtk_widget_add_css_class(r->retry, "suggested-action");
    gtk_box_append(GTK_BOX(r->cover), logo);
    gtk_box_append(GTK_BOX(r->cover), r->message);
    gtk_box_append(GTK_BOX(r->cover), r->spinner);
    gtk_box_append(GTK_BOX(r->cover), r->link);
    gtk_box_append(GTK_BOX(r->cover), r->retry);
    gtk_overlay_add_overlay(GTK_OVERLAY(overlay), r->cover);
    gtk_window_set_child(r->window, overlay);
}

static void activate(GtkApplication *app, Roam *r)
{
    if (r->window) {
        gtk_window_present(r->window);
        return;
    }
    const char *id = g_application_get_application_id(G_APPLICATION(app));
    g_autofree char *data = g_build_filename(g_get_user_data_dir(), "pi-roam-gtk", id, NULL);
    g_autofree char *cache = g_build_filename(g_get_user_cache_dir(), "pi-roam-gtk", id, NULL);
    if (g_mkdir_with_parents(data, 0700) || g_mkdir_with_parents(cache, 0700)) {
        g_printerr("Pi Roam: cannot create private WebKit data and cache directories.\n");
        return;
    }
    r->trust_file = g_build_filename(data, "trusted-certificate", NULL);
    g_autoptr(WebKitNetworkSession) session = webkit_network_session_new(data, cache);
    r->view = g_object_new(WEBKIT_TYPE_WEB_VIEW, "network-session", session, NULL);
    r->window = GTK_WINDOW(gtk_application_window_new(app));
    gtk_window_set_title(r->window, "Pi Roam");
    gtk_window_set_icon_name(r->window, "pi-roam");
    gtk_window_set_default_size(r->window, 1200, 860);
    gtk_widget_set_size_request(GTK_WIDGET(r->window), 560, 420);
    gtk_window_set_hide_on_close(r->window, TRUE);
    gtk_window_set_titlebar(r->window, header(r));
    make_content(r);
    roam_tray(r);
    roam_connect(r);
    roam_open(r);
    gtk_window_present(r->window);
}

static void action(GSimpleAction *item, GVariant *unused G_GNUC_UNUSED, gpointer user)
{
    Roam *r = user;
    const char *name = g_action_get_name(G_ACTION(item));
    if (g_str_equal(name, "quit")) g_application_quit(G_APPLICATION(r->app));
    else if (!r->window) return;
    else if (g_str_equal(name, "hide")) gtk_window_close(r->window);
    else if (g_str_equal(name, "stop")) roam_stop(r);
    else if (g_str_equal(name, "reconnect")) roam_open(r);
    else if (g_str_equal(name, "sign-in")) roam_remote_sign_in(r);
    else if (g_str_equal(name, "trust")) roam_remote_trust(r);
    else if (r->ready) roam_navigate(r, name);
}

static void startup(GtkApplication *app, Roam *r)
{
    static const GActionEntry actions[] = {
        {.name = "back", .activate = action}, {.name = "forward", .activate = action},
        {.name = "home", .activate = action}, {.name = "hide", .activate = action},
        {.name = "reconnect", .activate = action}, {.name = "stop", .activate = action},
        {.name = "sign-in", .activate = action}, {.name = "trust", .activate = action},
        {.name = "quit", .activate = action}
    };
    g_action_map_add_action_entries(G_ACTION_MAP(app), actions, G_N_ELEMENTS(actions), r);
    gtk_application_set_accels_for_action(app, "app.back", (const char *[]){"<Alt>Left", NULL});
    gtk_application_set_accels_for_action(app, "app.forward", (const char *[]){"<Alt>Right", NULL});
    gtk_application_set_accels_for_action(app, "app.home", (const char *[]){"<Alt>Home", NULL});
}

static int command_line(GApplication *app, GApplicationCommandLine *request,
                        gpointer unused G_GNUC_UNUSED)
{
    g_auto(GStrv) args = g_application_command_line_get_arguments(request, NULL);
    if (g_strcmp0(args[1], "quit") == 0) g_application_quit(app);
    else g_application_activate(app);
    return 0;
}

int main(int argc, char **argv)
{
    g_autofree char *pi = NULL, *dir = NULL, *port = NULL, *url = NULL;
    gboolean quit = FALSE;
    GOptionEntry options[] = {
        {"pi", 0, 0, G_OPTION_ARG_STRING, &pi, "Open a named Pi", "NAME"},
        {"dir", 0, 0, G_OPTION_ARG_FILENAME, &dir, "Open a Pi directory", "PATH"},
        {"port", 0, 0, G_OPTION_ARG_STRING, &port, "Local server port", "PORT"},
        {"url", 0, 0, G_OPTION_ARG_STRING, &url, "Open a Pi on another machine", "HTTPS-ADDRESS"},
        {"quit", 0, 0, G_OPTION_ARG_NONE, &quit, "Quit the desktop only", NULL}, {0}
    };
    g_set_prgname("pi-roam");
    g_set_application_name("Pi Roam");
    g_autoptr(GOptionContext) context = g_option_context_new(NULL);
    g_option_context_add_main_entries(context, options, NULL);
    g_autoptr(GError) error = NULL;
    if (!g_option_context_parse(context, &argc, &argv, &error) || argc != 1 || (pi && dir)) {
        g_printerr("pi-roam --open: %s\n", error ? error->message : "expected --pi NAME or --dir PATH");
        return 2;
    }
    g_autofree char *remote = url ? roam_address_origin(url) : NULL;
    if (url && (!remote || pi || dir || port)) {
        g_printerr("pi-roam --open: --url takes only an address like https://192.168.1.20:8443, without --pi, --dir or --port\n");
        return 2;
    }
    g_autofree char *exe = g_file_read_link("/proc/self/exe", NULL);
    if (!exe) return 1;
    g_autofree char *lib = g_path_get_dirname(exe);
    g_autofree char *home_css = g_build_filename(lib, "home.css", NULL);
    g_autofree char *launcher = g_build_filename(lib, "..", "..", "bin", "pi-roam", NULL);
    g_autofree char *absolute = dir ? g_canonicalize_filename(dir, NULL) : NULL;
    const char *name = dir ? absolute : (pi ? pi : "default");
    Roam state = {.profile_flag = dir ? "--dir" : "--pi", .profile = remote ? remote : name,
                  .port = port, .launcher = launcher, .home_css = home_css,
                  .remote = remote != NULL, .origin = g_strdup(remote)};
    g_autofree char *hash = g_compute_checksum_for_string(G_CHECKSUM_SHA256, state.profile, -1);
    g_autofree char *id = !dir && !remote && g_str_equal(state.profile, "default")
        ? g_strdup("com.earendil.PiRoam") : g_strdup_printf("com.earendil.PiRoam.%c%.24s", remote ? 'u' : dir ? 'd' : 'p', hash);
    g_autoptr(GtkApplication) app = gtk_application_new(id, G_APPLICATION_HANDLES_COMMAND_LINE);
    state.app = app;
    g_signal_connect(app, "startup", G_CALLBACK(startup), &state);
    g_signal_connect(app, "activate", G_CALLBACK(activate), &state);
    g_signal_connect(app, "command-line", G_CALLBACK(command_line), NULL);
    char *request[] = {argv[0], quit ? "quit" : "open", NULL};
    int status = g_application_run(G_APPLICATION(app), 2, request);
    if (state.tray_watch) g_bus_unwatch_name(state.tray_watch);
    if (state.window) gtk_window_destroy(state.window);
    g_clear_object(&state.command);
    g_clear_object(&state.certificate);
    g_free(state.trust_file);
    g_free(state.origin);
    g_free(state.owner_link);
    return status;
}
