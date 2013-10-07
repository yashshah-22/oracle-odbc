#!/bin/bash

if [ $# -ne 3 ]
then
    echo "Usage:"
    echo "    ./Build_PKG_DMG_Cloudera.sh <Impala_tarball_path> <Driver_ID_file_path> <Version_number>"
    echo ""
    echo "<Impala_tarball_path>      : The path to the Simba branded Impala driver tarball."
    echo "<Driver_ID_file_path>      : Customer driver ID file."
    echo "<Version_number>           : The driver's version number."
    exit 1
fi

perl ../Cloudera/CreatePKG_DMG.pl "$1" "$2" "$3"