using GLib;
using Gtk;
using Posix;

// External C function declarations
[CCode (cname = "SFDiskSetDriverMode", cheader_filename = "sf-api.h")]
extern static int SFDiskSetDriverMode(int nDriverMode);

[CCode (cname = "SFDiskGetCount", cheader_filename = "sf-api.h")]
extern static int SFDiskGetCount();

[CCode (cname = "SFDiskGetDrives", cheader_filename = "sf-api.h")]
extern static int SFDiskGetDrives([CCode (array_length = false)] char[] szDrives, int nBufferLength);

[CCode (cname = "SFDiskOpen", cheader_filename = "sf-api.h")]
extern static int SFDiskOpen(string szDrive, string? szPwd);

[CCode (cname = "SFDiskClose", cheader_filename = "sf-api.h")]
extern static int SFDiskClose();

[CCode (cname = "SFDiskUpdateCDROM", cheader_filename = "sf-api.h")]
extern static int SFDiskUpdateCDROM(string szDrive, string szISOFile, void* pCallBack, size_t pCustomData);

// C callback functions - declared in sf-burner-callback.c
[CCode (cname = "burn_progress_callback")]
extern static void burn_progress_callback(size_t nCustomData, size_t nPos, size_t nMax);

[CCode (cname = "get_console_burn_callback")]
extern static void* get_console_burn_callback();

[CCode (cname = "sf_burner_set_progress_ui")]
extern static void sf_burner_set_progress_ui(void* progress_bar, void* status_label);

[CCode (cname = "sf_burner_clear_progress_ui")]
extern static void sf_burner_clear_progress_ui();

[CCode (cname = "getErrorName", cheader_filename = "sf-api.h")]
extern static unowned string getErrorName(int code);

[CCode (cname = "sfx_init", cheader_filename = "sf-base.h")]
extern static void* sfx_init();

[CCode (cname = "sfx_use", cheader_filename = "sf-base.h")]
extern static bool sfx_use(void* config);

[CCode (cname = "drive_config_get_drive", cheader_filename = "sf-base.h")]
extern static unowned string drive_config_get_drive(void* config);

[CCode (cname = "drive_config_get_password", cheader_filename = "sf-base.h")]
extern static unowned string drive_config_get_password(void* config);


[CCode (cname = "drive_config_drive", cheader_filename = "sf-base.h")]
extern static void setDrive(void* config, string drive);

[CCode (cname = "drive_config_password", cheader_filename = "sf-base.h")]
extern static void setPassword(void* config, string password);

[CCode (cname = "drive_config_loadDefaultDrive", cheader_filename = "sf-base.h")]
extern static bool loadDefaultDrive(void* config);

[CCode (cname = "drive_config_loadDefaultPassword", cheader_filename = "sf-base.h")]
extern static bool loadDefaultPassword(void* config);

[CCode (cname = "SFDiskGetLUNInfoList", cheader_filename = "sf-api.h")]
extern static int SFDiskGetLUNInfoList(string szDrive, [CCode (type = "struct TFSLUNInfoList*")] void* aLUNInfoList);

[CCode (cname = "drive_config_partition", cheader_filename = "sf-base.h")]
extern static void setPartition(void* config, int partition);

// Helper functions to access config struct fields
private static string getConfigDrive(void* config) {
    return drive_config_get_drive(config);
}

private static string getConfigPassword(void* config) {
    return drive_config_get_password(config);
}

[CCode (cname = "sfx_readDir_legacy", cheader_filename = "sf-base.h")]
extern static unowned string? readDir(void* config, string path, out int count, out int error);

[CCode (cname = "SFDelete", cheader_filename = "sf-api.h")]
extern static int SFDelete(string fileName);

[CCode (cname = "sfx_create", cheader_filename = "sf-base.h")]
extern static int createFile(void* config, string fileName);

[CCode (cname = "SFWrite", cheader_filename = "sf-api.h")]
extern static uint32 SFWrite(int fd, [CCode (array_length = false)] uint8[] buffer, uint32 length);

[CCode (cname = "SFClose", cheader_filename = "sf-api.h")]
extern static int SFClose(int fd);

[CCode (cname = "sfx_newDir", cheader_filename = "sf-base.h")]
extern static int newDir(void* config, string dirPath);

static void* config = null;

public class SFBurnerWindow : Window {
    private Box main_box;
    private Button select_file_button;
    private Button select_folder_button;
    private Button create_iso_button;
    private Button burn_button;
    private Label file_label;
    private Label iso_info_label;
    private Label drive_label;
    private ComboBoxText drive_combo;
    private ComboBoxText partition_combo;
    private Entry password_entry;
    private ProgressBar progress_bar;
    private Label status_label;
    private string? selected_path = null;
    private string? iso_path = null;
    private bool is_burning = false;
    private string? selected_drive = null;
    private int selected_partition = -1; // Partition number (excluding CDROM)
    private int selected_partition_index = -1; // Actual partition index
    private uint32 selected_partition_type = 0; // Partition type (1=CDROM, 2=Public, 3=Secure, 4=Hidden)
    
    public SFBurnerWindow() {
        title = "SF Burner - ISO Burn Utility";
        set_default_size(600, 400);
        set_position(WindowPosition.CENTER);
        
        // Main container
        main_box = new Box(Orientation.VERTICAL, 10);
        main_box.margin = 20;
        add(main_box);
        
        // File selection area
        var file_frame = new Frame("Source File or Directory");
        var file_box = new Box(Orientation.VERTICAL, 10);
        file_box.margin = 10;
        file_frame.add(file_box);

        // Buttons for selecting files and folders
        var button_box = new Box(Orientation.HORIZONTAL, 10);
        file_box.pack_start(button_box, false, false, 0);

        select_file_button = new Button.with_label("Select File...");
        select_file_button.clicked.connect(on_select_file_clicked);
        button_box.pack_start(select_file_button, true, true, 0);

        select_folder_button = new Button.with_label("Select Folder...");
        select_folder_button.clicked.connect(on_select_folder_clicked);
        button_box.pack_start(select_folder_button, true, true, 0);
        
        file_label = new Label("No file selected");
        file_label.selectable = true;
        file_label.wrap = true;
        file_box.pack_start(file_label, false, false, 0);
        
        iso_info_label = new Label("");
        iso_info_label.selectable = true;
        iso_info_label.wrap = true;
        file_box.pack_start(iso_info_label, false, false, 0);
        
        main_box.pack_start(file_frame, false, false, 0);
        
        // Convert to ISO button (only shown for directories)
        create_iso_button = new Button.with_label("Convert to ISO");
        create_iso_button.sensitive = false;
        create_iso_button.clicked.connect(on_create_iso_clicked);
        create_iso_button.no_show_all = true;
        create_iso_button.hide();
        main_box.pack_start(create_iso_button, false, false, 0);
        
        // Drive selection
        var drive_frame = new Frame("Target Drive");
        var drive_box = new Box(Orientation.VERTICAL, 10);
        drive_box.margin = 10;
        drive_frame.add(drive_box);
        
        drive_combo = new ComboBoxText();
        drive_combo.changed.connect(on_drive_changed);
        drive_box.pack_start(drive_combo, false, false, 0);
        
        drive_label = new Label("No drives available");
        drive_box.pack_start(drive_label, false, false, 0);
        
        // Partition selection
        var partition_label = new Label("Partition:");
        drive_box.pack_start(partition_label, false, false, 0);
        
        partition_combo = new ComboBoxText();
        partition_combo.sensitive = false;
        partition_combo.changed.connect(on_partition_changed);
        drive_box.pack_start(partition_combo, false, false, 0);
        
        var refresh_button = new Button.with_label("Refresh Drives");
        refresh_button.clicked.connect(refresh_drives);
        drive_box.pack_start(refresh_button, false, false, 0);
        
        main_box.pack_start(drive_frame, false, false, 0);
        
        // Password entry
        var pass_frame = new Frame("Password (optional)");
        var pass_box = new Box(Orientation.VERTICAL, 10);
        pass_box.margin = 10;
        pass_frame.add(pass_box);
        
        password_entry = new Entry();
        password_entry.visibility = false; // Hide password
        password_entry.placeholder_text = "Leave empty to use default from ~/.sfpass";
        pass_box.pack_start(password_entry, false, false, 0);
        
        main_box.pack_start(pass_frame, false, false, 0);
        
        // Progress area
        var progress_frame = new Frame("Progress");
        var progress_box = new Box(Orientation.VERTICAL, 10);
        progress_box.margin = 10;
        progress_frame.add(progress_box);
        
        progress_bar = new ProgressBar();
        progress_box.pack_start(progress_bar, false, false, 0);
        
        status_label = new Label("Ready");
        status_label.selectable = true;
        progress_box.pack_start(status_label, false, false, 0);
        
        main_box.pack_start(progress_frame, false, false, 0);
        
        // Burn button
        burn_button = new Button.with_label("Burn to Partition");
        burn_button.sensitive = false;
        burn_button.clicked.connect(on_burn_clicked);
        main_box.pack_start(burn_button, false, false, 0);
        
        // Enable drag and drop
        Gtk.drag_dest_set(this, DestDefaults.ALL, {}, Gdk.DragAction.COPY);
        drag_data_received.connect(on_drag_data_received);
        
        // Initialize
        refresh_drives();
        load_default_password();
        
        delete_event.connect(() => {
            if (is_burning) {
                var dialog = new MessageDialog(this, DialogFlags.MODAL, MessageType.WARNING, 
                    ButtonsType.YES_NO, "Burn operation in progress. Are you sure you want to exit?");
                dialog.response.connect((id) => {
                    if (id == ResponseType.YES) {
                        dialog.destroy();
                        Gtk.main_quit();
                    } else {
                        dialog.destroy();
                    }
                });
                dialog.show();
                return true; // Prevent default close behavior
            }
            // Not burning - allow window to close and quit main loop
            Gtk.main_quit();
            return false; // Allow default destroy behavior
        });
    }
    
