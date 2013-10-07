#!/bin/bash
echo "In Shell Script -- Start Build"
perl ./Build.pl OracleODBC Driver OracleODBC_1.0.6.1006 Compiler=gcc Release
exit $?
