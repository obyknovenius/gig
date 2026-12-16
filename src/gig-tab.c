#include "config.h"

#include "gig-tab.h"

#include "gig-enums.h"
#include "gig-find-bar.h"
#include "gig-floating-bar.h"
#include "gig-web-view.h"
#include "gig-webkit-context-menu-utils.h"

struct _GigTab
{
  GtkWidget parent_instance;

  AdwToolbarView *toolbar_view;
  GtkStack *stack;
  AdwStatusPage *new_tab_page;
  GigWebView *web_view;
  GigFloatingBar *floating_bar;
  GigFindBar *find_bar;

  gboolean is_empty;
  GigSecurityLevel security_level;

  GSimpleActionGroup *action_group;
};

G_DEFINE_FINAL_TYPE (GigTab, gig_tab, GTK_TYPE_WIDGET)

enum
{
  PROP_0,
  PROP_WEB_VIEW,
  PROP_DISPLAY_URI,
  PROP_TITLE,
  PROP_ICON,
  PROP_SECURITY_LEVEL,
  PROP_IS_EMPTY,
  PROP_IS_LOADING,
  PROP_LOAD_PROGRESS,
  PROP_CAN_RELOAD,
  PROP_CAN_GO_BACK,
  PROP_CAN_GO_FORWARD,
  N_PROPS
};

enum
{
  OPEN_URI,
  OPEN_TAB,
  USER_NAVIGATION,
  CLOSE,
  N_SIGNALS
};

static GParamSpec *properties[N_PROPS];
static guint signals[N_SIGNALS];

static void gig_tab_open_uri_in_new_tab_action (GSimpleAction *action,
                                                GVariant *parameter,
                                                gpointer user_data);

static void gig_tab_open_uri_in_new_window_action (GSimpleAction *action,
                                                   GVariant *parameter,
                                                   gpointer user_data);

static const GActionEntry actions[] = {
  { "open-uri-in-new-tab", gig_tab_open_uri_in_new_tab_action, "s" },
  { "open-uri-in-new-window", gig_tab_open_uri_in_new_window_action, "s" }
};

static GigTab *
gig_tab_new_with_web_view (GigWebView *web_view)
{
  g_return_val_if_fail (GIG_IS_WEB_VIEW (web_view), NULL);

  return g_object_new (GIG_TYPE_TAB,
                       "web-view", web_view,
                       NULL);
}

static void
gig_tab_set_web_view (GigTab *self,
                      GigWebView *web_view)
{
  WebKitFindController *find_controller;

  g_assert (GIG_IS_TAB (self));
  g_assert (WEBKIT_IS_WEB_VIEW (web_view));

  if (!g_set_object (&self->web_view, web_view))
    return;

  find_controller = webkit_web_view_get_find_controller (WEBKIT_WEB_VIEW (web_view));
  self->find_bar = gig_find_bar_new (find_controller);
}

static void
gig_tab_set_is_empty (GigTab *self,
                      gboolean is_empty)
{
  g_assert (GIG_IS_TAB (self));

  if (self->is_empty == is_empty)
    return;

  self->is_empty = is_empty;

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_IS_EMPTY]);
  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_CAN_RELOAD]);
}

static void
gig_tab_set_security_level (GigTab *self,
                            GigSecurityLevel security_level)
{
  g_assert (GIG_IS_TAB (self));

  if (self->security_level == security_level)
    return;

  self->security_level = security_level;

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_SECURITY_LEVEL]);
}

static void
gig_tab_notify_web_view_uri_cb (GigTab *self,
                                GParamSpec *pspec,
                                GigWebView *web_view)
{
  g_assert (GIG_IS_TAB (self));

  gtk_stack_set_visible_child (self->stack, GTK_WIDGET (self->web_view));

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_TITLE]);
}

static void
gig_tab_notify_web_view_display_uri_cb (GigTab *self,
                                        GParamSpec *pspec,
                                        GigWebView *web_view)
{
  g_assert (GIG_IS_TAB (self));

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_DISPLAY_URI]);
}

static void
gig_tab_notify_web_view_title_cb (GigTab *self,
                                  GParamSpec *pspec,
                                  GigWebView *web_view)
{
  g_assert (GIG_IS_TAB (self));

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_TITLE]);
}

