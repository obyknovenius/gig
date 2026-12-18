#pragma once

#include "gig-types.h"

G_BEGIN_DECLS

#define GIG_TYPE_HISTORY_PAGE (gig_history_page_get_type ())

G_DECLARE_FINAL_TYPE (GigHistoryPage, gig_history_page, GIG, HISTORY_PAGE, GObject)

GigHistoryPage *gig_history_page_new (const gchar *uri,
                                      const gchar *title);

const gchar *gig_history_page_get_uri (GigHistoryPage *self);

const gchar *gig_history_page_get_title (GigHistoryPage *self);

G_END_DECLS
