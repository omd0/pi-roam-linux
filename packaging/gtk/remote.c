#include "roam.h"
#include "address.h"

// A Pi on another machine. This app never starts or stops it: the page keeps its
// own sign-in, and the person brings the one-time link for the first.

// The link page says a refusal only on itself, in words. Leaving it asks the page anew, and
// lets the next link load: another fragment on the same page would not.
static gboolean link_timeout(gpointer data)
{
    Roam *r = data;
    r->page_timer = 0;
    r->signing_in = FALSE;
    r->refused = TRUE;
    roam_load(r, r->origin);
    return G_SOURCE_REMOVE;
}

void roam_remote_sign_in(Roam *r)
{
    g_autofree char *link = g_strstrip(g_strdup(gtk_editable_get_text(GTK_EDITABLE(r->link))));
    gtk_editable_set_text(GTK_EDITABLE(r->link), "");
    if (!roam_address_is_link(r->origin, link)) {
        g_autofree char *message = g_strdup_printf("That is not a sign-in link for %s", r->origin);
        roam_ask(r, message, "Sign In", "app.sign-in", TRUE);
        return;
    }
    r->signing_in = TRUE;
    roam_status(r, "Signing in…", FALSE);
    webkit_web_view_load_uri(r->view, link);
    r->page_timer = g_timeout_add_seconds(10, link_timeout, r);
}

void roam_remote_signed_out(Roam *r)
{
    const char *message = r->refused
        ? "The link was not accepted. Links work once and expire; paste a new one."
        : "Paste a sign-in link. On the server, pi-roam login --link makes one.";
    r->refused = r->signing_in = FALSE;
    roam_ask(r, message, "Sign In", "app.sign-in", TRUE);
}

static char *fingerprint(GTlsCertificate *certificate)
{
    g_autoptr(GByteArray) der = NULL;
    g_object_get(certificate, "certificate", &der, NULL);
    return der ? g_compute_checksum_for_data(G_CHECKSUM_SHA256, der->data, der->len) : NULL;
}

static gboolean trusted(Roam *r, GTlsCertificate *certificate)
{
    g_autofree char *seen = fingerprint(certificate), *kept = NULL;
    return seen && g_file_get_contents(r->trust_file, &kept, NULL, NULL) && g_str_equal(kept, seen);
}

// Only a certificate no authority signed may be trusted by hand, and only that one:
// expired, revoked or issued for another address stays refused.
static gboolean accept(GTlsConnection *connection G_GNUC_UNUSED, GTlsCertificate *certificate,
                       GTlsCertificateFlags errors, Roam *r)
{
    g_set_object(&r->certificate, certificate);
    r->certificate_errors = errors;
    return errors == G_TLS_CERTIFICATE_UNKNOWN_CA && trusted(r, certificate);
}

static void handshake(GSocketClient *client G_GNUC_UNUSED, GSocketClientEvent event,
                      GSocketConnectable *server G_GNUC_UNUSED, GIOStream *connection, Roam *r)
{
    if (event != G_SOCKET_CLIENT_TLS_HANDSHAKING) return;
    // A name can have several addresses, tried in turn. A certificate refused at one
    // must not be allowed because another then succeeded.
    g_clear_object(&r->certificate);
    g_signal_connect(connection, "accept-certificate", G_CALLBACK(accept), r);
}

static void ask_trust(Roam *r)
{
    g_autofree char *seen = fingerprint(r->certificate);
    if (r->certificate_errors != G_TLS_CERTIFICATE_UNKNOWN_CA || !seen) {
        roam_status(r, "The server's certificate is not valid for this address, so the connection was refused.", TRUE);
        return;
    }
    g_autoptr(GString) shown = g_string_new(NULL);
    for (guint i = 0; seen[i]; i += 2)
        g_string_append_printf(shown, "%s%c%c", i == 0 ? "" : i == 32 ? "\n" : ":",
                               g_ascii_toupper(seen[i]), g_ascii_toupper(seen[i + 1]));
    g_autofree char *message = g_strdup_printf("%s\n\nSHA-256\n%s\n\nTrust it only if the server shows the same.",
        g_file_test(r->trust_file, G_FILE_TEST_EXISTS)
            ? "The server's certificate CHANGED since you trusted it. Someone may be intercepting the connection."
            : "This server made its own certificate, so its identity can't be checked for you.", shown->str);
    roam_ask(r, message, "Trust Certificate", "app.trust", FALSE);
}

static void checked(GObject *source, GAsyncResult *result, gpointer data)
{
    Roam *r = data;
    r->checking = FALSE;
    g_autoptr(GSocketConnection) connection =
        g_socket_client_connect_to_uri_finish(G_SOCKET_CLIENT(source), result, NULL);
    if (!connection) {
        if (r->certificate) ask_trust(r);
        else roam_status(r, "Cannot reach the server. Check that it runs and that this computer can connect to it.", TRUE);
        return;
    }
    if (r->certificate) {
        g_autoptr(GUri) uri = g_uri_parse(r->origin, G_URI_FLAGS_NONE, NULL);
        webkit_network_session_allow_tls_certificate_for_host(
            webkit_web_view_get_network_session(r->view), r->certificate, g_uri_get_host(uri));
    }
    roam_load(r, r->origin);
}

// Checks the certificate on a connection of its own first. Pi Roam's service worker can
// answer for the page, which would then show a sign-in form without asking the server.
void roam_remote_open(Roam *r)
{
    if (r->checking) return;
    r->checking = TRUE;
    r->refused = r->signing_in = FALSE;
    g_clear_object(&r->certificate);
    g_autofree char *message = g_strdup_printf("Connecting to %s…", r->origin);
    roam_status(r, message, FALSE);
    g_autoptr(GSocketClient) client = g_socket_client_new();
    g_socket_client_set_tls(client, TRUE);
    g_socket_client_set_timeout(client, 15);
    g_signal_connect(client, "event", G_CALLBACK(handshake), r);
    g_socket_client_connect_to_uri_async(client, r->origin, 443, NULL, checked, r);
}

void roam_remote_trust(Roam *r)
{
    if (r->checking || !r->certificate || r->certificate_errors != G_TLS_CERTIFICATE_UNKNOWN_CA) return;
    g_autofree char *seen = fingerprint(r->certificate);
    g_autoptr(GError) error = NULL;
    if (!seen || !g_file_set_contents_full(r->trust_file, seen, -1, G_FILE_SET_CONTENTS_CONSISTENT, 0600, &error)) {
        roam_status(r, "The certificate could not be remembered. Check the app's data folder.", TRUE);
        return;
    }
    roam_remote_open(r);
}
