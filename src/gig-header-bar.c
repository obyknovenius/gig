#include "gig-header-bar.h"

#include "gig-address-entry.h"
#include "gig-tab.h"

struct _GigHeaderBar
{
  GtkWidget parent_instance;

  GtkButton *stop_reload_button;
  GigAddressEntry *address_entry;
  GigTab *tab;

  GSignalGroup *tab_signals;

  guint hide_load_progress_timeout_id;
};

G_DEFINE_FINAL_TYPE (GigHeaderBar, gig_header_bar, GTK_TYPE_WIDGET)

static void
gig_header_bar_hide_load_progress_cb (gpointer user_data)
{
  GigHeaderBar *self = GIG_HEADER_BAR (user_data);

  g_assert (GIG_IS_HEADER_BAR (self));

  self->hide_load_progress_timeout_id = 0;

  gig_address_entry_set_progress_fraction (self->address_entry, 0.0);
}

static void
gig_header_bar_show_load_progress (GigHeaderBar *self,
                                   gdouble load_progress)
{
  g_assert (GIG_IS_HEADER_BAR (self));

  g_clear_handle_id (&self->hide_load_progress_timeout_id, g_source_remove);

  gig_address_entry_set_progress_fraction (self->address_entry, load_progress);

  if (load_progress == 1.0)
    self->hide_load_progress_timeout_id = g_timeout_add_once (500, gig_header_bar_hide_load_progress_cb, self);
}

static void
gig_header_bar_address_entry_activate_cb (GigHeaderBar *self,
                                          const gchar *uri,
                                          GigAddressEntry *entry)
{
  g_assert (GIG_IS_HEADER_BAR (self));
  g_assert (GIG_IS_ADDRESS_ENTRY (entry));
  g_assert (GIG_IS_TAB (self->tab));

  gig_tab_load_uri (self->tab, uri);

  gtk_widget_grab_focus (GTK_WIDGET (self->tab));
}

static void
gig_header_bar_notify_tab_display_uri_cb (GigHeaderBar *self,
                                          GParamSpec *pspec,
                                          GigTab *tab)
{
  g_assert (GIG_IS_HEADER_BAR (self));
  g_assert (GIG_IS_TAB (tab));

  gig_address_entry_set_uri (self->address_entry,
                             gig_tab_get_display_uri (tab));
}

static void
gig_header_bar_notify_tab_security_level_cb (GigHeaderBar *self,
                                             GParamSpec *pspec,
                                             GigTab *tab)
{
  g_assert (GIG_IS_HEADER_BAR (self));
  g_assert (GIG_IS_TAB (tab));

  gig_address_entry_set_security_level (self->address_entry,
                                        gig_tab_get_security_level (tab));
}

static void
gig_header_bar_notify_tab_is_loading_cb (GigHeaderBar *self,
                                         GParamSpec *pspec,
                                         GigTab *tab)
{
  g_assert (GIG_IS_HEADER_BAR (self));
  g_assert (GIG_IS_TAB (tab));

  gtk_button_set_icon_name (self->stop_reload_button,
                            gig_tab_is_loading (tab)
                                ? "process-stop-symbolic"
                                : "view-refresh-symbolic");
}

static void
gig_header_bar_notify_tab_load_progress_cb (GigHeaderBar *self,
                                            GParamSpec *pspec,
                                            GigTab *tab)
{
  g_assert (GIG_IS_HEADER_BAR (self));
  g_assert (GIG_IS_TAB (tab));

  gig_header_bar_show_load_progress (self, gig_tab_get_load_progress (tab));
}

static void
gig_header_bar_tab_user_navigation_cb (GigHeaderBar *self,
                                       GigTab *tab)
{
  g_assert (GIG_IS_HEADER_BAR (self));
  g_assert (GIG_IS_TAB (tab));

  gig_address_entry_reset (self->address_entry);
}

static void
gig_header_bar_dispose (GObject *object)
{
  GigHeaderBar *self = (GigHeaderBar *) object;
  GtkWidget *child;

  g_assert (GIG_IS_HEADER_BAR (self));

  g_clear_handle_id (&self->hide_load_progress_timeout_id, g_source_remove);

  gtk_widget_dispose_template (GTK_WIDGET (self), GIG_TYPE_HEADER_BAR);

  while ((child = gtk_widget_get_first_child (GTK_WIDGET (self))))
    gtk_widget_unparent (child);

  g_signal_group_set_target (self->tab_signals, NULL);
  g_clear_weak_pointer (&self->tab);

  G_OBJECT_CLASS (gig_header_bar_parent_class)->dispose (object);
}

