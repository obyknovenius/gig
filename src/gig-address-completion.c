#include "gig-address-completion.h"

#include "gig-address-completion-row.h"
#include "gig-application.h"
#include "history/gig-history-page.h"
#include "history/gig-history-service.h"

struct _GigAddressCompletion
{
  GtkPopover parent_instance;

  GtkListView *list_view;
  GtkSingleSelection *selection;

  gdouble pointer_x;
  gdouble pointer_y;
};

G_DEFINE_FINAL_TYPE (GigAddressCompletion, gig_address_completion, GTK_TYPE_POPOVER)

enum
{
  ACTIVATE,
  N_SIGNALS
};

static guint signals[N_SIGNALS];

static void
gig_address_completion_activate (GigAddressCompletion *self,
                                 guint position)
{
  g_autoptr (GigHistoryPage) page = NULL;

  g_assert (GIG_IS_ADDRESS_COMPLETION (self));
  g_assert (position != GTK_INVALID_LIST_POSITION);

  page = g_list_model_get_item (G_LIST_MODEL (self->selection), position);

  g_signal_emit (self, signals[ACTIVATE], 0, gig_history_page_get_uri (page));
}

static void
gig_address_completion_list_view_activate_cb (GigAddressCompletion *self,
                                              guint position,
                                              GtkListView *list_view)
{
  g_assert (GIG_IS_ADDRESS_COMPLETION (self));

  gig_address_completion_activate (self, position);
}

static void
gig_address_completion_list_view_enter_cb (GigAddressCompletion *self,
                                           gdouble x,
                                           gdouble y,
                                           GtkEventControllerMotion *controller)
{
  g_assert (GIG_IS_ADDRESS_COMPLETION (self));

  /* This runs before the row's own enter handler, which selects the row
   * when single-click-activate is on. Turn it off so that a popover
   * appearing under a resting pointer doesn't select anything; the first
   * real motion or click turns it back on. */
  gtk_list_view_set_single_click_activate (self->list_view, FALSE);

  self->pointer_x = x;
  self->pointer_y = y;
}

static void
gig_address_completion_list_view_motion_cb (GigAddressCompletion *self,
                                            gdouble x,
                                            gdouble y,
                                            GtkEventControllerMotion *controller)
{
  GtkWidget *widget;

  g_assert (GIG_IS_ADDRESS_COMPLETION (self));

  /* GTK synthesizes a motion event when the layout changes under a
   * pointer that didn't move, e.g. after the selection changed from the
   * keyboard. Only reselect when the pointer actually moved. */
  if (x == self->pointer_x && y == self->pointer_y)
    return;

  self->pointer_x = x;
  self->pointer_y = y;

  gtk_list_view_set_single_click_activate (self->list_view, TRUE);

  widget = gtk_widget_pick (GTK_WIDGET (self->list_view), x, y, GTK_PICK_DEFAULT);
  if (widget)
    gtk_widget_activate_action (widget, "listitem.select", "(bb)", FALSE, FALSE);
}

static void
gig_address_completion_list_view_leave_cb (GigAddressCompletion *self,
                                           GtkEventControllerMotion *controller)
{
  g_assert (GIG_IS_ADDRESS_COMPLETION (self));

  gtk_single_selection_set_selected (self->selection, GTK_INVALID_LIST_POSITION);
}

static void
gig_address_completion_list_view_pressed_cb (GigAddressCompletion *self,
                                             gint n_press,
                                             gdouble x,
                                             gdouble y,
                                             GtkGestureClick *gesture)
{
  g_assert (GIG_IS_ADDRESS_COMPLETION (self));

  /* A click is as deliberate as moving the pointer: let it activate. */
  gtk_list_view_set_single_click_activate (self->list_view, TRUE);

  /* Only watching; leave the click to the row. */
  gtk_gesture_set_state (GTK_GESTURE (gesture), GTK_EVENT_SEQUENCE_DENIED);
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

  gtk_widget_class_bind_template_child (widget_class, GigAddressCompletion, list_view);
  gtk_widget_class_bind_template_child (widget_class, GigAddressCompletion, selection);

  gtk_widget_class_bind_template_callback (widget_class, gig_address_completion_list_view_activate_cb);
  gtk_widget_class_bind_template_callback (widget_class, gig_address_completion_list_view_enter_cb);
  gtk_widget_class_bind_template_callback (widget_class, gig_address_completion_list_view_motion_cb);
  gtk_widget_class_bind_template_callback (widget_class, gig_address_completion_list_view_leave_cb);
  gtk_widget_class_bind_template_callback (widget_class, gig_address_completion_list_view_pressed_cb);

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

  /* The rows under a resting pointer get rebuilt and receive an enter
   * event of their own, but the list view doesn't. Stop them from
   * selecting until the pointer actually moves or clicks. */
  gtk_list_view_set_single_click_activate (self->list_view, FALSE);

  if (g_list_model_get_n_items (pages) > 0)
    gtk_popover_popup (GTK_POPOVER (self));
  else
    gtk_popover_popdown (GTK_POPOVER (self));
}

gboolean
gig_address_completion_select_next (GigAddressCompletion *self)
{
  guint position;
  guint n_items;

  g_return_val_if_fail (GIG_IS_ADDRESS_COMPLETION (self), FALSE);

  if (!gtk_widget_get_visible (GTK_WIDGET (self)))
    return FALSE;

  position = gtk_single_selection_get_selected (self->selection);
  n_items = g_list_model_get_n_items (G_LIST_MODEL (self->selection));

  if (position == GTK_INVALID_LIST_POSITION)
    position = 0;
  else if (position == n_items - 1)
    position = GTK_INVALID_LIST_POSITION;
  else
    position++;

  gtk_single_selection_set_selected (self->selection, position);

  return TRUE;
}

gboolean
gig_address_completion_select_previous (GigAddressCompletion *self)
{
  guint position;
  guint n_items;

  g_return_val_if_fail (GIG_IS_ADDRESS_COMPLETION (self), FALSE);

  if (!gtk_widget_get_visible (GTK_WIDGET (self)))
    return FALSE;

  position = gtk_single_selection_get_selected (self->selection);
  n_items = g_list_model_get_n_items (G_LIST_MODEL (self->selection));

  if (position == GTK_INVALID_LIST_POSITION)
    position = n_items - 1;
  else if (position == 0)
    position = GTK_INVALID_LIST_POSITION;
  else
    position--;

  gtk_single_selection_set_selected (self->selection, position);

  return TRUE;
}

gboolean
gig_address_completion_activate_selected (GigAddressCompletion *self)
{
  guint position;

  g_return_val_if_fail (GIG_IS_ADDRESS_COMPLETION (self), FALSE);

  if (!gtk_widget_get_visible (GTK_WIDGET (self)))
    return FALSE;

  position = gtk_single_selection_get_selected (self->selection);
  if (position == GTK_INVALID_LIST_POSITION)
    return FALSE;

  gig_address_completion_activate (self, position);

  return TRUE;
}
