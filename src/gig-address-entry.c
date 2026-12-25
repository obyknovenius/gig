#include "gig-address-entry.h"

#include "gig-address-completion.h"
#include "gig-uri-utils.h"

#define NATURAL_WIDTH 640
#define TEXT_FADE_WIDTH 18.0f
#define PROGRESS_ANIMATION_DURATION 250
#define PROGRESS_HIDE_DELAY 500

struct _GigAddressEntry
{
  GtkWidget parent_instance;

  GtkText *text;
  GtkImage *find_icon;
  GtkImage *security_level_icon;
  GtkImage *clear_icon;
  GtkImage *go_icon;
  GtkProgressBar *progress_bar;
  GigAddressCompletion *completion;

  gchar *uri;
  PangoAttrList *uri_attributes;

  GigSecurityLevel security_level;

  gdouble progress_fraction;
  AdwAnimation *progress_animation;
  guint hide_progress_timeout_id;

  gboolean contains_focus;
  gboolean modified;

  gboolean select_all;
  gint click_position;
};

G_DEFINE_FINAL_TYPE (GigAddressEntry, gig_address_entry, GTK_TYPE_WIDGET)

enum
{
  ACTIVATE,
  N_SIGNALS
};

static guint signals[N_SIGNALS];

static void gig_address_entry_select_all (GigAddressEntry *self);

static void gig_address_entry_text_changed_cb (GigAddressEntry *self,
                                               GtkText *text);

static gboolean
gig_address_entry_shows_uri (GigAddressEntry *self)
{
  g_assert (GIG_IS_ADDRESS_ENTRY (self));

  return self->uri && self->uri[0] != '\0' && !self->contains_focus && !self->modified;
}

static void
gig_address_entry_set_text (GigAddressEntry *self,
                            const gchar *text)
{
  g_assert (GIG_IS_ADDRESS_ENTRY (self));

  g_signal_handlers_block_by_func (self->text,
                                   G_CALLBACK (gig_address_entry_text_changed_cb),
                                   self);

  gtk_editable_set_text (GTK_EDITABLE (self->text), text ? text : "");

  if (gtk_widget_has_focus (GTK_WIDGET (self->text)))
    gig_address_entry_select_all (self);

  g_signal_handlers_unblock_by_func (self->text,
                                     G_CALLBACK (gig_address_entry_text_changed_cb),
                                     self);
}

static void
gig_address_entry_update_appearance (GigAddressEntry *self)
{
  gboolean shows_uri;
  gboolean has_text;
  PangoAttrList *attributes;

  g_assert (GIG_IS_ADDRESS_ENTRY (self));

  shows_uri = gig_address_entry_shows_uri (self);
  has_text = gtk_text_get_text_length (self->text) > 0;
  attributes = shows_uri ? self->uri_attributes : NULL;

  if (gtk_text_get_attributes (self->text) != attributes)
    gtk_text_set_attributes (self->text, attributes);

  gtk_widget_set_visible (GTK_WIDGET (self->find_icon), !shows_uri);
  gtk_widget_set_visible (GTK_WIDGET (self->security_level_icon), shows_uri);
  gtk_widget_set_visible (GTK_WIDGET (self->clear_icon),
                          self->contains_focus && !self->modified && has_text);
  gtk_widget_set_visible (GTK_WIDGET (self->go_icon), self->modified && has_text);
  gtk_widget_set_visible (GTK_WIDGET (self->progress_bar),
                          shows_uri && self->progress_fraction > 0.0);
}

static void
gig_address_entry_update_completion (GigAddressEntry *self)
{
  g_assert (GIG_IS_ADDRESS_ENTRY (self));

  if (self->contains_focus && self->modified)
    gig_address_completion_complete (self->completion,
                                     gtk_editable_get_text (GTK_EDITABLE (self->text)));
  else
    gtk_popover_popdown (GTK_POPOVER (self->completion));
}

