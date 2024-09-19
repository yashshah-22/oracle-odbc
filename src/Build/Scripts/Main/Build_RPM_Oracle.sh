#!/bin/bash

if [ $# -ne 4 ]
then
    echo "Usage:"
    echo "    ./Build_RPM_Oracle.sh <Oracle_tarball_path> <Driver_ID_file_path> <Version_number> <Release_number>"
    echo ""
    echo "<Oracle_tarball_path>      : The path to the Simba branded Oracle driver tarball."
    echo "<Driver_ID_file_path>     : Customer driver ID file."
    echo "<Version_number>          : The driver's version number."
    echo "<Release_number>          : The driver's release number."
    exit 1
fi

perl ../Oracle/CreateRPM.pl "$1" "$2" "$3" "$4"