static void
gig_tab_notify_web_view_favicon_cb (GigTab *self,
                                    GParamSpec *pspec,
                                    GigWebView *web_view)
{
  g_assert (GIG_IS_TAB (self));

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_ICON]);
}

static void
gig_tab_notify_web_view_is_loading_cb (GigTab *self,
                                       GParamSpec *pspec,
                                       GigWebView *web_view)
{
  g_assert (GIG_IS_TAB (self));

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_IS_LOADING]);
  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_CAN_RELOAD]);
}

static void
gig_tab_notify_web_view_estimated_load_progress_cb (GigTab *self,
                                                    GParamSpec *pspec,
                                                    GigWebView *web_view)
{
  g_assert (GIG_IS_TAB (self));

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_LOAD_PROGRESS]);
}

static gboolean
gig_tab_web_view_enter_fullscreen_cb (GigTab *self,
                                      GigWebView *web_view)
{
  g_assert (GIG_IS_TAB (self));

  gtk_widget_set_visible (GTK_WIDGET (self->find_bar), FALSE);

  return FALSE;
}

static gboolean
gig_tab_web_view_leave_fullscreen_cb (GigTab *self,
                                      GigWebView *web_view)
{
  g_assert (GIG_IS_TAB (self));

  gtk_widget_set_visible (GTK_WIDGET (self->find_bar), TRUE);

  return FALSE;
}

static gboolean
gig_tab_web_view_decide_policy_cb (GigTab *self,
                                   WebKitPolicyDecision *decision,
                                   WebKitPolicyDecisionType decision_type,
                                   GigWebView *web_view)
{
  WebKitNavigationAction *navigation_action;

  g_assert (GIG_IS_TAB (self));

  if (decision_type != WEBKIT_POLICY_DECISION_TYPE_NAVIGATION_ACTION)
    return FALSE;

  navigation_action =
      webkit_navigation_policy_decision_get_navigation_action (WEBKIT_NAVIGATION_POLICY_DECISION (decision));

  if (!webkit_navigation_action_is_user_gesture (navigation_action))
    return FALSE;

  g_signal_emit (self, signals[USER_NAVIGATION], 0);

  return FALSE;
}

static void
gig_tab_web_view_load_changed_cb (GigTab *self,
                                  WebKitLoadEvent load_event,
                                  WebKitWebView *web_view)
{
  g_assert (GIG_IS_TAB (self));
  g_assert (WEBKIT_IS_WEB_VIEW (web_view));

  switch (load_event)
    {
    case WEBKIT_LOAD_COMMITTED:
      {
        GTlsCertificate *certificate = NULL;
        GTlsCertificateFlags tls_errors = 0;

        gig_tab_set_is_empty (self, FALSE);

        if (webkit_web_view_get_tls_info (web_view, &certificate, &tls_errors) && tls_errors == 0)
          gig_tab_set_security_level (self, GIG_SECURITY_LEVEL_SECURE);
        else
          gig_tab_set_security_level (self, GIG_SECURITY_LEVEL_INSECURE);
        break;
      }

    default:
      break;
    }
}

static void
gig_tab_web_view_mouse_target_changed_cb (GigTab *self,
                                          WebKitHitTestResult *hit_test_result,
                                          guint modifiers,
                                          GigWebView *web_view)
{
  g_assert (GIG_IS_TAB (self));

  gig_floating_bar_set_text (self->floating_bar,
                             webkit_hit_test_result_get_link_uri (hit_test_result));
}