static void
gig_address_entry_update_uri_attributes (GigAddressEntry *self)
{
  g_autoptr (PangoAttrList) attributes = NULL;

  g_assert (GIG_IS_ADDRESS_ENTRY (self));

  if (self->uri && self->uri[0] != '\0')
    {
      PangoAttribute *attribute;
      GdkRGBA color;
      gfloat dim_opacity = 0.55;
      g_autofree gchar *domain = NULL;
      guint start_index = 0, end_index = 0;

      attributes = pango_attr_list_new ();

      gtk_widget_get_color (GTK_WIDGET (self), &color);
      attribute = pango_attr_foreground_alpha_new (
          CLAMP (color.alpha * dim_opacity * 65535. + 0.5, 0, 65535));
      pango_attr_list_insert (attributes, attribute);

      domain = gig_uri_get_base_domain (self->uri, &start_index, &end_index);
      if (domain)
        {
          attribute = pango_attr_foreground_alpha_new (0);
          attribute->start_index = start_index;
          attribute->end_index = end_index;
          pango_attr_list_insert (attributes, attribute);
        }
    }

  g_clear_pointer (&self->uri_attributes, pango_attr_list_unref);
  self->uri_attributes = g_steal_pointer (&attributes);
}

static void
gig_address_entry_set_contains_focus (GigAddressEntry *self,
                                      gboolean contains_focus)
{
  g_assert (GIG_IS_ADDRESS_ENTRY (self));

  if (self->contains_focus == contains_focus)
    return;

  self->contains_focus = contains_focus;

  if (!contains_focus)
    gtk_editable_select_region (GTK_EDITABLE (self->text), 0, 0);

  gig_address_entry_update_appearance (self);
  gig_address_entry_update_completion (self);
}

static void
gig_address_entry_update_contains_focus (GigAddressEntry *self)
{
  GtkRoot *root;
  GtkWidget *focus = NULL;

  g_assert (GIG_IS_ADDRESS_ENTRY (self));

  root = gtk_widget_get_root (GTK_WIDGET (self));

  if (GTK_IS_WINDOW (root))
    focus = gtk_window_get_focus (GTK_WINDOW (root));

  gig_address_entry_set_contains_focus (self,
                                        focus && gtk_widget_is_ancestor (focus, GTK_WIDGET (self)));
}

static void
gig_address_entry_select_all (GigAddressEntry *self)
{
  g_assert (GIG_IS_ADDRESS_ENTRY (self));

  gtk_editable_select_region (GTK_EDITABLE (self->text), -1, 0);
}

static void
gig_address_entry_activate (GigAddressEntry *self,
                            const gchar *uri)
{
  g_assert (GIG_IS_ADDRESS_ENTRY (self));

  gig_address_entry_set_uri (self, uri);
  gig_address_entry_reset (self);

  g_signal_emit (self, signals[ACTIVATE], 0, uri);
}

static void
gig_address_entry_notify_window_focus_widget_cb (GigAddressEntry *self,
                                                 GParamSpec *pspec,
                                                 GtkWindow *window)
{
  g_assert (GIG_IS_ADDRESS_ENTRY (self));

  gig_address_entry_update_contains_focus (self);
}

static void
gig_address_entry_text_click_pressed_cb (GigAddressEntry *self,
                                         gint n_press,
                                         gdouble x,
                                         gdouble y,
                                         GtkGestureClick *gesture_click)
{
  g_assert (GIG_IS_ADDRESS_ENTRY (self));

  switch (n_press)
    {
    case 1:
      self->select_all = !gtk_widget_has_focus (GTK_WIDGET (self->text));
      self->click_position = -1;
      break;

    case 2:
      if (self->click_position >= 0)
        gtk_editable_set_position (GTK_EDITABLE (self->text), self->click_position);
      self->click_position = -1;
      break;

    case 3:
      gtk_gesture_set_state (GTK_GESTURE (gesture_click), GTK_EVENT_SEQUENCE_CLAIMED);
      gig_address_entry_select_all (self);
      gtk_event_controller_reset (GTK_EVENT_CONTROLLER (gesture_click));
      break;

    default:
      break;
    }
}

static gboolean
gig_address_entry_text_key_pressed_cb (GigAddressEntry *self,
                                       guint keyval,
                                       guint keycode,
                                       GdkModifierType state,
                                       GtkEventControllerKey *controller)
{
  g_assert (GIG_IS_ADDRESS_ENTRY (self));

  if (state & (GDK_SHIFT_MASK | GDK_CONTROL_MASK | GDK_ALT_MASK | GDK_SUPER_MASK))
    return GDK_EVENT_PROPAGATE;

  switch (keyval)
    {
    case GDK_KEY_Down:
    case GDK_KEY_KP_Down:
      if (gig_address_completion_select_next (self->completion))
        return GDK_EVENT_STOP;
      break;

    case GDK_KEY_Up:
    case GDK_KEY_KP_Up:
      if (gig_address_completion_select_previous (self->completion))
        return GDK_EVENT_STOP;
      break;

    default:
      break;
    }

  return GDK_EVENT_PROPAGATE;
}

