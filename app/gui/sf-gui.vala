using GLib;
using Gtk;

// External C function declarations from logging-sf.h
[CCode (cname = "log_more", cheader_filename = "bas/log/uselog.h")]
extern static void log_more();

[CCode (cname = "log_less", cheader_filename = "bas/log/uselog.h")]
extern static void log_less();

[CCode (cname = "loginfo", cheader_filename = "bas/log/uselog.h")]
extern static void loginfo(string message);

[CCode (cname = "loginfo_fmt", cheader_filename = "bas/log/uselog.h")]
extern static void loginfo_fmt(string format, ...);

[CCode (cname = "logwarn", cheader_filename = "bas/log/uselog.h")]
extern static void logwarn(string message);

[CCode (cname = "logerror", cheader_filename = "bas/log/uselog.h")]
extern static void logerror(string message);

[CCode (cname = "logerror_fmt", cheader_filename = "bas/log/uselog.h")]
extern static void logerror_fmt(string format, ...);

[CCode (cname = "logwarn_fmt", cheader_filename = "bas/log/uselog.h")]
extern static void logwarn_fmt(string format, ...);

[CCode (cname = "set_loglevel", cheader_filename = "bas/log/uselog.h")]
extern static void set_loglevel(int value);

[CCode (cname = "get_loglevel", cheader_filename = "bas/log/uselog.h")]
extern static int get_loglevel();

// External C function declarations from sf-base.h
[CCode (cname = "drive_config_loadDefaultPassword", cheader_filename = "sf-base.h")]
extern static bool loadDefaultPassword(void* config);

[CCode (cname = "sfx_readHeader", cheader_filename = "sf-base.h")]
extern static string sfx_readHeader(void* config, string localPath, int bytes);

[CCode (cname = "detect_file_type", cheader_filename = "file_type.h")]
extern static unowned string detect_file_type(string path, [CCode (array_length = false)] uint8[] header, size_t header_len);

[CCode (cname = "drive_config_loadDefaultDrive", cheader_filename = "sf-base.h")]
extern static bool loadDefaultDrive(void* config);

[CCode (cname = "drive_config_loadDefaultPartition", cheader_filename = "sf-base.h")]
extern static bool loadDefaultPartition(void* config);

[CCode (cname = "drive_config_loadDefaults", cheader_filename = "sf-base.h")]
extern static bool loadDefaults(void* config);

[CCode (cname = "sfx_init", cheader_filename = "sf-base.h")]
extern static void* sfx_init();

[CCode (cname = "sfx_start", cheader_filename = "sf-base.h")]
extern static bool sfx_start(void* config);

[CCode (cname = "sfx_stop", cheader_filename = "sf-base.h")]
extern static bool sfx_stop(void* config);

[CCode (cname = "sfx_use", cheader_filename = "sf-base.h")]
extern static bool sfx_use(void* config);

[CCode (cname = "sfx_setFileListSeparators", cheader_filename = "sf-base.h")]
extern static void setFileListSeparators(void* config, string szDirHead, string szFileHead,
                                        string szHeadNameSeparator, string szItemSeparator);

[CCode (cname = "sfx_getAvailablePartitions", cheader_filename = "sf-base.h", array_length_pos = 2)]
extern static int getAvailablePartitions(string drive, int[] partitions);

[CCode (cname = "drive_config_drive", cheader_filename = "sf-base.h")]
extern static void setDrive(void* config, string drive);

[CCode (cname = "drive_config_partition", cheader_filename = "sf-base.h")]
extern static void setPartition(void* config, int partition);

[CCode (cname = "drive_config_password", cheader_filename = "sf-base.h")]
extern static void setPassword(void* config, string password);

[CCode (cname = "drive_config_get_drive", cheader_filename = "sf-base.h")]
extern static unowned string getDrive(void* config);

[CCode (cname = "drive_config_get_partition", cheader_filename = "sf-base.h")]
extern static int getPartition(void* config);

[CCode (cname = "drive_config_get_password", cheader_filename = "sf-base.h")]
extern static unowned string getPassword(void* config);

[CCode (cname = "drive_config_get_workdir", cheader_filename = "sf-base.h")]
extern static unowned string drive_config_get_workdir(void* config);

