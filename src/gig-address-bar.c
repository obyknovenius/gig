#include "gig-address-bar-private.h"

#include "gig-application.h"
#include "gig-tab.h"
#include "gig-uri-utils.h"
#include "gig-web-view.h"

#include "history/gig-history-service.h"

struct _GigAddressBar
{
  GtkWidget parent_instance;

  GtkEntry *entry;
  GtkPopover *suggestions_popover;
  GtkSingleSelection *suggestions_selection;

  gboolean editing;
  gboolean modified;
  gboolean select_all;

  GigWebView *web_view;

  GSignalGroup *web_view_signals;
};

G_DEFINE_FINAL_TYPE (GigAddressBar, gig_address_bar, GTK_TYPE_WIDGET)

static void gig_address_bar_update_attributes (GigAddressBar *self);

static void gig_address_bar_update_primary_icon (GigAddressBar *self);

static void gig_address_bar_update_secondary_icon (GigAddressBar *self);

static void gig_address_bar_update_progress (GigAddressBar *self);

static void gig_address_bar_update_suggestions (GigAddressBar *self);

static void gig_address_bar_entry_changed_cb (GigAddressBar *self,
                                              GtkEntry *entry);

static void
gig_address_bar_set_text (GigAddressBar *self,
                          const gchar *text)
{
  g_assert (GIG_IS_ADDRESS_BAR (self));

  g_signal_handlers_block_by_func (self->entry,
                                   G_CALLBACK (gig_address_bar_entry_changed_cb),
                                   self);

  gtk_editable_set_text (GTK_EDITABLE (self->entry), text ? text : "");

  gig_address_bar_update_attributes (self);

  g_signal_handlers_unblock_by_func (self->entry,
                                     G_CALLBACK (gig_address_bar_entry_changed_cb),
                                     self);
}

static void
gig_address_bar_set_editing (GigAddressBar *self,
                             gboolean editing)
{
  g_assert (GIG_IS_ADDRESS_BAR (self));

  if (self->editing == editing)
    return;

  self->editing = editing;

  gig_address_bar_update_attributes (self);
  gig_address_bar_update_primary_icon (self);
  gig_address_bar_update_secondary_icon (self);
  gig_address_bar_update_progress (self);
  gig_address_bar_update_suggestions (self);
}

static void
gig_address_bar_set_modified (GigAddressBar *self,
                              gboolean modified)
{
  g_assert (GIG_IS_ADDRESS_BAR (self));

  if (self->modified == modified)
    return;

  self->modified = modified;

  gig_address_bar_update_attributes (self);
  gig_address_bar_update_primary_icon (self);
  gig_address_bar_update_progress (self);
}

static void
gig_address_bar_update_attributes (GigAddressBar *self)
{
  const gchar *text;

  g_assert (GIG_IS_ADDRESS_BAR (self));

  text = gtk_editable_get_text (GTK_EDITABLE (self->entry));

  if (self->editing || self->modified || text[0] == '\0')
    gtk_entry_set_attributes (self->entry, NULL);
  else
    {
      g_autoptr (PangoAttrList) attrs = pango_attr_list_new ();
      PangoAttribute *attr;
      GdkRGBA color;
      gfloat dim_opacity = 0.55;
      g_autofree gchar *domain = NULL;
      guint start_index = 0, end_index = 0;

      gtk_widget_get_color (GTK_WIDGET (self->entry), &color);

      attr = pango_attr_foreground_alpha_new (
          CLAMP (color.alpha * dim_opacity * 65535. + 0.5, 0, 65535));
      pango_attr_list_insert (attrs, attr);

      domain = gig_get_base_domain (text, &start_index, &end_index);
      if (domain)
        {
          attr = pango_attr_foreground_alpha_new (0);
          attr->start_index = start_index;
          attr->end_index = end_index;
          pango_attr_list_insert (attrs, attr);
        }

      gtk_entry_set_attributes (self->entry, attrs);
    }
}

