#include "gig-address-bar-private.h"

#include "gig-address-entry.h"
#include "gig-tab.h"
#include "gig-web-view.h"

struct _GigAddressBar
{
  GtkWidget parent_instance;

  GigAddressEntry *entry;

  GigWebView *web_view;
};

G_DEFINE_FINAL_TYPE (GigAddressBar, gig_address_bar, GTK_TYPE_WIDGET)

static void
gig_address_bar_entry_activate_cb (GigAddressBar *self,
                                   const gchar *uri,
                                   GigAddressEntry *entry)
{
  g_assert (GIG_IS_ADDRESS_BAR (self));
  g_assert (GIG_IS_ADDRESS_ENTRY (entry));

  webkit_web_view_load_uri (WEBKIT_WEB_VIEW (self->web_view), uri);

  gtk_widget_grab_focus (GTK_WIDGET (self->web_view));
}

static void
gig_address_bar_dispose (GObject *object)
{
  GigAddressBar *self = (GigAddressBar *) object;

  g_assert (GIG_IS_ADDRESS_BAR (self));

  g_clear_object (&self->web_view);

  gtk_widget_dispose_template (GTK_WIDGET (self), GIG_TYPE_ADDRESS_BAR);

  G_OBJECT_CLASS (gig_address_bar_parent_class)->dispose (object);
}

static gboolean
gig_address_bar_grab_focus (GtkWidget *widget)
{
  GigAddressBar *self = (GigAddressBar *) widget;

  g_assert (GIG_IS_ADDRESS_BAR (self));

  return gtk_widget_grab_focus (GTK_WIDGET (self->entry));
}

static void
gig_address_bar_class_init (GigAddressBarClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->dispose = gig_address_bar_dispose;

  widget_class->grab_focus = gig_address_bar_grab_focus;

  gtk_widget_class_set_template_from_resource (widget_class, "/com/github/obyknovenius/Gig/gig-address-bar.ui");
  gtk_widget_class_set_layout_manager_type (widget_class, GTK_TYPE_BIN_LAYOUT);

  gtk_widget_class_bind_template_child (widget_class, GigAddressBar, entry);

  gtk_widget_class_bind_template_callback (widget_class, gig_address_bar_entry_activate_cb);

  g_type_ensure (GIG_TYPE_ADDRESS_ENTRY);
}

static void
gig_address_bar_init (GigAddressBar *self)
{
  gtk_widget_init_template (GTK_WIDGET (self));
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

  gtk_widget_set_sensitive (GTK_WIDGET (self->entry), self->web_view != NULL);
}

GigAddressEntry *
gig_address_bar_get_entry (GigAddressBar *self)
{
  g_return_val_if_fail (GIG_IS_ADDRESS_BAR (self), NULL);

  return self->entry;
}

void
gig_address_bar_reset (GigAddressBar *self)
{
  g_assert (GIG_IS_ADDRESS_BAR (self));

  gig_address_entry_reset (self->entry);
}
