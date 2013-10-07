#!/bin/bash

if [ $# -ne 4 ]
then
    echo "Usage:"
    echo "    ./Build_RPM_Cloudera.sh <Impala_tarball_path> <Driver_ID_file_path> <Version_number> <Release_number>"
    echo ""
    echo "<Hardy_tarball_path>      : The path to the Simba branded Impala driver tarball."
    echo "<Driver_ID_file_path>     : Customer driver ID file."
    echo "<Version_number>          : The driver's version number."
    echo "<Release_number>          : The driver's release number."
    exit 1
fi

perl ../Cloudera/CreateRPM.pl "$1" "$2" "$3" "$4"
