#pragma once

#include <gtk/gtk.h>
#include <webkit/webkit.h>

typedef struct {
    GtkApplication *app;
    GtkWindow *window;
    GtkMenuButton *menu;
    GtkWidget *back, *forward, *home, *cover, *spinner, *message, *retry;
    WebKitWebView *view;
    const char *profile_flag, *profile, *port, *launcher, *home_css;
    char *origin, *owner_link;
    GSubprocess *command;
    guint command_timer, page_timer, tray_watch;
    guint64 sequence;
    gboolean stopping, signing_in, ready;
} Roam;

void roam_open(Roam *roam);
void roam_stop(Roam *roam);
void roam_status(Roam *roam, const char *message, gboolean retry);
void roam_reveal(Roam *roam);
void roam_connect(Roam *roam);
void roam_navigate(Roam *roam, const char *action);
void roam_history(Roam *roam);
void roam_tray(Roam *roam);
