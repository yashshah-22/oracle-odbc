#!/bin/bash
echo "In Shell Script -- Start Build"
perl ./Build.pl OracleODBC Driver OracleODBC_0.0.0.0001 Compiler=gcc RTU
echo "In Shell Script -- Finish Build"