    private void load_default_password() {
        if (config != null && loadDefaultPassword(config)) {
            password_entry.text = getConfigPassword(config);
        }
    }
    
    private void refresh_drives() {
        drive_combo.remove_all();
        partition_combo.remove_all();
        drive_label.label = "Scanning for drives...";
        
        SFDiskSetDriverMode(1); // DRIVER_USB_SCSI
        int count = SFDiskGetCount();
        
        if (count <= 0) {
            drive_label.label = "No drives available";
            burn_button.sensitive = false;
            GLib.stdout.printf("No drives available\n");
            return;
        }
        
        // Allocate C string buffer
        char[] drives_buf = new char[256];
        int result = SFDiskGetDrives(drives_buf, 256);
        
        if (result > 0) {
            // Convert to Vala string - each character is a drive letter
            drives_buf.length = result; // Set actual length
            string drives_str = (string)drives_buf;

            GLib.stdout.printf("Found %d drive(s):\n", count);
            int valid_drive_count = 0;
            for (int i = 0; i < drives_str.length; i++) {
                string drive = drives_str[i].to_string();
                string trimmed_drive = drive.strip();
                if (trimmed_drive.length > 0) {
                    drive_combo.append_text(trimmed_drive);
                    GLib.stdout.printf("  Drive: %s\n", trimmed_drive);
                    valid_drive_count++;

                    // Print partitions for this drive
                    print_partitions_for_drive(trimmed_drive);
                }
            }

            if (drive_combo.get_active() < 0 && valid_drive_count > 0) {
                drive_combo.set_active(0);
            }
            
            drive_label.label = "%d drive(s) found".printf(count);
        } else {
            drive_label.label = "Failed to get drive list";
            GLib.stdout.printf("Failed to get drive list (result: %d)\n", result);
        }
        
        update_burn_button_state();
    }
    
    private void print_partitions_for_drive(string drive) {
        // Get LUN info list
        uint8[] lun_info_buf = new uint8[1024];
        Memory.set(lun_info_buf, 0, 1024);
        int result = SFDiskGetLUNInfoList(drive, lun_info_buf);
        
        if (result != 0) {
            GLib.stdout.printf("    Error getting partitions: %s (%d)\n", getErrorName(result), result);
            return;
        }
        
        // Parse LUN info list structure
        uint8[] buf = (uint8[])lun_info_buf;
        int partition_count = 0;
        int partition_number = 0; // Partition number excludes CDROM
        
        for (int i = 0; i < 8; i++) {
            int offset = i * 40;
            if (offset + 40 > buf.length) break;
            
            // Read size (uint64 at offset 24, little-endian)
            uint64 size = 0;
            for (int j = 0; j < 8; j++) {
                size |= ((uint64)buf[offset + 24 + j]) << (j * 8);
            }
            
            if (size > 0) {
                partition_count++;
                
                // Read type (uint32 at offset 8, little-endian)
                uint32 type = 0;
                for (int j = 0; j < 4; j++) {
                    type |= ((uint32)buf[offset + 8 + j]) << (j * 8);
                }
                
                // Read DevLUN (uint32 at offset 0)
                uint32 dev_lun = 0;
                for (int j = 0; j < 4; j++) {
                    dev_lun |= ((uint32)buf[offset + 0 + j]) << (j * 8);
                }
                
                // Read SysLUN (uint32 at offset 4)
                uint32 sys_lun = 0;
                for (int j = 0; j < 4; j++) {
                    sys_lun |= ((uint32)buf[offset + 4 + j]) << (j * 8);
                }
                
                string type_str = "Unknown";
                if (type == 1) type_str = "CDROM";
                else if (type == 2) type_str = "Public";
                else if (type == 3) type_str = "Secure";
                else if (type == 4) type_str = "Hidden";
                
                // Format size manually for console output
                string size_str;
                if (size < 1024) {
                    size_str = "%llu B".printf((uint64)size);
                } else if (size < 1024 * 1024) {
                    size_str = "%.1f KB".printf((double)size / 1024.0);
                } else if (size < 1024 * 1024 * 1024) {
                    size_str = "%.1f MB".printf((double)size / (1024.0 * 1024.0));
                } else {
                    size_str = "%.1f GB".printf((double)size / (1024.0 * 1024.0 * 1024.0));
                }
                
                // CDROM partitions are shown but not allocated partition numbers
                if (type == 1) {
                    GLib.stdout.printf("      Index %d (CDROM, no partition number): %s - %s (DevLUN: %u, SysLUN: %u)\n", 
                        i, size_str, type_str, dev_lun, sys_lun);
                } else {
                    GLib.stdout.printf("      Partition %d (index %d): %s - %s (DevLUN: %u, SysLUN: %u)\n", 
                        partition_number, i, size_str, type_str, dev_lun, sys_lun);
                    partition_number++;
                }
            }
        }
        
        if (partition_count == 0) {
            GLib.stdout.printf("    No partitions found\n");
        } else {
            GLib.stdout.printf("    Total: %d partition(s), %d non-CDROM partition(s) available\n", partition_count, partition_number);
        }
    }
    
    private void on_select_file_clicked() {
        var dialog = new FileChooserDialog("Select ISO File", this,
            FileChooserAction.OPEN, "_Cancel", ResponseType.CANCEL, "_Open", ResponseType.ACCEPT);

        var filter_iso = new FileFilter();
        filter_iso.set_name("ISO Files");
        filter_iso.add_pattern("*.iso");
        dialog.add_filter(filter_iso);

        var filter_all = new FileFilter();
        filter_all.set_name("All Files");
        filter_all.add_pattern("*");
        dialog.add_filter(filter_all);

        if (dialog.run() == ResponseType.ACCEPT) {
            selected_path = dialog.get_filename();
            update_file_label();
            check_and_prepare_iso();
        }

        dialog.destroy();
    }

    private void on_select_folder_clicked() {
        var dialog = new FileChooserDialog("Select Folder", this,
            FileChooserAction.SELECT_FOLDER, "_Cancel", ResponseType.CANCEL, "_Select", ResponseType.ACCEPT);

        if (dialog.run() == ResponseType.ACCEPT) {
            selected_path = dialog.get_filename();
            update_file_label();
            check_and_prepare_iso();
        }

        dialog.destroy();
    }
    
    private void on_drag_data_received(Gdk.DragContext context, int x, int y, 
                                       SelectionData selection_data, uint info, uint time) {
        if (selection_data.get_length() >= 0) {
            string[] uris = selection_data.get_uris();
            if (uris.length > 0) {
                string uri = uris[0];
                if (uri.has_prefix("file://")) {
                    selected_path = uri.substring(7); // Remove "file://" prefix
                    // Handle URL encoding
                    selected_path = Uri.unescape_string(selected_path, null);
                    update_file_label();
                    check_and_prepare_iso();
                }
            }
        }
        Gtk.drag_finish(context, true, false, time);
    }
    
    public void set_selected_path(string path) {
        selected_path = path;
        update_file_label();
        check_and_prepare_iso();
    }
    
    private void update_file_label() {
        if (selected_path != null) {
            file_label.label = "Selected: " + selected_path;
            update_iso_info();
            update_burn_button_state();
        } else {
            file_label.label = "No file selected";
            iso_info_label.label = "";
        }
    }
    
    private void update_iso_info() {
        if (iso_path != null && FileUtils.test(iso_path, FileTest.EXISTS)) {
            var file = File.new_for_path(iso_path);
            try {
                var file_info = file.query_info("standard::size,standard::name", FileQueryInfoFlags.NONE);
                int64 size = file_info.get_size();
                string filename = file_info.get_name();
                string size_str = format_size(size);
                iso_info_label.label = "ISO: %s (%s)".printf(filename, size_str);
            } catch (Error e) {
                iso_info_label.label = "ISO: " + iso_path;
            }
        } else {
            iso_info_label.label = "";
        }
    }
    
    private void check_and_prepare_iso() {
        if (selected_path == null) return;
        
        var file = File.new_for_path(selected_path);
        
        try {
            var file_info = file.query_info("standard::type", FileQueryInfoFlags.NONE);
            
            if (file_info.get_file_type() == FileType.DIRECTORY) {
                // It's a directory, need to create ISO
                status_label.label = "Checking directory...";
                iso_path = get_iso_path_for_directory(selected_path);
                
                if (FileUtils.test(iso_path, FileTest.EXISTS)) {
                    // ISO exists, check if it's up to date
                    status_label.label = "Checking ISO timestamp...";
                    if (is_iso_up_to_date(selected_path, iso_path)) {
                        status_label.label = "ISO is up to date: " + iso_path;
                        // Auto-select the ISO
                        selected_path = iso_path;
                        update_file_label();
                    } else {
                        status_label.label = "ISO is outdated, will regenerate...";
                        iso_path = null; // Force regeneration
                    }
                } else {
                    status_label.label = "ISO will be created: " + iso_path;
                    iso_path = null; // No ISO yet
                }
                // Show convert button for directories
                create_iso_button.show();
            } else {
                // It's a file, check if it's an ISO or create ISO from single file
                if (selected_path.has_suffix(".iso")) {
                    // It's already an ISO file
                    iso_path = selected_path;
                    status_label.label = "ISO file ready: " + iso_path;
                    // Hide convert button for ISO files
                    create_iso_button.hide();
                } else {
                    // It's a regular file, need to create ISO containing this single file
                    status_label.label = "Checking file...";
                    iso_path = get_iso_path_for_file(selected_path);

                    if (FileUtils.test(iso_path, FileTest.EXISTS)) {
                        // ISO exists, check if it's up to date
                        status_label.label = "Checking ISO timestamp...";
                        if (is_iso_up_to_date_for_file(selected_path, iso_path)) {
                            status_label.label = "ISO is up to date: " + iso_path;
                            // Auto-select the ISO
                            selected_path = iso_path;
                            update_file_label();
                        } else {
                            status_label.label = "ISO is outdated, will regenerate...";
                            iso_path = null; // Force regeneration
                        }
                    } else {
                        status_label.label = "ISO will be created: " + iso_path;
                        iso_path = null; // No ISO yet
                    }
                    // Show convert button for single files
                    create_iso_button.show();
                }
            }
        } catch (Error e) {
            status_label.label = "Error: " + e.message;
            iso_path = null;
        }
        
        update_iso_info();
        update_burn_button_state();
    }
    
