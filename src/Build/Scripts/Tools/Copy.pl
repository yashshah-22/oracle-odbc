#!/usr/bin/perl

#####################################################################
# Script: Copy.pl
# Description:
#    Copy files and directory trees
#
# Written By: Brett Taylor
# Adapted From: CopyFile.pl and CopyTree.pl
#
# Copyright (C) 1996-2009 Simba Technologies Incorporated
#
# History:
# DATE          Author        Comment
# 2006/07/21    BT            Initial creation based on existing scripts for Radicle
# 2007/08/09    HT            Modified DoCopyTree for Unix
# 2007/08/13    HT			  Modified DoCopyFile for Unix
# 2008/07/07    SL			  Modified for AIX
# 2008/08/15    SL            Modified for HPUX
# 2009/09/03	SL			  Updates for SQLEngineSDK 8.0
# 2010/04/25    JD            Fixed Unix copying when there are spaces in the path.
#
#####################################################################

#use current directory functions
use Cwd;
use Cwd 'abs_path';

# Fixup order of log output, for sub-calls
$| = 1;

sub DoCopyFile
{
    my $result = 1;

    LogBeginScript("DoCopyFile");

    # assign arguments
    $SourceFile = $_[0];
    $Destination = $_[1];

    # log arguments
    LogWriteArgument("SourceFile", $SourceFile);
    LogWriteArgument("Destination", $Destination);

    # check validity of SourceFile
    if ($SourceFile eq "")
    {
        LogWriteError("SourceFile parameter is empty.");
        $result = 1;
    }

    # check validity of Destination
    if ($Destination eq "")
    {
        LogWriteError("Destination parameter is empty.");
        $result = 1;
    }
    # return if there is an error, any negative value
    if ($result < 0)
    {
        LogEndScript("DoCopyFile", $result);
        return $result;
    }



    #######################################################
    # if ($Platform ...  should only happen in tool scripts
    # not in Build, BuildTools, or Specialization scripts.
    # Upperlevel scripts should 'require' different scripts
    # based on build flavour
    #######################################################
    # do a recursive directory listing based on platform

    if ($Platform eq $Platform_Windows)
    {
        $result = 
            AuditExec("copy", "/Y", "\""."$SourceFile"."\"", "\""."$Destination"."\"");
        if ($result != 0)
        {
            LogWriteError("Copy command failed.");
            LogEndScript("DoCopyFile", 1);
            return 1; # we should return an error and not exit.
        }
    }
    elsif ($Platform eq $Platform_Darwin)
    {
        $result = 
            AuditExec("cp", "-f", "-R", $SourceFile, $Destination);
    }
    else
    {
        $result = 
            AuditExec("cp", "-f", "-d", $SourceFile, $Destination);
    }

    LogEndScript("DoCopyFile", $result);
    return $result;

} # DoCopyFile



