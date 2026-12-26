#include "gig-floating-bar.h"

/* Extra space above the bar where the pointer already pushes it away. */
#define POINTER_MARGIN 24

struct _GigFloatingBar
{
  GtkWidget parent_instance;

  GtkRevealer *revealer;
  GtkLabel *label;

  GtkEventController *motion_controller;
  graphene_point_t pointer;

  gboolean constrained;
  gboolean flipped;

  guint show_timeout_id;
  guint hide_timeout_id;
};

G_DEFINE_FINAL_TYPE (GigFloatingBar, gig_floating_bar, GTK_TYPE_WIDGET)

static int
gig_floating_bar_compute_content_width (GigFloatingBar *self,
                                        int width,
                                        gboolean constrained)
{
  int minimum, natural;

  g_assert (GIG_IS_FLOATING_BAR (self));

  gtk_widget_measure (GTK_WIDGET (self->revealer), GTK_ORIENTATION_HORIZONTAL, -1,
                      &minimum, &natural, NULL, NULL);

  if (constrained)
    width /= 2;

  return MAX (minimum, MIN (natural, width));
}

static gboolean
gig_floating_bar_would_cover_pointer (GigFloatingBar *self,
                                      gboolean constrained,
                                      gboolean flipped)
{
  gboolean rtl;
  int parent_height, content_height;
  int width, content_width;

  g_assert (GIG_IS_FLOATING_BAR (self));

  /* Assumes the bar fills the bottom edge of its parent. */
  parent_height = gtk_widget_get_height (gtk_widget_get_parent (GTK_WIDGET (self)));

  /* Measure the label, because the revealer's height changes as it animates. */
  gtk_widget_measure (GTK_WIDGET (self->label), GTK_ORIENTATION_VERTICAL, -1,
                      NULL, &content_height, NULL, NULL);

  if (self->pointer.y < parent_height - content_height - POINTER_MARGIN)
    return FALSE;

  width = gtk_widget_get_width (GTK_WIDGET (self));
  content_width = gig_floating_bar_compute_content_width (self, width, constrained);

  rtl = gtk_widget_get_direction (GTK_WIDGET (self)) == GTK_TEXT_DIR_RTL;

  if (flipped != rtl)
    return self->pointer.x >= width - content_width;

  return self->pointer.x < content_width;
}

static void
gig_floating_bar_update_placement (GigFloatingBar *self)
{
  gboolean constrained, flipped;

  g_assert (GIG_IS_FLOATING_BAR (self));

  /* To avoid distracting movement, stay constrained until the next show, and
   * only switch sides when the pointer reaches the bar. */
  constrained = self->constrained || gig_floating_bar_would_cover_pointer (self, FALSE, FALSE);
  flipped = self->flipped;

  if (constrained && gig_floating_bar_would_cover_pointer (self, TRUE, flipped))
    flipped = !flipped;

  if (self->constrained == constrained && self->flipped == flipped)
    return;

  self->constrained = constrained;
  self->flipped = flipped;

  gtk_widget_queue_allocate (GTK_WIDGET (self));
}

static void
gig_floating_bar_motion_cb (GigFloatingBar *self,
                            double x,
                            double y,
                            GtkEventControllerMotion *controller)
{
  g_assert (GIG_IS_FLOATING_BAR (self));

  self->pointer = GRAPHENE_POINT_INIT (x, y);

  if (gtk_revealer_get_reveal_child (self->revealer))
    gig_floating_bar_update_placement (self);
}

static void
gig_floating_bar_show_timeout_cb (gpointer user_data)
{
  GigFloatingBar *self = user_data;

  g_assert (GIG_IS_FLOATING_BAR (self));

  self->show_timeout_id = 0;

  /* If the bar is still fading out, leave it where it is. */
  if (!gtk_revealer_get_child_revealed (self->revealer))
    {
      self->constrained = FALSE;
      self->flipped = FALSE;
      gtk_widget_queue_allocate (GTK_WIDGET (self));
    }

  gig_floating_bar_update_placement (self);

  gtk_revealer_set_reveal_child (self->revealer, TRUE);
}

static void
gig_floating_bar_hide_timeout_cb (gpointer user_data)
{
  GigFloatingBar *self = user_data;

  g_assert (GIG_IS_FLOATING_BAR (self));

  self->hide_timeout_id = 0;
  gtk_revealer_set_reveal_child (self->revealer, FALSE);
}