    private string get_iso_path_for_directory(string dir_path) {
        // Remove trailing slash
        string path = dir_path;
        if (path.has_suffix("/")) {
            path = path.substring(0, path.length - 1);
        }
        return path + ".iso";
    }

    private string get_iso_path_for_file(string file_path) {
        // Add .iso extension to the file path
        return file_path + ".iso";
    }
    
    private bool is_iso_up_to_date(string dir_path, string iso_path) {
        try {
            var iso_file = File.new_for_path(iso_path);
            var iso_info = iso_file.query_info("time::modified", FileQueryInfoFlags.NONE);
            // Use get_modification_time() which is available in older GLib versions
            var iso_time = iso_info.get_modification_time();
            var iso_mtime = iso_time.tv_sec;

            // Check all files in directory
            return check_directory_newer_than(dir_path, iso_mtime);
        } catch (Error e) {
            return false; // If we can't check, assume outdated
        }
    }

    private bool is_iso_up_to_date_for_file(string file_path, string iso_path) {
        try {
            var iso_file = File.new_for_path(iso_path);
            var iso_info = iso_file.query_info("time::modified", FileQueryInfoFlags.NONE);
            var iso_time = iso_info.get_modification_time();
            var iso_mtime = iso_time.tv_sec;

            // Check if the source file is newer than the ISO
            var source_file = File.new_for_path(file_path);
            var source_info = source_file.query_info("time::modified", FileQueryInfoFlags.NONE);
            var source_time = source_info.get_modification_time();
            var source_mtime = source_time.tv_sec;

            return source_mtime <= iso_mtime;
        } catch (Error e) {
            return false; // If we can't check, assume outdated
        }
    }
    
    private bool check_directory_newer_than(string dir_path, int64 iso_mtime) {
        try {
            var dir = File.new_for_path(dir_path);
            var enumerator = dir.enumerate_children("standard::name,time::modified", 
                FileQueryInfoFlags.NONE);
            
            FileInfo? file_info = null;
            while ((file_info = enumerator.next_file()) != null) {
                string child_path = Path.build_filename(dir_path, file_info.get_name());
                
                if (file_info.get_file_type() == FileType.DIRECTORY) {
                    if (!check_directory_newer_than(child_path, iso_mtime)) {
                        return false;
                    }
                } else {
                    var child_file = File.new_for_path(child_path);
                    var child_info = child_file.query_info("time::modified", 
                        FileQueryInfoFlags.NONE);
                    // Use get_modification_time() which is available in older GLib versions
                    var child_time = child_info.get_modification_time();
                    var child_mtime = child_time.tv_sec;
                    
                    if (child_mtime > iso_mtime) {
                        return false;
                    }
                }
            }
            
            return true;
        } catch (Error e) {
            return false;
        }
    }
    
    private void create_iso_from_directory(string dir_path, string iso_path, bool follow_symlinks = false, bool include_all = false) throws IOError {
        status_label.label = "Creating ISO from directory...";
        progress_bar.pulse();

        // make_iso will handle recursive enumeration internally
        string[] file_paths = {dir_path};
        make_iso(iso_path, file_paths, follow_symlinks, include_all, true);

        status_label.label = "ISO created successfully: " + iso_path;
        progress_bar.fraction = 0.0;
    }

    private void create_iso_from_file(string file_path, string iso_path, bool follow_symlinks = false, bool include_all = false) throws IOError {
        status_label.label = "Creating ISO from file...";
        progress_bar.pulse();

        // Create ISO containing just this single file
        string[] file_paths = {file_path};
        make_iso(iso_path, file_paths, follow_symlinks, include_all, true);

        status_label.label = "ISO created successfully: " + iso_path;
        progress_bar.fraction = 0.0;
    }
    
    // Helper function to delete all files in a partition recursively
    private void delete_all_files_in_partition(string path) throws IOError {
        if (config == null) {
            throw new IOError.FAILED("Failed to get drive configuration");
        }
        int count = 0;
        int error = 0;
        string? file_list = readDir(config, path, out count, out error);
        
        if (file_list == null || error != 0) {
            if (error != 0) {
                throw new IOError.FAILED("Failed to list files: %s (%d)".printf(getErrorName(error), error));
            }
            return; // Empty directory
        }
        
        // Parse file list: format is "/=dirname::>=filename::"
        string[] items = file_list.split("::");
        foreach (string item in items) {
            if (item.length == 0) continue;
            
            if (item.has_prefix("/=")) {
                // Directory
                string dir_name = item.substring(2);
                string dir_path = (path == "/") ? "/" + dir_name : path + "/" + dir_name;
                delete_all_files_in_partition(dir_path);
                // Delete directory itself (SFDelete works on directories too)
                int result = SFDelete(dir_path);
                if (result != 0) {
                    // Warning: directory deletion may fail if already empty, ignore
                }
            } else if (item.has_prefix(">=")) {
                // File
                string file_name = item.substring(2);
                string file_path = (path == "/") ? "/" + file_name : path + "/" + file_name;
                int result = SFDelete(file_path);
                if (result != 0) {
                    throw new IOError.FAILED("Failed to delete file %s: %s (%d)".printf(
                        file_path, getErrorName(result), result));
                }
            }
        }
    }
    
    // Helper function to write a file to partition
    private void write_file_to_partition(string local_path, string sf_path) throws IOError {
        var file = File.new_for_path(local_path);
        if (!file.query_exists()) {
            throw new IOError.FAILED("File does not exist: " + local_path);
        }
        
        var file_info = file.query_info("standard::type", FileQueryInfoFlags.NONE);
        if (file_info.get_file_type() != FileType.REGULAR) {
            throw new IOError.FAILED("Not a regular file: " + local_path);
        }
        
        // Create file on SF partition
        if (config == null) {
            throw new IOError.FAILED("Failed to get drive configuration");
        }
        int fd = createFile(config, sf_path);
        if (fd < 0) {
            throw new IOError.FAILED("Failed to create file %s: %s (%d)".printf(
                sf_path, getErrorName(fd), fd));
        }
        
        // Read and write file data
        var file_stream = file.read();
        uint8[] buffer = new uint8[4096];
        size_t bytes_read;
        
        while ((bytes_read = file_stream.read(buffer)) > 0) {
            // Create a properly sized buffer slice for SFWrite
            uint8[] write_buffer = buffer[0:(int)bytes_read];
            uint32 bytes_written = SFWrite(fd, write_buffer, (uint32)bytes_read);
            if (bytes_written != bytes_read) {
                SFClose(fd);
                throw new IOError.FAILED("Failed to write to file %s".printf(sf_path));
            }
        }
        
        int result = SFClose(fd);
        if (result != 0) {
            throw new IOError.FAILED("Failed to close file %s: %s (%d)".printf(
                sf_path, getErrorName(result), result));
        }
    }
    
    // Helper function to write directory recursively to partition
    private void write_directory_to_partition(string local_dir, string sf_dir) throws IOError {
        var dir = File.new_for_path(local_dir);
        if (!dir.query_exists()) {
            throw new IOError.FAILED("Directory does not exist: " + local_dir);
        }
        
        // Create directory on SF partition
        if (config == null) {
            throw new IOError.FAILED("Failed to get drive configuration");
        }
        int result = newDir(config, sf_dir);
        if (result != 0 && result != -1) { // -1 might mean directory already exists
            throw new IOError.FAILED("Failed to create directory %s: %s (%d)".printf(
                sf_dir, getErrorName(result), result));
        }
        
        // Enumerate directory contents
        var enumerator = dir.enumerate_children("standard::name,standard::type", FileQueryInfoFlags.NONE);
        FileInfo? file_info = null;
        
        while ((file_info = enumerator.next_file()) != null) {
            string name = file_info.get_name();
            if (name == "." || name == "..") continue;
            
            string local_path = Path.build_filename(local_dir, name);
            string sf_path = (sf_dir == "/") ? "/" + name : sf_dir + "/" + name;
            
            if (file_info.get_file_type() == FileType.DIRECTORY) {
                write_directory_to_partition(local_path, sf_path);
            } else if (file_info.get_file_type() == FileType.REGULAR) {
                write_file_to_partition(local_path, sf_path);
            }
        }
    }
    
