using Gtk;
using Gdk;

public class StorageFileList : Gtk.Box {
    public signal void file_activated(string path);
    public signal void directory_activated(string path);
    public signal void file_context_menu(Gdk.EventButton event, string path);
    public signal void file_selected(string path);
    
    private TreeView tree_view;
    private IconView icon_view;
    private Gtk.ListStore store;
    private ScrolledWindow scrolled;
    private CheckButton icon_view_check;
    private CheckButton detail_view_check;
    private bool is_icon_view = false;
    
    // Icon theme for file types
    private IconTheme icon_theme;
    
    public StorageFileList() {
        Object(orientation: Orientation.VERTICAL);
        icon_theme = IconTheme.get_default();
        setup_ui();
        setup_drag_drop();
    }
    
    private void setup_ui() {
        // View mode selection
        var view_box = new Box(Orientation.HORIZONTAL, 5);
        icon_view_check = new CheckButton.with_label("Icon View");
        detail_view_check = new CheckButton.with_label("Detail View");
        detail_view_check.set_active(true);
        
        icon_view_check.toggled.connect(on_view_mode_changed);
        detail_view_check.toggled.connect(on_view_mode_changed);
        
        view_box.pack_end(detail_view_check, false, false, 0);
        view_box.pack_end(icon_view_check, false, false, 0);
        view_box.set_margin_end(5);
        
        // Scrolled window for file list
        scrolled = new ScrolledWindow(null, null);
        scrolled.set_policy(PolicyType.AUTOMATIC, PolicyType.AUTOMATIC);
        scrolled.set_hexpand(true);
        scrolled.set_vexpand(true);
        
        // Create store with columns: name, type, size, date, path, icon
        store = new Gtk.ListStore(6, typeof(string), typeof(string), typeof(string), typeof(string), typeof(string), typeof(Pixbuf));
        
        // Create tree view
        tree_view = new TreeView.with_model(store);
        tree_view.set_hexpand(true);
        tree_view.set_vexpand(true);
        
        // Create icon view
        icon_view = new IconView.with_model(store);
        icon_view.set_text_column(0);
        icon_view.set_pixbuf_column(5);
        icon_view.set_hexpand(true);
        icon_view.set_vexpand(true);
        icon_view.set_selection_mode(SelectionMode.SINGLE);
        icon_view.item_activated.connect(on_icon_activated);
        
        // File list columns with icons
        var name_column = new TreeViewColumn();
        name_column.set_title("Name");
        var icon_renderer = new CellRendererPixbuf();
        var text_renderer = new CellRendererText();
        name_column.pack_start(icon_renderer, false);
        name_column.pack_start(text_renderer, true);
        name_column.add_attribute(icon_renderer, "pixbuf", 5);
        name_column.add_attribute(text_renderer, "text", 0);
        
        var type_column = new TreeViewColumn.with_attributes("Type", new CellRendererText(), "text", 1);
        var size_column = new TreeViewColumn.with_attributes("Size", new CellRendererText(), "text", 2);
        var date_column = new TreeViewColumn.with_attributes("Date", new CellRendererText(), "text", 3);
        
        name_column.sort_column_id = 0;
        type_column.sort_column_id = 1;
        size_column.sort_column_id = 2;
        date_column.sort_column_id = 3;
        
        tree_view.append_column(name_column);
        tree_view.append_column(type_column);
        tree_view.append_column(size_column);
        tree_view.append_column(date_column);
        
        // Enable sorting
        store.set_sort_func(0, sort_func_name);
        store.set_sort_func(1, sort_func_type);
        store.set_sort_func(2, sort_func_size);
        store.set_sort_func(3, sort_func_date);
        store.set_sort_column_id(0, SortType.ASCENDING);
        
        tree_view.headers_clickable = true;
        tree_view.row_activated.connect(on_row_activated);
        tree_view.button_press_event.connect(on_button_press);
        tree_view.get_selection().changed.connect(on_selection_changed);
        
        // Connect icon view selection
        icon_view.selection_changed.connect(on_icon_selection_changed);
        
        scrolled.add(tree_view);
        
        this.pack_start(view_box, false, false, 0);
        this.pack_start(scrolled, true, true, 0);
        this.set_hexpand(true);
        this.set_vexpand(true);
    }
    
    public void populate_list(string[] files) {
        store.clear();
        
        foreach (string file in files) {
            if (file != "") {
                // Parse file info (in a real implementation, this would come from the SF API)
                string[] parts = file.split("|"); // name|type|size|date|path
                if (parts.length >= 5) {
                    TreeIter iter;
                    store.append(out iter);
                    Pixbuf icon = get_file_icon(parts[0], parts[1]);
                    store.set(iter, 0, parts[0], 1, parts[1], 2, parts[2], 3, parts[3], 4, parts[4], 5, icon);
                }
            }
        }
    }
    