static void
gig_address_bar_update_primary_icon (GigAddressBar *self)
{
  const gchar *icon_name = NULL;
  const gchar *uri = NULL;
  GigConnectionSecurityLevel connection_security_level = GIG_CONNECTION_SECURITY_LEVEL_TBD;

  g_assert (GIG_IS_ADDRESS_BAR (self));

  if (self->web_view)
    {
      uri = gig_web_view_get_display_uri (self->web_view);
      connection_security_level = gig_web_view_get_connection_security_level (self->web_view);
    }

  if (self->editing || self->modified || !uri || uri[0] == '\0')
    icon_name = "system-search-symbolic";
  else if (connection_security_level == GIG_CONNECTION_SECURITY_LEVEL_SECURE)
    icon_name = "channel-secure-symbolic";
  else if (connection_security_level == GIG_CONNECTION_SECURITY_LEVEL_INSECURE)
    icon_name = "channel-insecure-symbolic";

  gtk_entry_set_icon_from_icon_name (self->entry, GTK_ENTRY_ICON_PRIMARY,
                                     icon_name);
}

static void
gig_address_bar_update_secondary_icon (GigAddressBar *self)
{
  const gchar *icon_name = NULL;
  const gchar *text = NULL;

  g_assert (GIG_IS_ADDRESS_BAR (self));

  text = gtk_editable_get_text (GTK_EDITABLE (self->entry));

  if (self->editing && text && text[0] != '\0')
    icon_name = "edit-clear-symbolic";

  gtk_entry_set_icon_from_icon_name (self->entry, GTK_ENTRY_ICON_SECONDARY,
                                     icon_name);
}

static void
gig_address_bar_update_progress (GigAddressBar *self)
{
  WebKitWebView *web_view = NULL;
  gdouble progress = 0.0;

  g_assert (GIG_IS_ADDRESS_BAR (self));

  web_view = WEBKIT_WEB_VIEW (self->web_view);

  if (!self->editing && !self->modified && web_view && webkit_web_view_is_loading (web_view))
    progress = webkit_web_view_get_estimated_load_progress (web_view);

  gtk_entry_set_progress_fraction (self->entry, progress);
}

static void
gig_address_bar_update_suggestions (GigAddressBar *self)
{
  GigHistoryService *history_service;
  g_autoptr (GListModel) pages = NULL;
  g_autoptr (GError) error = NULL;
  const gchar *text;

  g_assert (GIG_IS_ADDRESS_BAR (self));

  history_service = gig_application_get_history_service (GIG_APPLICATION_DEFAULT);
  text = gtk_editable_get_text (GTK_EDITABLE (self->entry));

  if (!self->editing || !self->modified || text[0] == '\0')
    {
      gtk_popover_popdown (self->suggestions_popover);
      return;
    }

  pages = gig_history_service_find_most_visited (history_service, text, 5, &error);
  if (!pages)
    {
      g_warning ("Could not find most visited pages: %s", error->message);
      gtk_popover_popdown (self->suggestions_popover);
      return;
    }

  gtk_single_selection_set_model (self->suggestions_selection, pages);

  if (g_list_model_get_n_items (pages) > 0)
    gtk_popover_popup (self->suggestions_popover);
  else
    gtk_popover_popdown (self->suggestions_popover);
}

static void
gig_address_bar_entry_changed_cb (GigAddressBar *self,
                                  GtkEntry *entry)
{
  g_assert (GIG_IS_ADDRESS_BAR (self));

  gig_address_bar_set_modified (self, TRUE);

  gig_address_bar_update_secondary_icon (self);
  gig_address_bar_update_suggestions (self);
}

static gboolean
gig_address_bar_entry_event_cb (GigAddressBar *self,
                                GdkEvent *event,
                                GtkEventControllerLegacy *controller)
{
  GdkEventType event_type;

  g_assert (GIG_IS_ADDRESS_BAR (self));

  event_type = gdk_event_get_event_type (event);

  if (event_type != GDK_BUTTON_PRESS && event_type != GDK_BUTTON_RELEASE)
    return GDK_EVENT_PROPAGATE;

  if (gdk_button_event_get_button (event) != GDK_BUTTON_PRIMARY)
    return GDK_EVENT_PROPAGATE;

  if (event_type == GDK_BUTTON_PRESS)
    {
      GtkWidget *focus = gtk_root_get_focus (gtk_widget_get_root (GTK_WIDGET (self)));
      gboolean has_focus = focus && gtk_widget_is_ancestor (focus, GTK_WIDGET (self->entry));

      self->select_all = !has_focus;
    }
  else
    {
      gboolean has_selection = gtk_editable_get_selection_bounds (GTK_EDITABLE (self->entry), NULL, NULL);

      if (self->select_all && !has_selection)
        gtk_editable_select_region (GTK_EDITABLE (self->entry), 0, -1);

      self->select_all = FALSE;
    }

  return GDK_EVENT_PROPAGATE;
}

