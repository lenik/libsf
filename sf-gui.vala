using GLib;
using Gtk;

// External C function declarations from logging.h
[CCode (cname = "log_more", cheader_filename = "logging.h")]
extern static void log_more();

[CCode (cname = "log_less", cheader_filename = "logging.h")]
extern static void log_less();

[CCode (cname = "loginfo", cheader_filename = "logging.h")]
extern static void loginfo(string message);

[CCode (cname = "loginfo_fmt", cheader_filename = "logging.h")]
extern static void loginfo_fmt(string format, ...);

[CCode (cname = "logwarn", cheader_filename = "logging.h")]
extern static void logwarn(string message);

[CCode (cname = "logerror", cheader_filename = "logging.h")]
extern static void logerror(string message);

[CCode (cname = "logerror_fmt", cheader_filename = "logging.h")]
extern static void logerror_fmt(string format, ...);

[CCode (cname = "logwarn_fmt", cheader_filename = "logging.h")]
extern static void logwarn_fmt(string format, ...);

[CCode (cname = "set_loglevel", cheader_filename = "logging.h")]
extern static void set_loglevel(int value);

[CCode (cname = "get_loglevel", cheader_filename = "logging.h")]
extern static int get_loglevel();

// External C function declarations from sf-base.h
[CCode (cname = "loadDefaultPassword", cheader_filename = "sf-base.h")]
extern static bool loadDefaultPassword();

[CCode (cname = "SFReadFileHeader", cheader_filename = "sf-base.h")]
extern static string SFReadFileHeader(string path, int bytes);

[CCode (cname = "loadDefaultDrive", cheader_filename = "sf-base.h")]
extern static bool loadDefaultDrive();

[CCode (cname = "loadDefaultPartition", cheader_filename = "sf-base.h")]
extern static bool loadDefaultPartition();

[CCode (cname = "loadDefaults", cheader_filename = "sf-base.h")]
extern static bool loadDefaults();

[CCode (cname = "SFStart", cheader_filename = "sf-base.h")]
extern static bool SFStart();

[CCode (cname = "SFStop", cheader_filename = "sf-base.h")]
extern static bool SFStop();

[CCode (cname = "setFileListSeparators", cheader_filename = "sf-base.h")]
extern static void setFileListSeparators(string szDirHead, string szFileHead, 
                                        string szHeadNameSeparator, string szItemSeparator);

[CCode (cname = "getAvailablePartitions", cheader_filename = "sf-base.h", array_length_pos = 2)]
extern static int getAvailablePartitions(string drive, int[] partitions);

[CCode (cname = "setDrive", cheader_filename = "sf-base.h")]
extern static void setDrive(string drive);

[CCode (cname = "setPartition", cheader_filename = "sf-base.h")]
extern static void setPartition(int partition);

[CCode (cname = "setPassword", cheader_filename = "sf-base.h")]
extern static void setPassword(string password);

[CCode (cname = "getCurrentDrive", cheader_filename = "sf-base.h")]
extern static unowned string getCurrentDrive();

[CCode (cname = "getCurrentPartition", cheader_filename = "sf-base.h")]
extern static int getCurrentPartition();

[CCode (cname = "getCurrentPassword", cheader_filename = "sf-base.h")]
extern static unowned string getCurrentPassword();

[CCode (cname = "SFGetFileListLocal", cheader_filename = "sf-base.h")]
extern static string SFGetFileListLocal(string path, out int count, out int error);

[CCode (cname = "SFDeleteLocal", cheader_filename = "sf-base.h")]
extern static int SFDeleteLocal(string localPath);

[CCode (cname = "SFRenameLocal", cheader_filename = "sf-base.h")]
extern static int SFRenameLocal(string szOldName, string szNewName);

[CCode (cname = "SFGetAttrExLocal", cheader_filename = "sf-base.h")]
extern static uint SFGetAttrExLocal(string localPath);

[CCode (cname = "printError", cheader_filename = "sf-base.h")]
extern static void printError(string operation, int error_code);

[CCode (cname = "checkError", cheader_filename = "sf-base.h")]
extern static bool checkError(int error_code, string operation);

// External C function declarations from sf-api.h (for backward compatibility)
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
extern static uint SFGetAttrEx(string localPath);

[CCode (cname = "SFFormat", cheader_filename = "sf-api.h")]
extern static int SFFormat(string szRootDir);

