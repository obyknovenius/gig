#pragma once

#include "gig-types.h"

G_BEGIN_DECLS

#define GIG_TYPE_ADDRESS_COMPLETION_ROW (gig_address_completion_row_get_type ())

G_DECLARE_FINAL_TYPE (GigAddressCompletionRow, gig_address_completion_row, GIG, ADDRESS_COMPLETION_ROW, GtkWidget)

const gchar *gig_address_completion_row_get_title (GigAddressCompletionRow *self);

void gig_address_completion_row_set_title (GigAddressCompletionRow *self,
                                           const gchar *title);

const gchar *gig_address_completion_row_get_uri (GigAddressCompletionRow *self);

void gig_address_completion_row_set_uri (GigAddressCompletionRow *self,
                                         const gchar *uri);

G_END_DECLS
