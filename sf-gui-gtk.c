#include <gtk/gtk.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sf-api.h"
#include "sf-utils.h"

#define MAX_PATH 512

// Global variables
static char current_path[MAX_PATH] = "0:\\";
static GtkWidget *window;
static GtkWidget *drive_entry;
static GtkWidget *password_entry;
static GtkWidget *file_list_view;
static GtkListStore *list_store;
static GtkWidget *status_bar;
static guint status_context_id;

// Function declarations
static void on_open_clicked(GtkWidget *widget, gpointer data);
static void on_refresh_clicked(GtkWidget *widget, gpointer data);
static void on_delete_clicked(GtkWidget *widget, gpointer data);
static void on_rename_clicked(GtkWidget *widget, gpointer data);
static void on_file_row_activated(GtkTreeView *tree_view, GtkTreePath *path, 
                                 GtkTreeViewColumn *column, gpointer user_data);
static void update_file_list();
static void update_status(const char *message);

// Function to update file list in the GUI
static void update_file_list() {
    GtkTreeIter iter;
    gtk_list_store_clear(list_store);
    
    char* file_list = malloc(BUFFER_SIZE);
    if (!file_list) {
        update_status("Memory allocation failed");
        return;
    }
    
    // Set separators for the file list format
    SFSetFileListSeparators("<DIR>", "<FILE>", " ", "\n");
    
    // Get the file list
    int result = SFGetFileList(current_path, file_list, BUFFER_SIZE - 1);
    if (result != 0) {
        char error_msg[256];
        snprintf(error_msg, sizeof(error_msg), "Error accessing directory: %s", current_path);
        update_status(error_msg);
        free(file_list);
        return;
    }
    
    // Make sure the string is null-terminated
    file_list[BUFFER_SIZE - 1] = '\0';
    
    char* line = strtok(file_list, "\n");
    while (line) {
        if (strncmp(line, "<DIR> ", 6) == 0) {
            // Directory
            gtk_list_store_append(list_store, &iter);
            gtk_list_store_set(list_store, &iter, 
                              0, "folder", 
                              1, line + 6,
                              2, 1, // is_dir
                              -1);
        } else if (strncmp(line, "<FILE> ", 7) == 0) {
            // File
            gtk_list_store_append(list_store, &iter);
            gtk_list_store_set(list_store, &iter, 
                              0, "file", 
                              1, line + 7,
                              2, 0, // is_dir
                              -1);
        }
        line = strtok(NULL, "\n");
    }
    
    free(file_list);
    
    char msg[256];
    snprintf(msg, sizeof(msg), "Showing contents of %s", current_path);
    update_status(msg);
}

// Function to update status bar
static void update_status(const char *message) {
    gtk_statusbar_pop(GTK_STATUSBAR(status_bar), status_context_id);
    gtk_statusbar_push(GTK_STATUSBAR(status_bar), status_context_id, message);
}

// Callback for open button
static void on_open_clicked(GtkWidget *widget, gpointer data) {
    const char *drive = gtk_entry_get_text(GTK_ENTRY(drive_entry));
    const char *password = gtk_entry_get_text(GTK_ENTRY(password_entry));
    
    if (strlen(drive) == 0) {
        update_status("Please specify a drive");
        return;
    }
    
    if (strlen(password) > 0) {
        set_password_value(password);
    } else {
        // Try to read default password
        read_default_password();
    }
    
    set_drive_name(drive);
    
    // Try to open the drive
    if (open_drive(drive) != 0) {
        update_status("Failed to open drive");
        return;
    }
    
    // Set current path
    snprintf(current_path, sizeof(current_path), "%s:\\", drive);
    
    update_file_list();
    update_status("Drive opened successfully");
}

// Callback for refresh button
static void on_refresh_clicked(GtkWidget *widget, gpointer data) {
    update_file_list();
}