static gboolean
gig_address_entry_text_event_cb (GigAddressEntry *self,
                                 GdkEvent *event,
                                 GtkEventControllerLegacy *controller)
{
  g_assert (GIG_IS_ADDRESS_ENTRY (self));

  if (gdk_event_get_event_type (event) != GDK_BUTTON_RELEASE)
    return GDK_EVENT_PROPAGATE;

  if (gdk_button_event_get_button (event) != GDK_BUTTON_PRIMARY)
    return GDK_EVENT_PROPAGATE;

  if (self->select_all && !gtk_editable_get_selection_bounds (GTK_EDITABLE (self->text), NULL, NULL))
    {
      self->click_position = gtk_editable_get_position (GTK_EDITABLE (self->text));
      gig_address_entry_select_all (self);
    }

  self->select_all = FALSE;

  return GDK_EVENT_PROPAGATE;
}

static void
gig_address_entry_text_changed_cb (GigAddressEntry *self,
                                   GtkText *text)
{
  g_assert (GIG_IS_ADDRESS_ENTRY (self));

  self->modified = TRUE;

  gig_address_entry_update_appearance (self);
  gig_address_entry_update_completion (self);
}

static void
gig_address_entry_text_activate_cb (GigAddressEntry *self,
                                    GtkText *widget)
{
  const gchar *text;
  g_autofree gchar *uri = NULL;

  g_assert (GIG_IS_ADDRESS_ENTRY (self));

  if (gig_address_completion_activate_selected (self->completion))
    return;

  text = gtk_editable_get_text (GTK_EDITABLE (widget));
  if (text[0] == '\0')
    return;

  uri = gig_uri_from_text (text);

  gig_address_entry_activate (self, uri);
}

static void
gig_address_entry_clear_released_cb (GigAddressEntry *self,
                                     gint n_press,
                                     gdouble x,
                                     gdouble y,
                                     GtkGestureClick *gesture_click)
{
  g_assert (GIG_IS_ADDRESS_ENTRY (self));

  gtk_editable_delete_text (GTK_EDITABLE (self->text), 0, -1);
}

static void
gig_address_entry_go_released_cb (GigAddressEntry *self,
                                  gint n_press,
                                  gdouble x,
                                  gdouble y,
                                  GtkGestureClick *gesture_click)
{
  const gchar *text;
  g_autofree gchar *uri = NULL;

  g_assert (GIG_IS_ADDRESS_ENTRY (self));

  text = gtk_editable_get_text (GTK_EDITABLE (self->text));
  if (text[0] == '\0')
    return;

  uri = gig_uri_from_text (text);

  gig_address_entry_activate (self, uri);
}

static void
gig_address_entry_completion_activate_cb (GigAddressEntry *self,
                                          const gchar *uri,
                                          GigAddressCompletion *completion)
{
  g_assert (GIG_IS_ADDRESS_ENTRY (self));

  gig_address_entry_activate (self, uri);
}

static void
gig_address_entry_hide_progress_cb (gpointer user_data)
{
  GigAddressEntry *self = GIG_ADDRESS_ENTRY (user_data);

  g_assert (GIG_IS_ADDRESS_ENTRY (self));

  self->hide_progress_timeout_id = 0;

  gig_address_entry_set_progress_fraction (self, 0.0, FALSE);
}

static void
gig_address_entry_schedule_hide_progress (GigAddressEntry *self)
{
  g_assert (GIG_IS_ADDRESS_ENTRY (self));

  g_clear_handle_id (&self->hide_progress_timeout_id, g_source_remove);

  if (self->progress_fraction == 1.0)
    self->hide_progress_timeout_id = g_timeout_add_once (PROGRESS_HIDE_DELAY,
                                                         gig_address_entry_hide_progress_cb,
                                                         self);
}

