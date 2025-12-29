using Gtk;

public class SimpleTextEditor : Gtk.Dialog {
    private TextView text_view;
    private string file_path;
    
    public signal void save_requested(string content);
    
    public SimpleTextEditor(string title, string path) {
        Object(title: title);
        this.file_path = path;
        setup_ui();
    }
    
    private void setup_ui() {
        this.set_default_size(600, 400);
        this.destroy_with_parent = true;
        
        // Add buttons
        this.add_button("Cancel", Gtk.ResponseType.CANCEL);
        this.add_button("Save", Gtk.ResponseType.OK);
        
        // Create text view
        text_view = new TextView();
        text_view.wrap_mode = WrapMode.WORD;
        text_view.pixels_above_lines = 2;
        text_view.pixels_below_lines = 2;
        
        // Put text view in a scrolled window
        var scrolled = new ScrolledWindow(null, null);
        scrolled.set_policy(PolicyType.AUTOMATIC, PolicyType.AUTOMATIC);
        scrolled.add(text_view);
        
        // Add to dialog content area
        var content_area = this.get_content_area();
        var box = content_area as Gtk.Box;
        if (box != null) {
            box.pack_start(scrolled, true, true, 0);
            box.set_border_width(5);
        }
        
        this.response.connect(on_response);
    }
    
    public void set_text(string text) {
        var buffer = text_view.get_buffer();
        buffer.set_text(text, -1);
    }
    
    public string get_text() {
        var buffer = text_view.get_buffer();
        Gtk.TextIter start, end;
        buffer.get_start_iter(out start);
        buffer.get_end_iter(out end);
        return buffer.get_text(start, end, false);
    }
    
    private void on_response(Gtk.Dialog dialog, int response_id) {
        if (response_id == Gtk.ResponseType.OK) {
            save_requested(get_text());
        }
        this.destroy();
    }
    
    public string get_file_path() {
        return file_path;
    }
}