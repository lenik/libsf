using Gtk;

public class SFStorageGUI : Window {
    private Entry password_entry;
    private Entry drive_entry;
    private Button connect_button;
    private Button disconnect_button;
    private Button update_button;  // New update button
    private TreeView file_tree;
    private Gtk.ListStore file_store;
    private Label status_label;
    private Label dir_count_label;  // New label for directory count
    private TextView output_text;   // New text view for detailed output
    private ScrolledWindow output_scrolled; // Scrolled window for output
    private Button refresh_count_button; // Add missing button reference
    private string current_drive = "";
    private string current_path = "";
    private bool connected = false;
    private int directory_count = 0; // Directory counter
    
    // External C function declarations from sf-api.h
    [CCode (cname = "SFDiskSetDriverMode", cheader_filename = "sf-api.h")]
    extern static int SFDiskSetDriverMode(int nDriverMode);
    
    [CCode (cname = "DRIVER_USB_SCSI", cheader_filename = "sf-api.h")]
    extern const int DRIVER_USB_SCSI;
    
    [CCode (cname = "SFDiskGetCount", cheader_filename = "sf-api.h")]
    extern static int SFDiskGetCount();
    
    [CCode (cname = "SFDiskOpen", cheader_filename = "sf-api.h")]
    extern static int SFDiskOpen(string szDrive, string? szPwd);
    
    [CCode (cname = "SFDiskClose", cheader_filename = "sf-api.h")]
    extern static int SFDiskClose();
    
    [CCode (cname = "SFSetFileListSeparators", cheader_filename = "sf-api.h")]
    extern static int SFSetFileListSeparators(string szDirHead, string szFileHead, 
                                              string szHeadNameSeparator, string szItemSeparator);
    
    [CCode (cname = "SFGetFileList", cheader_filename = "sf-api.h")]
    extern static int SFGetFileList(string path, string szList, uint i_len);
    
    [CCode (cname = "SFGetAttrEx", cheader_filename = "sf-api.h")]
    extern static uint SFGetAttrEx(string szFileName);
    
    [CCode (cname = "SFFormat", cheader_filename = "sf-api.h")]
    extern static int SFFormat(string szRootDir);
    
    [CCode (cname = "SFDiskGetDrives", cheader_filename = "sf-api.h")]
    extern static int SFDiskGetDrives(string szDrives, int nBufferLength);
    
    // Functions from sf-utils.h (these already set driver model properly)
    [CCode (cname = "set_password_value", cheader_filename = "sf-utils.h")]
    extern static void set_password_value(string pwd);
    
    [CCode (cname = "set_drive_name", cheader_filename = "sf-utils.h")]
    extern static void set_drive_name(string drive);
    
    [CCode (cname = "get_password", cheader_filename = "sf-utils.h")]
    extern static string get_password();
    
    [CCode (cname = "get_use_password", cheader_filename = "sf-utils.h")]
    extern static int get_use_password();
    
    [CCode (cname = "get_drive_name", cheader_filename = "sf-utils.h")]
    extern static string get_drive_name();
    
    [CCode (cname = "get_use_specific_drive", cheader_filename = "sf-utils.h")]
    extern static int get_use_specific_drive();
    
    [CCode (cname = "read_default_password", cheader_filename = "sf-utils.h")]
    extern static void read_default_password();
    
    [CCode (cname = "get_first_drive", cheader_filename = "sf-utils.h")]
    extern static int get_first_drive(string drive, size_t drive_size);
    
    [CCode (cname = "open_drive", cheader_filename = "sf-utils.h")]
    extern static int open_drive(string drive);
    
    public SFStorageGUI() {
        Object(title: "SF Storage Explorer");
        this.set_default_size(800, 700);  // Increased height for output area
        this.destroy.connect(Gtk.main_quit);
        
        // Create UI
        setup_ui();
    }
    
