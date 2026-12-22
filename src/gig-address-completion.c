#include "gig-address-completion.h"

#include "gig-address-completion-row.h"
#include "gig-application.h"
#include "history/gig-history-page.h"
#include "history/gig-history-service.h"

struct _GigAddressCompletion
{
  GtkPopover parent_instance;

  GtkSingleSelection *selection;
};

G_DEFINE_FINAL_TYPE (GigAddressCompletion, gig_address_completion, GTK_TYPE_POPOVER)

enum
{
  ACTIVATE,
  N_SIGNALS
};

static guint signals[N_SIGNALS];

static void
gig_address_completion_list_view_activate_cb (GigAddressCompletion *self,
                                              guint position,
                                              GtkListView *list_view)
{
  g_autoptr (GigHistoryPage) page = NULL;

  g_assert (GIG_IS_ADDRESS_COMPLETION (self));

  page = g_list_model_get_item (G_LIST_MODEL (self->selection), position);

  g_signal_emit (self, signals[ACTIVATE], 0,
                 gig_history_page_get_uri (page));
}

static void
gig_address_completion_dispose (GObject *object)
{
  GigAddressCompletion *self = (GigAddressCompletion *) object;

  g_assert (GIG_IS_ADDRESS_COMPLETION (self));

  gtk_widget_dispose_template (GTK_WIDGET (self), GIG_TYPE_ADDRESS_COMPLETION);

  G_OBJECT_CLASS (gig_address_completion_parent_class)->dispose (object);
}

static void
gig_address_completion_class_init (GigAddressCompletionClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->dispose = gig_address_completion_dispose;

  signals[ACTIVATE] =
      g_signal_new ("activate",
                    G_OBJECT_CLASS_TYPE (object_class),
                    G_SIGNAL_RUN_LAST,
                    0,
                    NULL, NULL,
                    NULL,
                    G_TYPE_NONE,
                    1,
                    G_TYPE_STRING);

  gtk_widget_class_set_template_from_resource (widget_class, "/com/github/obyknovenius/Gig/gig-address-completion.ui");

  gtk_widget_class_bind_template_child (widget_class, GigAddressCompletion, selection);

  gtk_widget_class_bind_template_callback (widget_class, gig_address_completion_list_view_activate_cb);

  g_type_ensure (GIG_TYPE_ADDRESS_COMPLETION_ROW);
}

static void
gig_address_completion_init (GigAddressCompletion *self)
{
  gtk_widget_init_template (GTK_WIDGET (self));

  gtk_popover_set_offset (GTK_POPOVER (self), 0, 6);
}

void
gig_address_completion_complete (GigAddressCompletion *self,
                                 const gchar *text)
{
  GigHistoryService *history_service;
  g_autoptr (GListModel) pages = NULL;
  g_autoptr (GError) error = NULL;

  g_return_if_fail (GIG_IS_ADDRESS_COMPLETION (self));
  g_return_if_fail (text != NULL);

  if (text[0] == '\0')
    {
      gtk_popover_popdown (GTK_POPOVER (self));
      return;
    }

  history_service = gig_application_get_history_service (GIG_APPLICATION_DEFAULT);

  pages = gig_history_service_find_most_visited (history_service, text, 5, &error);
  if (!pages)
    {
      g_warning ("Could not find most visited pages: %s", error->message);
      gtk_popover_popdown (GTK_POPOVER (self));
      return;
    }

  gtk_single_selection_set_model (self->selection, pages);

  if (g_list_model_get_n_items (pages) > 0)
    gtk_popover_popup (GTK_POPOVER (self));
  else
    gtk_popover_popdown (GTK_POPOVER (self));
}
