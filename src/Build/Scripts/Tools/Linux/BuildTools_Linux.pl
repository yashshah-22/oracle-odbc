#!/usr/bin/perl

#####################################################################
# Script: BuildTools_Unix.pl
# Description:
#   Wrapper functions to create layer in case we want to
#   change the underlying calls.
#
# Written By: Vladimir Samokhin
#
# Copyright (C) 1996-2004 Simba Technologies Incorporated
#
# History:
# DATE        Author    Comment
# 2004/02/16  VS        Initial creation.
# 2004/10/01  CS        Added functionalities for Binary, Eval kits
# 2006/07/24  BT        Changes for Radicle
#
#####################################################################

#use current directory functions
use Cwd;
use Cwd 'abs_path';

# Fixup order of log output, for sub-calls
$| = 1;

sub CreateInstaller
{
  require("$BuildScriptsRoot/Tools/Unix/CreateUnixInstallerTarball.pl");
  return DoCreateInstaller(@_);
}

sub CompileMakefile
{
  require("$BuildScriptsRoot/Tools/Unix/CompileUnix.pl");
  return DoCompileMakefile(@_);
}

sub CompileSimbaODBC
{
  require("$BuildScriptsRoot/Tools/Unix/CompileSimbaODBC.pl");
  return DoCompileSimbaODBC(@_);
}

sub CompileSimbaEngine
{
  require("$BuildScriptsRoot/Tools/Unix/CompileSimbaEngine.pl");
  return DoCompileSimbaEngine(@_);
}

sub CompileSimbaClientServer
{
  require("$BuildScriptsRoot/Tools/Unix/CompileSimbaClientServer.pl");
  return DoCompileSimbaClientServer(@_);
}

sub CompileSampleDSIIs
{
  require("$BuildScriptsRoot/Tools/Unix/CompileSampleDSIIs.pl");
  return DoCompileSampleDSIIs(@_);
}

sub CompileHardyDriver
{
    require("$BuildScriptsRoot/Tools/Unix/CompileHardyDriver.pl");
    return DoCompileHardyDriver(@_);
} # CompileHardyDriver


sub CompileSimbaJDBCClient
{
  require("$BuildScriptsRoot/Tools/Unix/CompileSimbaJDBCClient.pl");
  return DoCompileSimbaJDBCClient(@_);
}

sub GenerateDoxygenAPIRef
{
  require("$BuildScriptsRoot/Tools/Unix/GenerateDoxygenAPIRef.pl");
  return DoGenerateDoxygenAPIRef(@_);
}

sub CreateProductStructure
{
  require("$BuildScriptsRoot/Tools/Unix/CreateProductStructure.pl");
  return DoCreateProductStructure(@_);
}

sub TidyUpPlatform
{
  require("$BuildScriptsRoot/Tools/TidyUp_$Platform.pl");
  return DoTidyUpPlatform(@_);
}

1;
