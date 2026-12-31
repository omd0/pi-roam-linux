#include "../packaging/gtk/address.h"

static void origin(void)
{
    static const char *const cases[][2] = {
        {"https://192.168.1.20:8443", "https://192.168.1.20:8443/"},
        {"https://Pi.Example.com/", "https://pi.example.com/"},
        {"https://pi.example.com:443", "https://pi.example.com/"},
        {"https://[fd00::1]:8443/", "https://[fd00::1]:8443/"},
        {"https://[FD00:0:0:0:0:0:0:1]:8443", "https://[fd00::1]:8443/"},
        // Cleartext, credentials and anything past the address are refused.
        {"http://192.168.1.20:8443", NULL}, {"192.168.1.20:8443", NULL},
        {"https://me@pi.example.com", NULL}, {"https://pi.example.com/app", NULL},
        {"https://pi.example.com/?a=b", NULL}, {"https://pi.example.com/#token", NULL},
        {"https://[::ffff:192.168.1.20]", NULL}, {"https://[fe80::1%25eth0]", NULL},
        {"https://", NULL}, {"https://pi.example.com:99999", NULL}, {"", NULL}, {NULL, NULL},
    };
    for (guint i = 0; i < G_N_ELEMENTS(cases); i++) {
        g_autofree char *actual = roam_address_origin(cases[i][0]);
        g_assert_cmpstr(actual, ==, cases[i][1]);
    }
}

static void link(void)
{
    const char *pi = "https://192.168.1.20:8443/";
    g_assert_true(roam_address_is_link(pi, "https://192.168.1.20:8443/_pi-roam/sign-in/owner/#aB3_-x"));
    g_assert_true(roam_address_is_link(pi, "https://192.168.1.20:8443/_pi-roam/sign-in/link/#aB3_-x"));
    // The same address in another spelling is still the same server.
    const char *named = "https://pi.example.com/", *six = "https://[fd00::1]:8443/";
    g_assert_true(roam_address_is_link(named, "https://Pi.example.com:443/_pi-roam/sign-in/owner/#aB3"));
    g_assert_true(roam_address_is_link(six, "https://[fd00:0::1]:8443/_pi-roam/sign-in/link/#aB3"));
    g_assert_false(roam_address_is_link(named, "https://pi.example.com:8443/_pi-roam/sign-in/owner/#aB3"));
    g_assert_false(roam_address_is_link(named, "https://me@pi.example.com/_pi-roam/sign-in/owner/#aB3"));
    g_assert_false(roam_address_is_link(named, "https://evil.test/https://pi.example.com/_pi-roam/sign-in/owner/#aB3"));
    static const char *const refused[] = {
        "https://192.168.1.21:8443/_pi-roam/sign-in/owner/#aB3", "http://192.168.1.20:8443/_pi-roam/sign-in/owner/#aB3",
        "https://192.168.1.20:8443.evil.test/_pi-roam/sign-in/owner/#aB3",
        "https://192.168.1.20:8443/_pi-roam/sign-in/owner/", "https://192.168.1.20:8443/_pi-roam/sign-in/owner/#",
        "https://192.168.1.20:8443/_pi-roam/sign-in/other/#aB3", "https://192.168.1.20:8443/#aB3",
        "https://192.168.1.20:8443/_pi-roam/sign-in/owner/#aB3?x", "https://192.168.1.20:8443/_pi-roam/sign-in/owner/#aB3\n",
        "", NULL,
    };
    for (guint i = 0; i < G_N_ELEMENTS(refused); i++)
        g_assert_false(roam_address_is_link(pi, refused[i]));
}

int main(int argc, char **argv)
{
    g_test_init(&argc, &argv, NULL);
    g_test_add_func("/address/origin", origin);
    g_test_add_func("/address/link", link);
    return g_test_run();
}
