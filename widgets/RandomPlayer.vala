using Gtk;
using GLib;

public class RandomPlayer {
    private StorageTree? storage_tree;
    private StorageFileList? storage_file_list;
    private SFStorageGUIModular? gui;
    private uint timeout_id = 0;
    public bool running { get; private set; default = false; }
    private string temp_dir;
    
    // File operation callbacks (silent versions)
    public delegate void SilentFileCopy(string source, string dest);
    public delegate void SilentFileExport(string source, string dest);
    public delegate void SilentFileRead(string path);
    public delegate void SilentDirectoryNavigate(string path);
    public delegate void SilentFileSelect(string path);
    
    public SilentFileCopy? on_silent_copy = null;
    public SilentFileExport? on_silent_export = null;
    public SilentFileRead? on_silent_read = null;
    public SilentDirectoryNavigate? on_silent_navigate = null;
    public SilentFileSelect? on_silent_select = null;
    
    public RandomPlayer(StorageTree? tree, StorageFileList? file_list, SFStorageGUIModular? gui_window) {
        this.storage_tree = tree;
        this.storage_file_list = file_list;
        this.gui = gui_window;
        
        // Create temp directory for random player operations
        temp_dir = Path.build_filename(Environment.get_tmp_dir(), "sf-gui-random-player");
        try {
            var dir = File.new_for_path(temp_dir);
            if (!dir.query_exists()) {
                dir.make_directory_with_parents();
            }
        } catch (Error e) {
            stderr.printf("Warning: Failed to create temp dir: %s\n", e.message);
        }
    }
    
    public void start() {
        if (running) {
            return;
        }
        running = true;
        timeout_id = Timeout.add(2000, on_tick);
    }
    
    public void stop() {
        if (!running) {
            return;
        }
        running = false;
        if (timeout_id != 0) {
            Source.remove(timeout_id);
            timeout_id = 0;
        }
    }
    
    private bool on_tick() {
        if (!running) {
            timeout_id = 0;
            return false;
        }
        
        // Randomly choose an action
        int action = Random.int_range(0, 6);
        
        switch (action) {
            case 0:
                random_click_tree_node();
                break;
            case 1:
                random_click_file_item();
                break;
            case 2:
                random_copy_file();
                break;
            case 3:
                random_export_file();
                break;
            case 4:
                random_read_file();
                break;
            case 5:
                random_navigate_directory();
                break;
        }
        
        // Schedule next tick (random interval between 1-3 seconds)
        uint next_delay = Random.int_range(1000, 3000);
        timeout_id = Timeout.add(next_delay, on_tick);
        return false; // Remove this timeout
    }
    
    private void random_click_tree_node() {
        if (storage_tree == null) {
            return;
        }
        
        var model = storage_tree.get_model();
        if (model == null) {
            return;
        }
        
        // Collect all directory paths
        var paths_list = new GLib.List<string>();
        TreeIter iter;
        if (model.get_iter_first(out iter)) {
            collect_tree_paths(model, iter, paths_list);
        }
        
        if (paths_list.length() == 0) {
            return;
        }
        
        // Select a random directory
        uint index = Random.int_range(0, (int)paths_list.length());
        string selected_path = paths_list.nth_data(index);
        
        // Navigate silently
        if (on_silent_navigate != null) {
            on_silent_navigate(selected_path);
        } else {
            storage_tree.navigate_to_directory(selected_path);
        }
    }
    
    private void collect_tree_paths(TreeModel model, TreeIter iter, GLib.List<string> paths_list) {
        do {
            Value path_value;
            model.get_value(iter, 1, out path_value);
            string path = path_value.get_string();
            paths_list.append(path);
            
            // Recursively collect children
            TreeIter child_iter;
            if (model.iter_children(out child_iter, iter)) {
                collect_tree_paths(model, child_iter, paths_list);
            }
        } while (model.iter_next(ref iter));
    }
    