static void
gig_address_entry_dispose (GObject *object)
{
  GigAddressEntry *self = GIG_ADDRESS_ENTRY (object);
  GtkWidget *child;

  g_assert (GIG_IS_ADDRESS_ENTRY (self));

  g_clear_handle_id (&self->hide_progress_timeout_id, g_source_remove);
  g_clear_object (&self->progress_animation);

  gtk_widget_dispose_template (GTK_WIDGET (self), GIG_TYPE_ADDRESS_ENTRY);

  while ((child = gtk_widget_get_first_child (GTK_WIDGET (self))))
    gtk_widget_unparent (child);

  G_OBJECT_CLASS (gig_address_entry_parent_class)->dispose (object);
}

static void
gig_address_entry_finalize (GObject *object)
{
  GigAddressEntry *self = GIG_ADDRESS_ENTRY (object);

  g_assert (GIG_IS_ADDRESS_ENTRY (self));

  g_clear_pointer (&self->uri, g_free);
  g_clear_pointer (&self->uri_attributes, pango_attr_list_unref);

  G_OBJECT_CLASS (gig_address_entry_parent_class)->finalize (object);
}

static void
gig_address_entry_root (GtkWidget *widget)
{
  GigAddressEntry *self = GIG_ADDRESS_ENTRY (widget);
  GtkRoot *root;

  g_assert (GIG_IS_ADDRESS_ENTRY (self));

  GTK_WIDGET_CLASS (gig_address_entry_parent_class)->root (widget);

  root = gtk_widget_get_root (widget);

  if (GTK_IS_WINDOW (root))
    {
      gig_address_entry_update_contains_focus (self);

      g_signal_connect_object (root,
                               "notify::focus-widget",
                               G_CALLBACK (gig_address_entry_notify_window_focus_widget_cb),
                               self,
                               G_CONNECT_SWAPPED);
    }
}

static void
gig_address_entry_unroot (GtkWidget *widget)
{
  GigAddressEntry *self = GIG_ADDRESS_ENTRY (widget);
  GtkRoot *root;

  g_assert (GIG_IS_ADDRESS_ENTRY (self));

  root = gtk_widget_get_root (widget);

  if (GTK_IS_WINDOW (root))
    g_signal_handlers_disconnect_by_func (root,
                                          gig_address_entry_notify_window_focus_widget_cb,
                                          self);

  gig_address_entry_set_contains_focus (self, FALSE);

  GTK_WIDGET_CLASS (gig_address_entry_parent_class)->unroot (widget);
}

static void
gig_address_entry_measure_icon (GtkWidget *icon,
                                GtkOrientation orientation,
                                gint *minimum,
                                gint *natural)
{
  gint icon_minimum, icon_natural;

  if (!gtk_widget_should_layout (icon))
    return;

  gtk_widget_measure (icon, orientation, -1,
                      &icon_minimum, &icon_natural, NULL, NULL);

  if (orientation == GTK_ORIENTATION_HORIZONTAL)
    {
      *minimum += icon_minimum;
      *natural += icon_natural;
    }
  else
    {
      *minimum = MAX (*minimum, icon_minimum);
      *natural = MAX (*natural, icon_natural);
    }
}

static void
gig_address_entry_measure (GtkWidget *widget,
                           GtkOrientation orientation,
                           gint for_size,
                           gint *minimum,
                           gint *natural,
                           gint *minimum_baseline,
                           gint *natural_baseline)
{
  GigAddressEntry *self = GIG_ADDRESS_ENTRY (widget);

  g_assert (GIG_IS_ADDRESS_ENTRY (self));

  gtk_widget_measure (GTK_WIDGET (self->text), orientation, for_size,
                      minimum, natural, minimum_baseline, natural_baseline);

  gig_address_entry_measure_icon (GTK_WIDGET (self->find_icon),
                                  orientation, minimum, natural);

  gig_address_entry_measure_icon (GTK_WIDGET (self->security_level_icon),
                                  orientation, minimum, natural);

  gig_address_entry_measure_icon (GTK_WIDGET (self->clear_icon),
                                  orientation, minimum, natural);

  gig_address_entry_measure_icon (GTK_WIDGET (self->go_icon),
                                  orientation, minimum, natural);

  if (orientation == GTK_ORIENTATION_HORIZONTAL)
    *natural = MAX (*minimum, NATURAL_WIDTH);

  if (orientation == GTK_ORIENTATION_VERTICAL &&
      gtk_widget_should_layout (GTK_WIDGET (self->progress_bar)))
    {
      gint progress_bar_minimum, progress_bar_natural;

      gtk_widget_measure (GTK_WIDGET (self->progress_bar), orientation, -1,
                          &progress_bar_minimum, &progress_bar_natural, NULL, NULL);

      *minimum = MAX (*minimum, progress_bar_minimum);
      *natural = MAX (*natural, progress_bar_natural);
    }
}