static void
gig_address_bar_entry_focus_enter_cb (GigAddressBar *self,
                                      GtkEventControllerFocus *controller)
{
  g_assert (GIG_IS_ADDRESS_BAR (self));

  gig_address_bar_set_editing (self, TRUE);
}

static void
gig_address_bar_entry_focus_leave_cb (GigAddressBar *self,
                                      GtkEventControllerFocus *controller)
{
  GtkRoot *root = NULL;

  g_assert (GIG_IS_ADDRESS_BAR (self));

  root = gtk_widget_get_root (GTK_WIDGET (self));

  if (GTK_IS_WINDOW (root) && !gtk_window_is_active (GTK_WINDOW (root)))
    return;

  gig_address_bar_reset (self);
}

static void
gig_address_bar_entry_activate_cb (GigAddressBar *self,
                                   GtkEntry *entry)
{
  const gchar *text;
  g_autofree gchar *uri = NULL;

  g_assert (GIG_IS_ADDRESS_BAR (self));
  g_assert (GTK_IS_ENTRY (entry));

  text = gtk_editable_get_text (GTK_EDITABLE (entry));
  if (!text || text[0] == '\0')
    return;

  gig_address_bar_set_modified (self, FALSE);

  uri = gig_fixup_uri (text);
  if (!uri)
    uri = gig_build_search_uri (text);

  webkit_web_view_load_uri (WEBKIT_WEB_VIEW (self->web_view), uri);

  gtk_widget_grab_focus (GTK_WIDGET (self->web_view));
}

static void
gig_address_bar_entry_icon_release_cb (GigAddressBar *self,
                                       GtkEntryIconPosition icon_pos,
                                       GtkEntry *entry)
{
  g_assert (GIG_IS_ADDRESS_BAR (self));

  if (icon_pos == GTK_ENTRY_ICON_SECONDARY)
    gtk_editable_delete_text (GTK_EDITABLE (entry), 0, -1);
}

static void
gig_address_bar_suggestion_activate_cb (GigAddressBar *self,
                                        guint position,
                                        GtkListItem *list_item)
{
  g_autoptr (GtkStringObject) item = NULL;
  const gchar *uri;

  g_assert (GIG_IS_ADDRESS_BAR (self));

  item = g_list_model_get_item (G_LIST_MODEL (self->suggestions_selection), position);
  uri = gtk_string_object_get_string (item);

  gig_address_bar_set_text (self, uri);
  gig_address_bar_set_modified (self, FALSE);

  webkit_web_view_load_uri (WEBKIT_WEB_VIEW (self->web_view), uri);

  gtk_widget_grab_focus (GTK_WIDGET (self->web_view));
}

static gboolean
gig_address_bar_web_view_decide_policy_cb (GigAddressBar *self,
                                           WebKitPolicyDecision *decision,
                                           WebKitPolicyDecisionType decision_type,
                                           GigWebView *web_view)
{
  WebKitNavigationAction *navigation_action;

  g_assert (GIG_IS_ADDRESS_BAR (self));

  if (decision_type != WEBKIT_POLICY_DECISION_TYPE_NAVIGATION_ACTION)
    return FALSE;

  navigation_action =
      webkit_navigation_policy_decision_get_navigation_action (WEBKIT_NAVIGATION_POLICY_DECISION (decision));

  if (webkit_navigation_action_is_user_gesture (navigation_action))
    gig_address_bar_reset (self);

  return FALSE;
}

