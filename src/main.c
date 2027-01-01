
#include <stdint.h>
#include <time.h>

#include <gtk/gtk.h>

#define APP_ID "com.github.stvnhu.flash_anzan"
#define WINDOW_TITLE "Flash Anzan"
#define WINDOW_WIDTH 960
#define WINDOW_HEIGHT 540

typedef struct {
  guint timeout_loop_id;
  uint32_t total;
  uint8_t digits_per_number;
  uint16_t number_of_numbers;
} global_data_t;

static global_data_t global_data = {0};

static void on_ended(GObject *object, GParamSpec *pspec, gpointer user_data)
{
  g_object_unref(object);
}

static void play_beep(void)
{
  GtkMediaStream *stream = gtk_media_file_new_for_resource("/com/github/stvnhu/flash_anzan/audio/beep.wav");
  gtk_media_stream_set_volume(stream, 0.6);
  g_signal_connect(stream, "notify::ended", G_CALLBACK(on_ended), NULL);
  gtk_media_stream_play(stream);
}

static gboolean flash_label(gpointer user_data)
{
  gtk_widget_set_opacity(user_data, 1);
}

static gboolean update_number_display(gpointer user_data)
{
  GtkStack *stack = GTK_STACK(user_data);
  GtkWidget *box = gtk_stack_get_child_by_name(stack, "page2");
  GtkWidget *number_display = gtk_widget_get_first_child(box);

  if (global_data.number_of_numbers == 0)
    {
      gtk_stack_set_visible_child_name(stack, "page3");
      return G_SOURCE_REMOVE;
    }

  uint32_t num = (rand() % 9) + 1;

  for (uint8_t i = 1; i < global_data.digits_per_number; ++i)
    {
      num *= 10;
      num += (rand() % 10);
    }

  global_data.total += num;

  char *text = g_strdup_printf("%i", num);
  gtk_label_set_text(GTK_LABEL(number_display), text);
  g_free(text);

  gtk_widget_set_opacity(number_display, 0);
  g_timeout_add(100, flash_label, number_display);

  play_beep();

  --global_data.number_of_numbers;

  return G_SOURCE_CONTINUE;
}

// do not use button parameter, function is called from multiple buttons
static void start_flash_anzan(GtkButton *button, gpointer user_data)
{
  GtkStack *stack = GTK_STACK(user_data);
  gtk_stack_set_visible_child_name(stack, "page2");

  GtkGrid *grid = GTK_GRID(gtk_stack_get_child_by_name(stack, "page1"));
  GtkSpinButton *digits_per_number = GTK_SPIN_BUTTON(gtk_grid_get_child_at(grid, 1, 0));
  GtkSpinButton *time_per_number = GTK_SPIN_BUTTON(gtk_grid_get_child_at(grid, 1, 1));
  GtkSpinButton *number_of_numbers = GTK_SPIN_BUTTON(gtk_grid_get_child_at(grid, 1, 2));

  global_data.digits_per_number = (uint8_t)gtk_spin_button_get_value(digits_per_number);
  guint time_per_number_value = (guint)(1000 * (gtk_spin_button_get_value(time_per_number)));
  global_data.number_of_numbers = (uint16_t)gtk_spin_button_get_value(number_of_numbers);

  GtkWidget *box = gtk_stack_get_child_by_name(stack, "page2");
  GtkWidget *number_display = gtk_widget_get_first_child(box);

  global_data.total = 0;

  if (update_number_display(stack) == G_SOURCE_CONTINUE)
    {
      global_data.timeout_loop_id = g_timeout_add(time_per_number_value, update_number_display, stack);
    }
}

static void cancel_button_clicked(GtkButton *button, gpointer user_data)
{
  gtk_stack_set_visible_child_name(GTK_STACK(user_data), "page1");
  g_source_remove(global_data.timeout_loop_id);
}

