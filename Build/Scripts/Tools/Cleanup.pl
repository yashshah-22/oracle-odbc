#!/usr/local/bin/perl

################################################################
# Script: Cleanup.pl
# Description:
#   Directory and file clean up related functions
#
# Written By: Siuwing Tam
#
# Copyright (C) 1996-2004 Simba Technologies Incorporated
#
# History:
# DATE          Author      Comment
# 2004/02/09    ST          Initial creation.
# 2004/02/13    ST          Convert to tab-less and also
#                           non-package calls.
# 2004/02/19    VS          Fixed typos, added another case to removeDirContents
# 2006/07/24    BT          Changes for Radicle
# 2009/09/10	SL			Changes for SimbaEngineSDK 8.0
#
################################################################

#use current directory functions
use Cwd;
use Cwd 'abs_path';

# Fixup order of log output, for sub-calls
$| = 1;

# Deletes the contents of the WorkingRoot directory
# Deletes the contents of the StagingRoot directory
# IT DOES NOT CLEAN THE PRODUCT DIRECTORY

sub DoCleanup
{
    my $result = 0;

    LogBeginScript("DoCleanup");

    # empty out the WorkingRoot directory
    $result = RemoveDirContents($WorkingRoot);
    if ($result < 0)
    {
        LogWriteError("Call to RemoveDirContents failed for WorkingRoot.");
        LogEndScript("DoCleanup", $result);
        return $result;
    }
    
    $result = DeleteFolder($WorkingRoot);
    if ($result < 0)
    {
		LogWriteError("Call to DeleteFolder failed for WorkingRoot.");
		LogEndScript("DoCleanup", $result);
		return $result;
    }

    # empty out the StagingRoot directory
    $result = RemoveDirContents($StagingRoot);
    if ($result < 0)
    {
        LogWriteError("Call to RemoveDirContents failed for StagingRoot.");
        LogEndScript("DoCleanup", $result);
        return $result;
    }
    
    $result = DeleteFolder($StagingRoot);
    if ($result < 0)
    {
		LogWriteError("Call to DeleteFolder failed for StagingRoot.");
		LogEndScript("DoCleanup", $result);
		return $result;
    }

    LogEndScript("DoCleanup", $result);
    return $result;

} # DoCleanup


