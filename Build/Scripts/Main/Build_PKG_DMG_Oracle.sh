#!/bin/bash

if [ $# -ne 3 ]
then
    echo "Usage:"
    echo "    ./Build_PKG_DMG_Oracle.sh <Oracle_tarball_path> <Driver_ID_file_path> <Version_number>"
    echo ""
    echo "<Oracle_tarball_path>      : The path to the Simba branded Oracle driver tarball."
    echo "<Driver_ID_file_path>      : Customer driver ID file."
    echo "<Version_number>           : The driver's version number."
    exit 1
fi

perl ../Oracle/CreatePKG_DMG.pl "$1" "$2" "$3"