    public void add_file(string name, string type, string size, string date, string path) {
        TreeIter iter;
        store.append(out iter);
        Pixbuf icon = get_file_icon(name, type);
        store.set(iter, 0, name, 1, type, 2, size, 3, date, 4, path, 5, icon);
    }
    
    public void clear() {
        store.clear();
    }
    
    private void on_row_activated(TreePath path, TreeViewColumn column) {
        TreeIter iter;
        if (store.get_iter(out iter, path)) {
            Value path_value;
            Value type_value;
            store.get_value(iter, 4, out path_value); // path is column 4
            store.get_value(iter, 1, out type_value); // type is column 1
            string file_path = path_value.get_string();
            string item_type = type_value.get_string();

            if (item_type == "dir") {
                directory_activated(file_path);
            } else {
                file_activated(file_path);
            }
        }
    }
    
    private bool on_button_press(Gdk.EventButton event) {
        if (event.button == 3) { // Right click
            Gtk.TreePath path;
            if (tree_view.get_path_at_pos((int)event.x, (int)event.y, out path, null, null, null)) {
                TreeIter iter;
                if (store.get_iter(out iter, path)) {
                    Value path_value;
                    store.get_value(iter, 4, out path_value); // path is column 4
                    string file_path = path_value.get_string();
                    file_context_menu(event, file_path);
                }
            }
            return true;
        }
        return false;
    }
    
    private void on_view_mode_changed() {
        if (icon_view_check.get_active() && !is_icon_view) {
            // Switch to icon view
            scrolled.remove(tree_view);
            scrolled.add(icon_view);
            is_icon_view = true;
            detail_view_check.set_active(false);
            scrolled.show_all();
        } else if (detail_view_check.get_active() && is_icon_view) {
            // Switch to detail view
            scrolled.remove(icon_view);
            scrolled.add(tree_view);
            is_icon_view = false;
            icon_view_check.set_active(false);
            scrolled.show_all();
        }
    }
    
    private void on_icon_activated(TreePath path) {
        TreeIter iter;
        if (store.get_iter(out iter, path)) {
            Value path_value;
            Value type_value;
            store.get_value(iter, 4, out path_value); // path is column 4
            store.get_value(iter, 1, out type_value); // type is column 1
            string file_path = path_value.get_string();
            string item_type = type_value.get_string();

            if (item_type == "dir") {
                directory_activated(file_path);
            } else {
                file_activated(file_path);
            }
        }
    }
    
    private void on_selection_changed() {
        TreeIter iter;
        TreeModel model;
        if (tree_view.get_selection().get_selected(out model, out iter)) {
            Value path_value;
            Value type_value;
            store.get_value(iter, 4, out path_value); // path is column 4
            store.get_value(iter, 1, out type_value); // type is column 1
            string file_path = path_value.get_string();
            string item_type = type_value.get_string();
            
            // Only emit file_selected for files, not directories
            if (item_type == "file") {
                file_selected(file_path);
            }
        }
    }
    
    private void on_icon_selection_changed() {
        var selected_items = icon_view.get_selected_items();
        if (selected_items.length() > 0) {
            TreeIter iter;
            if (store.get_iter(out iter, selected_items.nth_data(0))) {
                Value path_value;
                Value type_value;
                store.get_value(iter, 4, out path_value); // path is column 4
                store.get_value(iter, 1, out type_value); // type is column 1
                string file_path = path_value.get_string();
                string item_type = type_value.get_string();
                
                // Only emit file_selected for files, not directories
                if (item_type == "file") {
                    file_selected(file_path);
                }
            }
        }
    }
    
    // Sorting functions
    private int sort_func_name(Gtk.TreeModel model, Gtk.TreeIter a, Gtk.TreeIter b) {
        Value val_a, val_b;
        model.get_value(a, 0, out val_a);
        model.get_value(b, 0, out val_b);
        return val_a.get_string().ascii_casecmp(val_b.get_string());
    }
    
    private int sort_func_type(Gtk.TreeModel model, Gtk.TreeIter a, Gtk.TreeIter b) {
        Value val_a, val_b;
        model.get_value(a, 1, out val_a);
        model.get_value(b, 1, out val_b);
        return val_a.get_string().ascii_casecmp(val_b.get_string());
    }
    
    private int sort_func_size(Gtk.TreeModel model, Gtk.TreeIter a, Gtk.TreeIter b) {
        Value val_a, val_b;
        model.get_value(a, 2, out val_a);
        model.get_value(b, 2, out val_b);
        return val_a.get_string().ascii_casecmp(val_b.get_string());
    }
    
    private int sort_func_date(Gtk.TreeModel model, Gtk.TreeIter a, Gtk.TreeIter b) {
        Value val_a, val_b;
        model.get_value(a, 3, out val_a);
        model.get_value(b, 3, out val_b);
        return val_a.get_string().ascii_casecmp(val_b.get_string());
    }
    
