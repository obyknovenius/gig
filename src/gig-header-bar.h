#pragma once

#include "gig-types.h"

G_BEGIN_DECLS

#define GIG_TYPE_HEADER_BAR (gig_header_bar_get_type ())

G_DECLARE_FINAL_TYPE (GigHeaderBar, gig_header_bar, GIG, HEADER_BAR, GtkWidget)

void gig_header_bar_set_tab (GigHeaderBar *self,
                             GigTab *tab);

G_END_DECLS