static gboolean
gig_tab_web_view_context_menu_cb (GigTab *self,
                                  WebKitContextMenu *menu,
                                  WebKitHitTestResult *hit_test_result,
                                  WebKitWebView *web_view)
{
  GAction *action;

  g_assert (GIG_IS_TAB (self));
  g_assert (WEBKIT_IS_WEB_VIEW (web_view));

  if (webkit_hit_test_result_context_is_link (hit_test_result))
    {
      const char *link_uri = webkit_hit_test_result_get_link_uri (hit_test_result);

      gig_webkit_context_menu_remove_stock_action (menu,
                                                   WEBKIT_CONTEXT_MENU_ACTION_OPEN_LINK);

      gig_webkit_context_menu_remove_stock_action (menu,
                                                   WEBKIT_CONTEXT_MENU_ACTION_OPEN_LINK_IN_NEW_WINDOW);

      gig_webkit_context_menu_rename_stock_action (menu,
                                                   WEBKIT_CONTEXT_MENU_ACTION_COPY_LINK_TO_CLIPBOARD,
                                                   "Copy Link Address");

      action = g_action_map_lookup_action (G_ACTION_MAP (self->action_group), "open-uri-in-new-window");
      gig_webkit_context_menu_prepend_action (menu,
                                              action,
                                              "Open Link in New Window",
                                              g_variant_new_string (link_uri));

      action = g_action_map_lookup_action (G_ACTION_MAP (self->action_group), "open-uri-in-new-tab");
      gig_webkit_context_menu_prepend_action (menu,
                                              action,
                                              "Open Link in New Tab",
                                              g_variant_new_string (link_uri));
    }

  if (webkit_hit_test_result_context_is_image (hit_test_result))
    {
      const char *image_uri = webkit_hit_test_result_get_image_uri (hit_test_result);

      action = g_action_map_lookup_action (G_ACTION_MAP (self->action_group), "open-uri-in-new-tab");
      gig_webkit_context_menu_replace_stock_action (menu,
                                                    WEBKIT_CONTEXT_MENU_ACTION_OPEN_IMAGE_IN_NEW_WINDOW,
                                                    action,
                                                    "Open Image in New Tab",
                                                    g_variant_new_string (image_uri));
    }

  return FALSE;
}

static void
gig_tab_web_view_close_cb (GigTab *self,
                           GigWebView *web_view)
{
  g_assert (GIG_IS_TAB (self));
  g_assert (GIG_IS_WEB_VIEW (web_view));

  g_signal_emit (self, signals[CLOSE], 0);
}

static void
gig_tab_web_view_ready_to_show_cb (GigTab *self,
                                   GigWebView *web_view)
{
  GigTab *new_tab;

  g_assert (GIG_IS_TAB (self));
  g_assert (GIG_IS_WEB_VIEW (web_view));

  g_signal_handlers_disconnect_by_func (web_view,
                                        gig_tab_web_view_ready_to_show_cb,
                                        self);

  new_tab = g_object_ref_sink (gig_tab_new_with_web_view (web_view));

  g_signal_emit (self, signals[OPEN_TAB], 0, new_tab);

  g_object_unref (new_tab);
}

static WebKitWebView *
gig_tab_web_view_create_cb (GigTab *self,
                            WebKitNavigationAction *navigation_action,
                            WebKitWebView *web_view)
{
  GigWebView *new_web_view;

  g_assert (GIG_IS_TAB (self));

  new_web_view = gig_web_view_new_for_navigation_action (navigation_action, web_view);

  g_signal_connect_object (new_web_view,
                           "ready-to-show",
                           G_CALLBACK (gig_tab_web_view_ready_to_show_cb),
                           self,
                           G_CONNECT_SWAPPED);

  return WEBKIT_WEB_VIEW (new_web_view);
}

static void
gig_tab_back_forward_list_changed_cb (GigTab *self,
                                      WebKitBackForwardListItem *item_added,
                                      gpointer items_removed,
                                      WebKitBackForwardList *back_forward_list)
{
  g_assert (GIG_IS_TAB (self));
  g_assert (WEBKIT_IS_BACK_FORWARD_LIST (back_forward_list));

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_CAN_GO_BACK]);
  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_CAN_GO_FORWARD]);
}

static void
gig_tab_open_uri_in_new_tab_action (GSimpleAction *action,
                                    GVariant *parameter,
                                    gpointer user_data)
{
  GigTab *self = user_data;

  g_assert (GIG_IS_TAB (self));

  g_signal_emit (self, signals[OPEN_URI], 0,
                 g_variant_get_string (parameter, NULL),
                 GIG_OPEN_DISPOSITION_NEW_BACKGROUND_TAB);
}

static void
gig_tab_open_uri_in_new_window_action (GSimpleAction *action,
                                       GVariant *parameter,
                                       gpointer user_data)
{
  GigTab *self = user_data;

  g_assert (GIG_IS_TAB (self));

  g_signal_emit (self, signals[OPEN_URI], 0,
                 g_variant_get_string (parameter, NULL),
                 GIG_OPEN_DISPOSITION_NEW_WINDOW);
}

