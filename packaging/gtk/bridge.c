#include "roam.h"

// origin always includes the slash after the port. Only exact URLs of this Pi
// (loopback, or the https address the person named) may host the privileged desktop conversation.
static gboolean local(Roam *r, const char *uri)
{
    return r->origin && uri && g_str_has_prefix(uri, r->origin);
}

static void send_event(Roam *r, const char *detail)
{
    g_autofree char *script = g_strdup_printf(
        "window.dispatchEvent(new CustomEvent('pi-host',{detail:{version:1,%s}}))", detail);
    webkit_web_view_evaluate_javascript(r->view, script, -1, NULL, NULL, NULL, NULL, NULL);
}

static char *text(JSCValue *message, const char *key)
{
    g_autoptr(JSCValue) value = jsc_value_object_get_property(message, key);
    return jsc_value_is_string(value) ? jsc_value_to_string(value) : NULL;
}

static double number(JSCValue *message, const char *key)
{
    g_autoptr(JSCValue) value = jsc_value_object_get_property(message, key);
    return jsc_value_is_number(value) ? jsc_value_to_double(value) : -1;
}

static void appearance(const char *choice)
{
    GtkSettings *settings = gtk_settings_get_default();
    const char *key = "gtk-application-prefer-dark-theme";
    if (!choice) return;
    if (g_str_equal(choice, "system"))
        gtk_settings_reset_property(settings, key);
    else if (g_str_equal(choice, "light"))
        g_object_set(settings, key, FALSE, NULL);
    else if (g_str_equal(choice, "dark"))
        g_object_set(settings, key, TRUE, NULL);
}

static void hello(Roam *r)
{
    // GTK draws the window controls above the web view. The whole row is
    // available to Pi, including when the user resizes the window.
    g_autofree char *detail = g_strdup_printf(
        "kind:'hello',sequence:%" G_GUINT64_FORMAT ",capabilities:['signIn','route'],"
        "values:{insets:{top:0,left:0,bottom:0,right:0},regions:[],"
        "titlebarArea:{x:0,y:0,width:innerWidth,height:44},titlebarAreaInsetRight:0}", ++r->sequence);
    send_event(r, detail);
}

static void signed_out(Roam *r)
{
    if (r->remote) {
        roam_remote_signed_out(r);
    } else if (r->signing_in) {
        roam_status(r, "The local sign-in was not accepted. Request a new link by trying again.", TRUE);
    } else if (!r->owner_link) {
        roam_open(r);
    } else {
        r->signing_in = TRUE;
        // Loading the link directly avoids exposing it to the previous document.
        webkit_web_view_load_uri(r->view, r->owner_link);
        g_clear_pointer(&r->owner_link, g_free);
    }
}

static void message(WebKitUserContentManager *manager G_GNUC_UNUSED, JSCValue *value, Roam *r)
{
    if (r->command || !local(r, webkit_web_view_get_uri(r->view)) ||
        !jsc_value_is_object(value) || number(value, "version") != 1) return;
    g_autofree char *kind = text(value, "kind");
    if (!kind) return;
    if (g_str_equal(kind, "hello") || g_str_equal(kind, "appearance")) {
        gboolean greeting = g_str_equal(kind, "hello");
        g_autofree char *theme = text(value, greeting ? "appearance" : "preference");
        appearance(theme);
        if (greeting) hello(r);
    } else if (g_str_equal(kind, "route")) {
        roam_reveal(r);
        roam_history(r);
    } else if (r->sequence && number(value, "sequence") == r->sequence) {
        if (g_str_equal(kind, "signedOut")) signed_out(r);
        else if (g_str_equal(kind, "ready") && !r->signing_in) roam_reveal(r);
    }
}

static gboolean has_previous(Roam *r)
{
    WebKitBackForwardList *list = webkit_web_view_get_back_forward_list(r->view);
    WebKitBackForwardListItem *item = webkit_back_forward_list_get_back_item(list);
    if (!item) return FALSE;
    const char *uri = webkit_back_forward_list_item_get_uri(item);
    return local(r, uri) && !g_str_has_prefix(uri + strlen(r->origin), "_pi-roam/sign-in/") &&
           !g_str_equal(uri, r->origin);
}

void roam_history(Roam *r)
{
    gtk_widget_set_sensitive(r->back, r->ready && has_previous(r));
    gtk_widget_set_sensitive(r->forward, r->ready && webkit_web_view_can_go_forward(r->view));
    gtk_widget_set_sensitive(r->home, r->ready);
}

void roam_navigate(Roam *r, const char *action)
{
    if (g_str_equal(action, "back") && has_previous(r)) webkit_web_view_go_back(r->view);
    else if (g_str_equal(action, "forward") && webkit_web_view_can_go_forward(r->view))
        webkit_web_view_go_forward(r->view);
    else if (g_str_equal(action, "home"))
        send_event(r, "kind:'navigate',key:'/?app=pi.home.app',entry:'push'");
}

