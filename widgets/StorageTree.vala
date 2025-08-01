using Gtk;

public class StorageTree : Gtk.Box {
    public signal void directory_selected(string path);
    public signal void directory_activated(string path);
    
    private TreeView tree_view;
    private Gtk.ListStore store;
    private ScrolledWindow scrolled;
    
    public StorageTree() {
        Object(orientation: Orientation.VERTICAL);
        setup_ui();
    }
    
    private void setup_ui() {
        scrolled = new ScrolledWindow(null, null);
        scrolled.set_policy(PolicyType.AUTOMATIC, PolicyType.AUTOMATIC);
        
        // Create store with columns: name, path, type
        store = new Gtk.ListStore(3, typeof(string), typeof(string), typeof(string));
        tree_view = new TreeView.with_model(store);
        
        var name_column = new TreeViewColumn.with_attributes("Name", new CellRendererText(), "text", 0);
        tree_view.append_column(name_column);
        
        tree_view.get_selection().changed.connect(on_selection_changed);
        tree_view.row_activated.connect(on_row_activated);
        
        scrolled.add(tree_view);
        this.add(scrolled);
    }
    
    public void populate_tree(string[] directories) {
        store.clear();
        
        foreach (string dir in directories) {
            if (dir != "") {
                TreeIter iter;
                store.append(out iter);
                store.set(iter, 0, dir, 1, dir, 2, "directory");
            }
        }
    }
    
    public void add_directory(string name, string path) {
        TreeIter iter;
        store.append(out iter);
        store.set(iter, 0, name, 1, path, 2, "directory");
    }
    
    public void clear() {
        store.clear();
    }
    
    private void on_selection_changed() {
        TreeIter iter;
        TreeModel model;
        
        if (tree_view.get_selection().get_selected(out model, out iter)) {
            Value path_value;
            model.get_value(iter, 1, out path_value);
            string path = path_value.get_string();
            directory_selected(path);
        }
    }
    
    private void on_row_activated(TreePath path, TreeViewColumn column) {
        TreeIter iter;
        if (store.get_iter(out iter, path)) {
            Value path_value;
            store.get_value(iter, 1, out path_value);
            string dir_path = path_value.get_string();
            directory_activated(dir_path);
        }
    }
    
    public Gtk.ListStore get_model() {
        return store;
    }
}