[CCode (cname = "SFDiskGetDrives", cheader_filename = "sf-api.h")]
extern static int SFDiskGetDrives(uint8[] szDrives);

[CCode (cname = "SFDelete", cheader_filename = "sf-api.h")]
extern static int SFDelete(string localPath);

[CCode (cname = "SFRename", cheader_filename = "sf-api.h")]
extern static int SFRename(string szOldName, string szNewName);

[CCode (cname = "DIR_HEAD", cheader_filename = "sf-base.h")]
extern static string DIR_HEAD;

[CCode (cname = "FILE_HEAD", cheader_filename = "sf-base.h")]
extern static string FILE_HEAD;

[CCode (cname = "HEAD_SEPARATOR", cheader_filename = "sf-base.h")]
extern static string HEAD_SEPARATOR;

[CCode (cname = "ITEM_SEPARATOR", cheader_filename = "sf-base.h")]
extern static string ITEM_SEPARATOR;

public class SFStorageGUIModular : Gtk.Window {
    // UI Components
    private DeviceBar device_bar;
    private StorageTree storage_tree;
    private StorageFileList storage_file_list;
    private Label status_label;
    private Label dir_count_label;
    private TextView output_text;
    private Paned main_paned;
    private Paned content_paned;
    private Button log_toggle_button;
    
    // Data
    private string current_drive = "";
    private int current_partition = 0;
    private string current_path = "";
    private bool connected = false;
    private int directory_count = 0;
    private bool log_expanded = true;
    private bool log_hidden = false;
    
    public SFStorageGUIModular() {
        loginfo("Creating SF Storage GUI window");
        Object(title: "SF Storage Explorer (Modular)");
        this.set_default_size(1000, 700);
        this.destroy.connect(Gtk.main_quit);
        
        loginfo("Setting up UI components");
        // Create UI
        setup_ui();

        // Set driver mode
        int result = SFDiskSetDriverMode(DRIVER_USB_SCSI);
        loginfo_fmt("Set driver mode result: %d", result);

        bool loaded = true;
        loaded = loadDefaults();
        if (! loaded) {
            logerror("error load defaults, quit");
            Process.exit(1);
        } else {
            //  set default password
            string password = getCurrentPassword();
            loginfo_fmt("password: \"%s\"", password);
            device_bar.set_password(password);
        }
        
        loginfo("Populating available drives");
        //  Populate drives on startup
        populate_drives();
        
        loginfo("SF Storage GUI initialized successfully");

        auto_connect();
    }
    
    private void auto_connect() {
        loginfo("Attempting to auto-connect");
        string drive = getCurrentDrive();
        int partition = getCurrentPartition();
        string password = getCurrentPassword();
        
        if (drive != null && drive != "") {
            loginfo_fmt("Auto-connecting to drive: %s, partition: %d", drive, partition);
            on_connect_clicked(drive, password, partition);
        } else {
            logwarn("Auto-connect failed: No default drive found");
        }
    }
    
