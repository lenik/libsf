using Gtk;

public class StorageTree : Gtk.Box {
    public signal void directory_selected(string path);
    public signal void directory_activated(string path);
    
    private TreeView tree_view;
    private Gtk.TreeStore store;
    private ScrolledWindow scrolled;
    private TreeIter root_iter;
    private bool has_root = false;
    
    public StorageTree() {
        Object(orientation: Orientation.VERTICAL);
        setup_ui();
    }
    
    private void setup_ui() {
        scrolled = new ScrolledWindow(null, null);
        scrolled.set_policy(PolicyType.AUTOMATIC, PolicyType.AUTOMATIC);
        scrolled.set_hexpand(true);
        scrolled.set_vexpand(true);
        
        // Create tree store with columns: name, path, type
        store = new Gtk.TreeStore(3, typeof(string), typeof(string), typeof(string));
        tree_view = new TreeView.with_model(store);
        tree_view.set_hexpand(true);
        tree_view.set_vexpand(true);
        
        var name_column = new TreeViewColumn.with_attributes("Name", new CellRendererText(), "text", 0);
        tree_view.append_column(name_column);
        
        tree_view.get_selection().changed.connect(on_selection_changed);
        tree_view.row_activated.connect(on_row_activated);
        
        scrolled.add(tree_view);
        this.pack_start(scrolled, true, true, 0);
        this.set_hexpand(true);
        this.set_vexpand(true);
    }
    
    public void populate_tree(string[] directories) {
        store.clear();
        
        foreach (string dir in directories) {
            if (dir != "") {
                TreeIter iter;
                store.append(out iter, null);
                store.set(iter, 0, dir, 1, dir, 2, "directory");
            }
        }
    }
    
    public void add_directory(string name, string path) {
        if (!has_root) {
            // Create root directory
            store.append(out root_iter, null);
            store.set(root_iter, 0, "/", 1, "/", 2, "directory");
            has_root = true;
        }
        
        // Find the appropriate parent for this path
        TreeIter parent_iter = root_iter;
        TreeIter iter;
        
        // For nested paths, find or create parent directories
        string[] path_parts = path.strip().split("/");
        string current_path = "/";
        
        for (int i = 1; i < path_parts.length - 1; i++) {
            if (path_parts[i] != "") {
                current_path += path_parts[i] + "/";
                TreeIter found_iter;
                if (!find_directory_iter(current_path, out found_iter)) {
                    store.append(out found_iter, parent_iter);
                    store.set(found_iter, 0, path_parts[i], 1, current_path, 2, "directory");
                }
                parent_iter = found_iter;
            }
        }
        
        // Add the final directory
        if (!find_directory_iter(path, out iter)) {
            store.append(out iter, parent_iter);
            store.set(iter, 0, name, 1, path, 2, "directory");
        }
        
        // Expand the tree to show new directories
        tree_view.expand_all();
    }
    
    private bool find_directory_iter(string path, out TreeIter found_iter) {
        TreeIter iter;
        if (store.get_iter_first(out iter)) {
            return find_directory_iter_recursive(iter, path, out found_iter);
        }
        return false;
    }
    
    private bool find_directory_iter_recursive(TreeIter iter, string path, out TreeIter found_iter) {
        do {
            Value path_value;
            store.get_value(iter, 1, out path_value);
            if (path_value.get_string() == path) {
                found_iter = iter;
                return true;
            }
            
            // Check children
            TreeIter child_iter;
            if (store.iter_children(out child_iter, iter)) {
                if (find_directory_iter_recursive(child_iter, path, out found_iter)) {
                    return true;
                }
            }
        } while (store.iter_next(ref iter));
        
        return false;
    }
    
    public void clear() {
        store.clear();
        has_root = false;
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
    
    public void navigate_to_directory(string path) {
        TreeIter iter;
        if (find_directory_iter(path, out iter)) {
            var tree_path = store.get_path(iter);
            tree_view.expand_to_path(tree_path);
            tree_view.get_selection().select_iter(iter);
            tree_view.scroll_to_cell(tree_path, null, false, 0.0f, 0.0f);
        }
    }
    
    public Gtk.TreeStore get_model() {
        return store;
    }
}