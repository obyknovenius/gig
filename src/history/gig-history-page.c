#include "gig-history-page.h"

struct _GigHistoryPage
{
  GObject parent_instance;

  gchar *uri;
  gchar *title;
};

G_DEFINE_FINAL_TYPE (GigHistoryPage, gig_history_page, G_TYPE_OBJECT)

enum
{
  PROP_0,
  PROP_URI,
  PROP_TITLE,
  N_PROPS,
};

static GParamSpec *properties[N_PROPS];

static void
gig_history_page_finalize (GObject *object)
{
  GigHistoryPage *self = (GigHistoryPage *) object;

  g_assert (GIG_IS_HISTORY_PAGE (self));

  g_clear_pointer (&self->uri, g_free);
  g_clear_pointer (&self->title, g_free);

  G_OBJECT_CLASS (gig_history_page_parent_class)->finalize (object);
}

static void
gig_history_page_get_property (GObject *object,
                               guint property_id,
                               GValue *value,
                               GParamSpec *pspec)
{
  GigHistoryPage *self = (GigHistoryPage *) object;

  g_assert (GIG_IS_HISTORY_PAGE (self));

  switch (property_id)
    {
    case PROP_URI:
      g_value_set_string (value, gig_history_page_get_uri (self));
      break;

    case PROP_TITLE:
      g_value_set_string (value, gig_history_page_get_title (self));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static void
gig_history_page_set_property (GObject *object,
                               guint property_id,
                               const GValue *value,
                               GParamSpec *pspec)
{
  GigHistoryPage *self = (GigHistoryPage *) object;

  g_assert (GIG_IS_HISTORY_PAGE (self));

  switch (property_id)
    {
    case PROP_URI:
      g_set_str (&self->uri, g_value_get_string (value));
      break;

    case PROP_TITLE:
      g_set_str (&self->title, g_value_get_string (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static void
gig_history_page_class_init (GigHistoryPageClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->finalize = gig_history_page_finalize;
  object_class->get_property = gig_history_page_get_property;
  object_class->set_property = gig_history_page_set_property;

  properties[PROP_URI] =
      g_param_spec_string ("uri",
                           NULL, NULL,
                           NULL,
                           G_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY | G_PARAM_STATIC_STRINGS);

  properties[PROP_TITLE] =
      g_param_spec_string ("title",
                           NULL, NULL,
                           NULL,
                           G_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY | G_PARAM_STATIC_STRINGS);

  g_object_class_install_properties (object_class, N_PROPS, properties);
}

static void
gig_history_page_init (GigHistoryPage *self)
{
}

GigHistoryPage *
gig_history_page_new (const gchar *uri,
                      const gchar *title)
{
  g_return_val_if_fail (uri != NULL, NULL);

  return g_object_new (GIG_TYPE_HISTORY_PAGE,
                       "uri", uri,
                       "title", title,
                       NULL);
}

const gchar *
gig_history_page_get_uri (GigHistoryPage *self)
{
  g_return_val_if_fail (GIG_IS_HISTORY_PAGE (self), NULL);

  return self->uri;
}

const gchar *
gig_history_page_get_title (GigHistoryPage *self)
{
  g_return_val_if_fail (GIG_IS_HISTORY_PAGE (self), NULL);

  return self->title;
}
