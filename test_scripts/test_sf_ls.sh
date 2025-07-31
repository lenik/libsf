#!/bin/bash

# Test script for sf-ls utility

# Change to the parent directory where the utilities are located
cd ..

echo "===== Testing sf-ls utility ====="

# Test 1: Help message
echo "Test 1: Displaying help message"
./sf-ls -h
echo ""

# Test 2: List files in root directory
echo "Test 2: Listing files in root directory"
./sf-ls /
echo ""

# Test 3: List files with hidden files
echo "Test 3: Listing files including hidden files"
./sf-ls -a /
echo ""

# Test 4: List files in long format
echo "Test 4: Listing files in long format"
./sf-ls -l /
echo ""

# Test 5: List specific file
echo "Test 5: Listing specific file"
./sf-ls /test_destination/sample.md
echo ""

# Test 6: List with specific drive
echo "Test 6: Listing with specific drive"
./sf-ls -b /dev/sdb1 /
echo ""

echo "===== sf-ls testing completed ====="

# Change back to the test_scripts directory
cd test_scripts