static void
gig_address_entry_allocate_icon (GtkWidget *icon,
                                 gboolean at_start,
                                 gint height,
                                 gint baseline,
                                 gint *start,
                                 gint *end)
{
  GtkAllocation allocation;
  gint icon_width;
  gint x;

  if (!gtk_widget_should_layout (icon))
    return;

  gtk_widget_measure (icon, GTK_ORIENTATION_HORIZONTAL, height,
                      NULL, &icon_width, NULL, NULL);

  if (at_start)
    {
      x = *start;
      *start += icon_width;
    }
  else
    {
      *end -= icon_width;
      x = *end;
    }

  allocation.x = x;
  allocation.y = 0;
  allocation.width = icon_width;
  allocation.height = height;

  gtk_widget_size_allocate (icon, &allocation, baseline);
}

static void
gig_address_entry_size_allocate (GtkWidget *widget,
                                 gint width,
                                 gint height,
                                 gint baseline)
{
  GigAddressEntry *self = GIG_ADDRESS_ENTRY (widget);
  GtkWidget *text;
  GtkWidget *progress_bar;
  GtkAllocation text_allocation;
  graphene_rect_t bounds;
  gboolean rtl;
  gint start = 0;
  gint end = width;

  g_assert (GIG_IS_ADDRESS_ENTRY (self));

  text = GTK_WIDGET (self->text);
  progress_bar = GTK_WIDGET (self->progress_bar);

  rtl = gtk_widget_get_direction (widget) == GTK_TEXT_DIR_RTL;

  if (!gtk_widget_compute_bounds (widget, widget, &bounds))
    g_assert_not_reached ();
  graphene_rect_round_extents (&bounds, &bounds);

  gig_address_entry_allocate_icon (GTK_WIDGET (self->find_icon), !rtl,
                                   height, baseline, &start, &end);

  gig_address_entry_allocate_icon (GTK_WIDGET (self->security_level_icon), !rtl,
                                   height, baseline, &start, &end);

  gig_address_entry_allocate_icon (GTK_WIDGET (self->clear_icon), rtl,
                                   height, baseline, &start, &end);

  gig_address_entry_allocate_icon (GTK_WIDGET (self->go_icon), rtl,
                                   height, baseline, &start, &end);

  text_allocation.x = start;
  text_allocation.y = 0;
  text_allocation.width = MAX (end - start, 0);
  text_allocation.height = height;

  gtk_widget_size_allocate (text, &text_allocation, baseline);

  if (gtk_widget_should_layout (progress_bar))
    {
      GtkAllocation progress_bar_allocation;
      gint progress_bar_height;

      gtk_widget_measure (progress_bar, GTK_ORIENTATION_VERTICAL, -1,
                          NULL, &progress_bar_height, NULL, NULL);

      progress_bar_allocation.x = bounds.origin.x;
      progress_bar_allocation.y = bounds.origin.y + bounds.size.height - progress_bar_height;
      progress_bar_allocation.width = bounds.size.width;
      progress_bar_allocation.height = progress_bar_height;

      gtk_widget_size_allocate (progress_bar, &progress_bar_allocation, -1);
    }

  gtk_widget_set_size_request (GTK_WIDGET (self->completion), bounds.size.width, -1);

  if (gtk_widget_get_visible (GTK_WIDGET (self->completion)))
    gtk_popover_present (GTK_POPOVER (self->completion));
}

