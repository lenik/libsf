using Gtk;
using Posix;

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
    
    public SFStorageGUIModular() {
        Object(title: "SF Storage Explorer (Modular)");
        this.set_default_size(1000, 700);
        this.destroy.connect(Gtk.main_quit);
        
        // Create UI
        setup_ui();
        
        // Populate drives on startup
        populate_drives();
    }
    
    private void setup_ui() {
        var main_box = new Box(Orientation.VERTICAL, 0);
        
        // Device bar
        device_bar = new DeviceBar();
        device_bar.connect_clicked.connect(on_connect_clicked);
        device_bar.disconnect_clicked.connect(on_disconnect_clicked);
        device_bar.refresh_clicked.connect(on_refresh_clicked);
        device_bar.update_clicked.connect(on_update_clicked);
        main_box.pack_start(device_bar, false, false, 0);
        
        // Status bar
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
        
        // Content area with directory tree and file list
        content_paned = new Paned(Orientation.HORIZONTAL);
        
        // Directory tree
        var dir_frame = new Frame("Directory Tree");
        storage_tree = new StorageTree();
        storage_tree.directory_selected.connect(on_directory_selected);
        storage_tree.directory_activated.connect(on_directory_activated);
        dir_frame.add(storage_tree);
        
        // File list
        var file_frame = new Frame("File List");
        storage_file_list = new StorageFileList();
        storage_file_list.file_activated.connect(on_file_activated);
        storage_file_list.file_context_menu.connect(on_file_context_menu);
        file_frame.add(storage_file_list);
        
        content_paned.pack1(dir_frame, false, false);
        content_paned.pack2(file_frame, true, false);
        content_paned.set_position(250);
        
        main_box.pack_start(content_paned, true, true, 0);
        
        // Log area
        main_paned = new Paned(Orientation.VERTICAL);
        main_paned.pack1(main_box, true, false);
        
        var log_frame = new Frame("Log");
        var log_scrolled = new ScrolledWindow(null, null);
        log_scrolled.set_policy(PolicyType.AUTOMATIC, PolicyType.AUTOMATIC);
        
        output_text = new TextView();
        output_text.set_editable(false);
        var output_buffer = output_text.get_buffer();
        output_buffer.create_tag("info", "foreground", "blue");
        output_buffer.create_tag("error", "foreground", "red");
        output_buffer.create_tag("warning", "foreground", "orange");
        
        log_scrolled.add(output_text);
        log_frame.add(log_scrolled);
        
        main_paned.pack2(log_frame, false, false);
        main_paned.set_position(550);
        
        // Log toggle button
        log_toggle_button = new Button.with_label("▲");
        log_toggle_button.set_size_request(20, 20);
        log_toggle_button.clicked.connect(on_log_toggle_clicked);
        
        var overlay = new Overlay();
        overlay.add(main_paned);
        overlay.add_overlay(log_toggle_button);
        
        this.add(overlay);
        
        // Position the log toggle button
        log_toggle_button.halign = Align.END;
        log_toggle_button.valign = Align.END;
        log_toggle_button.margin_end = 20;
    }
    
    // Populate drive list
    private void populate_drives() {
        add_output_text("Populating drive list...");
        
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
        device_bar.populate_drives(drives);
        
        add_output_text("Drive list populated: " + string.joinv(", ", drives));
    }
    
    private void on_connect_clicked(string drive, string password) {
        add_output_text("Connecting to device...");
        
        // In a real implementation, we would use the StorageOutputStream to save password
        current_drive = drive;
        add_output_text("Using drive: " + drive);
        
        // Open the drive
        int result = SFDiskOpen(current_drive, password.length > 0 ? password : null);
        if (result != 0) {
            status_label.set_text("Failed to open drive: " + current_drive);
            add_output_text("ERROR: Failed to open drive: " + current_drive);
            return;
        }
        
        connected = true;
        device_bar.update_connection_state(true);
        
        // Set current path
        current_path = current_drive + ":\\";
        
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
        device_bar.update_connection_state(false);
        
        // Clear directory tree and file list
        storage_tree.clear();
        storage_file_list.clear();
        directory_count = 0;
        update_directory_count();
        
        status_label.set_text("Disconnected");
        add_output_text("Successfully disconnected from device");
    }
    
    private void on_refresh_clicked() {
        if (connected) {
            add_output_text("Refreshing directory tree and file list...");
            populate_directory_tree();
            populate_file_list(current_path);
            update_directory_count();
            add_output_text("Refresh completed");
        }
    }
    
    private void on_update_clicked() {
        add_output_text("Updating device list...");
        populate_drives();
        add_output_text("Device list updated");
    }
    
    private void populate_directory_tree() {
        // In a real implementation, this would get directories from SF storage
        // For now, we'll simulate with some example directories
        string[] directories = {"root", "documents", "images", "music", "videos"};
        storage_tree.populate_tree(directories);
    }
    
    private void populate_file_list(string path) {
        // In a real implementation, this would get files from SF storage
        // For now, we'll simulate with some example files
        string[] files = {
            "file1.txt|text|1024|2023-01-01 10:00|/file1.txt",
            "file2.jpg|image|2048|2023-01-02 11:00|/file2.jpg",
            "file3.doc|document|4096|2023-01-03 12:00|/file3.doc"
        };
        storage_file_list.populate_list(files);
    }
    
    private void update_directory_count() {
        // In a real implementation, this would count directories from SF storage
        // For now, we'll simulate with a fixed count
        directory_count = 5;
        dir_count_label.set_markup("<b>%d</b>".printf(directory_count));
    }
    
    private void on_directory_selected(string path) {
        current_path = path;
        populate_file_list(path);
    }
    
    private void on_directory_activated(string path) {
        current_path = path;
        populate_file_list(path);
    }
    
    private void on_file_activated(string path) {
        // Check if it's a text file
        if (path.has_suffix(".txt")) {
            open_file_for_editing(path);
        } else {
            add_output_text("Opening file: " + path);
            // In a real implementation, this would open the file with appropriate application
        }
    }
    
    private void on_file_context_menu(Gdk.EventButton event, string path) {
        add_output_text("File context menu requested for: " + path);
        // In a real implementation, this would show a context menu
    }
    
    private void open_file_for_editing(string path) {
        add_output_text("Opening file for editing: " + path);
        
        // In a real implementation, we would use StorageInputStream to read the file
        var editor = new SimpleTextEditor("Edit File: " + path, path);
        editor.set_text(""); // In a real implementation, we would read the file content
        
        editor.save_requested.connect((content) => {
            // In a real implementation, we would use StorageOutputStream to save the file
            add_output_text("File saved: " + path);
        });
        
        editor.show_all();
    }
    
    private void add_output_text(string text) {
        var buffer = output_text.get_buffer();
        Gtk.TextIter end_iter;
        buffer.get_end_iter(out end_iter);
        
        // Add timestamp
        string timestamp = new DateTime.now().format("%H:%M:%S");
        string formatted_text = "[%s] %s\n".printf(timestamp, text);
        
        buffer.insert(ref end_iter, formatted_text, -1);
        
        // Scroll to the end
        buffer.get_end_iter(out end_iter);
        var mark = buffer.create_mark(null, end_iter, false);
        output_text.scroll_to_mark(mark, 0.0, false, 0.0, 0.0);
        buffer.delete_mark(mark);
    }
    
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
}

public static int main(string[] args) {
    Gtk.init(ref args);
    
    var window = new SFStorageGUIModular();
    window.show();
    
    Gtk.main();
    return 0;
}