    private void setup_ui() {
        loginfo("Setting up main UI layout");
        var main_box = new Box(Orientation.VERTICAL, 0);
        
        // Device bar
        loginfo("Creating device bar component");
        device_bar = new DeviceBar();
        device_bar.connect_clicked.connect(on_connect_clicked);
        device_bar.disconnect_clicked.connect(on_disconnect_clicked);
        device_bar.refresh_clicked.connect(on_refresh_clicked);
        device_bar.update_clicked.connect(on_update_clicked);
        device_bar.drive_changed.connect(on_drive_changed);
        main_box.pack_start(device_bar, false, false, 0);
        
        // Status bar
        loginfo("Creating status bar");
        var status_bar = new Box(Orientation.HORIZONTAL, 5);
        status_label = new Label("Ready");
        status_label.set_margin_start(5);
        status_label.set_margin_end(5);
        
        // Directory count display
        var count_box = new Box(Orientation.HORIZONTAL, 5);
        var count_label = new Label("Directories:");
        dir_count_label = new Label("0");
        dir_count_label.set_markup("<b>0</b>");
        
        count_box.pack_start(count_label, false, false, 0);
        count_box.pack_start(dir_count_label, false, false, 0);
        count_box.set_margin_start(5);
        count_box.set_margin_end(5);
        
        status_bar.pack_start(status_label, false, false, 0);
        status_bar.pack_end(count_box, false, false, 0);
        
        main_box.pack_start(status_bar, false, false, 0);
        
        // Main content area
        loginfo("Creating main content area");
        main_paned = new Paned(Orientation.HORIZONTAL);
        main_paned.set_position(250);
        main_paned.set_hexpand(true);
        main_paned.set_vexpand(true);
        
        // Left part - directory tree
        loginfo("Creating storage tree component");
        storage_tree = new StorageTree();
        storage_tree.directory_selected.connect(on_directory_selected);
        storage_tree.directory_activated.connect(on_directory_activated);
        main_paned.pack1(storage_tree, true, true);
        
        // Right part - file list and preview
        loginfo("Creating file list and preview area");
        content_paned = new Paned(Orientation.VERTICAL);
        content_paned.set_position(200);
        content_paned.set_hexpand(true);
        content_paned.set_vexpand(true);
        
        storage_file_list = new StorageFileList();
        storage_file_list.file_activated.connect(on_file_activated);
        storage_file_list.directory_activated.connect(on_directory_activated_from_list);
        storage_file_list.set_hexpand(true);
        storage_file_list.set_vexpand(true);
        
        var preview_label = new Label("Preview");
        preview_label.set_halign(Align.START);
        preview_label.set_margin_start(5);
        preview_label.set_margin_top(5);
        
        output_text = new TextView();
        output_text.set_editable(false);
        output_text.set_cursor_visible(false);
        output_text.set_wrap_mode(WrapMode.WORD_CHAR);
        
        var scrolled_preview = new ScrolledWindow(null, null);
        scrolled_preview.set_policy(PolicyType.AUTOMATIC, PolicyType.AUTOMATIC);
        scrolled_preview.add(output_text);
        
        var preview_box = new Box(Orientation.VERTICAL, 0);
        preview_box.pack_start(preview_label, false, false, 0);
        preview_box.pack_start(scrolled_preview, true, true, 0);
        
        content_paned.pack1(storage_file_list, true, true);
        content_paned.pack2(preview_box, true, true);
        
        main_paned.pack2(content_paned, true, true);
        
        main_box.pack_start(main_paned, true, true, 0);
        
        // Log area toggle
        loginfo("Creating log area toggle");
        var bottom_bar = new Box(Orientation.HORIZONTAL, 5);
        log_toggle_button = new Button.with_label("Hide Log");
        log_toggle_button.clicked.connect(on_log_toggle_clicked);
        bottom_bar.pack_end(log_toggle_button, false, false, 5);
        
        main_box.pack_start(bottom_bar, false, false, 0);
        
        this.add(main_box);
        loginfo("UI setup completed");
    }
    
    private void populate_drives() {
        loginfo("Populating drive list");
        
        // Get drive count
        int count = SFDiskGetCount();
        loginfo_fmt("Available drives count: %d", count);
        
        if (count <= 0) {
            logwarn("No drives available");
            status_label.set_text("No drives available");
            device_bar.populate_drives(new string[] {});
            return;
        }
        
        // Get drive list
        uint8[] drives_buffer = new uint8[256];
        int len = SFDiskGetDrives(drives_buffer);
        loginfo_fmt("Drive list length: %d", len);
        
        if (len <= 0) {
            logwarn("Empty drive list");
            status_label.set_text("No drives available");
            device_bar.populate_drives(new string[] {});
            return;
        }
        
        // Process drive list
        string drives_str = (string) drives_buffer;
        loginfo_fmt("Raw drive list: '%s'", drives_str);
        
        string[] drives = drives_str.split(":");
        loginfo_fmt("Processed drive list: %s", string.joinv(", ", drives));
        
        device_bar.populate_drives(drives);
        status_label.set_text("Drives populated");
        
        // If we have drives, populate partitions for the first drive
        if (drives.length > 0 && drives[0] != "") {
            // select first drive
            device_bar.select_drive(drives[0]);

            populate_partitions(drives[0]);
        }
    }
    
    private void populate_partitions(string drive) {
        loginfo_fmt("Populating partitions for drive: %s", drive);
        
        int[] partitions = new int[8]; // Max 8 partitions
        int count = getAvailablePartitions(drive, partitions);
        loginfo_fmt("Found %d available partitions", count);
        
        if (count > 0) {
            int[] available_partitions = new int[count];
            for (int i = 0; i < count; i++) {
                available_partitions[i] = partitions[i];
            }
            device_bar.populate_partitions(available_partitions);

            // select first partition
            device_bar.select_partition(available_partitions[0]);
        } else {
            device_bar.populate_partitions(new int[] {});
        }
    }
    