static void
gig_address_entry_snapshot_text (GigAddressEntry *self,
                                 GtkWidget *text,
                                 GtkSnapshot *snapshot)
{
  g_autoptr (PangoLayout) layout = NULL;
  graphene_rect_t text_bounds;
  gint uri_width;
  gfloat text_right;
  GskColorStop text_fade_stops[] = {
    { .offset = 0, .color = { .alpha = 1 } },
    { .offset = 1, .color = { .alpha = 0 } },
  };

  g_assert (GIG_IS_ADDRESS_ENTRY (self));
  g_assert (GTK_IS_TEXT (text));
  g_assert (GTK_IS_SNAPSHOT (snapshot));

  if (!gig_address_entry_shows_uri (self))
    {
      gtk_widget_snapshot_child (GTK_WIDGET (self), text, snapshot);
      return;
    }

  if (!gtk_widget_compute_bounds (text, GTK_WIDGET (self), &text_bounds))
    g_assert_not_reached ();

  layout = gtk_widget_create_pango_layout (text, self->uri);
  pango_layout_get_pixel_size (layout, &uri_width, NULL);

  if (uri_width <= text_bounds.size.width)
    {
      gtk_widget_snapshot_child (GTK_WIDGET (self), text, snapshot);
      return;
    }

  text_right = text_bounds.origin.x + text_bounds.size.width;

  gtk_snapshot_push_mask (snapshot, GSK_MASK_MODE_INVERTED_ALPHA);

  gtk_snapshot_append_linear_gradient (snapshot,
                                       &GRAPHENE_RECT_INIT (text_right - TEXT_FADE_WIDTH, text_bounds.origin.y,
                                                            TEXT_FADE_WIDTH, text_bounds.size.height),
                                       &GRAPHENE_POINT_INIT (text_right, 0),
                                       &GRAPHENE_POINT_INIT (text_right - TEXT_FADE_WIDTH, 0),
                                       text_fade_stops,
                                       G_N_ELEMENTS (text_fade_stops));

  gtk_snapshot_pop (snapshot);

  gtk_widget_snapshot_child (GTK_WIDGET (self), text, snapshot);

  gtk_snapshot_pop (snapshot);
}

static void
gig_address_entry_snapshot (GtkWidget *widget,
                            GtkSnapshot *snapshot)
{
  GigAddressEntry *self = (GigAddressEntry *) widget;
  GtkWidget *child;
  GtkWidget *text;

  g_assert (GIG_IS_ADDRESS_ENTRY (self));

  text = GTK_WIDGET (self->text);

  for (child = gtk_widget_get_first_child (widget);
       child;
       child = gtk_widget_get_next_sibling (child))
    {
      if (child == text)
        gig_address_entry_snapshot_text (self, text, snapshot);
      else
        gtk_widget_snapshot_child (widget, child, snapshot);
    }
}

static gboolean
gig_address_entry_grab_focus (GtkWidget *widget)
{
  GigAddressEntry *self = (GigAddressEntry *) widget;

  g_assert (GIG_IS_ADDRESS_ENTRY (self));

  return gtk_widget_grab_focus (GTK_WIDGET (self->text));
}

static void
gig_address_entry_css_changed (GtkWidget *widget,
                               GtkCssStyleChange *change)
{
  GigAddressEntry *self = (GigAddressEntry *) widget;

  g_assert (GIG_IS_ADDRESS_ENTRY (self));

  GTK_WIDGET_CLASS (gig_address_entry_parent_class)->css_changed (widget, change);

  gig_address_entry_update_uri_attributes (self);
  gig_address_entry_update_appearance (self);
}

static void
gig_address_entry_class_init (GigAddressEntryClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->dispose = gig_address_entry_dispose;
  object_class->finalize = gig_address_entry_finalize;

  widget_class->root = gig_address_entry_root;
  widget_class->unroot = gig_address_entry_unroot;
  widget_class->measure = gig_address_entry_measure;
  widget_class->size_allocate = gig_address_entry_size_allocate;
  widget_class->snapshot = gig_address_entry_snapshot;
  widget_class->grab_focus = gig_address_entry_grab_focus;
  widget_class->css_changed = gig_address_entry_css_changed;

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

  gtk_widget_class_set_template_from_resource (widget_class, "/com/github/obyknovenius/Gig/gig-address-entry.ui");
  gtk_widget_class_set_css_name (widget_class, "entry");
  gtk_widget_class_set_accessible_role (widget_class, GTK_ACCESSIBLE_ROLE_SEARCH_BOX);

  gtk_widget_class_bind_template_child (widget_class, GigAddressEntry, text);
  gtk_widget_class_bind_template_child (widget_class, GigAddressEntry, find_icon);
  gtk_widget_class_bind_template_child (widget_class, GigAddressEntry, security_level_icon);
  gtk_widget_class_bind_template_child (widget_class, GigAddressEntry, clear_icon);
  gtk_widget_class_bind_template_child (widget_class, GigAddressEntry, go_icon);
  gtk_widget_class_bind_template_child (widget_class, GigAddressEntry, progress_bar);
  gtk_widget_class_bind_template_child (widget_class, GigAddressEntry, completion);

  gtk_widget_class_bind_template_callback (widget_class, gig_address_entry_text_click_pressed_cb);
  gtk_widget_class_bind_template_callback (widget_class, gig_address_entry_text_key_pressed_cb);
  gtk_widget_class_bind_template_callback (widget_class, gig_address_entry_text_event_cb);
  gtk_widget_class_bind_template_callback (widget_class, gig_address_entry_text_changed_cb);
  gtk_widget_class_bind_template_callback (widget_class, gig_address_entry_text_activate_cb);
  gtk_widget_class_bind_template_callback (widget_class, gig_address_entry_clear_released_cb);
  gtk_widget_class_bind_template_callback (widget_class, gig_address_entry_go_released_cb);
  gtk_widget_class_bind_template_callback (widget_class, gig_address_entry_completion_activate_cb);

  g_type_ensure (GIG_TYPE_ADDRESS_COMPLETION);
}

