#include "address.h"
#include <gio/gio.h>

// The page's origin with its slash, as WebKit spells it; NULL unless url is only an https address.
char *roam_address_origin(const char *url)
{
    g_autoptr(GUri) uri = url ? g_uri_parse(url, G_URI_FLAGS_HAS_PASSWORD, NULL) : NULL;
    if (!uri || !g_str_equal(g_uri_get_scheme(uri), "https") || g_uri_get_userinfo(uri) ||
        g_uri_get_query(uri) || g_uri_get_fragment(uri)) return NULL;
    const char *host = g_uri_get_host(uri), *path = g_uri_get_path(uri);
    if (!host || !*host || (*path && !g_str_equal(path, "/"))) return NULL;
    int port = g_uri_get_port(uri);
    g_autofree char *lower = NULL;
    if (strchr(host, ':')) {
        // One IPv6 address has many spellings. WebKit has no zones, and writes an embedded
        // IPv4 address in hex where GLib uses dots: neither would match, so refuse them here.
        g_autoptr(GInetAddress) address = g_inet_address_new_from_string(host);
        lower = address ? g_inet_address_to_string(address) : NULL;
        if (!lower || strpbrk(lower, ".%")) return NULL;
    } else {
        lower = g_ascii_strdown(host, -1);
    }
    return g_uri_join(G_URI_FLAGS_NONE, "https", NULL, lower, port == 443 ? -1 : port, "/", NULL, NULL);
}

// A one-time link this server made: for its owner, or to sign in one more device.
gboolean roam_address_is_link(const char *origin, const char *link)
{
    const char *path = origin && link ? strstr(link, "/_pi-roam/") : NULL;
    if (!path) return FALSE;
    g_autofree char *address = g_strndup(link, path - link), *own = roam_address_origin(address);
    return g_strcmp0(own, origin) == 0 &&
        g_regex_match_simple("^/_pi-roam/sign-in/(owner|link)/#[A-Za-z0-9_-]+$", path, G_REGEX_DOLLAR_ENDONLY, 0);
}