    private async void burn_iso_async() {
        if (is_burning) return;
        
        is_burning = true;
        burn_button.sensitive = false;
        progress_bar.fraction = 0.0;
        status_label.label = "Preparing to burn...";
        
        try {
            // Get selected drive
            string? drive = null;
            if (drive_combo.get_active() >= 0) {
                drive = drive_combo.get_active_text();
            }
            
            if (drive == null || drive.length == 0) {
                throw new IOError.FAILED("No drive selected");
            }
            
            if (selected_partition_index < 0) {
                throw new IOError.FAILED("No partition selected");
            }
            
            // Set drive and password
            if (config == null) {
                throw new IOError.FAILED("Failed to get drive configuration");
            }
            setDrive(config, drive);
            string? password = password_entry.text.length > 0 ? password_entry.text : null;
            if (password != null) {
                setPassword(config, password);
            } else {
                loadDefaultPassword(config);
                password = getConfigPassword(config);
            }
            
            // Open drive
            status_label.label = "Opening drive...";
            if (! sfx_use(config)) {
                throw new IOError.FAILED("Failed to open drive: %s".printf(drive));
            }
            
            // Check partition type
            if (selected_partition_type == 1) {
                // CDROM partition: use ISO burning
                // Ensure ISO exists (create if needed from directory)
                if (iso_path == null || !FileUtils.test(iso_path, FileTest.EXISTS)) {
                    if (selected_path != null) {
                        var file = File.new_for_path(selected_path);
                        var file_info = file.query_info("standard::type", FileQueryInfoFlags.NONE);
                        
                        if (file_info.get_file_type() == FileType.DIRECTORY) {
                            // Create ISO from directory
                            string target_iso = get_iso_path_for_directory(selected_path);
                            create_iso_from_directory(selected_path, target_iso, false);
                            iso_path = target_iso;
                        } else if (file_info.get_file_type() == FileType.REGULAR) {
                            if (selected_path.has_suffix(".iso")) {
                                // It's already an ISO file
                                iso_path = selected_path;
                            } else {
                                // Create ISO from single file
                                string target_iso = get_iso_path_for_file(selected_path);
                                create_iso_from_file(selected_path, target_iso, false);
                                iso_path = target_iso;
                            }
                        } else {
                            throw new IOError.FAILED("Selected item is not a file or directory");
                        }
                    } else {
                        throw new IOError.FAILED("No ISO file to burn");
                    }
                }
                
                // Set progress UI for C callback
                sf_burner_set_progress_ui(progress_bar, status_label);
                
                // Burn ISO (normalize to absolute path for C function compatibility)
                status_label.label = "Burning ISO to CDROM...";
                string abs_iso_path = iso_path;
                if (!Path.is_absolute(iso_path)) {
                    abs_iso_path = Path.build_filename(Environment.get_current_dir(), iso_path);
                }
                // Resolve any symlinks or relative components
                try {
                    var iso_file = File.new_for_path(abs_iso_path);
                    abs_iso_path = iso_file.resolve_relative_path(".").get_path();
                } catch (Error e) {
                    // If resolution fails, use the absolute path we built
                }
                // Cast function pointer to void*
                void* callback_ptr = (void*)burn_progress_callback;

                // Run burning in a separate thread to allow UI updates
                int result = 0;
                Error? burn_error = null;
                bool thread_completed = false;

                var burn_thread = new Thread<int>("burn-thread", () => {
                    try {
                        result = SFDiskUpdateCDROM(drive, abs_iso_path, callback_ptr, 0);
                        thread_completed = true;
                        return result;
                    } catch (Error e) {
                        burn_error = e;
                        thread_completed = true;
                        return -1;
                    }
                });

                // Wait for burning to complete while allowing UI updates
                while (!thread_completed) {
                    // Process pending GTK events to allow progress updates
                    while (Gtk.events_pending()) {
                        Gtk.main_iteration();
                    }
                    // Small delay to prevent busy waiting
                    Thread.usleep(10000); // 10ms
                }

                // Get the result
                result = burn_thread.join();
                if (burn_error != null) {
                    throw burn_error;
                }
                if (result != 0) {
                    throw new IOError.FAILED("Failed to burn ISO: %s (%d)".printf(getErrorName(result), result));
                }
                
                // Success
                progress_bar.fraction = 1.0;
                status_label.label = "Burn completed successfully!";
                
                var dialog = new MessageDialog(this, DialogFlags.MODAL, MessageType.INFO, 
                    ButtonsType.OK, "ISO burned successfully to CDROM partition on drive %s".printf(drive));
                dialog.run();
                dialog.destroy();
                
            } else {
                // Non-CDROM partition: write files directly
                if (selected_path == null) {
                    throw new IOError.FAILED("No files selected to write");
                }
                
                // Set partition
                setPartition(config, selected_partition_index);
                
                // Delete all files in partition
                status_label.label = "Deleting existing files in partition...";
                progress_bar.pulse();
                delete_all_files_in_partition("/");
                
                // Write files to partition
                var file = File.new_for_path(selected_path);
                var file_info = file.query_info("standard::type", FileQueryInfoFlags.NONE);
                
                if (file_info.get_file_type() == FileType.DIRECTORY) {
                    status_label.label = "Writing directory to partition...";
                    progress_bar.pulse();
                    write_directory_to_partition(selected_path, "/");
                } else if (file_info.get_file_type() == FileType.REGULAR) {
                    status_label.label = "Writing file to partition...";
                    progress_bar.pulse();
                    string filename = Path.get_basename(selected_path);
                    write_file_to_partition(selected_path, "/" + filename);
                } else {
                    throw new IOError.FAILED("Selected path is not a file or directory");
                }
                
                // Success
                progress_bar.fraction = 1.0;
                status_label.label = "Files written successfully!";
                
                var dialog = new MessageDialog(this, DialogFlags.MODAL, MessageType.INFO, 
                    ButtonsType.OK, "Files written successfully to partition %d on drive %s".printf(
                        selected_partition_index, drive));
                dialog.run();
                dialog.destroy();
            }
            
            SFDiskClose();
            
        } catch (Error e) {
            status_label.label = "Error: " + e.message;
            progress_bar.fraction = 0.0;
            
            var dialog = new MessageDialog(this, DialogFlags.MODAL, MessageType.ERROR, 
                ButtonsType.OK, "Burn failed: %s".printf(e.message));
            dialog.run();
            dialog.destroy();
        } finally {
            // Clear progress UI references
            sf_burner_clear_progress_ui();
            
            is_burning = false;
            burn_button.sensitive = true;
            update_burn_button_state();
        }
    }
    
    private void on_burn_clicked() {
        burn_iso_async.begin();
    }
    
    private void update_burn_button_state() {
        bool can_burn = !is_burning &&
                        selected_drive != null &&
                        selected_partition_index >= 0;

        if (selected_partition_type == 1) {
            // CDROM partition: need either existing ISO or source file/directory to auto-convert
            can_burn = can_burn && (iso_path != null && FileUtils.test(iso_path, FileTest.EXISTS) ||
                                   selected_path != null);
        } else {
            // Regular partition: just need a source path
            can_burn = can_burn && selected_path != null;
        }

        burn_button.sensitive = can_burn;
        
        // Enable Convert to ISO button if directory or regular file is selected (but not ISO files)
        bool can_create_iso = !is_burning && selected_path != null && iso_path == null;
        if (can_create_iso) {
            var file = File.new_for_path(selected_path);
            try {
                var file_info = file.query_info("standard::type", FileQueryInfoFlags.NONE);
                FileType file_type = file_info.get_file_type();
                can_create_iso = file_type == FileType.DIRECTORY ||
                                (file_type == FileType.REGULAR && !selected_path.has_suffix(".iso"));
            } catch (Error e) {
                can_create_iso = false;
            }
        }
        create_iso_button.sensitive = can_create_iso;
    }
    
    private void on_drive_changed() {
        partition_combo.remove_all();
        selected_drive = null;
        selected_partition = -1;
        
        if (drive_combo.get_active() >= 0) {
            string? drive_text = drive_combo.get_active_text();
            if (drive_text != null && drive_text.length > 0) {
                selected_drive = drive_text;
                load_partitions(selected_drive);
            }
        }
        
        update_burn_button_state();
    }
    
    private void on_partition_changed() {
        selected_partition = -1;
        selected_partition_index = -1;
        selected_partition_type = 0;
        
        if (partition_combo.get_active() >= 0 && selected_drive != null) {
            string? partition_text = partition_combo.get_active_text();
            if (partition_text != null) {
                // Parse partition text to get index and type
                // Format: "Partition N (index I) (size) - Type" or "CDROM (index I) (size) - Type"
                if (partition_text.has_prefix("CDROM")) {
                    // CDROM partition
                    string[] parts = partition_text.split(" ");
                    if (parts.length >= 3) {
                        // Extract index from "CDROM (index I)"
                        string index_str = parts[2].replace(")", "");
                        selected_partition_index = int.parse(index_str);
                        selected_partition_type = 1; // CDROM
                        selected_partition = -1; // No partition number for CDROM
                    }
                } else if (partition_text.has_prefix("Partition")) {
                    // Non-CDROM partition
                    string[] parts = partition_text.split(" ");
                    if (parts.length >= 4) {
                        // Extract partition number and index
                        selected_partition = int.parse(parts[1]);
                        string index_str = parts[3].replace(")", "");
                        selected_partition_index = int.parse(index_str);
                        
                        // Get partition type from LUN info
                        uint8[] lun_info_buf = new uint8[1024];
                        Memory.set(lun_info_buf, 0, 1024);
                        int result = SFDiskGetLUNInfoList(selected_drive, lun_info_buf);
                        if (result == 0) {
                            uint8[] buf = (uint8[])lun_info_buf;
                            int offset = selected_partition_index * 40;
                            if (offset + 40 <= buf.length) {
                                // Read type (uint32 at offset 8, little-endian)
                                selected_partition_type = 0;
                                for (int j = 0; j < 4; j++) {
                                    selected_partition_type |= ((uint32)buf[offset + 8 + j]) << (j * 8);
                                }
                            }
                        }
                    }
                }
            }
        }
        
        update_burn_button_state();
    }
    