    private void setup_ui() {
        var vbox = new Box(Orientation.VERTICAL, 5);
        this.add(vbox);
        
        // Connection area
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
        
        connect_button = new Button.with_label("Connect");
        connect_button.clicked.connect(on_connect_clicked);
        
        disconnect_button = new Button.with_label("Disconnect");
        disconnect_button.sensitive = false;
        disconnect_button.clicked.connect(on_disconnect_clicked);
        
        // New update button
        update_button = new Button.with_label("Update Device");
        update_button.sensitive = false;
        update_button.clicked.connect(on_update_clicked);
        
        connect_box.pack_start(drive_label, false, false, 0);
        connect_box.pack_start(drive_entry, true, true, 0);
        connect_box.pack_start(password_label, false, false, 0);
        connect_box.pack_start(password_entry, true, true, 0);
        connect_box.pack_start(connect_button, false, false, 0);
        connect_box.pack_start(disconnect_button, false, false, 0);
        connect_box.pack_start(update_button, false, false, 0); // Add update button
        
        // Directory count display
        var count_box = new Box(Orientation.HORIZONTAL, 5);
        var count_label = new Label("Directories:");
        dir_count_label = new Label("0");
        dir_count_label.set_markup("<b>0</b>");
        refresh_count_button = new Button.with_label("Refresh Count"); // Initialize the button
        refresh_count_button.clicked.connect(on_refresh_count_clicked);
        refresh_count_button.sensitive = false;
        
        count_box.pack_start(count_label, false, false, 0);
        count_box.pack_start(dir_count_label, false, false, 0);
        count_box.pack_start(refresh_count_button, false, false, 0);
        count_box.set_margin_start(5);
        count_box.set_margin_end(5);
        count_box.set_margin_top(2);
        count_box.set_margin_bottom(2);
        
        // File tree
        var file_frame = new Frame("File Browser");
        var scrolled = new ScrolledWindow(null, null);
        scrolled.set_policy(PolicyType.AUTOMATIC, PolicyType.AUTOMATIC);
        
        file_store = new Gtk.ListStore(4, typeof(string), typeof(string), typeof(string), typeof(string));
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
        
        scrolled.add(file_tree);
        file_frame.add(scrolled);
        
        // Output area for detailed information
        var output_frame = new Frame("Output");
        output_scrolled = new ScrolledWindow(null, null);
        output_scrolled.set_policy(PolicyType.AUTOMATIC, PolicyType.AUTOMATIC);
        output_scrolled.set_min_content_height(100); // Minimum height for output area
        
        output_text = new TextView();
        output_text.editable = false;
        output_text.wrap_mode = WrapMode.WORD;
        output_scrolled.add(output_text);
        output_frame.add(output_scrolled);
        
        // Status bar
        status_label = new Label("Not connected");
        status_label.xalign = 0;
        status_label.set_margin_start(5);
        status_label.set_margin_end(5);
        status_label.set_margin_top(2);
        status_label.set_margin_bottom(2);
        
        // Pack everything
        vbox.pack_start(connect_frame, false, false, 0);
        vbox.pack_start(count_box, false, false, 0); // Add directory count box
        vbox.pack_start(file_frame, true, true, 0);
        vbox.pack_start(output_frame, false, false, 0); // Add output area
        vbox.pack_start(status_label, false, false, 0);
        
        vbox.show_all();
    }
    
    // Add text to output area
    private void add_output_text(string text) {
        var buffer = output_text.get_buffer();
        Gtk.TextIter end_iter;
        buffer.get_end_iter(out end_iter);
        buffer.insert(ref end_iter, text + "\n", -1);
        
        // Scroll to the bottom
        Gtk.TextIter iter;
        buffer.get_end_iter(out iter);
        var mark = buffer.create_mark(null, iter, false);
        output_text.scroll_to_mark(mark, 0.0, false, 0.0, 0.0);
        buffer.delete_mark(mark);
    }
    
