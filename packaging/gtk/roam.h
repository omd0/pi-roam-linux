#pragma once

#include <gtk/gtk.h>
#include <webkit/webkit.h>

typedef struct {
    GtkApplication *app;
    GtkWindow *window;
    GtkMenuButton *menu;
    GtkWidget *back, *forward, *home, *cover, *spinner, *message, *link, *retry;
    WebKitWebView *view;
    const char *profile_flag, *profile, *port, *launcher, *home_css;
    char *origin, *owner_link, *trust_file;
    GTlsCertificate *certificate;
    GTlsCertificateFlags certificate_errors;
    GSubprocess *command;
    guint command_timer, page_timer, tray_watch;
    guint64 sequence;
    gboolean remote, checking, refused, stopping, signing_in, ready;
} Roam;

void roam_open(Roam *roam);
void roam_stop(Roam *roam);
void roam_status(Roam *roam, const char *message, gboolean retry);
void roam_ask(Roam *roam, const char *message, const char *label, const char *action, gboolean link);
void roam_reveal(Roam *roam);
void roam_load(Roam *roam, const char *uri);
void roam_connect(Roam *roam);
void roam_navigate(Roam *roam, const char *action);
void roam_history(Roam *roam);
void roam_tray(Roam *roam);
void roam_remote_open(Roam *roam);
void roam_remote_sign_in(Roam *roam);
void roam_remote_signed_out(Roam *roam);
void roam_remote_trust(Roam *roam);