    private void load_partitions(string drive) {
        partition_combo.sensitive = false;
        partition_combo.remove_all();
        
        if (drive == null || drive.length == 0) {
            update_burn_button_state();
            return;
        }
        
        // Get LUN info list
        uint8[] lun_info_buf = new uint8[1024];
        Memory.set(lun_info_buf, 0, 1024);
        int result = SFDiskGetLUNInfoList(drive, lun_info_buf);
        
        if (result != 0) {
            status_label.label = "Error getting partitions: %s (%d)".printf(getErrorName(result), result);
            update_burn_button_state();
            return;
        }
        
        // Parse LUN info list structure
        // TFSLUNInfoList contains array of TFSLUNInfo (8 items)
        // Each TFSLUNInfo: m_DevLUN, m_SysLUN, m_Type, m_Path[4], m_PermReadOnly, m_TempReadOnly, m_Size, m_BuiltInSize
        uint8[] buf = (uint8[])lun_info_buf;
        
        // Structure: 8 * TFSLUNInfo
        // TFSLUNInfo: uint32 DevLUN, uint32 SysLUN, uint32 Type, uint8[4] Path, uint32 PermReadOnly, uint32 TempReadOnly, uint64 Size, uint64 BuiltInSize
        // Total: 8 * (4 + 4 + 4 + 4 + 4 + 4 + 8 + 8) = 8 * 40 = 320 bytes
        
        // Store partition info: index -> (type, size)
        int[] partition_indices = new int[8];
        uint32[] partition_types = new uint32[8];
        uint64[] partition_sizes = new uint64[8];
        int partition_count = 0;
        
        // First pass: collect all partitions (including CDROM)
        for (int i = 0; i < 8; i++) {
            int offset = i * 40;
            if (offset + 40 > buf.length) break;
            
            // Read size (uint64 at offset 24, little-endian)
            uint64 size = 0;
            for (int j = 0; j < 8; j++) {
                size |= ((uint64)buf[offset + 24 + j]) << (j * 8);
            }
            
            if (size > 0) {
                // Read type (uint32 at offset 8, little-endian)
                uint32 type = 0;
                for (int j = 0; j < 4; j++) {
                    type |= ((uint32)buf[offset + 8 + j]) << (j * 8);
                }
                
                partition_indices[partition_count] = i;
                partition_types[partition_count] = type;
                partition_sizes[partition_count] = size;
                partition_count++;
            }
        }
        
        // Second pass: add to combo box (excluding CDROM from partition numbers)
        int partition_number = 0;
        int first_non_cdrom_index = -1;
        
        for (int idx = 0; idx < partition_count; idx++) {
            int i = partition_indices[idx];
            uint32 type = partition_types[idx];
            uint64 size = partition_sizes[idx];
            
            string type_str = "Unknown";
            if (type == 1) type_str = "CDROM";
            else if (type == 2) type_str = "Public";
            else if (type == 3) type_str = "Secure";
            else if (type == 4) type_str = "Hidden";
            
            string size_str = format_size((int64)size);
            
            // CDROM partitions are shown but not allocated partition numbers
            if (type == 1) {
                partition_combo.append_text("CDROM (index %d) (%s) - %s".printf(i, size_str, type_str));
            } else {
                partition_combo.append_text("Partition %d (index %d) (%s) - %s".printf(partition_number, i, size_str, type_str));
                
                // Track first non-CDROM partition
                if (first_non_cdrom_index < 0) {
                    first_non_cdrom_index = partition_number;
                }
                
                partition_number++;
            }
        }
        
        // Store partition info for later retrieval
        // We'll use a simple approach: store indices and types in class variables when partition is selected
        
        if (partition_combo.get_model().iter_n_children(null) > 0) {
            // Select first partition (CDROM or non-CDROM)
            partition_combo.set_active(0);
            partition_combo.sensitive = true;
            status_label.label = "Partitions loaded";
        } else {
            status_label.label = "No partitions found";
        }
        
        update_burn_button_state();
    }
    
    private async void create_iso_async() {
        if (selected_path == null || is_burning) return;
        
        var file = File.new_for_path(selected_path);
        try {
            var file_info = file.query_info("standard::type", FileQueryInfoFlags.NONE);

            string target_iso;
            if (file_info.get_file_type() == FileType.DIRECTORY) {
                target_iso = get_iso_path_for_directory(selected_path);
                status_label.label = "Creating ISO from directory...";
                create_iso_from_directory(selected_path, target_iso, false);
            } else if (file_info.get_file_type() == FileType.REGULAR) {
                target_iso = get_iso_path_for_file(selected_path);
                status_label.label = "Creating ISO from file...";
                create_iso_from_file(selected_path, target_iso, false);
            } else {
                var dialog = new MessageDialog(this, DialogFlags.MODAL, MessageType.ERROR,
                    ButtonsType.OK, "Selected path is not a file or directory");
                dialog.run();
                dialog.destroy();
                return;
            }

            is_burning = true;
            create_iso_button.sensitive = false;
            burn_button.sensitive = false;
            progress_bar.fraction = 0.0;
            
            iso_path = target_iso;
            // Auto-select the created ISO
            selected_path = target_iso;
            status_label.label = "ISO created successfully: " + target_iso;
            progress_bar.fraction = 1.0;
            
            // Hide convert button and update UI
            create_iso_button.hide();
            update_file_label();
            
            var dialog = new MessageDialog(this, DialogFlags.MODAL, MessageType.INFO, 
                ButtonsType.OK, "ISO created successfully:\n%s".printf(target_iso));
            dialog.run();
            dialog.destroy();
            
            update_burn_button_state();
            
        } catch (Error e) {
            status_label.label = "Error: " + e.message;
            progress_bar.fraction = 0.0;
            
            var dialog = new MessageDialog(this, DialogFlags.MODAL, MessageType.ERROR, 
                ButtonsType.OK, "Failed to create ISO: %s".printf(e.message));
            dialog.run();
            dialog.destroy();
        } finally {
            is_burning = false;
            update_burn_button_state();
        }
    }
    
    private void on_create_iso_clicked() {
        create_iso_async.begin();
    }
}

// Helper function to map partition number (excluding CDROM) to actual partition index
static int map_partition_number_to_index(string drive, int partition_number) {
    // Get LUN info list
    uint8[] lun_info_buf = new uint8[1024];
    Memory.set(lun_info_buf, 0, 1024);
    int result = SFDiskGetLUNInfoList(drive, lun_info_buf);
    
    if (result != 0) {
        return -1;
    }
    
    uint8[] buf = (uint8[])lun_info_buf;
    int current_partition_number = 0;
    
    for (int i = 0; i < 8; i++) {
        int offset = i * 40;
        if (offset + 40 > buf.length) break;
        
        // Read size (uint64 at offset 24, little-endian)
        uint64 size = 0;
        for (int j = 0; j < 8; j++) {
            size |= ((uint64)buf[offset + 24 + j]) << (j * 8);
        }
        
        if (size > 0) {
            // Read type (uint32 at offset 8, little-endian)
            uint32 type = 0;
            for (int j = 0; j < 4; j++) {
                type |= ((uint32)buf[offset + 8 + j]) << (j * 8);
            }
            
            // Skip CDROM partitions (type == 1)
            if (type == 1) {
                continue;
            }
            
            // Check if this is the partition we're looking for
            if (current_partition_number == partition_number) {
                return i; // Return actual index
            }
            
            current_partition_number++;
        }
    }
    
    return -1; // Partition number not found
}

// Console mode burn function
// Returns 0 on success, non-zero on failure
// If delete_iso_after_burn is true, deletes the ISO file after successful burn
static int burn_console_mode(string iso_path, string? drive_arg, string? password_arg, int? partition_number_arg = null, bool delete_iso_after_burn = false) {
    GLib.stdout.printf("SF Burner - Console Mode\n");
    GLib.stdout.printf("========================\n\n");
    
    // Normalize ISO path to absolute path for C function compatibility
    string abs_iso_path = iso_path;
    if (!Path.is_absolute(iso_path)) {
        abs_iso_path = Path.build_filename(Environment.get_current_dir(), iso_path);
    }
    // Resolve any symlinks or relative components
    try {
        var iso_file = File.new_for_path(abs_iso_path);
        abs_iso_path = iso_file.resolve_relative_path(".").get_path();
    } catch (Error e) {
        // If resolution fails, use the absolute path we built
        if (g_verbose) {
            GLib.stdout.printf("Warning: Could not resolve ISO path: %s\n", e.message);
        }
    }
    
    // Check ISO exists
    if (!FileUtils.test(abs_iso_path, FileTest.EXISTS)) {
        GLib.printerr("Error: ISO file does not exist: %s\n", abs_iso_path);
        return 1;
    }
    
    // Get ISO file info
    if (!g_quiet) {
        var iso_file = File.new_for_path(abs_iso_path);
        try {
            var iso_info = iso_file.query_info("standard::size,standard::name", FileQueryInfoFlags.NONE);
            int64 size = iso_info.get_size();
            string filename = iso_info.get_name();
            string size_str = format_size(size);
            GLib.stdout.printf("ISO File: %s\n", filename);
            GLib.stdout.printf("ISO Size: %s\n\n", size_str);
        } catch (Error e) {
            GLib.stdout.printf("ISO File: %s\n\n", abs_iso_path);
        }
    }
    
    SFDiskSetDriverMode(1); // DRIVER_USB_SCSI
    int count = SFDiskGetCount();
    
    if (count <= 0) {
        GLib.printerr("Error: No drives available\n");
        return 1;
    }
    
    if (!g_quiet) {
        GLib.stdout.printf("Available drives: %d\n", count);
    }
    
    // Get drive
    string? drive = null;
    if (drive_arg != null && drive_arg.length > 0) {
        drive = drive_arg;
        if (g_verbose) {
            GLib.stdout.printf("Using specified drive: %s\n", drive);
        }
    } else {
        // Get first available drive
        if (!loadDefaultDrive(config)) {
            GLib.printerr("Error: Failed to find available drive\n");
            return 1;
        }
        drive = getConfigDrive(config);
        if (!g_quiet) {
            GLib.stdout.printf("Using first available drive: %s\n", drive);
        }
    }
    
    // Map partition number to actual index (excluding CDROM)
    int actual_partition_index = -1;
    if (partition_number_arg != null) {
        actual_partition_index = map_partition_number_to_index(drive, partition_number_arg);
        if (actual_partition_index < 0) {
            GLib.printerr("Error: Invalid partition number: %d\n", partition_number_arg);
            return 1;
        }
        if (g_verbose) {
            GLib.stdout.printf("Using partition number %d (index %d)\n", partition_number_arg, actual_partition_index);
        }
    }
    
    // Get password
    string? password = null;
    if (password_arg != null && password_arg.length > 0) {
        password = password_arg;
        setPassword(config, password);
    } else {
        if (loadDefaultPassword(config)) {
            password = getConfigPassword(config);
        }
    }
    
    // Open drive
    if (g_verbose) {
        GLib.stdout.printf("Opening drive...\n");
    }
    int result = SFDiskOpen(drive, password);
    if (result != 0) {
        GLib.printerr("Error: Failed to open drive: %s (%d)\n", getErrorName(result), result);
        return 1;
    }
    
    if (g_verbose) {
        GLib.stdout.printf("Drive opened successfully\n");
    }
    if (!g_quiet) {
        GLib.stdout.printf("Starting burn operation...\n\n");
    }
    
    // Burn ISO (use absolute path for C function)
    // Note: SFDiskUpdateCDROM always burns to CDROM partition, partition_number_arg is for future use
    void* callback_ptr = get_console_burn_callback();
    if (g_verbose) {
        GLib.stdout.printf("Burning ISO: %s\n", abs_iso_path);
    }
    result = SFDiskUpdateCDROM(drive, abs_iso_path, callback_ptr, 0);
    
    if (!g_quiet) {
        GLib.stdout.printf("\n"); // New line after progress
    }
    
    if (result != 0) {
        SFDiskClose();
        GLib.printerr("Error: Failed to burn ISO: %s (%d)\n", getErrorName(result), result);
        return 1;
    }
    
    if (!g_quiet) {
        GLib.stdout.printf("Burn completed successfully!\n");
    }
    
    SFDiskClose();
    
    // Delete ISO file if it was created from command-line files
    if (delete_iso_after_burn) {
        try {
            var iso_file_to_delete = File.new_for_path(iso_path);
            if (iso_file_to_delete.delete()) {
                if (g_verbose) {
                    GLib.stdout.printf("Deleted temporary ISO file: %s\n", iso_path);
                }
            } else {
                GLib.printerr("Warning: Failed to delete temporary ISO file: %s\n", iso_path);
            }
        } catch (Error e) {
            GLib.printerr("Warning: Error deleting temporary ISO file %s: %s\n", iso_path, e.message);
        }
    }
    
    return 0;
}