static void
gig_tab_constructed (GObject *object)
{
  GigTab *self = (GigTab *) object;
  WebKitBackForwardList *back_forward_list;

  g_assert (GIG_IS_TAB (self));

  G_OBJECT_CLASS (gig_tab_parent_class)->constructed (object);

  g_assert (GIG_IS_WEB_VIEW (self->web_view));
  g_assert (GIG_IS_FIND_BAR (self->find_bar));

  adw_status_page_set_icon_name (self->new_tab_page,
                                 APP_ID "-symbolic");

  adw_toolbar_view_add_bottom_bar (self->toolbar_view,
                                   GTK_WIDGET (self->find_bar));

  gtk_stack_add_child (self->stack, GTK_WIDGET (self->web_view));

  if (gig_web_view_get_display_uri (self->web_view))
    gtk_stack_set_visible_child (self->stack, GTK_WIDGET (self->web_view));

  g_signal_connect_object (self->web_view,
                           "notify::uri",
                           G_CALLBACK (gig_tab_notify_web_view_uri_cb),
                           self,
                           G_CONNECT_SWAPPED);

  g_signal_connect_object (self->web_view,
                           "notify::display-uri",
                           G_CALLBACK (gig_tab_notify_web_view_display_uri_cb),
                           self,
                           G_CONNECT_SWAPPED);

  g_signal_connect_object (self->web_view,
                           "notify::title",
                           G_CALLBACK (gig_tab_notify_web_view_title_cb),
                           self,
                           G_CONNECT_SWAPPED);

  g_signal_connect_object (self->web_view,
                           "notify::favicon",
                           G_CALLBACK (gig_tab_notify_web_view_favicon_cb),
                           self,
                           G_CONNECT_SWAPPED);

  g_signal_connect_object (self->web_view,
                           "notify::is-loading",
                           G_CALLBACK (gig_tab_notify_web_view_is_loading_cb),
                           self,
                           G_CONNECT_SWAPPED);

  g_signal_connect_object (self->web_view,
                           "notify::estimated-load-progress",
                           G_CALLBACK (gig_tab_notify_web_view_estimated_load_progress_cb),
                           self,
                           G_CONNECT_SWAPPED);

  g_signal_connect_object (self->web_view,
                           "enter-fullscreen",
                           G_CALLBACK (gig_tab_web_view_enter_fullscreen_cb),
                           self,
                           G_CONNECT_SWAPPED);

  g_signal_connect_object (self->web_view,
                           "leave-fullscreen",
                           G_CALLBACK (gig_tab_web_view_leave_fullscreen_cb),
                           self,
                           G_CONNECT_SWAPPED);

  g_signal_connect_object (self->web_view,
                           "decide-policy",
                           G_CALLBACK (gig_tab_web_view_decide_policy_cb),
                           self,
                           G_CONNECT_SWAPPED);

  g_signal_connect_object (self->web_view,
                           "load-changed",
                           G_CALLBACK (gig_tab_web_view_load_changed_cb),
                           self,
                           G_CONNECT_SWAPPED);

  g_signal_connect_object (self->web_view,
                           "mouse-target-changed",
                           G_CALLBACK (gig_tab_web_view_mouse_target_changed_cb),
                           self,
                           G_CONNECT_SWAPPED);

  g_signal_connect_object (self->web_view,
                           "context-menu",
                           G_CALLBACK (gig_tab_web_view_context_menu_cb),
                           self,
                           G_CONNECT_SWAPPED);

  g_signal_connect_object (self->web_view,
                           "close",
                           G_CALLBACK (gig_tab_web_view_close_cb),
                           self,
                           G_CONNECT_SWAPPED);

  g_signal_connect_object (self->web_view,
                           "create",
                           G_CALLBACK (gig_tab_web_view_create_cb),
                           self,
                           G_CONNECT_SWAPPED);

  back_forward_list = webkit_web_view_get_back_forward_list (WEBKIT_WEB_VIEW (self->web_view));

  g_signal_connect_object (back_forward_list,
                           "changed",
                           G_CALLBACK (gig_tab_back_forward_list_changed_cb),
                           self,
                           G_CONNECT_SWAPPED);
}

