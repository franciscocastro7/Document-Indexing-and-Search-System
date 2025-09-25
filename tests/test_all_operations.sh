#!/bin/bash

./bin/dclient -a "Romeo and Juliet" "William Shakespeare" 1997 ../dataset/1112.txt
./bin/dclient -c 1
./bin/dclient -l 1 Romeo
./bin/dclient -s Romeo 2
./bin/dclient -d 1
./bin/dclient -c 1  # deve falhar
./bin/dclient -f