// Helper function to check if a file is an ISO by extension
static bool is_iso_file(string path) {
    string lower_path = path.down();
    return lower_path.has_suffix(".iso");
}

// Helper function to list partitions for a drive
static int list_partitions(string? drive_arg) {
    SFDiskSetDriverMode(1); // DRIVER_USB_SCSI
    int count = SFDiskGetCount();
    
    if (count <= 0) {
        GLib.printerr("Error: No drives available\n");
        return 1;
    }
    
    // Get drive
    string? drive = null;
    if (drive_arg != null && drive_arg.length > 0) {
        drive = drive_arg;
    } else {
        // Get first available drive
        if (!loadDefaultDrive(config)) {
            GLib.printerr("Error: Failed to find available drive\n");
            return 1;
        }
        drive = getConfigDrive(config);
    }
    
    GLib.stdout.printf("Drive: %s\n", drive);
    GLib.stdout.printf("Partitions (CDROM partitions excluded from partition number allocation):\n");
    
    // Get LUN info list - need to allocate proper struct size
    uint8[] lun_info_buf = new uint8[1024];
    Memory.set(lun_info_buf, 0, 1024);
    int result = SFDiskGetLUNInfoList(drive, lun_info_buf);
    
    if (result != 0) {
        GLib.printerr("Error: Failed to get partition list: %s (%d)\n", getErrorName(result), result);
        return 1;
    }
    
    // Parse LUN info list structure
    uint8[] buf = (uint8[])lun_info_buf;
    int partition_count = 0;
    int partition_number = 0; // Partition number excludes CDROM
    
    for (int i = 0; i < 8; i++) {
        int offset = i * 40;
        if (offset + 40 > buf.length) break;
        
        // Read size (uint64 at offset 24, little-endian)
        uint64 size = 0;
        for (int j = 0; j < 8; j++) {
            size |= ((uint64)buf[offset + 24 + j]) << (j * 8);
        }
        
        if (size > 0) {
            partition_count++;
            
            // Read type (uint32 at offset 8, little-endian)
            uint32 type = 0;
            for (int j = 0; j < 4; j++) {
                type |= ((uint32)buf[offset + 8 + j]) << (j * 8);
            }
            
            // Read DevLUN (uint32 at offset 0)
            uint32 dev_lun = 0;
            for (int j = 0; j < 4; j++) {
                dev_lun |= ((uint32)buf[offset + 0 + j]) << (j * 8);
            }
            
            // Read SysLUN (uint32 at offset 4)
            uint32 sys_lun = 0;
            for (int j = 0; j < 4; j++) {
                sys_lun |= ((uint32)buf[offset + 4 + j]) << (j * 8);
            }
            
            string type_str = "Unknown";
            if (type == 1) type_str = "CDROM";
            else if (type == 2) type_str = "Public";
            else if (type == 3) type_str = "Secure";
            else if (type == 4) type_str = "Hidden";
            
            // Format size manually for console output
            string size_str;
            if (size < 1024) {
                size_str = "%llu B".printf((uint64)size);
            } else if (size < 1024 * 1024) {
                size_str = "%.1f KB".printf((double)size / 1024.0);
            } else if (size < 1024 * 1024 * 1024) {
                size_str = "%.1f MB".printf((double)size / (1024.0 * 1024.0));
            } else {
                size_str = "%.1f GB".printf((double)size / (1024.0 * 1024.0 * 1024.0));
            }
            
            // CDROM partitions are shown but not allocated partition numbers
            if (type == 1) {
                GLib.stdout.printf("  Index %d (CDROM, no partition number): %s - %s (DevLUN: %u, SysLUN: %u)\n", 
                    i, size_str, type_str, dev_lun, sys_lun);
            } else {
                GLib.stdout.printf("  Partition %d (index %d): %s - %s (DevLUN: %u, SysLUN: %u)\n", 
                    partition_number, i, size_str, type_str, dev_lun, sys_lun);
                partition_number++;
            }
        }
    }
    
    if (partition_count == 0) {
        GLib.stdout.printf("  No partitions found\n");
    } else {
        GLib.stdout.printf("\nTotal: %d partition(s), %d non-CDROM partition(s) available\n", partition_count, partition_number);
    }
    
    return 0;
}

// Helper function to find common parent directory of multiple file paths
static string find_common_parent_directory(string[] file_paths) {
    if (file_paths.length == 0) {
        return Environment.get_current_dir();
    }
    
    // Start with the directory of the first file
    string common_parent = Path.get_dirname(file_paths[0]);
    if (common_parent == "" || common_parent == ".") {
        common_parent = Environment.get_current_dir();
    } else if (!Path.is_absolute(common_parent)) {
        // Make it absolute
        common_parent = Path.build_filename(Environment.get_current_dir(), common_parent);
    }
    
    // For each subsequent file, find the common prefix
    for (int i = 1; i < file_paths.length; i++) {
        string file_dir = Path.get_dirname(file_paths[i]);
        if (file_dir == "" || file_dir == ".") {
            file_dir = Environment.get_current_dir();
        } else if (!Path.is_absolute(file_dir)) {
            // Make it absolute
            file_dir = Path.build_filename(Environment.get_current_dir(), file_dir);
        }
        
        // Find common prefix
        string[] common_parts = common_parent.split(Path.DIR_SEPARATOR_S);
        string[] file_parts = file_dir.split(Path.DIR_SEPARATOR_S);
        
        int min_len = int.min(common_parts.length, file_parts.length);
        int common_len = 0;
        for (int j = 0; j < min_len; j++) {
            if (common_parts[j] == file_parts[j]) {
                common_len++;
            } else {
                break;
            }
        }
        
        // Rebuild common parent from common parts
        if (common_len > 0) {
            string[] new_common = new string[common_len];
            for (int j = 0; j < common_len; j++) {
                new_common[j] = common_parts[j];
            }
            common_parent = string.joinv(Path.DIR_SEPARATOR_S, new_common);
            if (Path.is_absolute(file_dir)) {
                // Ensure absolute path
                if (!Path.is_absolute(common_parent)) {
                    common_parent = Path.DIR_SEPARATOR_S + common_parent;
                }
            }
        } else {
            // No common path, use current directory
            common_parent = Environment.get_current_dir();
        }
    }
    
    // Normalize the path
    if (common_parent == "" || common_parent == ".") {
        common_parent = Environment.get_current_dir();
    }
    
    return common_parent;
}

// Global verbose/quiet flags for ISO creation
static bool g_verbose = false;
static bool g_quiet = false;

