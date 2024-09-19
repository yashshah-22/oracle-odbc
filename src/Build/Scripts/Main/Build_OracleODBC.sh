#!/bin/bash
echo "In Shell Script -- Start Build"
perl ./Build.pl OracleODBC Driver OracleODBC_0.0.1.0001 Compiler=gcc Release
exit $?
