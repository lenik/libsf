#!/bin/bash

# Test script for sf-copy utility

# Change to the parent directory where the utilities are located
cd ..

echo "===== Testing sf-copy utility ====="

# Test 1: Help message
echo "Test 1: Displaying help message"
./sf-copy -h
echo ""

# Test 2: Copy a single file
echo "Test 2: Copying a single file"
./sf-copy samples/doc/sample.md /test_destination/
echo ""

# Test 3: Copy multiple files
echo "Test 3: Copying multiple files"
./sf-copy samples/doc/sample.md samples/doc/sample.html /test_destination/
echo ""

# Test 4: Copy with recursive option
echo "Test 4: Copying directory recursively"
./sf-copy -R samples/doc/ /test_doc_dir/
echo ""

# Test 5: Copy with verbose output
echo "Test 5: Copying with verbose output"
./sf-copy -v samples/doc/sample.md /test_destination/
echo ""

# Test 6: Copy with specific drive
echo "Test 6: Copying with specific drive"
./sf-copy -b /dev/sdb1 samples/doc/sample.md /test_destination/
echo ""

echo "===== sf-copy testing completed ====="

# Change back to the test_scripts directory
cd test_scripts