// Helper function to recursively collect all files from a directory
// Preserves internal directory structure - only strips the root argument directory
// include_all: if true, include hidden files (starting with .); if false, skip them
static void collect_files_recursive(string dir_path, ref GLib.List<string> file_list, bool include_all = false) throws Error {
    var dir = File.new_for_path(dir_path);
    if (!dir.query_exists()) {
        throw new FileError.NOENT("Directory does not exist: %s".printf(dir_path));
    }
    var enumerator = dir.enumerate_children("standard::name,standard::type", FileQueryInfoFlags.NONE);
    
    // Collect all entries first, then sort before processing
    // This ensures consistent order and prevents subdirectories from being used before created
    var entry_list = new GLib.List<FileInfo>();
    FileInfo? file_info = null;
    while ((file_info = enumerator.next_file()) != null) {
        string name = file_info.get_name();
        // Skip . and ..
        if (name == "." || name == "..") {
            continue;
        }
        // Skip hidden files unless include_all is true
        if (!include_all && name.has_prefix(".")) {
            continue;
        }
        entry_list.append(file_info);
    }
    
    // Convert to array for sorting
    FileInfo[] entries = new FileInfo[entry_list.length()];
    uint idx = 0;
    foreach (FileInfo info in entry_list) {
        entries[idx++] = info;
    }
    
    // Sort entries: directories first, then files, both alphabetically
    for (int i = 0; i < entries.length - 1; i++) {
        for (int j = i + 1; j < entries.length; j++) {
            string name_i = entries[i].get_name();
            string name_j = entries[j].get_name();
            FileType type_i = entries[i].get_file_type();
            FileType type_j = entries[j].get_file_type();
            
            bool should_swap = false;
            // Directories come before files
            if (type_i == FileType.DIRECTORY && type_j != FileType.DIRECTORY) {
                should_swap = false; // i is dir, j is file, keep order
            } else if (type_i != FileType.DIRECTORY && type_j == FileType.DIRECTORY) {
                should_swap = true; // i is file, j is dir, swap
            } else {
                // Same type, sort alphabetically
                if (name_i > name_j) {
                    should_swap = true;
                }
            }
            
            if (should_swap) {
                FileInfo tmp = entries[i];
                entries[i] = entries[j];
                entries[j] = tmp;
            }
        }
    }
    
    // Process sorted entries
    foreach (FileInfo info in entries) {
        string name = info.get_name();
        string child_path = Path.build_filename(dir_path, name);
        if (info.get_file_type() == FileType.DIRECTORY) {
            // Recursively collect files from subdirectory (preserves internal structure)
            collect_files_recursive(child_path, ref file_list, include_all);
        } else {
            // Add file to list (with full path to preserve directory structure)
            file_list.append(child_path);
            if (g_verbose) {
                GLib.stdout.printf("Found file: %s\n", child_path);
            }
        }
    }
}

// Unified function to create ISO from files/directories
// Each file argument will be included recursively with subdirectories preserved
// Only the dirname to the argument is stripped, but the internal directory structure is preserved
// include_all: if true, include hidden files (starting with .); if false, skip them
// Returns true on success, false on failure
// For GUI mode, throws IOError on failure
static bool make_iso(string output_iso, string[] file_paths, bool follow_symlinks = false, bool include_all = false, bool throw_on_error = false) throws IOError {
    if (file_paths.length == 0) {
        string error_msg = "Error: No files specified for ISO creation";
        if (throw_on_error) {
            throw new IOError.FAILED(error_msg);
        }
        GLib.printerr("%s\n", error_msg);
        return false;
    }
    
    // Sort file_paths for consistent processing order
    string[] sorted_file_paths = new string[file_paths.length];
    for (int i = 0; i < file_paths.length; i++) {
        sorted_file_paths[i] = file_paths[i];
    }
    // Simple bubble sort
    for (int i = 0; i < sorted_file_paths.length - 1; i++) {
        for (int j = i + 1; j < sorted_file_paths.length; j++) {
            if (sorted_file_paths[i] > sorted_file_paths[j]) {
                string tmp = sorted_file_paths[i];
                sorted_file_paths[i] = sorted_file_paths[j];
                sorted_file_paths[j] = tmp;
            }
        }
    }
    
    // Recursively collect all files from the file paths (preserving internal directory structure)
    var all_files = new GLib.List<string>();
    foreach (string file_path in sorted_file_paths) {
        string normalized = file_path;
        // Remove trailing slash
        if (normalized.has_suffix("/")) {
            normalized = normalized.substring(0, normalized.length - 1);
        }
        
        // If it's a directory, recursively enumerate all files
        if (FileUtils.test(normalized, FileTest.IS_DIR)) {
            try {
                collect_files_recursive(normalized, ref all_files, include_all);
            } catch (Error e) {
                string error_msg = "Error: Failed to enumerate directory %s: %s".printf(normalized, e.message);
                if (throw_on_error) {
                    throw new IOError.FAILED(error_msg);
                }
                GLib.stdout.printf("%s\n", error_msg);
                return false;
            }
        } else {
            // It's a file, add it directly (check if it's hidden)
            if (include_all || !Path.get_basename(normalized).has_prefix(".")) {
                all_files.append(normalized);
            }
        }
    }
    
    if (all_files.length() == 0) {
        string error_msg = "Error: No files found to include in ISO";
        if (throw_on_error) {
            throw new IOError.FAILED(error_msg);
        }
        // Use stdout for error message to avoid stderr issues
        GLib.stdout.printf("%s\n", error_msg);
        return false;
    }
    
    if (!g_quiet) {
        GLib.stdout.printf("Creating ISO from %d file(s)...\n", (int)all_files.length());
        GLib.stdout.printf("Output ISO: %s\n", output_iso);
    }
    
    // Convert list to array and normalize all paths to absolute for consistent processing
    string[] all_files_array = new string[all_files.length()];
    uint index = 0;
    string cwd = Environment.get_current_dir();
    foreach (string path in all_files) {
        // Normalize to absolute path for consistency
        if (Path.is_absolute(path)) {
            all_files_array[index++] = path;
        } else {
            all_files_array[index++] = Path.build_filename(cwd, path);
        }
    }
    
    // Find common parent directory of all files
    string common_parent = find_common_parent_directory(all_files_array);
    
    // Try genisoimage first, then mkisofs
    // Use ISO 9660 level 3 with Rock Ridge (relaxed -r), Joliet, and relaxed filename restrictions
    // These options ensure compatibility with seczure device CDROM format requirements
    string[] cmd = {"genisoimage", "-o", output_iso, "-iso-level", "3", "-r", "-J", "-U", "-l", "-L", "-d", "-N"};
    if (follow_symlinks) {
        cmd += "-follow-links";
    }
    
    // Use -graft-points to strip common directory prefix
    cmd += "-graft-points";
    
    // Add each file with the common prefix stripped (preserving internal directory structure)
    // Normalize common_parent to absolute path for comparison
    string abs_common_parent = common_parent;
    if (!Path.is_absolute(common_parent)) {
        abs_common_parent = Path.build_filename(Environment.get_current_dir(), common_parent);
    }
    // Normalize to remove trailing slashes
    if (abs_common_parent.has_suffix("/")) {
        abs_common_parent = abs_common_parent.substring(0, abs_common_parent.length - 1);
    }
    
    // Use sorted array (all_files_array) - all paths are now normalized to absolute
    foreach (string abs_file_path in all_files_array) {
        // Remove common parent prefix to get relative path for ISO
        string relative_path = abs_file_path;
        if (abs_common_parent != "" && abs_file_path.has_prefix(abs_common_parent)) {
            // Strip common parent and leading slash
            relative_path = abs_file_path.substring(abs_common_parent.length);
            if (relative_path.has_prefix("/")) {
                relative_path = relative_path.substring(1);
            }
            // If relative_path is empty, use basename
            if (relative_path == "") {
                relative_path = Path.get_basename(abs_file_path);
            }
        } else {
            // No common prefix, use basename
            relative_path = Path.get_basename(abs_file_path);
        }
        
        // For graft-points, convert absolute path back to relative to working directory
        // This ensures genisoimage gets consistent path format
        string source_path = abs_file_path;
        if (abs_file_path.has_prefix(cwd + "/")) {
            source_path = abs_file_path.substring(cwd.length + 1);
        } else if (abs_file_path == cwd) {
            source_path = ".";
        }
        
        // Graft-point format: "dest=source" where dest is relative path (without common prefix)
        // and source is relative to working directory
        if (g_verbose) {
            GLib.stdout.printf("Adding to ISO: %s -> %s\n", relative_path, source_path);
        }
        cmd += relative_path + "=" + source_path;
    }
    
    // Set working directory to current directory for graft-points
    string? working_dir = Environment.get_current_dir();
    
    int exit_status = 0;
    string? stderr = null;
    string[]? env = null;
    
    try {
        Process.spawn_sync(working_dir, cmd, env, SpawnFlags.SEARCH_PATH, null, 
            null, out stderr, out exit_status);
    } catch (SpawnError e) {
        // Try mkisofs instead
        cmd[0] = "mkisofs";
        try {
            Process.spawn_sync(working_dir, cmd, env, SpawnFlags.SEARCH_PATH, null, 
                null, out stderr, out exit_status);
        } catch (SpawnError e2) {
            string error_msg = "Error: Failed to create ISO: neither genisoimage nor mkisofs found";
            if (throw_on_error) {
                throw new IOError.FAILED(error_msg);
            }
            GLib.printerr("%s\n", error_msg);
            return false;
        }
    }
    
    if (exit_status != 0) {
        string error_msg = "Error: ISO creation failed (exit status %d)".printf(exit_status);
        if (stderr != null && stderr.length > 0) {
            error_msg += "\nError details: " + stderr;
        } else {
            error_msg += "\nNo error details available. Check if genisoimage/mkisofs is installed and paths are correct.";
        }
        if (throw_on_error) {
            throw new IOError.FAILED(error_msg);
        }
        // Use stdout to ensure error message is visible
        GLib.stdout.printf("%s\n", error_msg);
        return false;
    }
    
    if (!g_quiet) {
        GLib.stdout.printf("ISO created successfully: %s\n", output_iso);
    }
    return true;
}

// Helper function to create ISO from file list (kept for backward compatibility)
static string? create_iso_from_files(string[] file_paths, string output_iso, bool follow_symlinks = false, bool include_all = false) {
    try {
        if (make_iso(output_iso, file_paths, follow_symlinks, include_all, false)) {
            return output_iso;
        }
    } catch (Error e) {
        GLib.printerr("Error creating ISO: %s\n", e.message);
    }
    return null;
}