static void
gig_address_bar_notify_web_view_display_uri_cb (GigAddressBar *self,
                                                GParamSpec *pspec,
                                                GigWebView *web_view)
{
  const gchar *uri;

  g_assert (GIG_IS_ADDRESS_BAR (self));
  g_assert (GIG_IS_WEB_VIEW (web_view));

  if (self->modified)
    return;

  uri = gig_web_view_get_display_uri (web_view);
  gig_address_bar_set_text (self, uri);

  gig_address_bar_update_primary_icon (self);
}

static void
gig_address_bar_notify_web_view_is_loading_cb (GigAddressBar *self,
                                               GParamSpec *pspec,
                                               GigWebView *web_view)
{
  g_assert (GIG_IS_ADDRESS_BAR (self));

  gig_address_bar_update_progress (self);
}

static void
gig_address_bar_notify_web_view_estimated_load_progress_cb (GigAddressBar *self,
                                                            GParamSpec *pspec,
                                                            GigWebView *web_view)
{
  g_assert (GIG_IS_ADDRESS_BAR (self));

  gig_address_bar_update_progress (self);
}

static void
gig_address_bar_notify_web_view_connection_security_level_cb (GigAddressBar *self,
                                                              GParamSpec *pspec,
                                                              GigWebView *web_view)
{
  g_assert (GIG_IS_ADDRESS_BAR (self));

  gig_address_bar_update_primary_icon (self);
}

static void
gig_address_bar_dispose (GObject *object)
{
  GigAddressBar *self = (GigAddressBar *) object;

  g_assert (GIG_IS_ADDRESS_BAR (self));

  g_signal_group_set_target (self->web_view_signals, NULL);

  g_clear_object (&self->web_view);

  gtk_widget_dispose_template (GTK_WIDGET (self), GIG_TYPE_ADDRESS_BAR);

  G_OBJECT_CLASS (gig_address_bar_parent_class)->dispose (object);
}

static void
gig_address_bar_finalize (GObject *object)
{
  GigAddressBar *self = (GigAddressBar *) object;

  g_assert (GIG_IS_ADDRESS_BAR (self));

  g_clear_object (&self->web_view_signals);

  G_OBJECT_CLASS (gig_address_bar_parent_class)->finalize (object);
}

static void
gig_address_bar_measure (GtkWidget *widget,
                         GtkOrientation orientation,
                         int for_size,
                         int *minimum,
                         int *natural,
                         int *minimum_baseline,
                         int *natural_baseline)
{
  GigAddressBar *self = (GigAddressBar *) widget;

  gtk_widget_measure (GTK_WIDGET (self->entry), orientation, for_size,
                      minimum, natural, minimum_baseline, natural_baseline);
}

static void
gig_address_bar_size_allocate (GtkWidget *widget,
                               int width,
                               int height,
                               int baseline)
{
  GigAddressBar *self = (GigAddressBar *) widget;

  gtk_widget_allocate (GTK_WIDGET (self->entry), width, height, baseline, NULL);

  gtk_widget_set_size_request (GTK_WIDGET (self->suggestions_popover), width, -1);

  if (gtk_widget_get_visible (GTK_WIDGET (self->suggestions_popover)))
    gtk_popover_present (self->suggestions_popover);
}

static gboolean
gig_address_bar_grab_focus (GtkWidget *widget)
{
  GigAddressBar *self = (GigAddressBar *) widget;

  g_assert (GIG_IS_ADDRESS_BAR (self));

  return gtk_widget_grab_focus (GTK_WIDGET (self->entry));
}

static void
gig_address_bar_css_changed (GtkWidget *widget,
                             GtkCssStyleChange *change)
{
  GigAddressBar *self = (GigAddressBar *) widget;

  g_assert (GIG_IS_ADDRESS_BAR (self));

  GTK_WIDGET_CLASS (gig_address_bar_parent_class)->css_changed (widget, change);

  gig_address_bar_update_attributes (self);
}

