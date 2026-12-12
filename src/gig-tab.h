#pragma once

#include "gig-types.h"

G_BEGIN_DECLS

#define GIG_TYPE_TAB (gig_tab_get_type ())

G_DECLARE_FINAL_TYPE (GigTab, gig_tab, GIG, TAB, GtkWidget)

GigTab *gig_tab_new (void);

GigTab *gig_tab_new_for_uri (const gchar *uri);

GigTab *gig_tab_new_with_web_view (GigWebView *web_view);

GigTab *gig_tab_duplicate (GigTab *self);

GigWebView *gig_tab_get_web_view (GigTab *self);

const gchar *gig_tab_get_display_uri (GigTab *self);

const gchar *gig_tab_get_title (GigTab *self);

GdkTexture *gig_tab_get_icon (GigTab *self);

GigSecurityLevel gig_tab_get_security_level (GigTab *self);

gboolean gig_tab_is_empty (GigTab *self);

gboolean gig_tab_is_loading (GigTab *self);

gdouble gig_tab_get_load_progress (GigTab *self);

gboolean gig_tab_can_reload (GigTab *self);

gboolean gig_tab_can_go_back (GigTab *self);

gboolean gig_tab_can_go_forward (GigTab *self);

void gig_tab_load_uri (GigTab *self, const gchar *uri);

void gig_tab_reload (GigTab *self);

void gig_tab_stop_loading (GigTab *self);

void gig_tab_go_back (GigTab *self);

void gig_tab_go_forward (GigTab *self);

void gig_tab_reveal_find_bar (GigTab *self);

void gig_tab_dismiss_find_bar (GigTab *self);

G_END_DECLS