static void
gig_header_bar_finalize (GObject *object)
{
  GigHeaderBar *self = (GigHeaderBar *) object;

  g_assert (GIG_IS_HEADER_BAR (self));

  g_clear_object (&self->tab_signals);

  G_OBJECT_CLASS (gig_header_bar_parent_class)->finalize (object);
}

static gboolean
gig_header_bar_grab_focus (GtkWidget *widget)
{
  GigHeaderBar *self = (GigHeaderBar *) widget;

  g_assert (GIG_IS_HEADER_BAR (self));

  return gtk_widget_grab_focus (GTK_WIDGET (self->address_entry));
}

static void
gig_header_bar_class_init (GigHeaderBarClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->dispose = gig_header_bar_dispose;
  object_class->finalize = gig_header_bar_finalize;

  widget_class->grab_focus = gig_header_bar_grab_focus;

  gtk_widget_class_set_template_from_resource (widget_class, "/com/github/obyknovenius/Gig/gig-header-bar.ui");
  gtk_widget_class_set_layout_manager_type (widget_class, GTK_TYPE_BIN_LAYOUT);

  gtk_widget_class_bind_template_child (widget_class, GigHeaderBar, stop_reload_button);
  gtk_widget_class_bind_template_child (widget_class, GigHeaderBar, address_entry);

  gtk_widget_class_bind_template_callback (widget_class, gig_header_bar_address_entry_activate_cb);

  g_type_ensure (GIG_TYPE_ADDRESS_ENTRY);
}

static void
gig_header_bar_init (GigHeaderBar *self)
{
  gtk_widget_init_template (GTK_WIDGET (self));

  self->tab_signals = g_signal_group_new (GIG_TYPE_TAB);

  g_signal_group_connect_object (self->tab_signals,
                                 "notify::display-uri",
                                 G_CALLBACK (gig_header_bar_notify_tab_display_uri_cb),
                                 self,
                                 G_CONNECT_SWAPPED);

  g_signal_group_connect_object (self->tab_signals,
                                 "notify::security-level",
                                 G_CALLBACK (gig_header_bar_notify_tab_security_level_cb),
                                 self,
                                 G_CONNECT_SWAPPED);

  g_signal_group_connect_object (self->tab_signals,
                                 "notify::is-loading",
                                 G_CALLBACK (gig_header_bar_notify_tab_is_loading_cb),
                                 self,
                                 G_CONNECT_SWAPPED);

  g_signal_group_connect_object (self->tab_signals,
                                 "notify::load-progress",
                                 G_CALLBACK (gig_header_bar_notify_tab_load_progress_cb),
                                 self,
                                 G_CONNECT_SWAPPED);

  g_signal_group_connect_object (self->tab_signals,
                                 "user-navigation",
                                 G_CALLBACK (gig_header_bar_tab_user_navigation_cb),
                                 self,
                                 G_CONNECT_SWAPPED);
}

void
gig_header_bar_set_tab (GigHeaderBar *self,
                        GigTab *tab)
{
  const gchar *display_uri = NULL;
  GigSecurityLevel security_level = GIG_SECURITY_LEVEL_UNKNOWN;
  gboolean is_loading = FALSE;
  gdouble load_progress = 0.0;

  g_return_if_fail (GIG_IS_HEADER_BAR (self));
  g_return_if_fail (!tab || GIG_IS_TAB (tab));

  if (!g_set_weak_pointer (&self->tab, tab))
    return;

  if (tab)
    {
      display_uri = gig_tab_get_display_uri (tab);
      security_level = gig_tab_get_security_level (tab);
      if (gig_tab_is_loading (tab))
        {
          is_loading = TRUE;
          load_progress = gig_tab_get_load_progress (tab);
        }
    }

  gtk_widget_set_sensitive (GTK_WIDGET (self->address_entry), tab != NULL);
  gig_address_entry_set_uri (self->address_entry, display_uri);
  gig_address_entry_reset (self->address_entry);
  gig_address_entry_set_security_level (self->address_entry, security_level);
  gig_header_bar_show_load_progress (self, load_progress);

  gtk_button_set_icon_name (self->stop_reload_button,
                            is_loading
                                ? "process-stop-symbolic"
                                : "view-refresh-symbolic");

  g_signal_group_set_target (self->tab_signals, tab);
}