static void
gig_address_entry_init (GigAddressEntry *self)
{
  AdwAnimationTarget *progress_animation_target;

  gtk_widget_init_template (GTK_WIDGET (self));

  self->click_position = -1;

  progress_animation_target =
      adw_property_animation_target_new (G_OBJECT (self->progress_bar), "fraction");
  self->progress_animation =
      adw_timed_animation_new (GTK_WIDGET (self), 0.0, 0.0, PROGRESS_ANIMATION_DURATION,
                               progress_animation_target);
  adw_timed_animation_set_easing (ADW_TIMED_ANIMATION (self->progress_animation),
                                  ADW_LINEAR);
  g_signal_connect_object (self->progress_animation,
                           "done",
                           G_CALLBACK (gig_address_entry_schedule_hide_progress),
                           self,
                           G_CONNECT_SWAPPED);

  gig_address_entry_update_appearance (self);
}

void
gig_address_entry_set_uri (GigAddressEntry *self,
                           const gchar *uri)
{
  g_return_if_fail (GIG_IS_ADDRESS_ENTRY (self));

  if (!g_set_str (&self->uri, uri))
    return;

  gig_address_entry_update_uri_attributes (self);

  if (!self->modified)
    gig_address_entry_set_text (self, self->uri);

  gig_address_entry_update_appearance (self);
}

void
gig_address_entry_reset (GigAddressEntry *self)
{
  g_return_if_fail (GIG_IS_ADDRESS_ENTRY (self));

  self->modified = FALSE;

  gig_address_entry_set_text (self, self->uri);

  gig_address_entry_update_appearance (self);
  gig_address_entry_update_completion (self);
}

void
gig_address_entry_set_security_level (GigAddressEntry *self,
                                      GigSecurityLevel security_level)
{
  const gchar *icon_name = NULL;

  g_return_if_fail (GIG_IS_ADDRESS_ENTRY (self));

  if (self->security_level == security_level)
    return;

  self->security_level = security_level;

  switch (security_level)
    {
    case GIG_SECURITY_LEVEL_SECURE:
      icon_name = "channel-secure-symbolic";
      break;

    case GIG_SECURITY_LEVEL_INSECURE:
      icon_name = "channel-insecure-symbolic";
      break;

    default:
      break;
    }

  gtk_image_set_from_icon_name (GTK_IMAGE (self->security_level_icon), icon_name);
}

void
gig_address_entry_set_progress_fraction (GigAddressEntry *self,
                                         gdouble fraction,
                                         gboolean animate)
{
  g_return_if_fail (GIG_IS_ADDRESS_ENTRY (self));

  fraction = CLAMP (fraction, 0.0, 1.0);

  if (self->progress_fraction != fraction)
    {
      AdwTimedAnimation *animation = ADW_TIMED_ANIMATION (self->progress_animation);
      gdouble displayed_fraction = gtk_progress_bar_get_fraction (self->progress_bar);

      self->progress_fraction = fraction;

      adw_timed_animation_set_value_from (animation, displayed_fraction);
      adw_timed_animation_set_value_to (animation, fraction);
      adw_animation_play (self->progress_animation);

      if (fraction < displayed_fraction)
        animate = FALSE;
    }

  if (!animate)
    adw_animation_skip (self->progress_animation);

  gig_address_entry_update_appearance (self);
}
