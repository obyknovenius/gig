#pragma once

#include <glib.h>

G_BEGIN_DECLS

gchar *gig_uri_from_text (const gchar *text);

gchar *gig_uri_get_base_domain (const gchar *uri,
                                guint *start_index,
                                guint *end_index);

G_END_DECLS
