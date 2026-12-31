#include "roam.h"

static gboolean page_timeout(gpointer data)
{
    Roam *r = data;
    r->page_timer = 0;
    roam_status(r, "Pi Roam did not finish loading. Check the server and the host-bridge plugin.", TRUE);
    return G_SOURCE_REMOVE;
}

void roam_load(Roam *r, const char *uri)
{
    g_clear_handle_id(&r->page_timer, g_source_remove);
    r->page_timer = g_timeout_add_seconds(60, page_timeout, r);
    webkit_web_view_load_uri(r->view, uri);
}

static void load_profile(Roam *r, const char *output)
{
    // Parse exactly the CLI's loopback owner URL. A proxy URL isn't a local session.
    g_autoptr(GRegex) pattern = g_regex_new(
        "^Open ((http://127\\.0\\.0\\.1:[0-9]{1,5}/)_pi-roam/sign-in/owner/#[A-Za-z0-9_-]+)$",
        G_REGEX_MULTILINE, 0, NULL);
    g_autoptr(GMatchInfo) match = NULL;
    if (!output || !g_regex_match(pattern, output, 0, &match)) {
        roam_status(r, "No local sign-in link. Check that the sign-in plugin is enabled.", TRUE);
        return;
    }
    g_free(r->origin);
    g_free(r->owner_link);
    r->origin = g_match_info_fetch(match, 2);
    r->owner_link = g_match_info_fetch(match, 1);
    r->signing_in = FALSE;
    roam_load(r, r->origin);
}

static void finished(GObject *source, GAsyncResult *result, gpointer data)
{
    Roam *r = data;
    g_autofree char *output = NULL;
    gboolean ok = g_subprocess_communicate_utf8_finish(G_SUBPROCESS(source), result, &output, NULL, NULL)
                  && g_subprocess_get_successful(G_SUBPROCESS(source));
    g_clear_handle_id(&r->command_timer, g_source_remove);
    g_clear_object(&r->command);
    if (r->stopping && ok) {
        g_application_quit(G_APPLICATION(r->app));
        return;
    }
    if (!ok) {
        roam_status(r, r->stopping ? "Could not stop the server. Reconnect to check its status."
                                   : "Could not start your Pi. Check pi-roam status and the server log.", TRUE);
        r->stopping = FALSE;
        return;
    }
    load_profile(r, output);
}

static gboolean command_timeout(gpointer data)
{
    Roam *r = data;
    r->command_timer = 0;
    g_subprocess_force_exit(r->command);
    return G_SOURCE_REMOVE;
}

static void command(Roam *r, gboolean stop)
{
    if (r->command) return;
    const char *login[] = {r->launcher, "login", "--link", r->profile_flag, r->profile,
                           r->port ? "--port" : NULL, r->port, NULL};
    const char *shutdown[] = {r->launcher, "stop", r->profile_flag, r->profile, NULL};
    r->command = g_subprocess_newv(stop ? shutdown : login,
        G_SUBPROCESS_FLAGS_STDOUT_PIPE | G_SUBPROCESS_FLAGS_STDERR_SILENCE, NULL);
    if (!r->command) {
        roam_status(r, "The Pi Roam command could not be started. Check the installation.", TRUE);
        return;
    }
    r->stopping = stop;
    roam_status(r, stop ? "Stopping Pi Roam…" : "Opening Pi Roam…", FALSE);
    r->command_timer = g_timeout_add_seconds(90, command_timeout, r);
    g_subprocess_communicate_utf8_async(r->command, NULL, NULL, finished, r);
}

void roam_open(Roam *r)
{
    if (r->remote) roam_remote_open(r);
    else command(r, FALSE);
}

void roam_stop(Roam *r)
{
    if (!r->remote) command(r, TRUE);
}
