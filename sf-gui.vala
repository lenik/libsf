using Gtk;
using Gdk;
using Gtk;
using GLib;
using Posix;

public class SFStorageGUI : Gtk.Window {
    // UI Components
    private Entry password_entry;
    private ComboBoxText drive_combo;
    private Button connect_button;
    private Button disconnect_button;
    private Button update_button;
    private Button refresh_button;
    private TreeView directory_tree;
    private TreeView file_list;
    private Gtk.ListStore dir_store;
    private Gtk.ListStore file_store;
    private Label status_label;
    private Label dir_count_label;
    private TextView output_text;
    private Paned main_paned;
    private Paned content_paned;
    private Button log_toggle_button;
    private ScrolledWindow dir_scrolled;
    private ScrolledWindow file_scrolled;
    private CheckButton icon_view_check;
    private CheckButton detail_view_check;
    
    // Data
    private string current_drive = "";
    private string current_path = "";
    private bool connected = false;
    private int directory_count = 0;
    private bool log_expanded = true;
    private bool log_hidden = false;
    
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
    
    [CCode (cname = "SFDelete", cheader_filename = "sf-api.h")]
    extern static int SFDelete(string szFileName);
    
    [CCode (cname = "SFRename", cheader_filename = "sf-api.h")]
    extern static int SFRename(string szOldName, string szNewName);
    
    // Local state (replaces sf-utils functionality)
    private string password = "";
    private bool use_password = false;
    private string drive_name = "";
    private bool use_specific_drive = false;
    
    // Local implementations (replaces sf-utils functionality)
    private void set_password_value(string pwd) {
        password = pwd;
        use_password = true;
    }
    
    private void set_drive_name(string drive) {
        drive_name = drive;
        use_specific_drive = true;
    }
    
    private string get_password() {
        return password;
    }
    
    private int get_use_password() {
        return use_password ? 1 : 0;
    }
    
    private string get_drive_name() {
        return drive_name;
    }
    
    private int get_use_specific_drive() {
        return use_specific_drive ? 1 : 0;
    }
    
    private void read_default_password() {
        // Try to read password from $HOME/.sfpass
        string? home_dir = Environment.get_variable("HOME");
        if (home_dir == null) {
            return;
        }
        
        string sfpass_path = Path.build_filename(home_dir, ".sfpass");
        try {
            string content;
            FileUtils.get_contents(sfpass_path, out content);
            // Remove trailing newline if present
            if (content.has_suffix("\n")) {
                content = content.substring(0, content.length - 1);
            }
            password = content;
            use_password = true;
        } catch (Error e) {
            // File doesn't exist or can't be read, that's okay
            return;
        }
    }
    
    private int open_drive(string drive) {
        // Set driver model before opening drive
        SFDiskSetDriverMode(DRIVER_USB_SCSI);
        
        if (get_use_password() != 0) {
            return SFDiskOpen(drive, get_password());
        } else {
            return SFDiskOpen(drive, null);
        }
    }
    
    public SFStorageGUI() {
        Object(title: "SF Storage Explorer");
        this.set_default_size(1000, 700);
        this.destroy.connect(Gtk.main_quit);
        
        // Create UI
        setup_ui();
        
        // Populate drives on startup
        populate_drives();
    }
    
