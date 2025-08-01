using GLib;

public class StorageOutputStream : OutputStream {
    private string file_path;
    private bool closed;
    private new bool is_closed;
    
    // External C function declarations from sf-api.h
    [CCode (cname = "SFWriteFile", cheader_filename = "sf-api.h")]
    extern static int SFWriteFile(string szFileName, uint8[] buffer, uint length);
    
    public StorageOutputStream(string path) {
        Object();
        this.file_path = path;
        this.closed = false;
        this.is_closed = false;
    }
    
    public override bool close(Cancellable? cancellable = null) throws IOError {
        if (!is_closed) {
            is_closed = true;
        }
        return true;
    }
    
    public override bool flush(Cancellable? cancellable = null) throws IOError {
        // In a real implementation, this would flush data to the SF storage device
        return true;
    }
    
    public override ssize_t write(uint8[] buffer, Cancellable? cancellable = null) throws IOError {
        if (is_closed) {
            throw new IOError.CLOSED("Stream is closed");
        }
        
        // In a real implementation, this would write to the SF storage device
        // For now, we'll simulate by doing nothing
        return (ssize_t) buffer.length;
    }
    
    // Helper method to write entire content (for text editor)
    public new bool write_all(string content) {
        // In a real implementation, this would write the entire content to SF storage
        // For now, we'll just return true to indicate success
        return true;
    }
}