static void submit_button_clicked(GtkButton *button, gpointer user_data)
{
  GtkGrid *grid = GTK_GRID(user_data);
  GtkEntry *entry = GTK_ENTRY(gtk_grid_get_child_at(grid, 1, 0));
  GtkLabel *label = GTK_LABEL(gtk_grid_get_child_at(grid, 0, 1));

  const gchar *text = gtk_editable_get_text(GTK_EDITABLE(entry));
  guint64 converted = g_ascii_strtoull(text, NULL, 10);

  PangoAttrList *attrs = pango_attr_list_new();

  if ((uint32_t)converted == global_data.total)
    {
      pango_attr_list_insert(attrs, pango_attr_foreground_new(0, 25700, 0));
      gtk_label_set_text(label, "Correct");
    }
  else
    {
      pango_attr_list_insert(attrs, pango_attr_foreground_new(65535, 0, 0));
      gtk_label_set_text(label, "Wrong");
    }

  gtk_label_set_attributes(label, attrs);
  pango_attr_list_unref(attrs);
}

static void reset_page3(gpointer user_data)
{
  GtkStack *stack = GTK_STACK(user_data);
  GtkGrid *grid = GTK_GRID(gtk_stack_get_child_by_name(stack, "page3"));

  GtkWidget *entry = gtk_grid_get_child_at(grid, 1, 0);
  gtk_editable_set_text(GTK_EDITABLE(entry), "");

  GtkLabel *label = GTK_LABEL(gtk_grid_get_child_at(grid, 0, 1));
  gtk_label_set_text(label, NULL);
}

static void retry_button_clicked(GtkButton *button, gpointer user_data)
{
  reset_page3(user_data);
  start_flash_anzan(button, user_data);
}

static void menu_button_clicked(GtkButton *button, gpointer user_data)
{
  reset_page3(user_data);

  GtkStack *stack = GTK_STACK(user_data);
  gtk_stack_set_visible_child_name(stack, "page1");
}

static void create_row(GtkWidget *grid,
		       uint8_t row_counter,
		       double spin_opts[], // {min, max, increment, default}
		       char *name)
{
  GtkWidget *label = gtk_label_new(name);
  gtk_widget_set_halign(label, GTK_ALIGN_END);
  gtk_grid_attach(GTK_GRID(grid), label, 0, row_counter, 1, 1);

  GtkWidget *spin_button = gtk_spin_button_new_with_range(spin_opts[0], spin_opts[1], spin_opts[2]);
  gtk_spin_button_set_numeric(GTK_SPIN_BUTTON(spin_button), TRUE);
  gtk_spin_button_set_value(GTK_SPIN_BUTTON(spin_button), spin_opts[3]);
  gtk_grid_attach(GTK_GRID(grid), spin_button, 1, row_counter, 1, 1);
}

static void create_page1(GtkWidget *stack)
{
  GtkWidget *grid = gtk_grid_new();
  gtk_widget_set_halign(grid, GTK_ALIGN_CENTER);
  gtk_widget_set_valign(grid, GTK_ALIGN_CENTER);
  gtk_grid_set_row_spacing(GTK_GRID(grid), 10);
  gtk_grid_set_column_spacing(GTK_GRID(grid), 5);
  gtk_stack_add_named(GTK_STACK(stack), grid, "page1");

  uint8_t row_counter = 0;

  create_row(grid, row_counter++, (double[]){1.0, 10.0, 1.0, 1.0}, "Digits per number:");
  create_row(grid, row_counter++, (double[]){0.2, 10.0, 0.1, 3}, "Speed (seconds):");
  create_row(grid, row_counter++, (double[]){1, 1000, 5, 5}, "Numbers to display:");

  GtkWidget *box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
  gtk_widget_set_halign(box, GTK_ALIGN_CENTER);
  gtk_widget_set_valign(box, GTK_ALIGN_CENTER);
  gtk_widget_set_margin_top(box, 20);
  gtk_grid_attach(GTK_GRID(grid), box, 0, row_counter++, 2, 1);

  GtkWidget *button = gtk_button_new_with_label("Start");
  gtk_widget_set_size_request(button, 200, 30);
  g_signal_connect(button, "clicked", G_CALLBACK(start_flash_anzan), stack);
  gtk_box_append(GTK_BOX(box), button);
}

