#include <gtk/gtk.h>
#include <glib.h>
#include <stdint.h>

// Global progress bar and label for callback
static GtkProgressBar* g_progress_bar = NULL;
static GtkLabel* g_status_label = NULL;

// Forward declaration
static gboolean update_progress_ui(gpointer data);

// Set progress UI elements (called from Vala)
void sf_burner_set_progress_ui(void* progress_bar, void* status_label) {
    g_progress_bar = (GtkProgressBar*)progress_bar;
    g_status_label = (GtkLabel*)status_label;
}

// Clear progress UI elements
void sf_burner_clear_progress_ui(void) {
    g_progress_bar = NULL;
    g_status_label = NULL;
}

// Update UI function called from main thread
static gboolean update_progress_ui(gpointer data) {
    int percent_x100 = GPOINTER_TO_INT(data);
    double fraction = (double)percent_x100 / 10000.0;
    
    if (g_progress_bar != NULL) {
        gtk_progress_bar_set_fraction(g_progress_bar, fraction);
    }
    
    if (g_status_label != NULL) {
        char* text = g_strdup_printf("Burning: %.1f%%", fraction * 100);
        gtk_label_set_text(g_status_label, text);
        g_free(text);
    }
    
    return FALSE; // Remove source
}

// Progress callback function - called from C library (GUI mode)
void burn_progress_callback(size_t nCustomData, size_t nPos, size_t nMax) {
    if (g_progress_bar != NULL && g_status_label != NULL) {
        double fraction = (double)nPos / (double)nMax;

        // Update UI from main thread using gdk_threads_add_idle for GTK thread safety
        gdk_threads_add_idle((GSourceFunc)update_progress_ui, GINT_TO_POINTER((int)(fraction * 10000)));
    }
}

// Console progress callback - called from C library (console mode)
void console_burn_progress_callback(size_t nCustomData, size_t nPos, size_t nMax) {
    double percent = (double)nPos / (double)nMax * 100.0;
    printf("\rBurning progress: %.1f%% (%zu / %zu)", percent, nPos, nMax);
    fflush(stdout);
}

// Get console callback function pointer (for Vala)
void* get_console_burn_callback(void) {
    return (void*)console_burn_progress_callback;
}
