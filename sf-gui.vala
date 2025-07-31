using Gtk;
using GLib;
using Posix;

public class SFStorageExplorer : Window {
    // UI elements
    private Entry drive_entry;
    private Entry password_entry;
    private TreeView file_tree;
    private ListStore file_store;
    private Statusbar status_bar;
    private uint status_context_id;
    
    // State variables
    private string current_path = "";
    private bool connected = false;
    
    // Constants
    private const int BUFFER_SIZE = 4096;
    private const string DIR_PREFIX = "<DIR>";
    private const string FILE_PREFIX = "<FILE>";
    private const string SEPARATOR = " ";
    
    public SFStorageExplorer() {
        this.title = "SF Storage Explorer";
        this.set_default_size(800, 600);
        this.destroy.connect(Gtk.main_quit);
        
        // Create UI
        setup_ui();
        
        update_status("Please enter drive and password, then click Open");
    }
    
    private void setup_ui() {
        // Create the main vertical box
        var vbox = new Box(Orientation.VERTICAL, 5);
        this.add(vbox);
        
        // Connection frame
        var connect_frame = new Frame("Connection");
        var connect_box = new Box(Orientation.HORIZONTAL, 5);
        connect_frame.add(connect_box);
        
        var drive_label = new Label("Drive:");
        drive_entry = new Entry();
        drive_entry.placeholder_text = "Enter drive name or leave empty for auto-detect";
        
        var password_label = new Label("Password:");
        password_entry = new Entry();
        password_entry.visibility = false;
        password_entry.placeholder_text = "Enter password or leave empty to use default";
        
        var open_button = new Button.with_label("Connect");
        var refresh_button = new Button.with_label("Refresh");
        var disconnect_button = new Button.with_label("Disconnect");
        disconnect_button.sensitive = false;
        
        connect_box.pack_start(drive_label, false, false, 0);
        connect_box.pack_start(drive_entry, true, true, 0);
        connect_box.pack_start(password_label, false, false, 0);
        connect_box.pack_start(password_entry, true, true, 0);
        connect_box.pack_start(open_button, false, false, 0);
        connect_box.pack_start(refresh_button, false, false, 0);
        connect_box.pack_start(disconnect_button, false, false, 0);
        
        vbox.pack_start(connect_frame, false, false, 0);
        
        // Connect signals
        open_button.clicked.connect(on_open_clicked);
        refresh_button.clicked.connect(on_refresh_clicked);
        disconnect_button.clicked.connect(on_disconnect_clicked);
        
        // File tree with more detailed columns
        file_store = new ListStore(4, typeof(string), typeof(string), typeof(string), typeof(string));
        file_tree = new TreeView.with_model(file_store);
        
        // Add columns to tree view
        var name_column = new TreeViewColumn.with_attributes("Name", new CellRendererText(), "text", 0);
        var type_column = new TreeViewColumn.with_attributes("Type", new CellRendererText(), "text", 1);
        var size_column = new TreeViewColumn.with_attributes("Size", new CellRendererText(), "text", 2);
        var date_column = new TreeViewColumn.with_attributes("Date", new CellRendererText(), "text", 3);
        
        file_tree.append_column(name_column);
        file_tree.append_column(type_column);
        file_tree.append_column(size_column);
        file_tree.append_column(date_column);
        
        // Add the tree to a scrolled window
        var scrolled_window = new ScrolledWindow(null, null);
        scrolled_window.set_policy(PolicyType.AUTOMATIC, PolicyType.AUTOMATIC);
        scrolled_window.add(file_tree);
        vbox.pack_start(scrolled_window, true, true, 0);
        
        // Connect row activation signal
        file_tree.row_activated.connect(on_file_row_activated);
        
        // Create status bar
        status_bar = new Statusbar();
        status_context_id = status_bar.get_context_id("SF Explorer");
        vbox.pack_start(status_bar, false, false, 0);
    }
    
    private void on_open_clicked() {
        string drive = drive_entry.text;
        string password = password_entry.text;
        
        // In a real implementation, this would connect to the SF storage
        // For now, we'll just simulate a connection
        connected = true;
        
        // Enable/disable appropriate UI elements
        open_button.sensitive = false;
        disconnect_button.sensitive = true;
        
        // If drive is empty, use auto-detect
        if (drive.length == 0) {
            update_status("Auto-detecting drive...");
            // In real implementation, call SF functions to detect drive
            drive = "0"; // Simulated auto-detect
            drive_entry.text = drive;
        }
        
        current_path = drive + ":\\";
        update_file_list();
        update_status("Connected to SF Storage (simulated)");
    }
    
    private void on_disconnect_clicked() {
        // In a real implementation, this would disconnect from the SF storage
        connected = false;
        open_button.sensitive = true;
        disconnect_button.sensitive = false;
        
        // Clear the file list
        file_store.clear();
        update_status("Disconnected");
    }
    
