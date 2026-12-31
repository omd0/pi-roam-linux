#include "address.h"

// The page's origin with its slash, as WebKit spells it; NULL unless url is only an https address.
char *roam_address_origin(const char *url)
{
    g_autoptr(GUri) uri = url ? g_uri_parse(url, G_URI_FLAGS_HAS_PASSWORD, NULL) : NULL;
    if (!uri || !g_str_equal(g_uri_get_scheme(uri), "https") || g_uri_get_userinfo(uri) ||
        g_uri_get_query(uri) || g_uri_get_fragment(uri)) return NULL;
    const char *host = g_uri_get_host(uri), *path = g_uri_get_path(uri);
    if (!host || !*host || (*path && !g_str_equal(path, "/"))) return NULL;
    int port = g_uri_get_port(uri);
    g_autofree char *lower = g_ascii_strdown(host, -1);
    return g_uri_join(G_URI_FLAGS_NONE, "https", NULL, lower, port == 443 ? -1 : port, "/", NULL, NULL);
}

// A one-time link this server made: for its owner, or to sign in one more device.
gboolean roam_address_is_link(const char *origin, const char *link)
{
    if (!origin || !link || !g_str_has_prefix(link, origin)) return FALSE;
    return g_regex_match_simple("^_pi-roam/sign-in/(owner|link)/#[A-Za-z0-9_-]+$",
                                link + strlen(origin), G_REGEX_DOLLAR_ENDONLY, 0);
}