static void create_page2(GtkWidget *stack)
{
  GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 30);
  gtk_widget_set_halign(box, GTK_ALIGN_CENTER);
  gtk_widget_set_valign(box, GTK_ALIGN_CENTER);
  gtk_stack_add_named(GTK_STACK(stack), box, "page2");

  GtkWidget *number_display = gtk_label_new(NULL);
  gtk_box_append(GTK_BOX(box), number_display);

  PangoAttrList *attrs = pango_attr_list_new();
  pango_attr_list_insert(attrs, pango_attr_scale_new(10.0));
  gtk_label_set_attributes(GTK_LABEL(number_display), attrs);
  pango_attr_list_unref(attrs);

  GtkWidget *button = gtk_button_new_with_label("Cancel");
  gtk_widget_set_size_request(button, 200, 30);
  g_signal_connect(button, "clicked", G_CALLBACK(cancel_button_clicked), stack);
  gtk_box_append(GTK_BOX(box), button);
}

static void create_page3(GtkWidget *stack)
{
  GtkWidget *grid = gtk_grid_new();
  gtk_widget_set_halign(grid, GTK_ALIGN_CENTER);
  gtk_widget_set_valign(grid, GTK_ALIGN_CENTER);
  gtk_grid_set_row_spacing(GTK_GRID(grid), 10);
  gtk_grid_set_column_spacing(GTK_GRID(grid), 5);
  gtk_stack_add_named(GTK_STACK(stack), grid, "page3");

  GtkWidget *entry_label = gtk_label_new("Answer:");
  gtk_widget_set_halign(entry_label, GTK_ALIGN_END);
  gtk_grid_attach(GTK_GRID(grid), entry_label, 0, 0, 1, 1);

  GtkWidget *entry = gtk_entry_new();
  gtk_grid_attach(GTK_GRID(grid), entry, 1, 0, 1, 1);

  GtkWidget *submit_button = gtk_button_new_with_label("Submit");
  g_signal_connect(submit_button, "clicked", G_CALLBACK(submit_button_clicked), grid);
  gtk_grid_attach(GTK_GRID(grid), submit_button, 2, 0, 1, 1);

  GtkWidget *response_label = gtk_label_new(NULL);
  gtk_widget_set_halign(response_label, GTK_ALIGN_CENTER);
  gtk_widget_set_margin_top(response_label, 10);
  gtk_widget_set_margin_bottom(response_label, 10);
  gtk_grid_attach(GTK_GRID(grid), response_label, 0, 1, 3, 1);

  GtkWidget *box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
  gtk_widget_set_halign(box, GTK_ALIGN_CENTER);
  gtk_widget_set_valign(box, GTK_ALIGN_CENTER);
  gtk_grid_attach(GTK_GRID(grid), box, 0, 2, 3, 1);

  GtkWidget *retry_button = gtk_button_new_with_label("Retry");
  gtk_widget_set_size_request(retry_button, 120, 30);
  g_signal_connect(retry_button, "clicked", G_CALLBACK(retry_button_clicked), stack);
  gtk_box_append(GTK_BOX(box), retry_button);

  GtkWidget *menu_button = gtk_button_new_with_label("Menu");
  gtk_widget_set_size_request(menu_button, 120, 30);
  g_signal_connect(menu_button, "clicked", G_CALLBACK(menu_button_clicked), stack);
  gtk_box_append(GTK_BOX(box), menu_button);
}

static void activate(GtkApplication *app, gpointer user_data)
{
  GtkWidget *window = gtk_application_window_new(app);
  gtk_window_set_title(GTK_WINDOW(window), WINDOW_TITLE);
  gtk_window_set_default_size(GTK_WINDOW(window), WINDOW_WIDTH, WINDOW_HEIGHT);

  GtkWidget *stack = gtk_stack_new();
  gtk_window_set_child(GTK_WINDOW(window), stack);

  create_page1(stack);
  create_page2(stack);
  create_page3(stack);

  gtk_window_present(GTK_WINDOW(window));
}

int main(int argc, char *argv[])
{
  srand(time(NULL));

  GtkApplication *app = gtk_application_new(APP_ID, G_APPLICATION_DEFAULT_FLAGS);
  g_signal_connect(app, "activate", G_CALLBACK(activate), NULL);
  int status = g_application_run(G_APPLICATION(app), argc, argv);
  g_object_unref(app);
  return status;
}