// Callback for delete button
static void on_delete_clicked(GtkWidget *widget, gpointer data) {
    GtkTreeSelection *selection;
    GtkTreeModel *model;
    GtkTreeIter iter;
    gchar *filename;
    gint is_dir;
    
    selection = gtk_tree_view_get_selection(GTK_TREE_VIEW(file_list_view));
    
    if (gtk_tree_selection_get_selected(selection, &model, &iter)) {
        gtk_tree_model_get(model, &iter, 1, &filename, 2, &is_dir, -1);
        
        char full_path[MAX_PATH];
        snprintf(full_path, sizeof(full_path), "%s%s", current_path, filename);
        
        int result = SFDelete(full_path);
        if (result != 0) {
            char error_msg[256];
            snprintf(error_msg, sizeof(error_msg), "Failed to delete %s", filename);
            update_status(error_msg);
        } else {
            char success_msg[256];
            snprintf(success_msg, sizeof(success_msg), "Successfully deleted %s", filename);
            update_status(success_msg);
            update_file_list(); // Refresh the list
        }
        
        g_free(filename);
    } else {
        update_status("Please select a file or directory to delete");
    }
}

// Callback for rename button
static void on_rename_clicked(GtkWidget *widget, gpointer data) {
    GtkTreeSelection *selection;
    GtkTreeModel *model;
    GtkTreeIter iter;
    gchar *filename;
    gint is_dir;
    
    selection = gtk_tree_view_get_selection(GTK_TREE_VIEW(file_list_view));
    
    if (gtk_tree_selection_get_selected(selection, &model, &iter)) {
        gtk_tree_model_get(model, &iter, 1, &filename, 2, &is_dir, -1);
        
        // Get new name from user
        GtkWidget *dialog, *entry;
        GtkResponseType result;
        
        dialog = gtk_dialog_new_with_buttons("Rename File",
                                            GTK_WINDOW(window),
                                            GTK_DIALOG_MODAL,
                                            "Cancel", GTK_RESPONSE_CANCEL,
                                            "Rename", GTK_RESPONSE_OK,
                                            NULL);
        
        GtkWidget *content_area = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
        GtkWidget *label = gtk_label_new("Enter new name:");
        entry = gtk_entry_new();
        gtk_entry_set_text(GTK_ENTRY(entry), filename);
        
        gtk_box_pack_start(GTK_BOX(content_area), label, FALSE, FALSE, 5);
        gtk_box_pack_start(GTK_BOX(content_area), entry, FALSE, FALSE, 5);
        
        gtk_widget_show_all(dialog);
        result = gtk_dialog_run(GTK_DIALOG(dialog));
        
        if (result == GTK_RESPONSE_OK) {
            const char *new_name = gtk_entry_get_text(GTK_ENTRY(entry));
            
            if (strlen(new_name) > 0) {
                char old_path[MAX_PATH];
                char new_path[MAX_PATH];
                snprintf(old_path, sizeof(old_path), "%s%s", current_path, filename);
                snprintf(new_path, sizeof(new_path), "%s%s", current_path, new_name);
                
                int sf_result = SFRename(old_path, new_path);
                if (sf_result != 0) {
                    char error_msg[256];
                    snprintf(error_msg, sizeof(error_msg), "Failed to rename %s", filename);
                    update_status(error_msg);
                } else {
                    char success_msg[256];
                    snprintf(success_msg, sizeof(success_msg), "Successfully renamed %s to %s", filename, new_name);
                    update_status(success_msg);
                    update_file_list(); // Refresh the list
                }
            }
        }
        
        gtk_widget_destroy(dialog);
        g_free(filename);
    } else {
        update_status("Please select a file or directory to rename");
    }
}

// Callback for row activation (double-click)
static void on_file_row_activated(GtkTreeView *tree_view, GtkTreePath *path, 
                                 GtkTreeViewColumn *column, gpointer user_data) {
    GtkTreeModel *model;
    GtkTreeIter iter;
    gchar *filename;
    gint is_dir;
    
    model = gtk_tree_view_get_model(tree_view);
    
    if (gtk_tree_model_get_iter(model, &iter, path)) {
        gtk_tree_model_get(model, &iter, 1, &filename, 2, &is_dir, -1);
        
        if (is_dir) {
            // For directories, change to that directory
            char new_path[MAX_PATH];
            if (strcmp(filename, "..") == 0) {
                // Go up one level (simplified)
                snprintf(new_path, sizeof(new_path), "%s", current_path);
            } else {
                snprintf(new_path, sizeof(new_path), "%s%s\\", current_path, filename);
            }
            snprintf(current_path, sizeof(current_path), "%s", new_path);
            update_file_list();
        }
        
        g_free(filename);
    }
}