[CCode (cname = "drive_config_workdir", cheader_filename = "sf-base.h")]
extern static void drive_config_workdir(void* config, string workdir);

[CCode (cname = "drive_config_dup", cheader_filename = "sf-base.h")]
extern static void* drive_config_dup(void* template, string drive, int partition);

[CCode (cname = "sfx_readDir_legacy", cheader_filename = "sf-base.h")]
extern static string sfx_readDir_legacy(void* config, string path, out int count, out int error);

[CCode (cname = "sfx_openReadOnly", cheader_filename = "sf-base.h")]
extern static int sfx_openReadOnly(void* config, string filename);

[CCode (cname = "sfx_delete", cheader_filename = "sf-base.h")]
extern static int sfx_delete(void* config, string localPath);

[CCode (cname = "sfx_rename", cheader_filename = "sf-base.h")]
extern static int sfx_rename(void* config, string szOldName, string szNewName);

[CCode (cname = "sfx_getAttrEx", cheader_filename = "sf-base.h")]
extern static uint sfx_getAttrEx(void* config, string localPath);

[CCode (cname = "printError", cheader_filename = "sf-base.h")]
extern static void printError(string operation, int error_code);

[CCode (cname = "checkError", cheader_filename = "sf-base.h")]
extern static bool checkError(int error_code, string operation);

// External C function declarations from sf-api.h (for backward compatibility)
[CCode (cname = "SFDiskSetDriverMode", cheader_filename = "sf-api.h")]
extern static int SFDiskSetDriverMode(int nDriverMode);

// DRIVER_USB_SCSI is a C macro, so we define it as a Vala constant
const int DRIVER_USB_SCSI = 1;

[CCode (cname = "SFDiskGetCount", cheader_filename = "sf-api.h")]
extern static int SFDiskGetCount();

[CCode (cname = "SFDiskOpen", cheader_filename = "sf-api.h")]
extern static int SFDiskOpen(string szDrive, string? szPwd);

[CCode (cname = "SFDiskClose", cheader_filename = "sf-api.h")]
extern static int SFDiskClose();

[CCode (cname = "sf_read", cheader_filename = "sf-api.h")]
extern static uint32 SFRead(int fd, [CCode (array_length = false)] uint8[] buffer, uint32 len);