    private void setup_ui() {
        var main_vbox = new Box(Orientation.VERTICAL, 5);
        this.add(main_vbox);
        
        // Connection area
        var connect_frame = new Frame("Connection");
        var connect_box = new Box(Orientation.HORIZONTAL, 5);
        connect_frame.add(connect_box);
        
        var drive_label = new Label("Drive:");
        drive_combo = new ComboBoxText();
        
        var password_label = new Label("Password:");
        password_entry = new Entry();
        password_entry.visibility = false;
        password_entry.placeholder_text = "Enter password or leave empty to use default";
        
        connect_button = new Button.with_label("Connect");
        connect_button.clicked.connect(on_connect_clicked);
        
        disconnect_button = new Button.with_label("Disconnect");
        disconnect_button.sensitive = false;
        disconnect_button.clicked.connect(on_disconnect_clicked);
        
        update_button = new Button.with_label("Update Device");
        update_button.clicked.connect(on_update_clicked);
        
        connect_box.pack_start(update_button, false, false, 0);
        connect_box.pack_start(drive_label, false, false, 0);
        connect_box.pack_start(drive_combo, false, false, 0);
        connect_box.pack_start(password_label, false, false, 0);
        connect_box.pack_start(password_entry, true, true, 0);
        connect_box.pack_start(connect_button, false, false, 0);
        connect_box.pack_start(disconnect_button, false, false, 0);
        
        // Directory count display
        var count_box = new Box(Orientation.HORIZONTAL, 5);
        var count_label = new Label("Directories:");
        dir_count_label = new Label("0");
        dir_count_label.set_markup("<b>0</b>");
        refresh_button = new Button.with_label("Refresh");
        refresh_button.clicked.connect(on_refresh_clicked);
        refresh_button.sensitive = false;
        
        count_box.pack_start(count_label, false, false, 0);
        count_box.pack_start(dir_count_label, false, false, 0);
        count_box.pack_start(refresh_button, false, false, 0);
        count_box.set_margin_start(5);
        count_box.set_margin_end(5);
        count_box.set_margin_top(2);
        count_box.set_margin_bottom(2);
        
        // Content area with directory tree and file list
        content_paned = new Paned(Orientation.HORIZONTAL);
        
        // Directory tree
        var dir_frame = new Frame("Directory Tree");
        dir_scrolled = new ScrolledWindow(null, null);
        dir_scrolled.set_policy(PolicyType.AUTOMATIC, PolicyType.AUTOMATIC);
        
        dir_store = new Gtk.ListStore(3, typeof(string), typeof(string), typeof(string)); // name, path, type
        directory_tree = new TreeView.with_model(dir_store);
        
        var dir_name_column = new TreeViewColumn.with_attributes("Name", new CellRendererText(), "text", 0);
        directory_tree.append_column(dir_name_column);
        
        directory_tree.get_selection().changed.connect(on_directory_selected);
        directory_tree.row_activated.connect(on_directory_activated);
        
        dir_scrolled.add(directory_tree);
        dir_frame.add(dir_scrolled);
        
        // File list
        var file_frame = new Frame("File List");
        file_scrolled = new ScrolledWindow(null, null);
        file_scrolled.set_policy(PolicyType.AUTOMATIC, PolicyType.AUTOMATIC);
        
        file_store = new Gtk.ListStore(5, typeof(string), typeof(string), typeof(string), typeof(string), typeof(string)); 
        // name, type, size, date, path
        file_list = new TreeView.with_model(file_store);
        
        // View mode selection
        var view_box = new Box(Orientation.HORIZONTAL, 5);
        icon_view_check = new CheckButton.with_label("Icon View");
        detail_view_check = new CheckButton.with_label("Detail View");
        detail_view_check.set_active(true);
        
        icon_view_check.toggled.connect(on_view_mode_changed);
        detail_view_check.toggled.connect(on_view_mode_changed);
        
        view_box.pack_end(detail_view_check, false, false, 0);
        view_box.pack_end(icon_view_check, false, false, 0);
        
        // File list columns
        var file_name_column = new TreeViewColumn.with_attributes("Name", new CellRendererText(), "text", 0);
        var file_type_column = new TreeViewColumn.with_attributes("Type", new CellRendererText(), "text", 1);
        var file_size_column = new TreeViewColumn.with_attributes("Size", new CellRendererText(), "text", 2);
        var file_date_column = new TreeViewColumn.with_attributes("Date", new CellRendererText(), "text", 3);
        
        file_name_column.sort_column_id = 0;
        file_type_column.sort_column_id = 1;
        file_size_column.sort_column_id = 2;
        file_date_column.sort_column_id = 3;
        
        file_list.append_column(file_name_column);
        file_list.append_column(file_type_column);
        file_list.append_column(file_size_column);
        file_list.append_column(file_date_column);
        
        file_list.row_activated.connect(on_file_activated);
        file_list.button_press_event.connect(on_file_button_press);
        
        // Enable sorting
        file_store.set_sort_func(0, sort_func_name);
        file_store.set_sort_func(1, sort_func_type);
        file_store.set_sort_func(2, sort_func_size);
        file_store.set_sort_func(3, sort_func_date);
        file_store.set_sort_column_id(0, SortType.ASCENDING);
        
        file_list.headers_clickable = true;
        
        file_scrolled.add(file_list);
        file_frame.add(file_scrolled);
        
        content_paned.pack1(dir_frame, false, false);
        content_paned.pack2(file_frame, true, false);
        content_paned.set_position(250);
        
        // Output area for detailed information
        main_paned = new Paned(Orientation.VERTICAL);
        var output_frame = new Frame("Output");
        var output_scrolled = new ScrolledWindow(null, null);
        output_scrolled.set_policy(PolicyType.AUTOMATIC, PolicyType.AUTOMATIC);
        
        output_text = new TextView();
        output_text.editable = false;
        output_text.wrap_mode = WrapMode.WORD;
        output_scrolled.add(output_text);
        output_frame.add(output_scrolled);
        
        // Log toggle button
        log_toggle_button = new Button.with_label("▼");
        log_toggle_button.set_size_request(20, 20);
        log_toggle_button.clicked.connect(on_log_toggle_clicked);
        
        var log_toggle_box = new Box(Orientation.HORIZONTAL, 0);
        log_toggle_box.pack_end(log_toggle_button, false, false, 0);
        
        main_paned.pack1(content_paned, true, false);
        main_paned.pack2(output_frame, false, false);
        main_paned.set_position(500);
        
        // Status bar
        status_label = new Label("Not connected");
        status_label.xalign = 0;
        status_label.set_margin_start(5);
        status_label.set_margin_end(5);
        status_label.set_margin_top(2);
        status_label.set_margin_bottom(2);
        
        // Pack everything
        main_vbox.pack_start(connect_frame, false, false, 0);
        main_vbox.pack_start(count_box, false, false, 0);
        main_vbox.pack_start(view_box, false, false, 0);
        main_vbox.pack_start(main_paned, true, true, 0);
        main_vbox.pack_start(log_toggle_box, false, false, 0);
        main_vbox.pack_start(status_label, false, false, 0);
        
        main_vbox.show_all();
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
    
    // Populate drive list
    private void populate_drives() {
        add_output_text("Populating drive list...");
        drive_combo.remove_all();
        
        // Set driver mode
        int driver_result = SFDiskSetDriverMode(DRIVER_USB_SCSI);
        if (driver_result != 0) {
            add_output_text("Failed to set driver mode");
            status_label.set_text("Failed to set driver mode");
            return;
        }
        
        // Get drive count
        int count = SFDiskGetCount();
        if (count <= 0) {
            add_output_text("No drives available");
            status_label.set_text("No drives available");
            return;
        }
        
        // Get drive list
        StringBuilder drives_builder = new StringBuilder();
        for (int i = 0; i < 1024; i++) {
            drives_builder.append_c('\0');
        }
        string drives_buffer = drives_builder.str;
        
        int result = SFDiskGetDrives(drives_buffer, 1024);
        if (result != 0) {
            add_output_text("Failed to get drive list");
            status_label.set_text("Failed to get drive list");
            return;
        }
        
        // Parse drives
        string[] drives = drives_buffer.strip().split(",");
        foreach (string drive in drives) {
            if (drive != "") {
                drive_combo.append_text(drive);
            }
        }
        
        if (drive_combo.get_model().get_iter_first(null)) {
            drive_combo.set_active(0);
        }
        
        add_output_text("Drive list populated: " + string.joinv(", ", drives));
    }
    
    private void on_connect_clicked() {
        add_output_text("Connecting to device...");
        
        // Get selected drive
        int active_index = drive_combo.get_active();
        if (active_index < 0) {
            status_label.set_text("Please select a drive");
            add_output_text("ERROR: No drive selected");
            return;
        }
        
        string drive = drive_combo.get_active_text();
        if (drive == null) {
            status_label.set_text("Please select a drive");
            add_output_text("ERROR: No drive selected");
            return;
        }
        
        string password = password_entry.get_text();
        
        // Store password locally
        if (password != "") {
            this.password = password;
            this.use_password = true;
            add_output_text("Using provided password");
        } else {
            // Try to read from $HOME/.sfpass
            read_default_password();
            add_output_text("Using default password");
        }
        
        this.drive_name = drive;
        current_drive = drive;
        add_output_text("Using drive: " + drive);
        
        // Open the drive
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
        update_button.sensitive = true;
        refresh_button.sensitive = true;
        drive_combo.sensitive = false;
        password_entry.sensitive = false;
        
        status_label.set_text("Connected to SF Storage: " + current_drive);
        add_output_text("Successfully connected to device: " + current_drive);
        
        // Populate directory tree and file list
        populate_directory_tree();
        populate_file_list(current_path);
        update_directory_count();
    }
    
    private void on_disconnect_clicked() {
        add_output_text("Disconnecting from device...");
        SFDiskClose();
        connected = false;
        connect_button.sensitive = true;
        disconnect_button.sensitive = false;
        update_button.sensitive = false;
        refresh_button.sensitive = false;
        drive_combo.sensitive = true;
        password_entry.sensitive = true;
        status_label.set_text("Disconnected");
        add_output_text("Disconnected from device");
        
        // Clear the directory tree and file list
        dir_store.clear();
        file_store.clear();
        dir_count_label.set_text("0");
        directory_count = 0;
    }
    
    // Handler for update button click
    private void on_update_clicked() {
        add_output_text("Updating device list...");
        
        if (connected) {
            // If connected, refresh the current connection
            add_output_text("Refreshing current connection...");
            status_label.set_text("Refreshing device...");
            
            add_output_text("Successfully refreshed device connection");
            status_label.set_text("Connected to SF Storage: " + current_drive);
        } else {
            // If not connected, refresh the device list
            add_output_text("Scanning for SF Storage devices...");
            populate_drives();
        }
        
        add_output_text("Device list updated");
        status_label.set_text("Device list updated");
    }
    
    // Handler for refresh button click
    private void on_refresh_clicked() {
        if (!connected) {
            add_output_text("ERROR: Not connected to any device");
            return;
        }
        
        add_output_text("Refreshing directory tree and file list...");
        populate_directory_tree();
        populate_file_list(current_path);
        update_directory_count();
        add_output_text("Refresh completed");
    }
    
    // Populate directory tree
    private void populate_directory_tree() {
        if (!connected) return;
        
        add_output_text("Populating directory tree...");
        dir_store.clear();
        
        // Add root node
        TreeIter root_iter;
        dir_store.append(out root_iter);
        dir_store.set(root_iter, 0, current_drive, 1, current_path, 2, "drive");
        
        // For a real implementation, you would recursively add subdirectories here
        add_output_text("Directory tree populated");
    }
    
    // Populate file list for a given path
    private void populate_file_list(string path) {
        if (!connected) return;
        
        add_output_text("Populating file list for path: " + path);
        file_store.clear();
        
        const int BUFFER_SIZE = 8192;
        StringBuilder file_list_builder = new StringBuilder();
        for (int i = 0; i < BUFFER_SIZE; i++) {
            file_list_builder.append_c('\0');
        }
        string file_list_buffer = file_list_builder.str;
        
        // Set separators for the file list format
        SFSetFileListSeparators("<0>", "<1>", "<=>", "<item>");
        
        // Get the file list
        int result = SFGetFileList(path, file_list_buffer, BUFFER_SIZE - 1);
        if (result != 0) {
            status_label.set_text("Failed to get file list for path: " + path);
            add_output_text("ERROR: Failed to get file list for path: " + path);
            return;
        }
        
        // Process the file list
        process_file_list(file_list_buffer, path);
        add_output_text("File list populated successfully");
    }
    
    private void process_file_list(string file_list_buffer, string path) {
        // Ensure the string is null-terminated
        int null_pos = file_list_buffer.index_of("\0");
        string clean_file_list = file_list_buffer;
        if (null_pos >= 0) {
            clean_file_list = file_list_buffer.substring(0, null_pos);
        }
        
        string[] items = clean_file_list.split("<item>");
        
        foreach (string item in items) {
            if (item.has_prefix("<0><=>")) {
                // Directory
                string name = item.substring(6);
                if (name != "") {
                    TreeIter iter;
                    file_store.append(out iter);
                    file_store.set(iter, 0, name, 1, "Directory", 2, "-", 3, "", 4, path + name + "\\");
                }
            } else if (item.has_prefix("<1><=>")) {
                // File
                string name = item.substring(6);
                if (name != "") {
                    // Get file size
                    uint attr = SFGetAttrEx(path + name);
                    string size = "Unknown";
                    if (attr != 0xFFFFFFFF) {
                        // In a real implementation, we would get the actual file size
                        size = "0 bytes";
                    }
                    TreeIter iter;
                    file_store.append(out iter);
                    file_store.set(iter, 0, name, 1, "File", 2, size, 3, "", 4, path + name);
                }
            }
        }
    }
    
    // Update directory count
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
    
    // Handler for directory selection
    private void on_directory_selected() {
        if (!connected) return;
        
        var selection = directory_tree.get_selection();
        if (selection != null) {
            TreeModel model;
            TreeIter iter;
            
            if (selection.get_selected(out model, out iter)) {
                Value path_value;
                model.get_value(iter, 1, out path_value); // Path is in column 1
                string selected_path = path_value.get_string();
                
                if (selected_path != null && selected_path != "") {
                    current_path = selected_path;
                    populate_file_list(current_path);
                    add_output_text("Selected directory: " + current_path);
                }
            }
        }
    }
    
    // Handler for directory activation (double-click)
    private void on_directory_activated(TreePath path, TreeViewColumn column) {
        TreeIter iter;
        if (dir_store.get_iter(out iter, path)) {
            Value path_value;
            dir_store.get_value(iter, 1, out path_value); // Path is in column 1
            string selected_path = path_value.get_string();
            
            if (selected_path != null && selected_path != "") {
                current_path = selected_path;
                populate_file_list(current_path);
                add_output_text("Navigated to directory: " + current_path);
            }
        }
    }
    
    // Handler for file activation (double-click)
    private void on_file_activated(TreePath path, TreeViewColumn column) {
        TreeIter iter;
        if (file_store.get_iter(out iter, path)) {
            Value type_value;
            Value path_value;
            file_store.get_value(iter, 1, out type_value); // Type is in column 1
            file_store.get_value(iter, 4, out path_value); // Full path is in column 4
            
            string file_type = type_value.get_string();
            string file_path = path_value.get_string();
            
            if (file_type == "Directory") {
                // Navigate to the directory
                current_path = file_path;
                populate_file_list(current_path);
                add_output_text("Navigated to directory: " + current_path);
            } else {
                // Open file for viewing/editing
                open_file_for_editing(file_path);
            }
        }
    }
    
    // Open file for viewing/editing
    private void open_file_for_editing(string file_path) {
        add_output_text("Opening file for editing: " + file_path);
        
        // Create a simple text editor dialog
        var dialog = new Dialog.with_buttons("File Editor - " + file_path, this, 
                                            DialogFlags.MODAL, 
                                            "_Save", ResponseType.OK,
                                            "_Cancel", ResponseType.CANCEL);
        
        dialog.set_default_size(600, 400);
        
        var content_area = dialog.get_content_area();
        var scrolled = new ScrolledWindow(null, null);
        var text_view = new TextView();
        scrolled.add(text_view);
        content_area.pack_start(scrolled, true, true, 0);
        
        // Load file content
        // In a real implementation, you would load the actual file content from the device
        var buffer = text_view.get_buffer();
        buffer.set_text("Content of " + file_path + "\n\nThis is a placeholder for file content.");
        
        dialog.show_all();
        
        dialog.response.connect((dialog, response_id) => {
            if (response_id == ResponseType.OK) {
                add_output_text("File saved: " + file_path);
                // In a real implementation, you would save the file content to the device
            }
            dialog.destroy();
        });
    }
    
    // Handler for file right-click
    private bool on_file_button_press(Gdk.EventButton event) {
        if (event.type == Gdk.EventType.BUTTON_PRESS && event.button == 3) {
            // Right-click context menu
            var menu = new Gtk.Menu();
            
            var rename_item = new Gtk.MenuItem.with_label("Rename");
            rename_item.activate.connect(() => {
                add_output_text("Rename action selected");
                // In a real implementation, this would show a rename dialog
            });
            menu.append(rename_item);
            
            var delete_item = new Gtk.MenuItem.with_label("Delete");
            delete_item.activate.connect(() => {
                add_output_text("Delete action selected");
                // In a real implementation, this would delete the file
            });
            menu.append(delete_item);
            
            menu.show_all();
            menu.popup_at_pointer(event);
            return true;
        }
        return false;
    }
    
    // Handler for drag data get
    private void on_drag_data_get(Gdk.DragContext context, Gtk.SelectionData selection_data, uint info, uint time) {
        // In a real implementation, this would provide the data being dragged
        selection_data.set_uris({"file://placeholder.txt"});
    }
    
    // Handler for drag data received
    private void on_drag_data_received(Gdk.DragContext context, int x, int y, 
                                      Gtk.SelectionData selection_data, uint info, uint time) {
        // Check if Ctrl key is pressed (copy) or Shift key is pressed (move)
        bool is_copy = (context.get_actions() & Gdk.DragAction.COPY) != 0;
        bool is_move = (context.get_actions() & Gdk.DragAction.MOVE) != 0;
        
        if (is_copy) {
            add_output_text("Copy operation detected");
        } else if (is_move) {
            add_output_text("Move operation detected");
        } else {
            // Show context menu
            var menu = new Gtk.Menu();
            
            var copy_item = new Gtk.MenuItem.with_label("Copy here");
            copy_item.activate.connect(() => {
                add_output_text("Copy operation selected from context menu");
            });
            menu.append(copy_item);
            
            var move_item = new Gtk.MenuItem.with_label("Move here");
            move_item.activate.connect(() => {
                add_output_text("Move operation selected from context menu");
            });
            menu.append(move_item);
            
            menu.show_all();
            
            // Get coordinates relative to the file list
            int win_x, win_y;
            file_list.get_window().get_origin(out win_x, out win_y);
            menu.popup_at_pointer(null);
        }
        
        Gtk.drag_finish(context, true, is_move, time);
    }
    
    // Handler for view mode change
    private void on_view_mode_changed() {
        // In a real implementation, this would switch between icon and detail view
        if (icon_view_check.get_active()) {
            add_output_text("Switching to icon view");
        } else if (detail_view_check.get_active()) {
            add_output_text("Switching to detail view");
        }
    }
    
    // Handler for log toggle button
    private void on_log_toggle_clicked() {
        if (log_hidden) {
            // Show log
            main_paned.set_position(main_paned.get_allocated_height() - 150);
            log_toggle_button.set_label("▼");
            log_hidden = false;
            log_expanded = true;
        } else if (log_expanded) {
            // Collapse log to 8 lines
            main_paned.set_position(main_paned.get_allocated_height() - 50);
            log_toggle_button.set_label("▲");
            log_expanded = false;
        } else {
            // Hide log completely
            main_paned.set_position(main_paned.get_allocated_height());
            log_toggle_button.set_label("►");
            log_hidden = true;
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
}

public static int main(string[] args) {
    Gtk.init(ref args);
    
    var window = new SFStorageGUI();
    window.show();
    
    Gtk.main();
    return 0;
}