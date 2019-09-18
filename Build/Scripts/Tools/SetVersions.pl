#!/usr/bin/perl

###########################################################################################################
# Script: SetVersions.pl
# This script sets the client, server and Radicle version 
#
# Copyright (C) 1996-2009 Simba Technologies Incorporated
#
# History:
# DATE          Author        Comment
# 2009/09/03	SL			  Initial creation based on SetVersions.pl (2006/07/21)
#
###########################################################################################################

#use current directory functions
use Cwd;
use Cwd 'abs_path';

# Fixup order of log output, for sub-calls
$| = 1;

sub DoSetVersions
{
  LogBeginScript("DoSetVersions", join(" ", @_));

  my $VersionDir;
  my $VersionFile;
  
  #########################################################
  ##
  ## Set Version
  ##
  #########################################################

  if ($Platform eq $Platform_Windows)
  {
    $VersionDir = "$WorkingRoot";
    $VersionFile = "$VersionDir\\Version.h";
  }
  else 
  {
    $VersionDir = "$WorkingRoot";
    $VersionFile = "$VersionDir/Version.h";
  }

  EnsureDirectoryExists($VersionDir);

  $res = open(VERSION_FILE, ">$VersionFile");

  if ($res == 0) {

    LogWriteError("Could not open file $versionFile\n");
    LogEndScript("SetServerVersion", 1);
    return 1;

  }
  else
  {
    # set res back to 0, no error
    $res = 0;
  }

  print VERSION_FILE "/";
  print VERSION_FILE "*" x 78;
  print VERSION_FILE "\n    Version.h - Simba version info\n";
  print VERSION_FILE "    Copyright: Copyright (c) 2009 Simba Technologies Incorporated\n";
  print VERSION_FILE "*" x 78;
  print VERSION_FILE "/\n";
    
  print VERSION_FILE "#define VERSION_MAJOR       $VersionMajor\n"; 
  print VERSION_FILE "#define VERSION_MINOR       $VersionMinor\n"; 
  print VERSION_FILE "#define VERSION_REVISION    $VersionRevision\n"; 
  print VERSION_FILE "#define VERSION_HOTFIX      $VersionHotFix\n"; 
  print VERSION_FILE "#define VERSION_STRING      $VersionString\n"; 
  print VERSION_FILE "#define VERSION_DATETIME    $BuildDateTime\n"; 

  $res = close(VERSION_FILE);
  if ($res == 0) {
    LogWriteError("Could not close file $versionFile\n");
    LogEndScript("SetServerVersion", $res);
    return 1;
  }
  else
  {
    # set res back to 0, no error
    $res = 0;
  }

  #########################################################
  ##
  ## Set Version
  ##
  #########################################################

  if ($Platform eq $Platform_Windows)
  {
    $VersionDir = "$WorkingRoot";
    $VersionFile = "$VersionDir\\ProductVersion.h";
  }
  else 
  {
    $VersionDir = "$WorkingRoot";
    $VersionFile = "$VersionDir/ProductVersion.h";
  }

  EnsureDirectoryExists($VersionDir);

  $res = open(VERSION_FILE, ">$VersionFile");

  if ($res == 0) {

    LogWriteError("Could not open file $versionFile\n");
    LogEndScript("SetServerVersion", 1);
    return 1;

  }
  else
  {
    # set res back to 0, no error
    $res = 0;
  }

  print VERSION_FILE "/";
  print VERSION_FILE "*" x 78;
  print VERSION_FILE "\n    Version.h - Simba version info\n";
  print VERSION_FILE "    Copyright: Copyright (c) 2009 Simba Technologies Incorporated\n";
  print VERSION_FILE "*" x 78;
  print VERSION_FILE "/\n";
    
  print VERSION_FILE "#define VER_FILEVERSION       $VersionMajor,$VersionMinor,$VersionRevision,$VersionHotFix\n"; 
  print VERSION_FILE "#define VER_FILEVERSION_STR   \"$VersionMajor.$VersionMinor.$VersionRevision.$VersionHotFix\\0\"\n"; 

  $res = close(VERSION_FILE);
  if ($res == 0) {
    LogWriteError("Could not close file $versionFile\n");
    LogEndScript("SetServerVersion", $res);
    return 1;
  }
  else
  {
    # set res back to 0, no error
    $res = 0;
  }


  LogEndScript("DoSetVersions", $res);
  return 0; #success

}
