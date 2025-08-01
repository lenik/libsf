using Gtk;

public class DeviceBar : Gtk.Box {
    public signal void connect_clicked(string drive, string password);
    public signal void disconnect_clicked();
    public signal void refresh_clicked();
    public signal void update_clicked();
    
    private ComboBoxText drive_combo;
    private Entry password_entry;
    private Button connect_button;
    private Button disconnect_button;
    private Button update_button;
    private Button refresh_button;
    
    public bool connected { get; set; default = false; }
    
    public DeviceBar() {
        Object(orientation: Orientation.HORIZONTAL, spacing: 5);
        setup_ui();
    }
    
    private void setup_ui() {
        // Update button
        update_button = new Button.with_label("Update Device");
        update_button.clicked.connect(on_update_clicked);
        
        // Drive selection
        var drive_label = new Label("Drive:");
        drive_combo = new ComboBoxText();
        drive_combo.set_size_request(150, -1);
        
        // Password entry
        var password_label = new Label("Password:");
        password_entry = new Entry();
        password_entry.set_visibility(false);
        password_entry.set_size_request(150, -1);
        
        // Connect/Disconnect buttons
        connect_button = new Button.with_label("Connect");
        connect_button.clicked.connect(on_connect_clicked);
        
        disconnect_button = new Button.with_label("Disconnect");
        disconnect_button.sensitive = false;
        disconnect_button.clicked.connect(on_disconnect_clicked);
        
        // Refresh button
        refresh_button = new Button.with_label("Refresh");
        refresh_button.sensitive = false;
        refresh_button.clicked.connect(on_refresh_clicked);
        
        // Pack widgets
        this.pack_start(update_button, false, false, 0);
        this.pack_start(drive_label, false, false, 0);
        this.pack_start(drive_combo, false, false, 0);
        this.pack_start(password_label, false, false, 0);
        this.pack_start(password_entry, false, false, 0);
        this.pack_start(connect_button, false, false, 0);
        this.pack_start(disconnect_button, false, false, 0);
        this.pack_start(refresh_button, false, false, 0);
        
        this.set_margin_start(5);
        this.set_margin_end(5);
        this.set_margin_top(5);
        this.set_margin_bottom(5);
    }
    
    public void populate_drives(string[] drives) {
        drive_combo.remove_all();
        foreach (string drive in drives) {
            if (drive != "") {
                drive_combo.append_text(drive);
            }
        }
        
        if (drive_combo.get_model().get_iter_first(null)) {
            drive_combo.set_active(0);
        }
    }
    
    public string? get_selected_drive() {
        return drive_combo.get_active_text();
    }
    
    public string get_password() {
        return password_entry.get_text();
    }
    
    public void update_connection_state(bool is_connected) {
        connected = is_connected;
        connect_button.sensitive = !is_connected;
        disconnect_button.sensitive = is_connected;
        refresh_button.sensitive = is_connected;
        drive_combo.sensitive = !is_connected;
        password_entry.sensitive = !is_connected;
    }
    
    private void on_connect_clicked() {
        string? drive = get_selected_drive();
        if (drive != null) {
            connect_clicked(drive, get_password());
        }
    }
    
    private void on_disconnect_clicked() {
        disconnect_clicked();
    }
    
    private void on_refresh_clicked() {
        refresh_clicked();
    }
    
    private void on_update_clicked() {
        update_clicked();
    }
}