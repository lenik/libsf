#!/bin/bash

# Test script for sf-export utility

# Change to the parent directory where the utilities are located
cd ..

# Create a local directory for export testing
mkdir -p ./exported_files

echo "===== Testing sf-export utility ====="

# Test 1: Help message
echo "Test 1: Displaying help message"
./sf-export -h
echo ""

# Test 2: Export a single file
echo "Test 2: Exporting a single file"
./sf-export /test_destination/sample.md ./exported_files/
echo ""

# Test 3: Export multiple files
echo "Test 3: Exporting multiple files"
./sf-export /test_destination/sample.md /test_destination/sample.html ./exported_files/
echo ""

# Test 4: Export with recursive option
echo "Test 4: Exporting directory recursively"
./sf-export -R /test_doc_dir/ ./exported_files/
echo ""

# Test 5: Export with verbose output
echo "Test 5: Exporting with verbose output"
./sf-export -v /test_destination/sample.md ./exported_files/
echo ""

# Test 6: Export with specific drive
echo "Test 6: Exporting with specific drive"
./sf-export -b /dev/sdb1 /test_destination/sample.md ./exported_files/
echo ""

# Clean up
rm -rf ./exported_files

echo "===== sf-export testing completed ====="

# Change back to the test_scripts directory
cd test_scripts