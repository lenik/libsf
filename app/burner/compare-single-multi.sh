#!/bin/bash

# Verbose mode - set to 1 to enable verbose output
VERBOSE=${VERBOSE:-0}

# ANSI color codes
COLOR_RESET='\033[0m'
COLOR_VERBOSE='\033[0;36m'  # Cyan
COLOR_ERROR='\033[0;31m'     # Red
COLOR_SUCCESS='\033[0;32m'   # Green
COLOR_INFO='\033[0;34m'      # Blue

# Check if output is a terminal and colors are supported
if [ -t 2 ] && command -v tput >/dev/null 2>&1 && [ "$(tput colors)" -ge 8 ]; then
    USE_COLOR=1
else
    USE_COLOR=0
fi

# Function to apply color if supported
apply_color() {
    local color=$1
    shift
    if [ "$USE_COLOR" = "1" ]; then
        echo -e "${color}$*${COLOR_RESET}" >&2
    else
        echo "$*" >&2
    fi
}

# Function for verbose logging
log_verbose() {
    if [ "$VERBOSE" = "1" ]; then
        apply_color "$COLOR_VERBOSE" "[VERBOSE] $*"
    fi
}

# Function for error logging
log_error() {
    apply_color "$COLOR_ERROR" "[ERROR] $*"
}

# Function for success logging
log_success() {
    apply_color "$COLOR_SUCCESS" "[SUCCESS] $*"
}

# Function for info logging
log_info() {
    apply_color "$COLOR_INFO" "[INFO] $*"
}

# Function to check command exit status
check_exit() {
    local exit_code=$1
    local cmd="$2"
    if [ $exit_code -ne 0 ]; then
        log_error "Command failed with exit code $exit_code: $cmd"
        return $exit_code
    fi
    log_verbose "Command succeeded: $cmd"
    return 0
}

log_info "Starting ISO comparison test"
log_verbose "Removing existing testdrive.iso if present"

rm -f testdrive.iso single.iso multi.iso

log_verbose "Creating ISO from single directory: testdrive"
sf-burner -P testdrive
exit_code=$?
# Note: sf-burner may exit with non-zero if burn fails, but ISO might still be created
# Check if ISO file exists rather than just exit code
if [ ! -f testdrive.iso ]; then
    log_error "testdrive.iso was not created (exit code: $exit_code)"
    if [ $exit_code -ne 0 ]; then
        log_error "sf-burner failed with exit code $exit_code"
    fi
    exit 1
fi
log_success "ISO created successfully: testdrive.iso (sf-burner exit code: $exit_code)"

log_verbose "Moving testdrive.iso to single.iso"
mv testdrive.iso single.iso
if ! check_exit $? "mv testdrive.iso single.iso"; then
    log_error "Failed to move testdrive.iso to single.iso"
    exit 1
fi

log_verbose "Creating ISO from expanded glob: testdrive/*"
sf-burner -P testdrive/*
exit_code=$?
# Note: sf-burner may exit with non-zero if burn fails, but ISO might still be created
# Check if ISO file exists rather than just exit code
if [ ! -f testdrive.iso ]; then
    log_error "testdrive.iso was not created (exit code: $exit_code)"
    if [ $exit_code -ne 0 ]; then
        log_error "sf-burner failed with exit code $exit_code"
    fi
    exit 1
fi
log_success "ISO created successfully: testdrive.iso (sf-burner exit code: $exit_code)"

log_verbose "Moving testdrive.iso to multi.iso"
mv testdrive.iso multi.iso
if ! check_exit $? "mv testdrive.iso multi.iso"; then
    log_error "Failed to move testdrive.iso to multi.iso"
    exit 1
fi

log_info "Comparing volume descriptors"
echo "=== diff of vol ==="
if ! diff <(isoinfo -i single.iso -d 2>/dev/null) <(isoinfo -i multi.iso -d 2>/dev/null); then
    exit_code=$?
    if [ $exit_code -eq 1 ]; then
        log_error "Volume descriptors differ between single.iso and multi.iso"
    else
        log_error "Error comparing volume descriptors (exit code: $exit_code)"
        exit $exit_code
    fi
else
    log_success "Volume descriptors are identical"
fi

log_info "Comparing file listings"
echo "=== diff of list ==="
if ! diff <(isoinfo -i single.iso -l 2>/dev/null) <(isoinfo -i multi.iso -l 2>/dev/null); then
    exit_code=$?
    if [ $exit_code -eq 1 ]; then
        log_error "File listings differ between single.iso and multi.iso"
    else
        log_error "Error comparing file listings (exit code: $exit_code)"
        exit $exit_code
    fi
else
    log_success "File listings are identical"
fi

log_info "ISO comparison test completed"

