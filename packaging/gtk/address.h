#pragma once

#include <glib.h>

char *roam_address_origin(const char *url);
gboolean roam_address_is_link(const char *origin, const char *link);