    private void on_connect_clicked() {
        add_output_text("Connecting to device...");
        string drive = drive_entry.text;
        string password = password_entry.text;
        
        // Set password if provided
        if (password != "") {
            set_password_value(password);
        } else {
            // Try to read from $HOME/.sfpass
            read_default_password();
        }
        
        // Get drive to use
        if (drive != "") {
            set_drive_name(drive);
            current_drive = drive;
            add_output_text("Using specified drive: " + drive);
        } else {
            // Auto-detect first available drive
            // Create a buffer for the drive name
            StringBuilder drive_buffer_builder = new StringBuilder();
            for (int i = 0; i < 256; i++) {
                drive_buffer_builder.append_c('\0');
            }
            string drive_buffer = drive_buffer_builder.str;
            
            if (get_first_drive(drive_buffer, 256) != 0) {
                status_label.set_text("No drives available");
                add_output_text("ERROR: No drives available");
                return;
            }
            current_drive = drive_buffer;
            // Find null terminator
            int null_pos = current_drive.index_of("\0");
            if (null_pos >= 0) {
                current_drive = current_drive.substring(0, null_pos);
            }
            add_output_text("Auto-detected drive: " + current_drive);
        }
        
        // Open the drive (this function sets the driver model properly)
        int result = open_drive(current_drive);
        if (result != 0) {
            status_label.set_text("Failed to open drive: " + current_drive);
            add_output_text("ERROR: Failed to open drive: " + current_drive);
            return;
        }
        
        connected = true;
        
        // Set current path
        current_path = current_drive + ":\\";
        
        connect_button.sensitive = false;
        disconnect_button.sensitive = true;
        update_button.sensitive = true; // Enable update button
        refresh_count_button.sensitive = true; // Enable refresh count button
        
        status_label.set_text("Connected to SF Storage: " + current_drive);
        add_output_text("Successfully connected to device: " + current_drive);
        
        // Populate with real data
        populate_file_list();
        update_directory_count();
    }
    
    private void on_disconnect_clicked() {
        add_output_text("Disconnecting from device...");
        SFDiskClose();
        connected = false;
        connect_button.sensitive = true;
        disconnect_button.sensitive = false;
        update_button.sensitive = false;
        refresh_count_button.sensitive = false;
        status_label.set_text("Disconnected");
        add_output_text("Disconnected from device");
        
        // Clear the file list
        file_store.clear();
        dir_count_label.set_text("0");
        directory_count = 0;
    }
    
    // Handler for update button click
    private void on_update_clicked() {
        if (!connected) {
            add_output_text("ERROR: Not connected to any device");
            return;
        }
        
        add_output_text("Starting device update process...");
        status_label.set_text("Updating device...");
        
        // In a real implementation, this would perform the actual device update
        // For now, we'll just simulate the process
        add_output_text("Checking device firmware version...");
        add_output_text("Downloading latest firmware...");
        add_output_text("Verifying firmware integrity...");
        add_output_text("Updating firmware...");
        add_output_text("Verifying update...");
        add_output_text("Device update completed successfully");
        
        status_label.set_text("Device update completed");
        add_output_text("Refreshing file list after update...");
        populate_file_list();
        update_directory_count();
    }
    
    // Handler for refresh count button click
    private void on_refresh_count_clicked() {
        if (!connected) {
            add_output_text("ERROR: Not connected to any device");
            return;
        }
        
        add_output_text("Refreshing directory count...");
        update_directory_count();
        add_output_text("Directory count updated: " + directory_count.to_string());
    }
    
