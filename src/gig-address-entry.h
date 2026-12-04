#pragma once

#include "gig-types.h"

G_BEGIN_DECLS

#define GIG_TYPE_ADDRESS_ENTRY (gig_address_entry_get_type ())

G_DECLARE_FINAL_TYPE (GigAddressEntry, gig_address_entry, GIG, ADDRESS_ENTRY, GtkWidget)

void gig_address_entry_set_address (GigAddressEntry *self,
                                    const gchar *address);

void gig_address_entry_set_show_search_icon (GigAddressEntry *self,
                                             gboolean show);

void gig_address_entry_set_show_clear_icon (GigAddressEntry *self,
                                            gboolean show);

void gig_address_entry_set_security_level_icon_name (GigAddressEntry *self,
                                                     const gchar *icon_name);

void gig_address_entry_set_show_progress (GigAddressEntry *self,
                                          gboolean show);

void gig_address_entry_set_progress_fraction (GigAddressEntry *self,
                                              gdouble fraction);

PangoAttrList *gig_address_entry_get_attributes (GigAddressEntry *self);

void gig_address_entry_set_attributes (GigAddressEntry *self,
                                       PangoAttrList *attrs);

G_END_DECLS
