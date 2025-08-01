#!/bin/bash

# Test script for sf-rsync utility

# Change to the parent directory where the utilities are located
cd ..

# Create test directories
mkdir -p ./local_sync_test
mkdir -p ./local_sync_test/subdir
echo "Test file content" > ./local_sync_test/test_file.txt
echo "Subdir test file" > ./local_sync_test/subdir/sub_file.txt

echo "===== Testing sf-rsync utility ====="

# Test 1: Help message
echo "Test 1: Displaying help message"
./sf-rsync -h
echo ""

# Test 2: Basic sync
echo "Test 2: Basic synchronization"
./sf-rsync ./local_sync_test/ /sf_sync_test/
echo ""

# Test 3: Sync with verbose output
echo "Test 3: Synchronization with verbose output"
./sf-rsync -v ./local_sync_test/ /sf_sync_test_loglevel/
echo ""

# Test 4: Sync with delete option
echo "Test 4: Synchronization with delete option"
./sf-rsync --delete ./local_sync_test/ /sf_sync_test_delete/
echo ""

# Test 5: Sync with both verbose and delete
echo "Test 5: Synchronization with verbose and delete options"
./sf-rsync -v --delete ./local_sync_test/ /sf_sync_test_loglevel_delete/
echo ""

# Test 6: Sync with specific drive
echo "Test 6: Synchronization with specific drive"
./sf-rsync -b /dev/sdb1 ./local_sync_test/ /sf_sync_test_drive/
echo ""

# Clean up
rm -rf ./local_sync_test

echo "===== sf-rsync testing completed ====="

# Change back to the test_scripts directory
cd test_scripts