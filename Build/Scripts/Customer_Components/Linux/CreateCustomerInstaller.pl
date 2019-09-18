#!/usr/local/bin/perl

#####################################################################
# Script: CreateRebrandableClientInstaller.pl
# Description:
#   Compile and run the Installshield scripts to create a
#   rebrandable client installer.
#
# Written By: James Duong
#
# Copyright (C) 1996-2010 Simba Technologies Incorporated
#
# History:
# DATE          Author        Comment
# 2010/11/03    JD            Initial revision.
# 
#####################################################################

#use current directory functions
use Cwd;
use Cwd 'abs_path';

# Fixup order of log output, for sub-calls
$| = 1;

sub DoCreateCustomerInstaller
{
    my $result = 0;

    LogBeginScript("DoCreateCustomerInstaller");
   
    if ($Platform eq $Platform_Windows)
    {
       if($BuildCustomerInstaller)
		{
        chdir($StagingRoot);
        $res = 
        AuditExec("\"c:\\Program Files (x86)\\GnuWin32\\bin\\sed\" s/GEN_WINXX_INSTALLER__YOU_MUST_SET_THIS__SEE_BELOW/GEN_WIN32_INSTALLER/ HardyInstaller_Universal.iss > HardyInstaller_Win32.iss");   
        if ($res != 0)
        {
          LogWriteError("Failed to create HardyInstaller_Win32.iss.");
          LogEndScript("DoCreateCustomerInstaller", -1);
          return -1; # we should return an error and not exit.
        }
        
		chdir($StagingRoot);
        $res = 
        AuditExec("\"c:\\Program Files (x86)\\GnuWin32\\bin\\sed\" s/GEN_WINXX_INSTALLER__YOU_MUST_SET_THIS__SEE_BELOW/GEN_WIN64_INSTALLER/ HardyInstaller_Universal.iss > HardyInstaller_Win64.iss");
        if ($result != 0)
        {
          LogWriteError("Failed to create HardyInstaller_Win64.iss.");
          LogEndScript("DoCreateCustomerInstaller", -1);
         return -1; # we should return an error and not exit.
        }
		
        chdir($StagingRoot);
        $res = 
        AuditExec("\"c:\\Program Files (x86)\\Inno Setup 5\\compil32\" /cc HardyInstaller_Win32.iss");
		if ($res != 0)
        {
          LogWriteError("Failed to create SimbaHardy_x86.exe.");
          LogEndScript("DoCreateCustomerInstaller", -1);
          return -1; # we should return an error and not exit.
        }
		
		chdir($StagingRoot);
		$res = 
        AuditExec("\"c:\\Program Files (x86)\\Inno Setup 5\\compil32\" /cc HardyInstaller_Win64.iss");
        if ($res != 0)
        {
          LogWriteError("Failed to create SimbaHardy_x64.exe.");
          LogEndScript("DoCreateCustomerInstaller", -1);
          return -1; # we should return an error and not exit.
        }


        $Res += CopyFile($StagingRoot.$_Slash."SimbaHardy_x86.exe",$ProductOutputRoot.$_Slash."SimbaHardy_x86.exe");
		if ($res != 0)
        {
          LogWriteError("Failed to copy SimbaHardy_x86.exe");
          LogEndScript("DoCreateCustomerInstaller", -1);
          return -1; # we should return an error and not exit.
        }
		$Res += CopyFile($StagingRoot.$_Slash."SimbaHardy_x64.exe",$ProductOutputRoot.$_Slash."SimbaHardy_x64.exe");
		if ($res != 0)
        {
          LogWriteError("Failed to copy SimbaHardy_x64.exe.");
          LogEndScript("DoCreateCustomerInstaller", -1);
          return -1; # we should return an error and not exit.
        }
		}
    }
	
    else
    {
        LogWriteWarning("Code NOT WRITTEN for $Platform.");        
        LogEndScript("DoCreateCustomerInstaller", 0);
        return 0; 
    }
    
    LogEndScript("DoCreateCustomerInstaller", $result);
    return $result;

} # DoCreateCustomerInstaller

1;