    private Pixbuf get_file_icon(string name, string type) {
        try {
            if (type == "dir") {
                return icon_theme.load_icon("folder", 16, IconLookupFlags.USE_BUILTIN);
            }
            
            string extension = "";
            int dot_pos = name.last_index_of(".");
            if (dot_pos > 0) {
                extension = name.substring(dot_pos + 1).down();
            }
            
            string icon_name = "text-x-generic"; // Default text file icon
            
            switch (extension) {
                case "txt":
                case "md":
                case "readme":
                    icon_name = "text-x-generic";
                    break;
                case "jpg":
                case "jpeg":
                case "png":
                case "gif":
                case "bmp":
                case "svg":
                    icon_name = "image-x-generic";
                    break;
                case "mp3":
                case "wav":
                case "ogg":
                case "flac":
                    icon_name = "audio-x-generic";
                    break;
                case "mp4":
                case "avi":
                case "mkv":
                case "mov":
                    icon_name = "video-x-generic";
                    break;
                case "pdf":
                    icon_name = "application-pdf";
                    break;
                case "zip":
                case "tar":
                case "gz":
                case "rar":
                    icon_name = "package-x-generic";
                    break;
                case "exe":
                case "bin":
                    icon_name = "application-x-executable";
                    break;
                default:
                    icon_name = "text-x-generic";
                    break;
            }
            
            return icon_theme.load_icon(icon_name, 16, IconLookupFlags.USE_BUILTIN);
        } catch (Error e) {
            // Fallback to generic file icon
            try {
                return icon_theme.load_icon("text-x-generic", 16, IconLookupFlags.USE_BUILTIN);
            } catch (Error e2) {
                return new Pixbuf(Colorspace.RGB, true, 8, 16, 16);
            }
        }
    }
    
    private void setup_drag_drop() {
        // Set up drag source for files
        Gtk.drag_source_set(tree_view, Gdk.ModifierType.BUTTON1_MASK, 
                           new TargetEntry[] {
                               {"text/uri-list", 0, 0}
                           }, Gdk.DragAction.COPY);
        
        tree_view.drag_data_get.connect(on_drag_data_get);
        
        // Set up drop target for files
        Gtk.drag_dest_set(tree_view, DestDefaults.ALL,
                         new TargetEntry[] {
                             {"text/uri-list", 0, 0}
                         }, Gdk.DragAction.COPY);
        
        tree_view.drag_data_received.connect(on_drag_data_received);
        
        // Same for icon view
        Gtk.drag_source_set(icon_view, Gdk.ModifierType.BUTTON1_MASK, 
                           new TargetEntry[] {
                               {"text/uri-list", 0, 0}
                           }, Gdk.DragAction.COPY);
        
        icon_view.drag_data_get.connect(on_drag_data_get_icon);
        
        Gtk.drag_dest_set(icon_view, DestDefaults.ALL,
                         new TargetEntry[] {
                             {"text/uri-list", 0, 0}
                         }, Gdk.DragAction.COPY);
        
        icon_view.drag_data_received.connect(on_drag_data_received_icon);
    }
    
    private void on_drag_data_get(Widget widget, DragContext context, SelectionData selection_data, uint info, uint time) {
        TreeIter iter;
        TreeModel model;
        
        if (tree_view.get_selection().get_selected(out model, out iter)) {
            Value path_value;
            model.get_value(iter, 4, out path_value);
            string file_path = path_value.get_string();
            selection_data.set_uris(new string[] {"file://" + file_path});
        }
    }
    
    private void on_drag_data_get_icon(Widget widget, DragContext context, SelectionData selection_data, uint info, uint time) {
        var selected_items = icon_view.get_selected_items();
        if (selected_items.length() > 0) {
            TreeIter iter;
            if (store.get_iter(out iter, selected_items.nth_data(0))) {
                Value path_value;
                store.get_value(iter, 4, out path_value);
                string file_path = path_value.get_string();
                selection_data.set_uris(new string[] {"file://" + file_path});
            }
        }
    }
    
    private void on_drag_data_received(Widget widget, DragContext context, int x, int y, SelectionData selection_data, uint info, uint time) {
        string[] uris = selection_data.get_uris();
        if (uris.length > 0) {
            foreach (string uri in uris) {
                if (uri.has_prefix("file://")) {
                    string local_path = uri.substring(7);
                    // Signal that a file was dropped for copying
                    stdout.printf("File dropped for copy: %s\n", local_path);
                }
            }
        }
        Gtk.drag_finish(context, true, false, time);
    }
    
    private void on_drag_data_received_icon(Widget widget, DragContext context, int x, int y, SelectionData selection_data, uint info, uint time) {
        on_drag_data_received(widget, context, x, y, selection_data, info, time);
    }
    
    public Gtk.ListStore get_model() {
        return store;
    }
}
