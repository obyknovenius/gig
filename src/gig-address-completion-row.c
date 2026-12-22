#include "gig-address-completion-row.h"

struct _GigAddressCompletionRow
{
  GtkWidget parent_instance;

  gchar *title;
  gchar *uri;
};

G_DEFINE_FINAL_TYPE (GigAddressCompletionRow, gig_address_completion_row, GTK_TYPE_WIDGET)

enum
{
  PROP_0,
  PROP_TITLE,
  PROP_URI,
  N_PROPS,
};

static GParamSpec *properties[N_PROPS];

static void
gig_address_completion_row_dispose (GObject *object)
{
  GigAddressCompletionRow *self = (GigAddressCompletionRow *) object;
  GtkWidget *child;

  g_assert (GIG_IS_ADDRESS_COMPLETION_ROW (self));

  gtk_widget_dispose_template (GTK_WIDGET (self), GIG_TYPE_ADDRESS_COMPLETION_ROW);

  while ((child = gtk_widget_get_first_child (GTK_WIDGET (self))))
    gtk_widget_unparent (child);

  G_OBJECT_CLASS (gig_address_completion_row_parent_class)->dispose (object);
}

static void
gig_address_completion_row_finalize (GObject *object)
{
  GigAddressCompletionRow *self = (GigAddressCompletionRow *) object;

  g_assert (GIG_IS_ADDRESS_COMPLETION_ROW (self));

  g_clear_pointer (&self->title, g_free);
  g_clear_pointer (&self->uri, g_free);

  G_OBJECT_CLASS (gig_address_completion_row_parent_class)->finalize (object);
}

static void
gig_address_completion_row_get_property (GObject *object,
                                         guint prop_id,
                                         GValue *value,
                                         GParamSpec *pspec)
{
  GigAddressCompletionRow *self = (GigAddressCompletionRow *) object;

  g_assert (GIG_IS_ADDRESS_COMPLETION_ROW (self));

  switch (prop_id)
    {
    case PROP_TITLE:
      g_value_set_string (value, gig_address_completion_row_get_title (self));
      break;

    case PROP_URI:
      g_value_set_string (value, gig_address_completion_row_get_uri (self));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
gig_address_completion_row_set_property (GObject *object,
                                         guint prop_id,
                                         const GValue *value,
                                         GParamSpec *pspec)
{
  GigAddressCompletionRow *self = (GigAddressCompletionRow *) object;

  g_assert (GIG_IS_ADDRESS_COMPLETION_ROW (self));

  switch (prop_id)
    {
    case PROP_TITLE:
      gig_address_completion_row_set_title (self, g_value_get_string (value));
      break;

    case PROP_URI:
      gig_address_completion_row_set_uri (self, g_value_get_string (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
gig_address_completion_row_class_init (GigAddressCompletionRowClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->dispose = gig_address_completion_row_dispose;
  object_class->finalize = gig_address_completion_row_finalize;
  object_class->get_property = gig_address_completion_row_get_property;
  object_class->set_property = gig_address_completion_row_set_property;

  properties[PROP_TITLE] =
      g_param_spec_string ("title",
                           NULL, NULL,
                           NULL,
                           G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  properties[PROP_URI] =
      g_param_spec_string ("uri",
                           NULL, NULL,
                           NULL,
                           G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  g_object_class_install_properties (object_class, N_PROPS, properties);

  gtk_widget_class_set_template_from_resource (widget_class, "/com/github/obyknovenius/Gig/gig-address-completion-row.ui");
  gtk_widget_class_set_css_name (widget_class, "address-completion-row");
}

static void
gig_address_completion_row_init (GigAddressCompletionRow *self)
{
  gtk_widget_init_template (GTK_WIDGET (self));
}

const gchar *
gig_address_completion_row_get_title (GigAddressCompletionRow *self)
{
  g_return_val_if_fail (GIG_IS_ADDRESS_COMPLETION_ROW (self), NULL);

  return self->title;
}

void
gig_address_completion_row_set_title (GigAddressCompletionRow *self,
                                      const gchar *title)
{
  g_return_if_fail (GIG_IS_ADDRESS_COMPLETION_ROW (self));

  if (!g_set_str (&self->title, title))
    return;

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_TITLE]);
}

const gchar *
gig_address_completion_row_get_uri (GigAddressCompletionRow *self)
{
  g_return_val_if_fail (GIG_IS_ADDRESS_COMPLETION_ROW (self), NULL);

  return self->uri;
}

void
gig_address_completion_row_set_uri (GigAddressCompletionRow *self,
                                    const gchar *uri)
{
  g_return_if_fail (GIG_IS_ADDRESS_COMPLETION_ROW (self));

  if (!g_set_str (&self->uri, uri))
    return;

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_URI]);
}