    private void on_refresh_clicked() {
        if (!drive_opened) {
            update_status("Please open a drive first");
            return;
        }
        
        update_file_list();
    }
    
    private void on_delete_clicked() {
        if (!drive_opened) {
            update_status("Please open a drive first");
            return;
        }
        
        // Get selected item
        var selection = file_list_view.get_selection();
        TreeModel model;
        TreeIter iter;
        
        if (selection.get_selected(out model, out iter)) {
            Value name_value;
            Value is_dir_value;
            model.get_value(iter, 1, out name_value); // Name column
            model.get_value(iter, 2, out is_dir_value); // Is directory column
            
            string name = name_value.get_string();
            bool is_dir = is_dir_value.get_boolean();
            
            // Show confirmation dialog
            var dialog = new MessageDialog(this, DialogFlags.MODAL, MessageType.QUESTION, 
                                         ButtonsType.YES_NO, 
                                         "Are you sure you want to delete \"%s\"?", name);
            
            var response = dialog.run();
            dialog.destroy();
            
            if (response == ResponseType.YES) {
                // In a real implementation, we would call SFDelete here
                // For now, we'll just simulate the operation
                update_status("Deleted: " + name);
                update_file_list();
            }
        } else {
            update_status("Please select a file or directory to delete");
        }
    }
    
    private void on_rename_clicked() {
        if (!drive_opened) {
            update_status("Please open a drive first");
            return;
        }
        
        // Get selected item
        var selection = file_list_view.get_selection();
        TreeModel model;
        TreeIter iter;
        
        if (selection.get_selected(out model, out iter)) {
            Value name_value;
            model.get_value(iter, 1, out name_value); // Name column
            string old_name = name_value.get_string();
            
            // Show rename dialog
            var dialog = new Dialog.with_buttons("Rename", this, DialogFlags.MODAL,
                                               "Cancel", ResponseType.CANCEL,
                                               "Rename", ResponseType.OK);
            
            var content = dialog.get_content_area();
            
            var label = new Label("Enter new name:");
            content.add(label);
            
            var entry = new Entry();
            entry.text = old_name;
            content.add(entry);
            
            dialog.show_all();
            
            var response = dialog.run();
            if (response == ResponseType.OK) {
                string new_name = entry.text;
                if (new_name.length > 0 && new_name != old_name) {
                    // In a real implementation, we would call SFRename here
                    // For now, we'll just simulate the operation
                    update_status("Renamed: " + old_name + " -> " + new_name);
                    update_file_list();
                }
            }
            
            dialog.destroy();
        } else {
            update_status("Please select a file or directory to rename");
        }
    }
    
    private void on_file_row_activated(TreePath path, TreeViewColumn column) {
        if (!drive_opened) {
            update_status("Please open a drive first");
            return;
        }
        
        TreeModel model;
        TreeIter iter;
        
        if (list_store.get_iter(out iter, path)) {
            Value name_value;
            Value is_dir_value;
            list_store.get_value(iter, 1, out name_value); // Name column
            list_store.get_value(iter, 2, out is_dir_value); // Is directory column
            
            string name = name_value.get_string();
            bool is_dir = is_dir_value.get_boolean();
            
            if (is_dir) {
                // Navigate into directory
                // In a real implementation, we would update the current path
                update_status("Navigating to: " + name);
            } else {
                // Handle file activation
                update_status("Opening file: " + name);
            }
        }
    }
    
    private void update_file_list() {
        // Clear existing items
        file_store.clear();
        
        // Add sample data (in a real implementation, this would come from SF storage)
        add_file_item("..", "Directory", "-", "2023-01-01 12:00"); // Parent directory
        
        add_file_item("Documents", "Directory", "-", "2023-01-04 16:45");
        add_file_item("Pictures", "Directory", "-", "2023-01-04 16:45");
        add_file_item("Music", "Directory", "-", "2023-01-04 16:45");
        add_file_item("Videos", "Directory", "-", "2023-01-04 16:45");
        
        add_file_item("readme.txt", "File", "1024 bytes", "2023-01-02 14:30");
        add_file_item("data.bin", "File", "2048 bytes", "2023-01-03 09:15");
        add_file_item("config.xml", "File", "512 bytes", "2023-01-05 11:00");
        add_file_item("image.jpg", "File", "4096 bytes", "2023-01-06 15:20");
    }
    
    private void add_file_item(string name, string type, string size, string date) {
        TreeIter iter;
        file_store.append(out iter);
        file_store.set(iter, 0, name, 1, type, 2, size, 3, date);
    }
    
    private void update_status(string message) {
        status_bar.remove_all(status_context_id);
        status_bar.push(status_context_id, message);
    }
    
    public static int main(string[] args) {
        Gtk.init(ref args);
        
        var window = new SFStorageExplorer();
        window.show_all();
        
        Gtk.main();
        return 0;
    }
}

