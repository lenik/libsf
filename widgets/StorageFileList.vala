using Gtk;

public class StorageFileList : Gtk.Box {
    public signal void file_activated(string path);
    public signal void file_context_menu(Gdk.EventButton event, string path);
    
    private TreeView tree_view;
    private Gtk.ListStore store;
    private ScrolledWindow scrolled;
    private CheckButton icon_view_check;
    private CheckButton detail_view_check;
    
    public StorageFileList() {
        Object(orientation: Orientation.VERTICAL);
        setup_ui();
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
        
        // Create store with columns: name, type, size, date, path
        store = new Gtk.ListStore(5, typeof(string), typeof(string), typeof(string), typeof(string), typeof(string));
        tree_view = new TreeView.with_model(store);
        
        // File list columns
        var name_column = new TreeViewColumn.with_attributes("Name", new CellRendererText(), "text", 0);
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
        
        scrolled.add(tree_view);
        
        this.add(view_box);
        this.add(scrolled);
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
                    store.set(iter, 0, parts[0], 1, parts[1], 2, parts[2], 3, parts[3], 4, parts[4]);
                }
            }
        }
    }
    
    public void add_file(string name, string type, string size, string date, string path) {
        TreeIter iter;
        store.append(out iter);
        store.set(iter, 0, name, 1, type, 2, size, 3, date, 4, path);
    }
    
    public void clear() {
        store.clear();
    }
    
    private void on_row_activated(TreePath path, TreeViewColumn column) {
        TreeIter iter;
        if (store.get_iter(out iter, path)) {
            Value path_value;
            store.get_value(iter, 4, out path_value); // path is column 4
            string file_path = path_value.get_string();
            file_activated(file_path);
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
        // In a real implementation, this would switch between icon and detail view
        if (icon_view_check.get_active()) {
            stdout.printf("Switching to icon view\n");
        } else if (detail_view_check.get_active()) {
            stdout.printf("Switching to detail view\n");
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
    
    public Gtk.ListStore get_model() {
        return store;
    }
}
