#!/usr/bin/perl

###########################################################################################################
# Script: Delete.pl
# Delete subroutines
#
# Author: Andrew Peddie
#
# Copyright (C) 1996-2007 Simba Technologies Incorporated
#
# History:
# DATE          Author      Comment
# 2004/02/26    AP          Created.
# 2004/04/29    ST/AP       Add directories to DoDeleteAllExcept.
# 2006/07/21    BT          Changes for Radicle
# 2007/08/01    AC          Changes for Radicle SimbaLib Productization
#
###########################################################################################################

use Cwd;
use Cwd 'abs_path';
use File::Spec;
use File::Find;

# Fixup order of log output, for sub-calls
$| = 1;

sub DoDeleteAllExcept
{
    ## arg 0: path
    ## arg 1: file list
    ## arg 2: dir list

    LogBeginScript("DoDeleteAllExcept", @_);

    my $res = 0;
    my $allRes = 0;

    # make sure we got 2 or 3 arguments
    if ((scalar(@_) != 2) && (scalar(@_) != 3))
    {
        $allRes = 1;
        LogEndScript("DoDeleteAllExcept", $allRes);
        return $allRes;
    }

    # get the exception arrays from the arguments
    my $path = $_[0];
    my $exceptionFilesArray = $_[1];
    my $exceptionDirectoriesArray = ();

    if (scalar(@_) == 2)
      {
        $exceptionDirectoriesArray = ();
      }

    if (scalar(@_) == 3)
      {
        $exceptionDirectoriesArray = $_[2];
      }

    LogWriteArgument("Path", $path);
    LogWriteArgument("Exception Files", join(", ", @$exceptionFilesArray));
    LogWriteArgument("Exception Directories", join(", ", @$exceptionDirectoriesArray));
    #LogWriteArgument("Exception Files#", scalar(@$exceptionFilesArray));

    # convert array to hash for fast lookup
    my %exceptionFilesHash = ();
    foreach $exception (@$exceptionFilesArray)
        {
        $exceptionFilesHash{ $exception } = '1';
        }

    #print %exceptionFilesHash, "\n";

    # convert array to hash for fast lookup
    my %exceptionDirectoriesHash = ();
    foreach $exception (@$exceptionDirectoriesArray)
        {
        $exceptionDirectoriesHash{ $exception } = '1';
        }

    #print %exceptionDirectoriesHash, "\n";

    $res = RecurseDirectoryAndFiles($path, "", \%exceptionFilesHash, \%exceptionDirectoriesHash);
    $allRes = $allRes + $res;

    LogEndScript("DoDeleteAllExcept", $allRes);
    return $allRes;
}

sub RecurseDirectoryAndFiles
{
    my $res = 0;
    my $allRes = 0;
    my $dir = 0;

    if (scalar(@_) != 4)
        {
        $allRes = 1;
        return $allRes;
        }

    my $path = $_[0];
    my $name = $_[1];
    my $exceptionFilesHash = $_[2];
    my $exceptionDirectoriesHash = $_[3];

    if (-e $path)
        {
        #path exists
        if (-d $path)
            {
            # path is a directory
            #print "Directory: ", $path, "\n";

            my @dirs = File::Spec->splitdir( $path );
            my $dirname = $dirs[-1];

            if (exists($$exceptionDirectoriesHash{$dirname}))
                {
                # This is a directory we don't want to delete
                LogWrite("Not removing directory $path");
                }
            else
                {
            # Get list of the files and directories contained in the directory $path
            opendir ($dir, $path);
            my @contents = readdir($dir);
            # push @recurse, readdir($dir);
            closedir ($dir);

            # for each file and directory in #path
            my $relPath = "";
            foreach $relPath (@contents)
                {
                ###################################################################
                # CAUTION
                ###################################################################
                # Do not remove the check for '..' here or you could wipe out your
                # hard drive.  Parent directory is included in readdir, and 
                # could lead to the recursion deleting all files and directories
                ###################################################################
                if (($relPath ne ".") && ($relPath ne ".."))
                    {
                    my $absPath = File::Spec->rel2abs($relPath, $path);

                    # recurse to sub-directories and files, items not on the exception list will be deleted
                    $res = RecurseDirectoryAndFiles($absPath, $relPath, $exceptionFilesHash, $exceptionDirectoriesHash);
                    $allRes = $allRes + $res;
                    }
                }

            # now check if the $path directory is empty after deletions (contains only . and ..)
            opendir ($dir, $path);
            @contents = readdir($dir);
            closedir ($dir);

            my $size = scalar(@contents);
            #print $path, " size = ", $size, "\n";
            if ($size <= 2)
                {
                #empty directory - remove

                $res = rmdir $path;
                #rmdir returns code 1 = success, so reverse it for our normal use
                $res = 1-$res;
                $allRes = $allRes + $res;

                LogWrite("Removing directory $path result = $res");
                }
            else
                {
                LogWrite("Not removing directory $path");
                }

            }

            }
        else
            {
            # path is a file
            #print "File: ", $name, "\n";
            #print %$exceptionFilesHash, "\n";

            if (exists($$exceptionFilesHash{$name}))
                {
                # This is a file we don't want to delete
                LogWrite("Not removing file $path");
                }
            else
                {
                # Delete this file

                $res = unlink $path;
                #unlink returns code 1 = success, so reverse it for our normal use
                $res = 1-$res; 
                $allRes = $allRes + $res;

                LogWrite("Removing file $path result = $res");
                }
            }
        }
    return $allRes;
}

sub DoDeleteByRegex
{
  ## Note that this function uses the fully qualified path to evaluate the regex
  ## arg 0: root
  ## arg 1: include dir regex
  ## arg 2: exclude dir regex
  ## arg 3: include file regex
  ## arg 4: exclude file regex

  my $root = $_[0];

  my $RegexIncludeDir = $_[1];
  my $RegexExcludeDir = $_[2];
  my $RegexIncludeFile = $_[3];
  my $RegexExcludeFile = $_[4];

  LogBeginScript("DoDeleteByRegex", @_);

  opendir(DIR, $root);
  my @dir = readdir(DIR);
  closedir(DIR);

  my $res = 0;

  foreach $file (@dir)
  {
    if($file eq '.' || $file eq '..')
    {
      next;
    }

    ## fully-qualified path and filename
    my $fqfile = "$root/$file";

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
        DoDeleteByRegex($fqfile, $RegexIncludeDir, $RegexExcludeDir, $RegexIncludeFile, $RegexExcludeFile);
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

        ### delete file
        $res = unlink($fqfile);
        if($res != 1)
        {
          LogEndScript("DoDeleteByRegex", $res);
          return -1;
        }
      }
    }
  }

  ## clean-up empty folders
  finddepth(sub{rmdir},$root); 


  LogEndScript("DoDeleteByRegex", 0);
  return 0;

}

sub DoDeleteFile
{
  ## arg 0: file

  LogBeginScript("DoDeleteFile", @_);

  unlink($_[0]);

  LogEndScript("DoDeleteFile", 0);

  return 0;
}

sub DoDeleteFolder
{
  ## arg 0: folder

  LogBeginScript("DoDeleteFolder", @_);

  $folder = $_[0];

  my $res = "";

  if($Platform eq $Platform_Windows)
  {
    my $winfolder = $folder;
    $winfolder =~ s/\//\\/g;
    $res = AuditExec("rd", "/s", "/q", $winfolder);
  }
  else
  {
    $res = AuditExec("rm", "-rf", $folder);
  }

  LogEndScript("DoDeleteFolder", $res);
  return $res;

}


1;