[CCode (cname = "SFClose", cheader_filename = "sf-api.h")]
extern static int SFClose(int fd);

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
extern static int SFDiskGetDrives(char[] szDrives);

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
    private void* config = null;
    private bool connected = false;
    private int directory_count = 0;
    private bool log_expanded = true;
    private bool log_hidden = false;
    
    // File info timeout
    private uint info_timeout_ms = 1000;
    private uint file_info_timeout_id = 0;
    private string pending_file_path = "";
    
    // Random player mode
    private RandomPlayer? random_player = null;
    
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
        config = sfx_init();
        loaded = loadDefaults(config);
        if (! loaded) {
            logerror("error load defaults, quit");
            Process.exit(1);
        } else {
            //  set default password
            string password = getPassword(config);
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
        string drive = getDrive(config);
        int partition = getPartition(config);
        string password = getPassword(config);
        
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
        storage_file_list.file_selected.connect(on_file_selected);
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
        char[] drives_buffer = new char[256];
        int len = SFDiskGetDrives(drives_buffer);
        loginfo_fmt("Drive list length: %d", len);
        
        if (len <= 0) {
            logwarn("Empty drive list");
            status_label.set_text("No drives available");
            device_bar.populate_drives(new string[] {});
            return;
        }
        
        // Process drive list - each character is a drive letter
        string drives_str = (string) drives_buffer;
        loginfo_fmt("Raw drive list: '%s'", drives_str);

        string[] drives = new string[len];
        for (int i = 0; i < len; i++) {
            drives[i] = drives_str[i].to_string();
        }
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
    
    private string get_workdir() {
        return drive_config_get_workdir(config);
    }
    
    private void set_workdir(string path) {
        drive_config_workdir(config, path);
    }
    
    private void on_connect_clicked(string drive, string password, int partition) {
        loginfo("Connect button clicked");
        loginfo_fmt("Selected drive: %s, partition: %d", drive, partition);

        if (config != null) {
            sfx_stop(config);
        }

        if (drive != null && drive != "") {
            setDrive(config, drive);
        }
        if (partition >= 0) {
            setPartition(config, partition);
        }
        if (password != null && password != "") {
            setPassword(config, password);
        }

        if (!sfx_use(config)) {
            logerror_fmt("Failed to open drive %s", drive);
            var dialog = new MessageDialog(this, DialogFlags.MODAL, MessageType.ERROR,
                                         ButtonsType.OK, "Failed to connect to drive %s", drive);
            dialog.run();
            dialog.destroy();
            return;
        }
        
        loginfo("Drive connected successfully");
        connected = true;
        device_bar.update_connection_state(true);
        status_label.set_text("Connected to " + drive + " partition " + partition.to_string());
        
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
            refresh_file_list(get_workdir());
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
        set_workdir(path);
        refresh_file_list(path);
    }
    
    private void on_file_selected(string path) {
        loginfo_fmt("File selected: %s", path);
        
        // Cancel any pending timeout
        if (file_info_timeout_id != 0) {
            Source.remove(file_info_timeout_id);
            file_info_timeout_id = 0;
        }
        
        pending_file_path = path;
        
        // If timeout is 0, show info immediately
        if (info_timeout_ms == 0) {
            show_file_info(path);
        } else {
            // Set timeout to show file info
            file_info_timeout_id = Timeout.add(info_timeout_ms, () => {
                show_file_info(pending_file_path);
                file_info_timeout_id = 0;
                return false; // Remove timeout
            });
        }
    }
    
    private bool show_file_info(string path) {
        if (!connected || path == null || path == "") {
            return false;
        }
        
        try {
            // Read first 512 bytes for file type detection
            string header = sfx_readHeader(config, path, 512);
            if (header == null || header == "") {
                status_label.set_text("File: " + path + " (empty or unreadable)");
                return false;
            }
            
            // Detect file type using C function
            // Convert string to uint8 array for C function
            uint8[] header_bytes = new uint8[header.length];
            for (int i = 0; i < header.length; i++) {
                header_bytes[i] = (uint8)header[i];
            }
            unowned string? file_type_cstr = detect_file_type(path, header_bytes, (size_t)header_bytes.length);
            string file_type = file_type_cstr ?? "unknown";
            status_label.set_text("File: " + path + " - " + file_type);
            loginfo_fmt("File info: %s - %s", path, file_type);
            
        } catch (Error e) {
            status_label.set_text("File: " + path + " (error: " + e.message + ")");
            logwarn_fmt("Error reading file info for %s: %s", path, e.message);
        }
        
        return false;
    }
    
    
    private void on_directory_activated(string path) {
        loginfo_fmt("Directory activated: %s", path);
        set_workdir(path);
        refresh_file_list(path);
    }
    
    private void on_directory_activated_from_list(string path) {
        loginfo_fmt("Directory activated from list: %s", path);
        set_workdir(path);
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
            string header = sfx_readHeader(config, path, 100);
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
            string content = sfx_readHeader(config, path, 4096);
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
        string file_list = sfx_readDir_legacy(config, path, out count, out error);
        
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
        GLib.stdout.printf("  -v, --verbose         Increase verbosity (can be used multiple times)\n");
        GLib.stdout.printf("  -q, --quiet           Decrease verbosity (can be used multiple times)\n");
        GLib.stdout.printf("  --info-timeout=NUM    File info display timeout in milliseconds (default: 1000, 0 = immediate)\n");
        GLib.stdout.printf("  --random-player       Enable random player mode for auto GUI testing\n");
        GLib.stdout.printf("  -h, --help            Show this help message\n");
        GLib.stdout.printf("\nThis will start the SF Storage GUI application.\n");
    }
    
    public void set_info_timeout(uint timeout_ms) {
        info_timeout_ms = timeout_ms;
        if (random_player != null && random_player.running) {
            info_timeout_ms = 0; // Remove timeout in random player mode
        }
    }
    
    public void set_random_player_mode(bool enable) {
        if (enable) {
            if (random_player == null) {
                random_player = new RandomPlayer(storage_tree, storage_file_list, this);
                // Set up silent callbacks
                random_player.on_silent_copy = silent_copy_file;
                random_player.on_silent_export = silent_export_file;
                random_player.on_silent_read = silent_read_file;
                random_player.on_silent_navigate = silent_navigate_directory;
                random_player.on_silent_select = silent_select_file;
            }
            info_timeout_ms = 0; // Remove timeout in random player mode
            random_player.start();
            loginfo("Random player mode enabled");
        } else {
            if (random_player != null) {
                random_player.stop();
            }
            loginfo("Random player mode disabled");
        }
    }
    
    // Silent file operations (no dialogs)
    private void silent_copy_file(string source, string dest) {
        if (!connected) {
            return;
        }
        
        try {
            // Open source file
            int src_fd = sfx_openReadOnly(config, source);
            if (src_fd < 0) {
                logwarn_fmt("Failed to open source file for copy: %s", source);
                return;
            }
            
            // Create destination file
            var dest_file = File.new_for_path(dest);
            var parent = dest_file.get_parent();
            if (parent != null && !parent.query_exists()) {
                parent.make_directory_with_parents();
            }
            
            var dest_stream = dest_file.create(FileCreateFlags.NONE);
            var dest_ostream = new DataOutputStream(dest_stream);
            
            // Copy data
            uint8[] buffer = new uint8[4096];
            int bytes_read;
            while ((bytes_read = (int)SFRead(src_fd, buffer, 4096)) > 0) {
                dest_ostream.write(buffer[0:bytes_read]);
            }
            
            dest_ostream.close();
            SFClose(src_fd);
            loginfo_fmt("Silent copy: %s -> %s", source, dest);
        } catch (Error e) {
            logwarn_fmt("Error in silent copy: %s", e.message);
        }
    }
    
    private void silent_export_file(string source, string dest) {
        // Export is same as copy for now
        silent_copy_file(source, dest);
    }
    
    private void silent_read_file(string path) {
        if (!connected) {
            return;
        }
        
        // Just trigger file selection (which will show file info)
        on_file_selected(path);
    }
    
    private void silent_navigate_directory(string path) {
        if (!connected) {
            return;
        }
        
        // Navigate without showing dialogs
        set_workdir(path);
        refresh_file_list(path);
        if (storage_tree != null) {
            storage_tree.navigate_to_directory(path);
        }
    }
    
    private void silent_select_file(string path) {
        if (!connected) {
            return;
        }
        
        // Select file silently (triggers file info display)
        on_file_selected(path);
    }

    public static int main(string[] args) {
        // Parse command line options
        bool verbose = false;
        bool quiet = false;
        bool help = false;
        bool random_player = false;
        string? info_timeout_str = null;
        
        try {
            var options = new OptionEntry[6];
            options[0] = { "verbose", 'v', 0, OptionArg.NONE, ref verbose, "Increase verbosity", null };
            options[1] = { "quiet", 'q', 0, OptionArg.NONE, ref quiet, "Decrease verbosity", null };
            options[2] = { "info-timeout", 0, 0, OptionArg.STRING, ref info_timeout_str, "File info timeout in ms (0 = immediate)", "NUM" };
            options[3] = { "random-player", 0, 0, OptionArg.NONE, ref random_player, "Enable random player mode", null };
            options[4] = { "help", 'h', 0, OptionArg.NONE, ref help, "Show help", null };
            options[5] = { null };
            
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
        
        // Set info timeout if specified
        if (info_timeout_str != null) {
            int64 parsed = 0;
            if (int64.try_parse(info_timeout_str, out parsed) && parsed >= 0) {
                uint timeout_ms = (uint)parsed;
                app.set_info_timeout(timeout_ms);
                GLib.stdout.printf("File info timeout set to %u ms\n", timeout_ms);
            } else {
                GLib.stderr.printf("Warning: Invalid info-timeout value: %s\n", info_timeout_str);
            }
        }
        
        // Enable random player mode if requested
        if (random_player) {
            app.set_random_player_mode(true);
            GLib.stdout.printf("Random player mode enabled\n");
        }

        app.show_all();
        
        // Start the GTK main loop
        Gtk.main();
        
        return 0;
    }
}
