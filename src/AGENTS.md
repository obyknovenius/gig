# Code style

## Vfunc overrides in `class_init`

Assign `GObjectClass` overrides before any other class's overrides, in this order:

```c
object_class->constructed = gig_foo_constructed;
object_class->dispose = gig_foo_dispose;
object_class->finalize = gig_foo_finalize;
object_class->get_property = gig_foo_get_property;
object_class->set_property = gig_foo_set_property;
```

Then assign `GtkWidgetClass` overrides, following the widget's lifecycle:

```c
widget_class->root = gig_foo_root;
widget_class->unroot = gig_foo_unroot;
widget_class->realize = gig_foo_realize;
widget_class->unrealize = gig_foo_unrealize;
widget_class->map = gig_foo_map;
widget_class->unmap = gig_foo_unmap;
widget_class->compute_expand = gig_foo_compute_expand;
widget_class->get_request_mode = gig_foo_get_request_mode;
widget_class->measure = gig_foo_measure;
widget_class->size_allocate = gig_foo_size_allocate;
widget_class->snapshot = gig_foo_snapshot;
widget_class->focus = gig_foo_focus;
widget_class->grab_focus = gig_foo_grab_focus;
widget_class->css_changed = gig_foo_css_changed;
widget_class->direction_changed = gig_foo_direction_changed;
```

Leave out the ones a class doesn't override, and keep the rest in this order.

## Property flags

Pass `G_PARAM_STATIC_STRINGS` for every property.

Also pass `G_PARAM_EXPLICIT_NOTIFY` for writable properties that aren't construct-only. Their setters return early when the value doesn't change, and notify only when it does:

```c
properties[PROP_TITLE] =
    g_param_spec_string ("title",
                         NULL, NULL,
                         NULL,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);
```

```c
void
gig_foo_set_title (GigFoo *self,
                   const gchar *title)
{
  g_return_if_fail (GIG_IS_FOO (self));

  if (!g_set_str (&self->title, title))
    return;

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_TITLE]);
}
```

Without `G_PARAM_EXPLICIT_NOTIFY`, GObject emits `notify` on every `g_object_set ()`, even when the value stays the same.

Read-only properties don't need `G_PARAM_EXPLICIT_NOTIFY`, since GObject never sets them. Call `g_object_notify_by_pspec ()` wherever their value changes.

## Argument checks

Guard public functions, the ones declared in a header, with `g_return_if_fail ()` or `g_return_val_if_fail ()`:

```c
void
gig_foo_set_title (GigFoo *self,
                   const gchar *title)
{
  g_return_if_fail (GIG_IS_FOO (self));
  ...
}
```

Check arguments of private functions, including vfunc overrides and signal callbacks, with `g_assert ()`:

```c
static void
gig_foo_dispose (GObject *object)
{
  GigFoo *self = (GigFoo *) object;

  g_assert (GIG_IS_FOO (self));
  ...
}
```

Don't check arguments in `class_init` or `_init` functions. The type system always calls them with the right class or instance.

## Template children

A widget with a template calls `gtk_widget_dispose_template ()` in `dispose`. That only unparents children bound with `gtk_widget_class_bind_template_child ()`. If the template has direct children without an ID, also unparent whatever is left, or GTK warns that the widget still has children when it is finalized:

```c
static void
gig_foo_dispose (GObject *object)
{
  GigFoo *self = (GigFoo *) object;
  GtkWidget *child;

  g_assert (GIG_IS_FOO (self));

  gtk_widget_dispose_template (GTK_WIDGET (self), GIG_TYPE_FOO);

  while ((child = gtk_widget_get_first_child (GTK_WIDGET (self))))
    gtk_widget_unparent (child);

  G_OBJECT_CLASS (gig_foo_parent_class)->dispose (object);
}
```

## Layout managers

Set a templated widget's layout manager in its `.blp`, with its properties, instead of calling `gtk_widget_class_set_layout_manager_type ()` in `class_init`:

```blp
template $GigFoo: Gtk.Widget {
    layout-manager: Gtk.BoxLayout {
        orientation: vertical;
    };

    ...
}
```

## Boolean names

Name boolean struct fields, and the locals and parameters that mirror them, with a bare adjective or participle, without an `is_` prefix, as GTK and libadwaita mostly do:

```c
gboolean visible;
gboolean expanded;
```

Use `has_`, `can_` or a similar prefix when the bare word would mean something else, such as `has_text` next to a `text` field. Keep `is_` for nouns, such as `is_separator`.

Functions that return a boolean do use `is_`, `can_` or `has_`, whichever reads as a question: `gig_foo_is_visible ()`, `gig_foo_can_reload ()`.
