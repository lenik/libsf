using Gtk;

public class SFStorageGUI : Window {
    private Entry password_entry;
    private Entry drive_entry;
    private Button connect_button;
    private Button disconnect_button;
    private TreeView file_tree;
    private Gtk.ListStore file_store;
    private Label status_label;
    private string current_drive = "";
    private string current_path = "";
    private bool connected = false;
    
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
        this.set_default_size(800, 600);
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
        
        connect_box.pack_start(drive_label, false, false, 0);
        connect_box.pack_start(drive_entry, true, true, 0);
        connect_box.pack_start(password_label, false, false, 0);
        connect_box.pack_start(password_entry, true, true, 0);
        connect_box.pack_start(connect_button, false, false, 0);
        connect_box.pack_start(disconnect_button, false, false, 0);
        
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
        
        // Status bar
        status_label = new Label("Not connected");
        status_label.xalign = 0;
        
        // Pack everything
        vbox.pack_start(connect_frame, false, false, 0);
        vbox.pack_start(file_frame, true, true, 0);
        vbox.pack_start(status_label, false, false, 0);
        
        vbox.show_all();
    }
    
    private void on_connect_clicked() {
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
        } else {
            // Auto-detect first available drive
            // Create a buffer for the drive name
            string drive_buffer = "\0".repeat(256);
            
            if (get_first_drive(drive_buffer, 256) != 0) {
                status_label.set_text("No drives available");
                return;
            }
            current_drive = drive_buffer;
            // Find null terminator
            int null_pos = current_drive.index_of("\0");
            if (null_pos >= 0) {
                current_drive = current_drive.substring(0, null_pos);
            }
        }
        
        // Open the drive (this function sets the driver model properly)
        int result = open_drive(current_drive);
        if (result != 0) {
            status_label.set_text("Failed to open drive: " + current_drive);
            return;
        }
        
        connected = true;
        
        // Set current path
        current_path = current_drive + ":\\";
        
        connect_button.sensitive = false;
        disconnect_button.sensitive = true;
        status_label.set_text("Connected to SF Storage: " + current_drive);
        
        // Populate with real data
        populate_file_list();
    }
    
    private void on_disconnect_clicked() {
        SFDiskClose();
        connected = false;
        connect_button.sensitive = true;
        disconnect_button.sensitive = false;
        status_label.set_text("Disconnected");
        
        // Clear the file list
        file_store.clear();
    }
    
    private void populate_file_list() {
        const int BUFFER_SIZE = 4096;
        
        // Clear existing items
        file_store.clear();
        
        // Get file list from SF storage
        string file_list = "\0".repeat(BUFFER_SIZE);
        
        // Set separators for the file list format
        SFSetFileListSeparators("<0>", "<1>", "<=>", "<item>");
        
        // Get the file list
        int result = SFGetFileList(current_path, file_list, BUFFER_SIZE - 1);
        if (result != 0) {
            status_label.set_text("Failed to get file list");
            return;
        }
        
        // Process the file list
        process_file_list(file_list);
    }
    
    private void process_file_list(string file_list) {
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
                    add_file_item(name, "Directory", "-", "");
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