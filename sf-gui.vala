using Gtk;

public class SFStorageExplorer : Window {
    private Entry drive_entry;
    private Entry password_entry;
    private TreeView file_list_view;
    private ListStore list_store;
    private Statusbar status_bar;
    private uint status_context_id;
    
    private string current_path = "0:\\";
    
    public SFStorageExplorer() {
        this.title = "SF Storage Explorer";
        this.set_default_size(800, 600);
        this.destroy.connect(Gtk.main_quit);
        
        // Create the main vertical box
        var vbox = new Box(Orientation.VERTICAL, 5);
        this.add(vbox);
        
        // Create the drive and password entry fields
        var drive_box = new Box(Orientation.HORIZONTAL, 5);
        var drive_label = new Label("Drive:");
        drive_entry = new Entry();
        drive_entry.text = "0"; // Default drive
        
        var password_label = new Label("Password:");
        password_entry = new Entry();
        password_entry.visibility = false; // Hide password
        
        var open_button = new Button.with_label("Open");
        var refresh_button = new Button.with_label("Refresh");
        var delete_button = new Button.with_label("Delete");
        var rename_button = new Button.with_label("Rename");
        
        drive_box.pack_start(drive_label, false, false, 0);
        drive_box.pack_start(drive_entry, false, false, 0);
        drive_box.pack_start(password_label, false, false, 0);
        drive_box.pack_start(password_entry, false, false, 0);
        drive_box.pack_start(open_button, false, false, 0);
        drive_box.pack_start(refresh_button, false, false, 0);
        drive_box.pack_start(delete_button, false, false, 0);
        drive_box.pack_start(rename_button, false, false, 0);
        
        vbox.pack_start(drive_box, false, false, 0);
        
        // Connect signals
        open_button.clicked.connect(on_open_clicked);
        refresh_button.clicked.connect(on_refresh_clicked);
        delete_button.clicked.connect(on_delete_clicked);
        rename_button.clicked.connect(on_rename_clicked);
        
        // Create the file list view
        list_store = new ListStore(3, typeof(string), typeof(string), typeof(int));
        file_list_view = new TreeView.with_model(list_store);
        
        // Create columns
        var icon_renderer = new CellRendererPixbuf();
        var icon_column = new TreeViewColumn.with_attributes("Type", icon_renderer, "icon-name", 0);
        file_list_view.append_column(icon_column);
        
        var name_renderer = new CellRendererText();
        var name_column = new TreeViewColumn.with_attributes("Name", name_renderer, "text", 1);
        file_list_view.append_column(name_column);
        
        // Add the list view to a scrolled window
        var scrolled_window = new ScrolledWindow(null, null);
        scrolled_window.add(file_list_view);
        vbox.pack_start(scrolled_window, true, true, 0);
        
        // Connect row activation signal
        file_list_view.row_activated.connect(on_file_row_activated);
        
        // Create status bar
        status_bar = new Statusbar();
        status_context_id = status_bar.get_context_id("SF Explorer");
        vbox.pack_start(status_bar, false, false, 0);
        
        update_status("Please enter drive and password, then click Open");
    }
    
    private void on_open_clicked() {
        string drive = drive_entry.text;
        string password = password_entry.text;
        
        if (drive.length == 0) {
            update_status("Please specify a drive");
            return;
        }
        
        // In a real implementation, we would call the SF functions here
        // For now, we'll just simulate the operation
        current_path = drive + ":\\";
        update_file_list();
        update_status("Drive opened successfully");
    }
    
    private void on_refresh_clicked() {
        update_file_list();
    }
    
    private void on_delete_clicked() {
        // In a real implementation, we would call the SF functions here
        update_status("Delete functionality would be implemented here");
    }
    
    private void on_rename_clicked() {
        // In a real implementation, we would call the SF functions here
        update_status("Rename functionality would be implemented here");
    }
    
    private void on_file_row_activated(TreePath path, TreeViewColumn column) {
        // In a real implementation, we would handle directory navigation here
        update_status("File/directory activated");
    }
    
    private void update_file_list() {
        // Clear the list
        list_store.clear();
        
        // In a real implementation, we would populate the list with actual files
        // For now, we'll just add some sample data
        TreeIter iter;
        list_store.append(out iter);
        list_store.set(iter, 0, "folder", 1, "Documents", 2, 1);
        
        list_store.append(out iter);
        list_store.set(iter, 0, "folder", 1, "Pictures", 2, 1);
        
        list_store.append(out iter);
        list_store.set(iter, 0, "file", 1, "readme.txt", 2, 0);
        
        list_store.append(out iter);
        list_store.set(iter, 0, "file", 1, "data.bin", 2, 0);
        
        update_status("Showing sample file list");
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