# Pass in: source_dir, dest_dir, relative_path_of_both_dirs(optional)
# Do not put in any directory delimiters at the end of the dirs passed in.
# Examples:
#   Windows: DoCopyTree("sourcedir\\bin", "destdir\\bin", "");
#   UNIX: DoCopyTree("sourcedir/bin", "destdir/bin", "");
sub DoCopyTree
{

	my $result = 0;

	LogBeginScript("DoCopyTree");

	# assign arguments
    $SourceRoot = $_[0];
    $DestinationRoot = $_[1];
    if (!defined ($_[2]))
    {
        $RelativePath = "";
    }
    else
    { 
      if($Platform eq $Platform_Windows) 
      {
        $RelativePath = "\\" . "$_[2]";
      } 
      else
      {
        $RelativePath = "/" . "$_[2]";
      }
    }


	# log arguments
	LogWriteArgument("SourceRoot", $SourceRoot);
	LogWriteArgument("DestinationRoot", $DestinationRoot);
	LogWriteArgument("RelativePath(we add \"\\\\\" in front)", $RelativePath);

	# check variables we will use

	# check validity of SourceRoot
	if ($SourceRoot eq "")
	{
		LogWriteError("SourceRoot parameter is empty.");
		$result = 1;
	}

	# check validity of DestinationRoot
	if ($DestinationRoot eq "")
	{
		LogWriteError("DestinationRoot parameter is empty.");
		$result = 1;
	}

	# return if there is an error, any negative value
	if ($result < 0)
	{
		LogEndScript("DoCopyTree", $result);
		return $result;
	}


    # set up for the command
    if ($Platform eq $Platform_Windows) 
    {
      $command = "xcopy";
      @arguments = ("$SourceRoot"."$RelativePath", "$DestinationRoot"."$RelativePath", "/E", "/Y");
    }
    else
    {
      $command = "cp";
      # In UNIX, our destination is specified as a parent directory  (By Brett)
      # Modified to copy contents under $Source\$RelativePath to the destination folder
                   
      if ( ($Platform eq $Platform_Solaris) and ($OSVersion ne "9") )
      {       
        @arguments = ("-rH", "$SourceRoot"."$RelativePath"."/.", "$DestinationRoot"."$RelativePath");
      }
      elsif ($Platform eq $Platform_AIX)
      {        
        @arguments = ("-rh", "$SourceRoot"."$RelativePath"."/.", "$DestinationRoot"."$RelativePath");
      }
      elsif ($Platform eq $Platform_Darwin)
      {
        @arguments = ("-RH", "$SourceRoot"."$RelativePath"."/.", "$DestinationRoot"."$RelativePath");
      }
      else
      {
        # Linux and HP-UX cases
        # SPARC9 is the only platform that doesn't preserve symbolic links
        @arguments = ("-r", "$SourceRoot"."$RelativePath"."/.", "$DestinationRoot"."$RelativePath");
      }
    }

    # Try and open both source and dest dir's
    my $res;

    # EnsureDirectoryExists creates a dir if it does not exist,
    # hence the result is not useful but left in as a reminder. 
    $res = EnsureDirectoryExists("$DestinationRoot"."$RelativePath"); 
    $res = EnsureDirectoryExists("$SourceRoot"."$RelativePath"); 


    $result = AuditExec($command, @arguments);
    if ($result != 0)
    {
        LogWriteError("copy command failed.");
        LogEndScript("DoCopyTree", 1);
        return 1;
    }

	LogEndScript("DoCopyTree", $result);
	return $result;

} # DoCopyTree


sub DoCopyByRegex
{
  ## arg 0: source root
  ## arg 1: destination root
  ## arg 2: IncludeDir
  ## arg 3: ExcludeDir
  ## arg 4: IncludeFile
  ## arg 5: ExcludeFile

  LogBeginScript("DoCopyByRegex", @_);
  
  my $CopySourceRoot = $_[0];
  my $CopyDestRoot = $_[1];

  my $RegexIncludeDir = $_[2];
  my $RegexExcludeDir = $_[3];
  my $RegexIncludeFile = $_[4];
  my $RegexExcludeFile = $_[5];

  opendir(DIR, $CopySourceRoot);
  my @dir = readdir(DIR);
  closedir(DIR);

  foreach $file (@dir)
  {
    if($file eq '.' || $file eq '..')
    {
      next;
    }

    ## fully-qualified path and filename
    my $fqfile = "$CopySourceRoot/$file";

    if(-d $fqfile)
    {
      ### directory entry is a directory
      if($RegexIncludeDir eq "" || $fqfile =~ /$RegexIncludeDir/)
      {
        if($RegexExcludeDir ne "" && $fqfile =~ /$RegexExcludeDir/)
        {
          ### if it matches the exclusion, skip it
          next;
        }

        ### recurse
        EnsureDirectoryExists($CopyDestRoot.$_Slash.$file); 
        DoCopyByRegex($fqfile, "$CopyDestRoot/$file", $RegexIncludeDir, $RegexExcludeDir, $RegexIncludeFile, $RegexExcludeFile);
      }

    }
    elsif(-f $fqfile)
    {
      ### directory entry is a file
      if($RegexIncludeFile eq "" || $fqfile =~ /$RegexIncludeFile/)
      {
        if($RegexExcludeFile ne "" && $fqfile =~ /$RegexExcludeFile/)
        {
          ### if it matches the exclusion, skip it
          next;
        }

        ### copy file
        $res = DoCopyFile($fqfile, "$CopyDestRoot/$file");
        if($res != 0)
        {
          LogEndScript("DoCopyByRegex", $res);
          return $res;
        }

      }
    }
  }

  LogEndScript("DoCopyByRegex", 0);

  return 0;

} # DoCopyByRegex



1;