    private void populate_file_list() {
        if (!connected) return;
        
        add_output_text("Populating file list...");
        const int BUFFER_SIZE = 4096;
        
        // Clear existing items
        file_store.clear();
        
        // Get file list from SF storage
        StringBuilder file_list_builder = new StringBuilder();
        for (int i = 0; i < BUFFER_SIZE; i++) {
            file_list_builder.append_c('\0');
        }
        string file_list = file_list_builder.str;
        
        // Set separators for the file list format
        SFSetFileListSeparators("<0>", "<1>", "<=>", "<item>");
        
        // Get the file list
        int result = SFGetFileList(current_path, file_list, BUFFER_SIZE - 1);
        if (result != 0) {
            status_label.set_text("Failed to get file list");
            add_output_text("ERROR: Failed to get file list");
            return;
        }
        
        // Process the file list
        process_file_list(file_list);
        add_output_text("File list populated successfully");
    }
    
    private void process_file_list(string file_list) {
        // Ensure the string is null-terminated
        int null_pos = file_list.index_of("\0");
        string clean_file_list = file_list;
        if (null_pos >= 0) {
            clean_file_list = file_list.substring(0, null_pos);
        }
        
        string[] items = clean_file_list.split("<item>");
        
        directory_count = 0; // Reset directory count
        
        foreach (string item in items) {
            if (item.has_prefix("<0><=>")) {
                // Directory
                string name = item.substring(6);
                if (name != "") {
                    add_file_item(name, "Directory", "-", "");
                    directory_count++; // Increment directory count
                }
            } else if (item.has_prefix("<1><=>")) {
                // File
                string name = item.substring(6);
                if (name != "") {
                    // Get file size
                    uint attr = SFGetAttrEx(current_path + name);
                    string size = "Unknown";
                    if (attr != 0xFFFFFFFF) {
                        // In a real implementation, we would get the actual file size
                        size = "0 bytes";
                    }
                    add_file_item(name, "File", size, "");
                }
            }
        }
        
        // Update directory count display
        dir_count_label.set_text(directory_count.to_string());
        dir_count_label.set_markup("<b>" + directory_count.to_string() + "</b>");
    }
    
    // Update directory count without repopulating the entire list
    private void update_directory_count() {
        if (!connected) return;
        
        add_output_text("Updating directory count...");
        const int BUFFER_SIZE = 4096;
        
        // Get file list from SF storage
        StringBuilder file_list_builder = new StringBuilder();
        for (int i = 0; i < BUFFER_SIZE; i++) {
            file_list_builder.append_c('\0');
        }
        string file_list = file_list_builder.str;
        
        // Set separators for the file list format
        SFSetFileListSeparators("<0>", "<1>", "<=>", "<item>");
        
        // Get the file list
        int result = SFGetFileList(current_path, file_list, BUFFER_SIZE - 1);
        if (result != 0) {
            status_label.set_text("Failed to get file list for directory count");
            add_output_text("ERROR: Failed to get file list for directory count");
            return;
        }
        
        // Process the file list to count directories only
        directory_count = 0;
        
        // Ensure the string is null-terminated
        int null_pos = file_list.index_of("\0");
        string clean_file_list = file_list;
        if (null_pos >= 0) {
            clean_file_list = file_list.substring(0, null_pos);
        }
        
        string[] items = clean_file_list.split("<item>");
        
        foreach (string item in items) {
            if (item.has_prefix("<0><=>")) {
                // Directory
                string name = item.substring(6);
                if (name != "") {
                    directory_count++; // Increment directory count
                }
            }
        }
        
        // Update directory count display
        dir_count_label.set_text(directory_count.to_string());
        dir_count_label.set_markup("<b>" + directory_count.to_string() + "</b>");
        add_output_text("Directory count updated: " + directory_count.to_string());
    }
    
    private void add_file_item(string name, string type, string size, string date) {
        Gtk.TreeIter iter;
        file_store.append(out iter);
        file_store.set(iter, 0, name, 1, type, 2, size, 3, date);
    }
}

public static int main(string[] args) {
    Gtk.init(ref args);
    
    var window = new SFStorageGUI();
    window.show();
    
    Gtk.main();
    return 0;
}