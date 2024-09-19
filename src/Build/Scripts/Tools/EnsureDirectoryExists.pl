###########################################################################################################
# Script: EnsureDirectoryExists.pl
# This script creates the directories needed for the build 
#
# Author: Vladimir Samokhin
#
# Copyright (C) 1996-2010 Simba Technologies Incorporated
#
# History:
# DATE          Author      Comment
# 2004/02/04    VS          Initial creation.
# 2004/02/13    VS          Overhaul to get rid of packages
# 2006/07/21    BT          Changes for Radicle
# 2008/07/07	SL	    Changes for AIX
# 2008/08/15    SL          Changes for HPUX
# 2009/09/03	SL	    Updates for SimbaEngineSDK 8.0
# 2010/03/25	MB	    Updates for 8.0.0.3 (addition of DSIIToODBC sample)
# 2010/04/22	JD	    Fix creation of the dummy file License.rtf file to work on *NIX platforms.
# 
###########################################################################################################

#!/usr/bin/perl
# Fixup order of log output, for sub-calls

$| = 1;

sub DoEnsureDirectoryExists
{
    ($ListExtractDir)=@_;
    $ListExtractDir=~ s/^.://;
    @word = split(/\\|\//, $ListExtractDir);
    $ListExtractDirTmp=$word[0];
    foreach $i (1 .. ($#word))
        {
        if ( ($^O) eq ("MSWin32"))
            { 
            $ListExtractDirTmp = $ListExtractDirTmp."\\".$word[$i];
                        }
        else
            {
            $ListExtractDirTmp = $ListExtractDirTmp."\/".$word[$i];                              
            }
        opendir(DstDir, $ListExtractDirTmp) || mkdir($ListExtractDirTmp,111111111111111) || 
            print "Can not Open/Create Directory $ListExtractDirTmp \n";
        closedir(DstDir);           
        }
    # Add error check if problems occur
    return 0;
}



sub DoCreateRequiredDirectories
{
    $AllRes = 0;
    $Res=DoEnsureDirectoryExists($SimbaEngineRoot);
    $AllRes=$AllRes+$Res;
    
    $Res=DoEnsureDirectoryExists($CodebaseRoot);
    $AllRes=$AllRes+$Res;
    
    $Res=DoEnsureDirectoryExists($QuickstartRoot);
    $AllRes=$AllRes+$Res;

    $Res=DoEnsureDirectoryExists($DSIIToODBCRoot);
    $AllRes=$AllRes+$Res;
    
    $Res=DoEnsureDirectoryExists($WorkingRoot);
    $AllRes=$AllRes+$Res;

    $Res=DoEnsureDirectoryExists($StagingRoot);
    $AllRes=$AllRes+$Res;

    $Res=DoEnsureDirectoryExists($ProductOutputRoot);
    $AllRes=$AllRes+$Res;
   
    # Create the SimbaEngine working directories
    $Res=DoEnsureDirectoryExists("$SimbaEngineWorkingRoot");
    $AllRes=$AllRes+$Res;
    
	$Res=DoEnsureDirectoryExists("$SimbaEngineWorkingRoot\\$BinariesRelative");
	$AllRes=$AllRes+$Res;

	$Res=DoEnsureDirectoryExists("$SimbaEngineWorkingRoot\\$BinariesRelative\\JDBCClient");
	$AllRes=$AllRes+$Res;
	
	# Create the CodebaseDSII working directory
	$Res=DoEnsureDirectoryExists("$CodebaseWorkingRoot");
	$AllRes=$AllRes+$Res;
	
	# Create the QuickstartDSII working directory
	$Res=DoEnsureDirectoryExists("$QuickstartWorkingRoot");
	$AllRes=$AllRes+$Res;

	# Create the DSIIToODBC working directory
	$Res=DoEnsureDirectoryExists("$DSIIToODBCWorkingRoot");
	$AllRes=$AllRes+$Res;
    
    # Create a placeholder file named License.rtf in the dest directory.
    #$Res=DoEnsureDirectoryExists("$WorkingRoot\\SimbaEngineSDK\\$ShortVersionString");
    #$AllRes=$AllRes+$Res;
    #$Res=DoEnsureDirectoryExists("$WorkingRoot\\SimbaEngineSDK\\$ShortVersionString\\$DocumentationRelative");
    #$AllRes=$AllRes+$Res;
    #$Res=DoEnsureDirectoryExists("$WorkingRoot\\SimbaEngineSDK\\$ShortVersionString\\$DocumentationRelative\\EULA");
    #$AllRes=$AllRes+$Res;

    # Create the placeholder. Different command in Windows than UNIX.
    #if ($Platform eq $Platform_Windows)
    #{
    #    $Res = AuditExec("Copy", "null", ">", "$ProductDocumentationRoot\\EULA\\License.rtf");
    #}
    #else
    #{
    #    $Res = AuditExec("touch", "$ProductDocumentationRoot/EULA/License.rtf");
    #}
    #$AllRes=$AllRes+$Res;

    # if $Platform is anything else, the script had to exit by now.
    if ($AllRes != 0)
    {
        print "Error: Error occured during Creating Directories\n";
    }

    return $AllRes;
}


1;
