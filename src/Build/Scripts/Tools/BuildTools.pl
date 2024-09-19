#!/usr/bin/perl
###########################################################################################################
# Script: BuildTools.pl
# This script implements build tools 
#
# Author: Vladimir Samokhin
#
# Copyright (C) 1996-2009 Simba Technologies Incorporated
#
# History:
# DATE          Author      Comment
# 2004/02/09    VS          Added "the meat" to the functions
# 2009/09/03	SL          Updates for SQLEngineSDK 8.0
# 2010/04/21    JD          Add GetUnixNameIfNeeded() to return the name of a file/directory with
#                           with the correct directory separator.
# 2010/08/25    VD          Adapted for customer drivers
# 
###########################################################################################################

# Fixup order of log output, for sub-calls
$| = 1;

if($Platform eq $Platform_Windows)
{
  require("$BuildScriptsRoot/Tools/Windows/BuildTools_Windows.pl");
}
else
{
  require("$BuildScriptsRoot/Tools/Linux/BuildTools_Linux.pl");
}

sub GetUnixNameIfNeeded
{
    if ($Platform eq $Platform_Windows)
    {
        return $_[0];
    }
    else
    {
        my $result = $_[0];
        $result =~ s/\\/\//g; # replace globally "\" with "/"
        return $result;
    }
}

require("$BuildScriptsRoot/Tools/MD5Sum.pl");

sub CopyTree 
{
  require("$BuildScriptsRoot/Tools/Copy.pl");
  return DoCopyTree(@_);
}

sub RenameFolder
{
  require("$BuildScriptsRoot/Tools/RenameFolder.pl");
  return DoRenameFolder(@_);
}

sub SetVersions
{
  require("$BuildScriptsRoot/Tools/SetVersions.pl");
  DoSetVersions();
}

sub CompileJDBC
{
  require("$BuildScriptsRoot/Tools/CompileJDBC.pl");
  return DoCompileJDBC(@_);
}

sub CreateRequiredDirectories
{
  require("$BuildScriptsRoot/Tools/EnsureDirectoryExists.pl");
  return DoCreateRequiredDirectories(@_);
}

sub SetFilesWritable
{
  require("$BuildScriptsRoot/Tools/SetFilesWritable.pl");
  return DoSetFilesWritable(@_);
} 

sub Cleanup
{
  require("$BuildScriptsRoot/Tools/Cleanup.pl");
  return DoCleanup(@_);
}

sub ExtractArchiveFiles
{
  require("$BuildScriptsRoot/Tools/ExtractArchiveFiles.pl");
  return DoExtractArchiveFiles(@_);
}

sub CopyFile
{
  require("$BuildScriptsRoot/Tools/Copy.pl");
  return DoCopyFile(@_);
}

sub TidyUpSpecialization()
{
  require("$BuildScriptsRoot/Tools/TidyUp_$Specialization.pl");
  return DoTidyUpSpecialization(@_);
}

sub RemoveSimbaLibFiles
{
  require("$BuildScriptsRoot/Tools/RemoveSimbaLibFiles.pl");
  return DoRemoveSimbaLibFiles(@_);
}

sub RemoveSimbaEngineFiles
{
  require("$BuildScriptsRoot/Tools/RemoveSimbaEngineFiles.pl");
  return DoRemoveSimbaEngineFiles(@_);
}

sub TidyUpPlatform
{
  require("$BuildScriptsRoot/Tools/TidyUp_$Platform.pl");
  return DoTidyUpPlatform();
}

sub DeleteAllExcept
{
  require("$BuildScriptsRoot/Tools/Delete.pl");
  return DoDeleteAllExcept(@_);
}

sub DeleteByRegex
{
  require("$BuildScriptsRoot/Tools/Delete.pl");
  return DoDeleteByRegex(@_);
}

sub CopyByRegex
{
  require("$BuildScriptsRoot/Tools/Copy.pl");
  return DoCopyByRegex(@_);
}

sub Replace
{
  require("$BuildScriptsRoot/Tools/Replace.pl");
  return DoReplace(@_);
}

sub EnsureDirectoryExists
{
  require("$BuildScriptsRoot/Tools/EnsureDirectoryExists.pl");
  return DoEnsureDirectoryExists(@_);
}

sub AuditExec
{
  require("$BuildScriptsRoot/Tools/AuditExec.pl");
  return AuditExec(@_);
}

sub SetLicenseFiles
{
  require("$BuildScriptsRoot/Tools/SetLicenseFiles.pl");
  return DoSetLicenseFiles(@_);
}

sub SetSetupFiles
{
  require("$BuildScriptsRoot/Tools/SetSetupFiles.pl");
  return DoSetSetupFiles(@_);
}

sub DeleteFile
{
  require("$BuildScriptsRoot/Tools/Delete.pl");
  return DoDeleteFile(@_);
}

sub DeleteFolder
{
  require("$BuildScriptsRoot/Tools/Delete.pl");
  return DoDeleteFolder(@_);
}

sub TidyUpBitness
{
  my $bitness = $BuildSettings{'Bits'};
  require("$BuildScriptsRoot/Tools/TidyUp_" . $bitness . "bit.pl");
  return DoTidyUpBitness(@_);
}

sub RemoveDirContents
{
  require("$BuildScriptsRoot/Tools/RemoveDirContents.pl");
  return RemoveDirContents(@_);
}

sub CopyDocumentation
{
  require("$BuildScriptsRoot/Tools/CopyDocumentation.pl");
  return DoCopyDocumentation(@_);
}

sub UpdateVersion
{
  require("$BuildScriptsRoot/Tools/UpdateVersion.pl");
  return DoUpdateVersion();
}
1;