    private void on_connect_clicked(string drive, string password, int partition) {
        loginfo("Connect button clicked");
        loginfo_fmt("Selected drive: %s, partition: %d", drive, partition);
        
        // Set the drive, partition, and password in base functions
        setDrive(drive);
        setPartition(partition);
        setPassword(password);
        
        // Connect to the drive using base functions
        loginfo("Connecting to selected drive and partition");
        if (SFDiskOpen(drive, password) != 0) {
            logerror_fmt("Failed to open drive %s", drive);
            var dialog = new MessageDialog(this, DialogFlags.MODAL, MessageType.ERROR,
                                         ButtonsType.OK, "Failed to connect to drive %s", drive);
            dialog.run();
            dialog.destroy();
            return;
        }
        
        loginfo("Drive connected successfully");
        current_drive = drive;
        current_partition = partition;
        connected = true;
        device_bar.update_connection_state(true);
        status_label.set_text("Connected to " + drive + " partition " + partition.to_string());
        
        // Set file list separators
        loginfo("Setting file list separators");
        setFileListSeparators("/", ">", "=", "::");
        
        // Refresh the file list
        loginfo("Refreshing file list");
        refresh_file_list("/");
    }
    
    private void on_disconnect_clicked() {
        loginfo("Disconnect button clicked");
        if (connected) {
            loginfo("Closing drive connection");
            SFDiskClose();
            connected = false;
            device_bar.update_connection_state(false);
            status_label.set_text("Disconnected");
            loginfo("Drive disconnected successfully");
        }
    }
    
    private void on_refresh_clicked() {
        loginfo("Refresh button clicked");
        if (connected) {
            loginfo("Refreshing file list");
            refresh_file_list(current_path);
        }
    }
    
    private void on_drive_changed(string drive) {
        loginfo_fmt("Drive changed to: %s", drive);
        if (!connected) {
            populate_partitions(drive);
        }
    }
    
    private void on_update_clicked() {
        loginfo("Update button clicked");
        loginfo("Updating drive list");
        populate_drives();
    }
    
    private void on_directory_selected(string path) {
        loginfo_fmt("Directory selected: %s", path);
        current_path = path;
        refresh_file_list(path);
    }
    
    private void on_file_selected(string path) {
        loginfo_fmt("File selected: %s", path);
        // For now, just display the file path in the preview area
        var buffer = output_text.get_buffer();
        buffer.set_text("Selected file: " + path, -1);
    }
    
    private void on_directory_activated(string path) {
        loginfo_fmt("Directory activated: %s", path);
        current_path = path;
        refresh_file_list(path);
    }
    
    private void on_directory_activated_from_list(string path) {
        loginfo_fmt("Directory activated from list: %s", path);
        current_path = path;
        // Auto-navigate the directory tree to this path
        storage_tree.navigate_to_directory(path);
        refresh_file_list(path);
    }
    
    private void on_file_activated(string path) {
        loginfo_fmt("File activated: %s", path);
        
        // Check if it's a text file by reading header
        if (is_text_file(path)) {
            display_text_file_preview(path);
        } else {
            var buffer = output_text.get_buffer();
            buffer.set_text("Binary file: " + path + "\n\nPreview not available for binary files.", -1);
        }
    }
    
    private bool is_text_file(string path) {
        if (!connected) {
            return false;
        }
        
        try {
            // Read first 100 bytes to detect if file is text
            string header = SFReadFileHeader(path, 100);
            if (header == null || header == "") {
                return false;
            }
            
            // Check for binary characters (null bytes, control chars except tab/newline)
            for (int i = 0; i < header.length; i++) {
                char c = header[i];
                if (c == 0 || (c < 32 && c != 9 && c != 10 && c != 13)) {
                    return false;
                }
            }
            return true;
        } catch (Error e) {
            logwarn_fmt("Error reading file header for %s: %s", path, e.message);
            return false;
        }
    }
    
