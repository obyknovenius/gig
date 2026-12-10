#pragma once

#include "gig-types.h"

G_BEGIN_DECLS

#define GIG_TYPE_ADDRESS_COMPLETION (gig_address_completion_get_type ())

G_DECLARE_FINAL_TYPE (GigAddressCompletion, gig_address_completion, GIG, ADDRESS_COMPLETION, GtkPopover)

void gig_address_completion_complete (GigAddressCompletion *self,
                                      const gchar *text);

G_END_DECLS