static void
gig_address_bar_class_init (GigAddressBarClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->dispose = gig_address_bar_dispose;
  object_class->finalize = gig_address_bar_finalize;

  widget_class->measure = gig_address_bar_measure;
  widget_class->size_allocate = gig_address_bar_size_allocate;
  widget_class->grab_focus = gig_address_bar_grab_focus;
  widget_class->css_changed = gig_address_bar_css_changed;

  gtk_widget_class_set_template_from_resource (widget_class, "/com/github/obyknovenius/Gig/gig-address-bar.ui");

  gtk_widget_class_bind_template_child (widget_class, GigAddressBar, entry);
  gtk_widget_class_bind_template_child (widget_class, GigAddressBar, suggestions_popover);
  gtk_widget_class_bind_template_child (widget_class, GigAddressBar, suggestions_selection);

  gtk_widget_class_bind_template_callback (widget_class, gig_address_bar_entry_changed_cb);
  gtk_widget_class_bind_template_callback (widget_class, gig_address_bar_entry_activate_cb);
  gtk_widget_class_bind_template_callback (widget_class, gig_address_bar_entry_icon_release_cb);
  gtk_widget_class_bind_template_callback (widget_class, gig_address_bar_entry_event_cb);
  gtk_widget_class_bind_template_callback (widget_class, gig_address_bar_entry_focus_enter_cb);
  gtk_widget_class_bind_template_callback (widget_class, gig_address_bar_entry_focus_leave_cb);
  gtk_widget_class_bind_template_callback (widget_class, gig_address_bar_suggestion_activate_cb);
}

static void
gig_address_bar_init (GigAddressBar *self)
{
  gtk_widget_init_template (GTK_WIDGET (self));

  gtk_popover_set_offset (self->suggestions_popover, 0, 6);

  self->web_view_signals = g_signal_group_new (GIG_TYPE_WEB_VIEW);

  g_signal_group_connect_object (self->web_view_signals,
                                 "decide-policy",
                                 G_CALLBACK (gig_address_bar_web_view_decide_policy_cb),
                                 self,
                                 G_CONNECT_SWAPPED);

  g_signal_group_connect_object (self->web_view_signals,
                                 "notify::display-uri",
                                 G_CALLBACK (gig_address_bar_notify_web_view_display_uri_cb),
                                 self,
                                 G_CONNECT_SWAPPED);

  g_signal_group_connect_object (self->web_view_signals,
                                 "notify::is-loading",
                                 G_CALLBACK (gig_address_bar_notify_web_view_is_loading_cb),
                                 self,
                                 G_CONNECT_SWAPPED);

  g_signal_group_connect_object (self->web_view_signals,
                                 "notify::estimated-load-progress",
                                 G_CALLBACK (gig_address_bar_notify_web_view_estimated_load_progress_cb),
                                 self,
                                 G_CONNECT_SWAPPED);

  g_signal_group_connect_object (self->web_view_signals,
                                 "notify::connection-security-level",
                                 G_CALLBACK (gig_address_bar_notify_web_view_connection_security_level_cb),
                                 self,
                                 G_CONNECT_SWAPPED);
}

GigAddressBar *
gig_address_bar_new (void)
{
  return g_object_new (GIG_TYPE_ADDRESS_BAR, NULL);
}

void
gig_address_bar_set_web_view (GigAddressBar *self,
                              GigWebView *web_view)
{
  g_return_if_fail (GIG_IS_ADDRESS_BAR (self));
  g_return_if_fail (!web_view || GIG_IS_WEB_VIEW (web_view));

  if (!g_set_object (&self->web_view, web_view))
    return;

  g_signal_group_set_target (self->web_view_signals, web_view);

  gtk_widget_set_sensitive (GTK_WIDGET (self->entry), self->web_view != NULL);

  gig_address_bar_reset (self);

  gig_address_bar_update_primary_icon (self);
  gig_address_bar_update_progress (self);
}

void
gig_address_bar_reset (GigAddressBar *self)
{
  const gchar *uri = NULL;

  g_assert (GIG_IS_ADDRESS_BAR (self));

  gig_address_bar_set_modified (self, FALSE);
  gig_address_bar_set_editing (self, FALSE);

  if (self->web_view)
    uri = gig_web_view_get_display_uri (self->web_view);

  gig_address_bar_set_text (self, uri);
}