    private void random_click_file_item() {
        if (storage_file_list == null) {
            return;
        }
        
        var model = storage_file_list.get_model();
        if (model == null) {
            return;
        }
        
        // Collect all file paths
        var files_list = new GLib.List<string>();
        TreeIter iter;
        bool valid = model.get_iter_first(out iter);
        while (valid) {
            Value type_value;
            Value path_value;
            model.get_value(iter, 1, out type_value);
            model.get_value(iter, 4, out path_value);
            string item_type = type_value.get_string();
            string file_path = path_value.get_string();
            if (item_type == "file") {
                files_list.append(file_path);
            }
            valid = model.iter_next(ref iter);
        }
        
        if (files_list.length() == 0) {
            return;
        }
        
        // Select a random file
        uint index = Random.int_range(0, (int)files_list.length());
        string selected_file = files_list.nth_data(index);
        
        // Select silently
        if (on_silent_select != null) {
            on_silent_select(selected_file);
        }
    }
    
    private void random_copy_file() {
        if (storage_file_list == null || on_silent_copy == null) {
            return;
        }
        
        var model = storage_file_list.get_model();
        if (model == null) {
            return;
        }
        
        // Get a random file
        var files_list = new GLib.List<string>();
        TreeIter iter;
        bool valid = model.get_iter_first(out iter);
        while (valid) {
            Value type_value;
            Value path_value;
            model.get_value(iter, 1, out type_value);
            model.get_value(iter, 4, out path_value);
            string item_type = type_value.get_string();
            string file_path = path_value.get_string();
            if (item_type == "file") {
                files_list.append(file_path);
            }
            valid = model.iter_next(ref iter);
        }
        
        if (files_list.length() == 0) {
            return;
        }
        
        uint index = Random.int_range(0, (int)files_list.length());
        string source_file = files_list.nth_data(index);
        
        // Generate destination in temp dir
        string filename = Path.get_basename(source_file);
        string dest_file = Path.build_filename(temp_dir, "copy_" + Random.int_range(0, 10000).to_string() + "_" + filename);
        
        // Copy silently
        on_silent_copy(source_file, dest_file);
    }
    
    private void random_export_file() {
        if (storage_file_list == null || on_silent_export == null) {
            return;
        }
        
        var model = storage_file_list.get_model();
        if (model == null) {
            return;
        }
        
        // Get a random file
        var files_list = new GLib.List<string>();
        TreeIter iter;
        bool valid = model.get_iter_first(out iter);
        while (valid) {
            Value type_value;
            Value path_value;
            model.get_value(iter, 1, out type_value);
            model.get_value(iter, 4, out path_value);
            string item_type = type_value.get_string();
            string file_path = path_value.get_string();
            if (item_type == "file") {
                files_list.append(file_path);
            }
            valid = model.iter_next(ref iter);
        }
        
        if (files_list.length() == 0) {
            return;
        }
        
        uint index = Random.int_range(0, (int)files_list.length());
        string source_file = files_list.nth_data(index);
        
        // Generate destination in temp dir
        string filename = Path.get_basename(source_file);
        string dest_file = Path.build_filename(temp_dir, "export_" + Random.int_range(0, 10000).to_string() + "_" + filename);
        
        // Export silently
        on_silent_export(source_file, dest_file);
    }
    
    private void random_read_file() {
        if (storage_file_list == null || on_silent_read == null) {
            return;
        }
        
        var model = storage_file_list.get_model();
        if (model == null) {
            return;
        }
        
        // Get a random file
        var files_list = new GLib.List<string>();
        TreeIter iter;
        bool valid = model.get_iter_first(out iter);
        while (valid) {
            Value type_value;
            Value path_value;
            model.get_value(iter, 1, out type_value);
            model.get_value(iter, 4, out path_value);
            string item_type = type_value.get_string();
            string file_path = path_value.get_string();
            if (item_type == "file") {
                files_list.append(file_path);
            }
            valid = model.iter_next(ref iter);
        }
        
        if (files_list.length() == 0) {
            return;
        }
        
        uint index = Random.int_range(0, (int)files_list.length());
        string selected_file = files_list.nth_data(index);
        
        // Read silently
        on_silent_read(selected_file);
    }
    
    private void random_navigate_directory() {
        random_click_tree_node();
    }
    
    public string get_temp_dir() {
        return temp_dir;
    }
    
    public void cleanup() {
        stop();
        // Optionally clean up temp directory
        // For now, leave it for debugging
    }
}

