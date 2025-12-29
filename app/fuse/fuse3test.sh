#!/bin/bash

echo Test fuse mount
./sf-fuse3 -o debug -f mount/ &

sleep 1

echo Test file list
ls -al mount/

echo Test touch file
touch mount/touch

echo Test create file
echo Hello >mount/hello

echo Test append file
echo world >> mount/hello

echo Test copy file
cp mount/hello mount/world

echo Test done
umount mount/