    private void display_text_file_preview(string path) {
        if (!connected) {
            return;
        }
        
        try {
            // Read first 4KB for preview
            string content = SFReadFileHeader(path, 4096);
            if (content != null && content != "") {
                var buffer = output_text.get_buffer();
                buffer.set_text("File: " + path + "\n\n" + content, -1);
            } else {
                var buffer = output_text.get_buffer();
                buffer.set_text("File: " + path + "\n\nEmpty file or read error.", -1);
            }
        } catch (Error e) {
            var buffer = output_text.get_buffer();
            buffer.set_text("File: " + path + "\n\nError reading file: " + e.message, -1);
        }
    }
    
    private void on_log_toggle_clicked() {
        loginfo("Log toggle button clicked");
        // This would normally toggle the log area visibility
        // For now, just change the button text
        log_expanded = !log_expanded;
        log_toggle_button.set_label(log_expanded ? "Hide Log" : "Show Log");
    }
    
    private void refresh_file_list(string path) {
        loginfo_fmt("Refreshing file list for path: %s", path);
        if (!connected) {
            return;
        }
        
        // Use the partition-aware file list function
        int count = 0;
        int error = 0;
        string file_list = SFGetFileListLocal(path, out count, out error);
        
        if (file_list == null) {
            logerror_fmt("Failed to get file list for path %s: %d", path, error);
            status_label.set_text("Error getting file list");
            return;
        }
    
        loginfo_fmt("File list result: %s", file_list);
        status_label.set_text("Browsing: " + path);

        storage_file_list.clear();
        // Don't clear the tree - maintain full tree structure
        var files = file_list.split("::");
        foreach (var file in files) {
            if (file.length > 2) {
                var type = file.substring(0, 2);
                var name = file.substring(2);
                if (type == "/=") {
                    storage_file_list.add_file(name, "dir", "", "", path + name + "/");
                    storage_tree.add_directory(name, path + name + "/"); // Add to directory tree
                    directory_count++;
                } else if (type == ">=") {
                    storage_file_list.add_file(name, "file", "", "", path + name);
                }
            }
        }
        
        // Update directory count display
        dir_count_label.set_markup("<b>" + directory_count.to_string() + "</b>");
    }
    
    private void print_usage(string program_name) {
        GLib.stdout.printf("Usage: %s [options]\n", program_name);
        GLib.stdout.printf("\nOptions:\n");
        GLib.stdout.printf("  -v, --verbose    Increase verbosity (can be used multiple times)\n");
        GLib.stdout.printf("  -q, --quiet      Decrease verbosity (can be used multiple times)\n");
        GLib.stdout.printf("  -h, --help       Show this help message\n");
        GLib.stdout.printf("\nThis will start the SF Storage GUI application.\n");
    }

    public static int main(string[] args) {
        // Parse command line options
        bool verbose = false;
        bool quiet = false;
        bool help = false;
        
        try {
            var options = new OptionEntry[4];
            options[0] = { "verbose", 'v', 0, OptionArg.NONE, ref verbose, "Increase verbosity", null };
            options[1] = { "quiet", 'q', 0, OptionArg.NONE, ref quiet, "Decrease verbosity", null };
            options[2] = { "help", 'h', 0, OptionArg.NONE, ref help, "Show help", null };
            options[3] = { null };
            
            var opt_context = new OptionContext("- SF Storage GUI");
            opt_context.set_help_enabled(true);
            opt_context.add_main_entries(options, null);
            
            if (!opt_context.parse(ref args)) {
                return 1;
            }
            
            if (help) {
                var app = new SFStorageGUIModular();
                app.print_usage(args[0]);
                return 0;
            }
            
            // Process logging options
            if (verbose) {
                log_more();
                GLib.stdout.printf("Verbose mode enabled. Log level: %d\n", get_loglevel());
            }
            
            if (quiet) {
                log_less();
                GLib.stdout.printf("Quiet mode enabled. Log level: %d\n", get_loglevel());
            }
            
            GLib.stdout.printf("Starting SF Storage GUI. Log level: %d\n", get_loglevel());
            
        } catch (OptionError e) {
            GLib.stderr.printf("Error: %s\n", e.message);
            GLib.stderr.printf("Run '%s --help' to see a full list of available command line options.\n", args[0]);
            return 1;
        }
        
        // Initialize GTK
        Gtk.init(ref args);
        
        // Create and show the main window
        var app = new SFStorageGUIModular();
        //  return 0;

        app.show_all();
        
        // Start the GTK main loop
        Gtk.main();
        
        return 0;
    }
}