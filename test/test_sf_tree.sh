#!/bin/bash

# Test script for sf-tree utility

# Change to the parent directory where the utilities are located
cd ..

echo "===== Testing sf-tree utility ====="

# Test 1: Help message
echo "Test 1: Displaying help message"
./sf-tree -h
echo ""

# Test 2: List available drives
echo "Test 2: Listing available drives"
./sf-tree -l
echo ""

# Test 3: Show tree of root directory (using default drive)
echo "Test 3: Showing tree of root directory"
./sf-tree /
echo ""

# Test 4: Show tree with hidden files
echo "Test 4: Showing tree with hidden files"
./sf-tree -a /
echo ""

# Test 5: Show tree with limited depth
echo "Test 5: Showing tree with limited depth"
./sf-tree -d 1 /
echo ""

# Test 6: Show tree with specific drive (if available)
echo "Test 6: Showing tree with specific drive"
./sf-tree -b /dev/sdb1 /
echo ""

echo "===== sf-tree testing completed ====="

# Change back to the test_scripts directory
cd test_scripts