#pragma once

#include <webkit/webkit.h>

#include "gig-types.h"

G_BEGIN_DECLS

#define GIG_TYPE_WEB_VIEW (gig_web_view_get_type ())

G_DECLARE_FINAL_TYPE (GigWebView, gig_web_view, GIG, WEB_VIEW, WebKitWebView)

WebKitSettings *gig_web_view_get_default_settings (void);

GigWebView *gig_web_view_new (void);

GigWebView *gig_web_view_new_for_navigation_action (WebKitNavigationAction *navigation_action,
                                                    WebKitWebView *related_view);

GigWebView *gig_web_view_duplicate (GigWebView *web_view);

const gchar *gig_web_view_get_display_uri (GigWebView *web_view);

GigSecurityLevel gig_web_view_get_security_level (GigWebView *web_view);

G_END_DECLS