// Activate callback for the application
static void activate(GtkApplication *app, gpointer user_data) {
    // Create the main window
    window = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(window), "SF Storage Explorer");
    gtk_window_set_default_size(GTK_WINDOW(window), 800, 600);
    
    // Create the main vertical box
    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_container_add(GTK_CONTAINER(window), vbox);
    
    // Create the toolbar
    GtkWidget *toolbar = gtk_toolbar_new();
    gtk_box_pack_start(GTK_BOX(vbox), toolbar, FALSE, FALSE, 0);
    
    // Create the drive and password entry fields
    GtkWidget *drive_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
    GtkWidget *drive_label = gtk_label_new("Drive:");
    drive_entry = gtk_entry_new();
    gtk_entry_set_text(GTK_ENTRY(drive_entry), "0"); // Default drive
    
    GtkWidget *password_label = gtk_label_new("Password:");
    password_entry = gtk_entry_new();
    gtk_entry_set_visibility(GTK_ENTRY(password_entry), FALSE); // Hide password
    
    gtk_box_pack_start(GTK_BOX(drive_box), drive_label, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(drive_box), drive_entry, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(drive_box), password_label, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(drive_box), password_entry, FALSE, FALSE, 0);
    
    GtkWidget *open_button = gtk_button_new_with_label("Open");
    GtkWidget *refresh_button = gtk_button_new_with_label("Refresh");
    GtkWidget *delete_button = gtk_button_new_with_label("Delete");
    GtkWidget *rename_button = gtk_button_new_with_label("Rename");
    
    gtk_box_pack_start(GTK_BOX(drive_box), open_button, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(drive_box), refresh_button, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(drive_box), delete_button, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(drive_box), rename_button, FALSE, FALSE, 0);
    
    gtk_box_pack_start(GTK_BOX(vbox), drive_box, FALSE, FALSE, 0);
    
    // Connect signals
    g_signal_connect(open_button, "clicked", G_CALLBACK(on_open_clicked), NULL);
    g_signal_connect(refresh_button, "clicked", G_CALLBACK(on_refresh_clicked), NULL);
    g_signal_connect(delete_button, "clicked", G_CALLBACK(on_delete_clicked), NULL);
    g_signal_connect(rename_button, "clicked", G_CALLBACK(on_rename_clicked), NULL);
    
    // Create the file list view
    list_store = gtk_list_store_new(3, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_INT);
    file_list_view = gtk_tree_view_new_with_model(GTK_TREE_MODEL(list_store));
    
    // Create columns
    GtkCellRenderer *renderer;
    GtkTreeViewColumn *column;
    
    // Icon column
    renderer = gtk_cell_renderer_pixbuf_new();
    column = gtk_tree_view_column_new_with_attributes("Type", renderer, "icon-name", 0, NULL);
    gtk_tree_view_append_column(GTK_TREE_VIEW(file_list_view), column);
    
    // Name column
    renderer = gtk_cell_renderer_text_new();
    column = gtk_tree_view_column_new_with_attributes("Name", renderer, "text", 1, NULL);
    gtk_tree_view_append_column(GTK_TREE_VIEW(file_list_view), column);
    
    // Add the list view to a scrolled window
    GtkWidget *scrolled_window = gtk_scrolled_window_new(NULL, NULL);
    gtk_container_add(GTK_CONTAINER(scrolled_window), file_list_view);
    gtk_box_pack_start(GTK_BOX(vbox), scrolled_window, TRUE, TRUE, 0);
    
    // Connect row activation signal
    g_signal_connect(file_list_view, "row-activated", G_CALLBACK(on_file_row_activated), NULL);
    
    // Create status bar
    status_bar = gtk_statusbar_new();
    status_context_id = gtk_statusbar_get_context_id(GTK_STATUSBAR(status_bar), "SF Explorer");
    gtk_box_pack_start(GTK_BOX(vbox), status_bar, FALSE, FALSE, 0);
    
    // Show the window
    gtk_widget_show_all(window);
    
    update_status("Please enter drive and password, then click Open");
}

// Main function
int main(int argc, char *argv[]) {
    GtkApplication *app;
    int status;
    
    app = gtk_application_new("com.example.sf-gui-gtk", G_APPLICATION_FLAGS_NONE);
    g_signal_connect(app, "activate", G_CALLBACK(activate), NULL);
    status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);
    
    return status;
}