static gboolean policy(WebKitWebView *view, WebKitPolicyDecision *decision,
                       WebKitPolicyDecisionType type, Roam *r)
{
    if (type == WEBKIT_POLICY_DECISION_TYPE_RESPONSE) {
        WebKitResponsePolicyDecision *response = WEBKIT_RESPONSE_POLICY_DECISION(decision);
        if (!webkit_response_policy_decision_is_main_frame_main_resource(response)) return FALSE;
        const char *uri = webkit_uri_request_get_uri(webkit_response_policy_decision_get_request(response));
        if (!local(r, uri)) webkit_policy_decision_ignore(decision);
        else if (!webkit_response_policy_decision_is_mime_type_supported(response))
            webkit_policy_decision_download(decision);
        else return FALSE;
        return TRUE;
    }
    if (type != WEBKIT_POLICY_DECISION_TYPE_NAVIGATION_ACTION &&
        type != WEBKIT_POLICY_DECISION_TYPE_NEW_WINDOW_ACTION) return FALSE;
    WebKitNavigationAction *nav = webkit_navigation_policy_decision_get_navigation_action(
        WEBKIT_NAVIGATION_POLICY_DECISION(decision));
    const char *uri = webkit_uri_request_get_uri(webkit_navigation_action_get_request(nav));
    if (local(r, uri) && type == WEBKIT_POLICY_DECISION_TYPE_NAVIGATION_ACTION) return FALSE;
    if (webkit_navigation_action_is_user_gesture(nav)) {
        if (local(r, uri)) webkit_web_view_load_uri(view, uri);
        else if (g_str_has_prefix(uri, "https://") || g_str_has_prefix(uri, "http://"))
            g_app_info_launch_default_for_uri_async(uri, NULL, NULL, NULL, NULL);
    }
    webkit_policy_decision_ignore(decision);
    return TRUE;
}

static gboolean failed(WebKitWebView *view G_GNUC_UNUSED, WebKitLoadEvent event G_GNUC_UNUSED,
                       const char *uri G_GNUC_UNUSED, GError *error, Roam *r)
{
    if (!r->command && !g_error_matches(error, WEBKIT_NETWORK_ERROR, WEBKIT_NETWORK_ERROR_CANCELLED) &&
        !g_error_matches(error, WEBKIT_POLICY_ERROR, WEBKIT_POLICY_ERROR_FRAME_LOAD_INTERRUPTED_BY_POLICY_CHANGE))
        roam_status(r, r->remote ? "Cannot reach the server. Check that it runs and that this computer can connect to it."
                                 : "Cannot reach your local Pi. Reconnect to start the server again.", TRUE);
    return TRUE;
}

static void terminated(WebKitWebView *view G_GNUC_UNUSED,
                       WebKitWebProcessTerminationReason reason G_GNUC_UNUSED, Roam *r)
{
    roam_status(r, "The WebKit process stopped. Reconnect to reload your Pi.", TRUE);
}

static void shortcut(WebKitUserContentManager *manager G_GNUC_UNUSED, JSCValue *value, Roam *r)
{
    if (!jsc_value_is_string(value) || !local(r, webkit_web_view_get_uri(r->view))) return;
    g_autofree char *key = jsc_value_to_string(value);
    if (g_str_equal(key, "q")) g_application_quit(G_APPLICATION(r->app));
    if (g_str_equal(key, "w")) gtk_window_close(r->window);
}

void roam_connect(Roam *r)
{
    WebKitUserContentManager *manager = webkit_web_view_get_user_content_manager(r->view);
    g_autofree char *css = NULL;
    g_autoptr(GError) error = NULL;
    if (g_file_get_contents(r->home_css, &css, NULL, &error)) {
        g_autoptr(WebKitUserStyleSheet) home = webkit_user_style_sheet_new(
            css, WEBKIT_USER_CONTENT_INJECT_TOP_FRAME, WEBKIT_USER_STYLE_LEVEL_AUTHOR, NULL, NULL);
        webkit_user_content_manager_add_style_sheet(manager, home);
    } else {
        g_warning("Cannot load Home layout: %s", error->message);
    }
    // The page gets first refusal on Ctrl+W/Q. Keep this channel out of
    // page scripts and subframes, especially terminal and widget frames.
    const char *world = "PiRoamShortcuts";
    g_signal_connect(manager, "script-message-received::shortcut", G_CALLBACK(shortcut), r);
    webkit_user_content_manager_register_script_message_handler(manager, "shortcut", world);
    g_autoptr(WebKitUserScript) keys = webkit_user_script_new_for_world(
        "addEventListener('keydown', e => {"
        "if (!e.isTrusted || !e.ctrlKey || e.shiftKey || e.altKey || e.metaKey || e.isComposing ||"
        " e.defaultPrevented || e.target.closest?.('input,textarea,select,[contenteditable],[role=textbox],.xterm')) return;"
        "const key = e.key.toLowerCase(); if (key !== 'q' && key !== 'w') return;"
        "e.preventDefault(); window.webkit.messageHandlers.shortcut.postMessage(key); });",
        WEBKIT_USER_CONTENT_INJECT_TOP_FRAME, WEBKIT_USER_SCRIPT_INJECT_AT_DOCUMENT_END, world, NULL, NULL);
    webkit_user_content_manager_add_script(manager, keys);
    g_signal_connect(manager, "script-message-received::piHost", G_CALLBACK(message), r);
    webkit_user_content_manager_register_script_message_handler(manager, "piHost", NULL);
    g_signal_connect(r->view, "decide-policy", G_CALLBACK(policy), r);
    g_signal_connect(r->view, "load-failed", G_CALLBACK(failed), r);
    g_signal_connect(r->view, "web-process-terminated", G_CALLBACK(terminated), r);
    g_signal_connect_swapped(webkit_web_view_get_back_forward_list(r->view),
                             "changed", G_CALLBACK(roam_history), r);
}
