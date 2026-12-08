#include "gig-address-entry.h"

typedef struct
{
  GtkWindow *window;
  GigAddressEntry *entry;
  GtkWidget *button;
} Fixture;

static GtkWidget *
get_child (Fixture *fixture,
           const gchar *name)
{
  return GTK_WIDGET (gtk_widget_get_template_child (GTK_WIDGET (fixture->entry),
                                                    GIG_TYPE_ADDRESS_ENTRY,
                                                    name));
}

static void
fixture_set_up (Fixture *fixture,
                gconstpointer user_data)
{
  GtkWidget *box;

  fixture->window = GTK_WINDOW (gtk_window_new ());
  fixture->entry = g_object_new (GIG_TYPE_ADDRESS_ENTRY, NULL);
  fixture->button = gtk_button_new ();

  box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
  gtk_box_append (GTK_BOX (box), GTK_WIDGET (fixture->entry));
  gtk_box_append (GTK_BOX (box), fixture->button);
  gtk_window_set_child (fixture->window, box);
}

static void
fixture_tear_down (Fixture *fixture,
                   gconstpointer user_data)
{
  gtk_window_destroy (fixture->window);
}

static void
test_find_icon (Fixture *fixture,
                gconstpointer user_data)
{
  GtkWidget *text = get_child (fixture, "text");
  GtkWidget *find_icon = get_child (fixture, "find_icon");

  /* Empty: shown whether focused or not. */
  g_assert_cmpstr (gtk_editable_get_text (GTK_EDITABLE (fixture->entry)), ==, "");

  gtk_widget_grab_focus (fixture->button);
  g_assert_true (gtk_window_get_focus (fixture->window) != text);
  g_assert_true (gtk_widget_get_visible (find_icon));

  gtk_widget_grab_focus (GTK_WIDGET (fixture->entry));
  g_assert_true (gtk_window_get_focus (fixture->window) == text);
  g_assert_true (gtk_widget_get_visible (find_icon));

  /* With a URI: shown only when focused. */
  gig_address_entry_set_uri (fixture->entry, "https://example.com/");
  g_assert_cmpstr (gtk_editable_get_text (GTK_EDITABLE (fixture->entry)), ==, "https://example.com/");
  g_assert_true (gtk_widget_get_visible (find_icon));

  gtk_widget_grab_focus (fixture->button);
  g_assert_true (gtk_window_get_focus (fixture->window) != text);
  g_assert_false (gtk_widget_get_visible (find_icon));

  gtk_widget_grab_focus (GTK_WIDGET (fixture->entry));
  g_assert_true (gtk_window_get_focus (fixture->window) == text);
  g_assert_true (gtk_widget_get_visible (find_icon));

  /* Edited: shown whether focused or not. */
  gtk_editable_set_text (GTK_EDITABLE (fixture->entry), "https://example.com/foo");
  g_assert_true (gtk_widget_get_visible (find_icon));

  gtk_widget_grab_focus (fixture->button);
  g_assert_true (gtk_window_get_focus (fixture->window) != text);
  g_assert_true (gtk_widget_get_visible (find_icon));

  gtk_widget_grab_focus (GTK_WIDGET (fixture->entry));
  g_assert_true (gtk_window_get_focus (fixture->window) == text);
  g_assert_true (gtk_widget_get_visible (find_icon));
}

int
main (int argc,
      char *argv[])
{
  gtk_test_init (&argc, &argv, NULL);

  g_test_add ("/address-entry/find-icon", Fixture, NULL,
              fixture_set_up, test_find_icon, fixture_tear_down);

  return g_test_run ();
}