public static int main(string[] args) {
    // Initialize SF configuration
    config = sfx_init();
    if (config == null) {
        GLib.stderr.printf("Failed to initialize SF configuration\n");
        return 1;
    }

    // Parse command line arguments
    string? iso_arg = null;
    string? drive_arg = null;
    string? password_arg = null;
    int? partition_number_arg = null;
    bool console_mode = false;
    bool force_gui = false;
    bool follow_symlinks = false; // Follow symlinks when creating ISO
    bool include_all = false; // Include hidden files (starting with .)
    bool verbose = false; // Verbose output
    bool quiet = false; // Quiet output (suppress non-error messages)
    bool preserve_iso = false; // Preserve ISO file (don't delete after burn)
    bool iso_created_from_files = false; // Track if ISO will be created from files (not existing ISO)
    var file_args_list = new GLib.List<string>(); // Non-option arguments (files/directories)
    
    for (int i = 1; i < args.length; i++) {
        if (args[i] == "-b" || args[i] == "--drive") {
            if (i + 1 < args.length) {
                drive_arg = args[++i];
            } else {
                GLib.printerr("Error: %s requires a drive path\n", args[i]);
                return 1;
            }
        } else if (args[i] == "-n" || args[i] == "--partition") {
            if (i + 1 < args.length) {
                partition_number_arg = int.parse(args[++i]);
            } else {
                GLib.printerr("Error: %s requires a partition number\n", args[i]);
                return 1;
            }
        } else if (args[i] == "-p" || args[i] == "--password") {
            if (i + 1 < args.length) {
                password_arg = args[++i];
            } else {
                GLib.printerr("Error: %s requires a password\n", args[i]);
                return 1;
            }
        } else if (args[i] == "-g" || args[i] == "--gui") {
            force_gui = true;
            console_mode = false; // Force GUI mode
        } else if (args[i] == "-L" || args[i] == "--follow-symlinks") {
            follow_symlinks = true;
        } else if (args[i] == "-a" || args[i] == "--all") {
            include_all = true;
        } else if (args[i] == "-v" || args[i] == "--verbose") {
            verbose = true;
            quiet = false; // Verbose overrides quiet
            g_verbose = true; // Set global verbose flag for ISO creation
            g_quiet = false;
        } else if (args[i] == "-q" || args[i] == "--quiet") {
            quiet = true;
            verbose = false; // Quiet overrides verbose
            g_verbose = false;
            g_quiet = true; // Set global quiet flag for ISO creation
        } else if (args[i] == "-P" || args[i] == "--preserve") {
            preserve_iso = true;
        } else if (args[i] == "-l" || args[i] == "--list-partitions") {
            // List partitions and quit immediately
            return list_partitions(drive_arg);
        } else if (args[i] == "-h" || args[i] == "--help") {
            GLib.stdout.printf("Usage: %s [OPTIONS] [FILES...]\n", args[0]);
            GLib.stdout.printf("Options:\n");
            GLib.stdout.printf("  -b, --drive DRIVE  Specify target drive (implies --seczure)\n");
            GLib.stdout.printf("  -n, --partition N  Specify partition number (excludes CDROM, implies --seczure)\n");
            GLib.stdout.printf("  -p, --password PWD Specify password (optional)\n");
            GLib.stdout.printf("  -l, --list-partitions List partitions and quit (implies --seczure)\n");
            GLib.stdout.printf("  -g, --gui          Always show GUI, don't burn immediately\n");
            GLib.stdout.printf("  -L, --follow-symlinks Follow symbolic links when creating ISO\n");
            GLib.stdout.printf("  -a, --all          Include hidden files (starting with .)\n");
            GLib.stdout.printf("  -v, --verbose      Verbose output\n");
            GLib.stdout.printf("  -q, --quiet        Quiet output (suppress non-error messages)\n");
            GLib.stdout.printf("  -P, --preserve     Preserve ISO file (don't delete after burn)\n");
            GLib.stdout.printf("  -h, --help         Show this help message\n");
            GLib.stdout.printf("\n");
            GLib.stdout.printf("If only one argument is given and it's an ISO file, select it as image.\n");
            GLib.stdout.printf("If 1+ arguments are given (not a single ISO), create ISO from file list.\n");
            GLib.stdout.printf("If files are specified without --gui, runs in console mode.\n");
            GLib.stdout.printf("Otherwise, opens GUI interface.\n");
            return 0;
        } else if (args[i].has_prefix("-")) {
            GLib.printerr("Unknown option: %s\n", args[i]);
            GLib.printerr("Use -h or --help for usage information\n");
            return 1;
        } else {
            // Non-option argument - treat as file/directory
            file_args_list.append(args[i]);
        }
    }
    
    // Handle file arguments (non-option arguments)
    if (file_args_list.length() > 0) {
        if (file_args_list.length() == 1 && is_iso_file(file_args_list.nth_data(0))) {
            // Single ISO file argument
            iso_arg = file_args_list.nth_data(0);
            if (!force_gui) {
                console_mode = true;
            }
        } else {
            // Check if single file argument is a directory symlink - enable -L implicitly
            if (file_args_list.length() == 1) {
                string single_path = file_args_list.nth_data(0);
                try {
                    var file = File.new_for_path(single_path);
                    var info = file.query_info("standard::is-symlink,standard::type", FileQueryInfoFlags.NOFOLLOW_SYMLINKS);
                    if (info.get_is_symlink() && info.get_file_type() == FileType.DIRECTORY) {
                        follow_symlinks = true;
                    }
                } catch (Error e) {
                    // Ignore errors, will be handled later
                }
            }
            
            // Multiple files or non-ISO - create ISO from file list
            iso_created_from_files = true; // Mark that ISO will be created from files
            // Convert list to array
            string[] file_args = new string[file_args_list.length()];
            uint index = 0;
            foreach (string file_path in file_args_list) {
                file_args[index++] = file_path;
            }
            
            // Generate output ISO name based on the case
            string first_file = file_args[0];
            string output_iso;
            
            // Generate output ISO name based on the case
            if (file_args.length == 1) {
                // Single file or directory
                // Normalize directory path: remove trailing slash
                string normalized_first_file = first_file;
                if (normalized_first_file.has_suffix("/")) {
                    normalized_first_file = normalized_first_file.substring(0, normalized_first_file.length - 1);
                }
                if (FileUtils.test(normalized_first_file, FileTest.IS_DIR)) {
                    // Single directory: output is <dirname>.iso beside the directory
                    output_iso = normalized_first_file + ".iso";
                } else {
                    // Single file: output is <filename>.iso beside the file
                    string file_name = Path.get_basename(first_file);
                    int dot_pos = file_name.last_index_of(".");
                    if (dot_pos > 0) {
                        file_name = file_name.substring(0, dot_pos);
                    }
                    string dir_name = Path.get_dirname(first_file);
                    output_iso = Path.build_filename(dir_name, file_name + ".iso");
                }
            } else {
                // Multiple files: find common parent directory
                // Output is <parent_dirname>.iso beside the common parent directory
                string common_parent = find_common_parent_directory(file_args);
                string parent_dir_name = Path.get_basename(common_parent);
                if (parent_dir_name == "" || parent_dir_name == "." || parent_dir_name == "..") {
                    // If common parent is root or current dir, use current working directory name
                    string cwd = Environment.get_current_dir();
                    parent_dir_name = Path.get_basename(cwd);
                    if (parent_dir_name == "" || parent_dir_name == "." || parent_dir_name == "..") {
                        parent_dir_name = "files";
                    }
                    // Output beside cwd (in parent of cwd)
                    string cwd_parent = Path.get_dirname(cwd);
                    if (cwd_parent == "" || cwd_parent == "." || cwd_parent == "..") {
                        output_iso = parent_dir_name + ".iso";
                    } else {
                        output_iso = Path.build_filename(cwd_parent, parent_dir_name + ".iso");
                    }
                } else {
                    // Output beside common parent (in its parent directory)
                    string common_parent_parent = Path.get_dirname(common_parent);
                    if (common_parent_parent == "" || common_parent_parent == "." || common_parent_parent == "..") {
                        // Common parent is at root, output in current directory
                        output_iso = parent_dir_name + ".iso";
                    } else {
                        output_iso = Path.build_filename(common_parent_parent, parent_dir_name + ".iso");
                    }
                }
            }
            
            // Create ISO from file list (make_iso will handle recursive enumeration)
            string? created_iso = create_iso_from_files(file_args, output_iso, follow_symlinks, include_all);
            if (created_iso == null) {
                GLib.printerr("Error: Failed to create ISO from file list\n");
                return 1;
            }
            
            iso_arg = created_iso;
            if (!force_gui) {
                console_mode = true;
            }
        }
    }
    
    // Console mode: burn immediately
    if (console_mode) {
        string? target_iso = null;
        bool iso_was_created = false; // Track if ISO was created from files/directories
        
        if (iso_arg != null) {
            target_iso = iso_arg;
            // If ISO was created from command-line files, mark for deletion
            if (iso_created_from_files) {
                iso_was_created = true;
            }
        }
        
        if (target_iso == null) {
            GLib.printerr("Error: No ISO file to burn\n");
            return 1;
        }
        
        // Burn in console mode
        // Delete ISO after burn if it was created from command-line files (unless -P/--preserve is set)
        bool delete_iso_after_burn = iso_was_created && !preserve_iso;
        return burn_console_mode(target_iso, drive_arg, password_arg, partition_number_arg, delete_iso_after_burn);
    }
    
    // GUI mode: no console mode or -g/--gui was specified
    Gtk.init(ref args);
    
    var window = new SFBurnerWindow();
    
    // Set initial path from command line arguments (if any, for GUI preview)
    // If --gui was specified, don't burn immediately, just show the GUI
    if (iso_arg != null) {
        window.set_selected_path(iso_arg);
    }
    
    window.show_all();
    
    Gtk.main();
    return 0;
}