static void
gig_tab_dispose (GObject *object)
{
  GigTab *self = (GigTab *) object;

  g_assert (GIG_IS_TAB (self));

  if (self->web_view)
    {
      g_signal_handlers_disconnect_by_data (self->web_view, self);
      adw_toolbar_view_remove (self->toolbar_view, GTK_WIDGET (self->find_bar));
    }

  gtk_widget_dispose_template (GTK_WIDGET (self), GIG_TYPE_TAB);

  g_clear_object (&self->web_view);
  self->find_bar = NULL;

  G_OBJECT_CLASS (gig_tab_parent_class)->dispose (object);
}

static void
gig_tab_set_property (GObject *object,
                      guint prop_id,
                      const GValue *value,
                      GParamSpec *pspec)
{
  GigTab *self = (GigTab *) object;

  g_assert (GIG_IS_TAB (self));

  switch (prop_id)
    {
    case PROP_WEB_VIEW:
      gig_tab_set_web_view (self, g_value_get_object (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
    }
}

static void
gig_tab_get_property (GObject *object,
                      guint prop_id,
                      GValue *value,
                      GParamSpec *pspec)
{
  GigTab *self = (GigTab *) object;

  g_assert (GIG_IS_TAB (self));

  switch (prop_id)
    {
    case PROP_DISPLAY_URI:
      g_value_set_string (value, gig_tab_get_display_uri (self));
      break;

    case PROP_TITLE:
      g_value_set_string (value, gig_tab_get_title (self));
      break;

    case PROP_ICON:
      g_value_set_object (value, gig_tab_get_icon (self));
      break;

    case PROP_SECURITY_LEVEL:
      g_value_set_enum (value, gig_tab_get_security_level (self));
      break;

    case PROP_IS_EMPTY:
      g_value_set_boolean (value, gig_tab_is_empty (self));
      break;

    case PROP_IS_LOADING:
      g_value_set_boolean (value, gig_tab_is_loading (self));
      break;

    case PROP_LOAD_PROGRESS:
      g_value_set_double (value, gig_tab_get_load_progress (self));
      break;

    case PROP_CAN_RELOAD:
      g_value_set_boolean (value, gig_tab_can_reload (self));
      break;

    case PROP_CAN_GO_BACK:
      g_value_set_boolean (value, gig_tab_can_go_back (self));
      break;

    case PROP_CAN_GO_FORWARD:
      g_value_set_boolean (value, gig_tab_can_go_forward (self));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
    }
}

static void
gig_tab_finalize (GObject *object)
{
  GigTab *self = (GigTab *) object;

  g_assert (GIG_IS_TAB (self));

  g_clear_object (&self->action_group);

  G_OBJECT_CLASS (gig_tab_parent_class)->finalize (object);
}

static gboolean
gig_tab_grab_focus (GtkWidget *widget)
{
  GigTab *self = (GigTab *) widget;

  g_assert (GIG_IS_TAB (self));

  if (!gig_web_view_get_display_uri (self->web_view))
    return FALSE;

  return gtk_widget_grab_focus (GTK_WIDGET (self->web_view));
}

static void
gig_tab_class_init (GigTabClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->constructed = gig_tab_constructed;
  object_class->dispose = gig_tab_dispose;
  object_class->set_property = gig_tab_set_property;
  object_class->get_property = gig_tab_get_property;
  object_class->finalize = gig_tab_finalize;

  widget_class->grab_focus = gig_tab_grab_focus;

  properties[PROP_WEB_VIEW] =
      g_param_spec_object ("web-view",
                           NULL, NULL,
                           GIG_TYPE_WEB_VIEW,
                           G_PARAM_WRITABLE | G_PARAM_CONSTRUCT_ONLY | G_PARAM_STATIC_STRINGS);

  properties[PROP_DISPLAY_URI] =
      g_param_spec_string ("display-uri",
                           NULL, NULL,
                           NULL,
                           G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

  properties[PROP_TITLE] =
      g_param_spec_string ("title",
                           NULL, NULL,
                           NULL,
                           G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

  properties[PROP_ICON] =
      g_param_spec_object ("icon",
                           NULL, NULL,
                           GDK_TYPE_TEXTURE,
                           G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

  properties[PROP_SECURITY_LEVEL] =
      g_param_spec_enum ("security-level",
                         NULL, NULL,
                         GIG_TYPE_SECURITY_LEVEL,
                         GIG_SECURITY_LEVEL_UNKNOWN,
                         G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

  properties[PROP_IS_EMPTY] =
      g_param_spec_boolean ("is-empty",
                            NULL, NULL,
                            TRUE,
                            G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

  properties[PROP_IS_LOADING] =
      g_param_spec_boolean ("is-loading",
                            NULL, NULL,
                            FALSE,
                            G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

  properties[PROP_LOAD_PROGRESS] =
      g_param_spec_double ("load-progress",
                           NULL, NULL,
                           0.0, 1.0,
                           0.0,
                           G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

  properties[PROP_CAN_RELOAD] =
      g_param_spec_boolean ("can-reload",
                            NULL, NULL,
                            FALSE,
                            G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

  properties[PROP_CAN_GO_BACK] =
      g_param_spec_boolean ("can-go-back",
                            NULL, NULL,
                            FALSE,
                            G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

  properties[PROP_CAN_GO_FORWARD] =
      g_param_spec_boolean ("can-go-forward",
                            NULL, NULL,
                            FALSE,
                            G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

  g_object_class_install_properties (object_class, N_PROPS, properties);

  signals[OPEN_URI] =
      g_signal_new ("open-uri",
                    G_TYPE_FROM_CLASS (object_class),
                    G_SIGNAL_RUN_LAST,
                    0,
                    NULL, NULL,
                    NULL,
                    G_TYPE_NONE,
                    2,
                    G_TYPE_STRING | G_SIGNAL_TYPE_STATIC_SCOPE,
                    GIG_TYPE_OPEN_DISPOSITION);

  signals[OPEN_TAB] =
      g_signal_new ("open-tab",
                    G_TYPE_FROM_CLASS (object_class),
                    G_SIGNAL_RUN_LAST,
                    0,
                    NULL, NULL,
                    NULL,
                    G_TYPE_NONE,
                    1,
                    GIG_TYPE_TAB);

  signals[USER_NAVIGATION] =
      g_signal_new ("user-navigation",
                    G_TYPE_FROM_CLASS (object_class),
                    G_SIGNAL_RUN_LAST,
                    0,
                    NULL, NULL,
                    NULL,
                    G_TYPE_NONE,
                    0);

  signals[CLOSE] =
      g_signal_new ("close",
                    G_TYPE_FROM_CLASS (object_class),
                    G_SIGNAL_RUN_LAST,
                    0,
                    NULL, NULL,
                    NULL,
                    G_TYPE_NONE,
                    0);

  gtk_widget_class_set_template_from_resource (widget_class, "/com/github/obyknovenius/Gig/gig-tab.ui");
  gtk_widget_class_set_layout_manager_type (widget_class, GTK_TYPE_BIN_LAYOUT);

  gtk_widget_class_bind_template_child (widget_class, GigTab, toolbar_view);
  gtk_widget_class_bind_template_child (widget_class, GigTab, stack);
  gtk_widget_class_bind_template_child (widget_class, GigTab, new_tab_page);
  gtk_widget_class_bind_template_child (widget_class, GigTab, floating_bar);

  g_type_ensure (GIG_TYPE_FLOATING_BAR);
}

static void
gig_tab_init (GigTab *self)
{
  self->is_empty = TRUE;
  self->security_level = GIG_SECURITY_LEVEL_UNKNOWN;

  gtk_widget_init_template (GTK_WIDGET (self));

  self->action_group = g_simple_action_group_new ();

  g_action_map_add_action_entries (G_ACTION_MAP (self->action_group),
                                   actions,
                                   G_N_ELEMENTS (actions),
                                   self);
}

GigTab *
gig_tab_new (void)
{
  return gig_tab_new_with_web_view (gig_web_view_new ());
}

GigTab *
gig_tab_new_for_uri (const gchar *uri)
{
  GigTab *self;

  g_return_val_if_fail (uri != NULL, NULL);

  self = gig_tab_new ();
  gig_tab_load_uri (self, uri);

  return self;
}

GigTab *
gig_tab_duplicate (GigTab *self)
{
  g_return_val_if_fail (GIG_IS_TAB (self), NULL);

  return gig_tab_new_with_web_view (gig_web_view_duplicate (self->web_view));
}

const gchar *
gig_tab_get_display_uri (GigTab *self)
{
  g_return_val_if_fail (GIG_IS_TAB (self), NULL);

  return gig_web_view_get_display_uri (self->web_view);
}

const gchar *
gig_tab_get_title (GigTab *self)
{
  const gchar *title = NULL;

  g_return_val_if_fail (GIG_IS_TAB (self), NULL);

  title = webkit_web_view_get_title (WEBKIT_WEB_VIEW (self->web_view));
  if (title && title[0] != '\0')
    return title;

  title = gig_web_view_get_display_uri (self->web_view);
  if (title && title[0] != '\0')
    return title;

  return "New Tab";
}

GdkTexture *
gig_tab_get_icon (GigTab *self)
{
  g_return_val_if_fail (GIG_IS_TAB (self), NULL);

  return webkit_web_view_get_favicon (WEBKIT_WEB_VIEW (self->web_view));
}

GigSecurityLevel
gig_tab_get_security_level (GigTab *self)
{
  g_return_val_if_fail (GIG_IS_TAB (self), GIG_SECURITY_LEVEL_UNKNOWN);

  return self->security_level;
}

gboolean
gig_tab_is_empty (GigTab *self)
{
  g_return_val_if_fail (GIG_IS_TAB (self), FALSE);

  return self->is_empty;
}

gboolean
gig_tab_is_loading (GigTab *self)
{
  g_return_val_if_fail (GIG_IS_TAB (self), FALSE);

  return webkit_web_view_is_loading (WEBKIT_WEB_VIEW (self->web_view));
}

gdouble
gig_tab_get_load_progress (GigTab *self)
{
  g_return_val_if_fail (GIG_IS_TAB (self), 0.0);

  return webkit_web_view_get_estimated_load_progress (WEBKIT_WEB_VIEW (self->web_view));
}

void
gig_tab_load_uri (GigTab *self,
                  const gchar *uri)
{
  g_return_if_fail (GIG_IS_TAB (self));
  g_return_if_fail (uri != NULL);

  webkit_web_view_load_uri (WEBKIT_WEB_VIEW (self->web_view), uri);
}

gboolean
gig_tab_can_reload (GigTab *self)
{
  gboolean is_loading;

  g_return_val_if_fail (GIG_IS_TAB (self), FALSE);

  is_loading = webkit_web_view_is_loading (WEBKIT_WEB_VIEW (self->web_view));

  return !self->is_empty || is_loading;
}

gboolean
gig_tab_can_go_back (GigTab *self)
{
  g_return_val_if_fail (GIG_IS_TAB (self), FALSE);

  return webkit_web_view_can_go_back (WEBKIT_WEB_VIEW (self->web_view));
}

gboolean
gig_tab_can_go_forward (GigTab *self)
{
  g_return_val_if_fail (GIG_IS_TAB (self), FALSE);

  return webkit_web_view_can_go_forward (WEBKIT_WEB_VIEW (self->web_view));
}

void
gig_tab_reload (GigTab *self)
{
  g_return_if_fail (GIG_IS_TAB (self));

  g_signal_emit (self, signals[USER_NAVIGATION], 0);

  webkit_web_view_reload (WEBKIT_WEB_VIEW (self->web_view));
}

void
gig_tab_stop_loading (GigTab *self)
{
  g_return_if_fail (GIG_IS_TAB (self));

  webkit_web_view_stop_loading (WEBKIT_WEB_VIEW (self->web_view));
}

void
gig_tab_go_back (GigTab *self)
{
  g_return_if_fail (GIG_IS_TAB (self));

  webkit_web_view_go_back (WEBKIT_WEB_VIEW (self->web_view));
}

void
gig_tab_go_forward (GigTab *self)
{
  g_return_if_fail (GIG_IS_TAB (self));

  webkit_web_view_go_forward (WEBKIT_WEB_VIEW (self->web_view));
}

void
gig_tab_reveal_find_bar (GigTab *self)
{
  g_return_if_fail (GIG_IS_TAB (self));

  adw_toolbar_view_set_reveal_bottom_bars (self->toolbar_view, TRUE);

  gig_find_bar_search (self->find_bar);

  gtk_widget_grab_focus (GTK_WIDGET (self->find_bar));
}

void
gig_tab_dismiss_find_bar (GigTab *self)
{
  g_return_if_fail (GIG_IS_TAB (self));

  adw_toolbar_view_set_reveal_bottom_bars (self->toolbar_view, FALSE);

  gig_find_bar_search_finish (self->find_bar);
}