static void
gig_floating_bar_dispose (GObject *object)
{
  GigFloatingBar *self = (GigFloatingBar *) object;

  g_assert (GIG_IS_FLOATING_BAR (self));

  g_clear_handle_id (&self->show_timeout_id, g_source_remove);
  g_clear_handle_id (&self->hide_timeout_id, g_source_remove);

  gtk_widget_dispose_template (GTK_WIDGET (self), GIG_TYPE_FLOATING_BAR);

  G_OBJECT_CLASS (gig_floating_bar_parent_class)->dispose (object);
}

static void
gig_floating_bar_root (GtkWidget *widget)
{
  GigFloatingBar *self = (GigFloatingBar *) widget;

  g_assert (GIG_IS_FLOATING_BAR (self));

  GTK_WIDGET_CLASS (gig_floating_bar_parent_class)->root (widget);

  /* The bar can't be targeted, so watch the pointer from the parent. */
  gtk_widget_add_controller (gtk_widget_get_parent (widget),
                             g_object_ref (self->motion_controller));
}

static void
gig_floating_bar_unroot (GtkWidget *widget)
{
  GigFloatingBar *self = (GigFloatingBar *) widget;

  g_assert (GIG_IS_FLOATING_BAR (self));

  gtk_widget_remove_controller (gtk_widget_get_parent (widget), self->motion_controller);

  GTK_WIDGET_CLASS (gig_floating_bar_parent_class)->unroot (widget);
}

static void
gig_floating_bar_measure (GtkWidget *widget,
                          GtkOrientation orientation,
                          int for_size,
                          int *minimum,
                          int *natural,
                          int *minimum_baseline,
                          int *natural_baseline)
{
  GigFloatingBar *self = (GigFloatingBar *) widget;

  g_assert (GIG_IS_FLOATING_BAR (self));

  gtk_widget_measure (GTK_WIDGET (self->revealer), orientation, -1,
                      minimum, natural, NULL, NULL);
}

static void
gig_floating_bar_size_allocate (GtkWidget *widget,
                                int width,
                                int height,
                                int baseline)
{
  GigFloatingBar *self = (GigFloatingBar *) widget;
  gboolean rtl;
  GtkAllocation allocation;

  g_assert (GIG_IS_FLOATING_BAR (self));

  rtl = gtk_widget_get_direction (widget) == GTK_TEXT_DIR_RTL;

  allocation.width = gig_floating_bar_compute_content_width (self, width, self->constrained);
  allocation.height = height;
  allocation.x = self->flipped != rtl ? width - allocation.width : 0;
  allocation.y = 0;

  gtk_widget_size_allocate (GTK_WIDGET (self->revealer), &allocation, -1);
}

static void
gig_floating_bar_class_init (GigFloatingBarClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->dispose = gig_floating_bar_dispose;

  widget_class->root = gig_floating_bar_root;
  widget_class->unroot = gig_floating_bar_unroot;
  widget_class->measure = gig_floating_bar_measure;
  widget_class->size_allocate = gig_floating_bar_size_allocate;

  gtk_widget_class_set_template_from_resource (widget_class, "/com/github/obyknovenius/Gig/gig-floating-bar.ui");
  gtk_widget_class_set_css_name (widget_class, "floatingbar");

  gtk_widget_class_bind_template_child (widget_class, GigFloatingBar, revealer);
  gtk_widget_class_bind_template_child (widget_class, GigFloatingBar, label);
  gtk_widget_class_bind_template_child (widget_class, GigFloatingBar, motion_controller);

  gtk_widget_class_bind_template_callback (widget_class, gig_floating_bar_motion_cb);
}

static void
gig_floating_bar_init (GigFloatingBar *self)
{
  gtk_widget_init_template (GTK_WIDGET (self));
}

void
gig_floating_bar_set_text (GigFloatingBar *self,
                           const gchar *text)
{
  gboolean revealed;

  g_return_if_fail (GIG_IS_FLOATING_BAR (self));

  revealed = gtk_revealer_get_reveal_child (self->revealer);

  if (text && text[0] != '\0')
    {
      gtk_label_set_text (self->label, text);

      g_clear_handle_id (&self->hide_timeout_id, g_source_remove);

      if (revealed)
        gig_floating_bar_update_placement (self);
      else if (self->show_timeout_id == 0)
        self->show_timeout_id = g_timeout_add_once (80, gig_floating_bar_show_timeout_cb, self);
    }
  else
    {
      g_clear_handle_id (&self->show_timeout_id, g_source_remove);

      if (revealed && self->hide_timeout_id == 0)
        self->hide_timeout_id = g_timeout_add_once (250, gig_floating_bar_hide_timeout_cb, self);
    }
}
