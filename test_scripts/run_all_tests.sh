#!/bin/bash

# Master test script to run all sf- utility tests

echo "========================================="
echo "Running all sf- utility tests"
echo "========================================="
echo ""

# Make sure all test scripts are executable
chmod +x *.sh

# Run each test script
echo "Running sf-tree tests..."
./test_sf_tree.sh
echo ""
echo "-----------------------------------------"
echo ""

echo "Running sf-copy tests..."
./test_sf_copy.sh
echo ""
echo "-----------------------------------------"
echo ""

echo "Running sf-ls tests..."
./test_sf_ls.sh
echo ""
echo "-----------------------------------------"
echo ""

echo "Running sf-export tests..."
./test_sf_export.sh
echo ""
echo "-----------------------------------------"
echo ""

echo "Running sf-rsync tests..."
./test_sf_rsync.sh
echo ""
echo "-----------------------------------------"
echo ""

echo "========================================="
echo "All tests completed"
echo "========================================="
