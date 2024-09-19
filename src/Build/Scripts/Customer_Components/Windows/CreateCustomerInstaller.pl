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
    my $res = 0;

    LogBeginScript("DoCreateCustomerInstaller");

    if($BuildCustomerExeInstaller)
    {
        chdir($StagingRoot);
        $res = 
            AuditExec("\"c:\\Program Files (x86)\\GnuWin32\\bin\\sed\" s/GEN_WINXX_INSTALLER__YOU_MUST_SET_THIS__SEE_BELOW/GEN_WIN32_INSTALLER/ SFODBCInstaller_universal.iss > SFODBCInstaller_Win32.iss");   
        if ($res != 0)
        {
            LogWriteError("Failed to create SFODBCInstaller_Win32.iss.");
            LogEndScript("DoCreateCustomerInstaller", -1);
            return -1; # we should return an error and not exit.
        }

        chdir($StagingRoot);
        $res = 
            AuditExec("\"c:\\Program Files (x86)\\GnuWin32\\bin\\sed\" s/GEN_WINXX_INSTALLER__YOU_MUST_SET_THIS__SEE_BELOW/GEN_WIN64_INSTALLER/ SFODBCInstaller_universal.iss > SFODBCInstaller_Win64.iss");
        if ($result != 0)
        {
            LogWriteError("Failed to create SFODBCInstaller_Win64.iss.");
            LogEndScript("DoCreateCustomerInstaller", -1);
            return -1; # we should return an error and not exit.
        }


        if($Build32BitDriver)
        {
            chdir($StagingRoot);
            $res = 
                AuditExec("\"c:\\Program Files (x86)\\Inno Setup 5\\compil32\" /cc SFODBCInstaller_Win32.iss");
            if ($res != 0)
            {
                LogWriteError("Failed to create SimbaSFODBC_x86.exe.");
                LogEndScript("DoCreateCustomerInstaller", -1);
                return -1; # we should return an error and not exit.
            }
            $Res += CopyFile($StagingRoot.$_Slash."SimbaSFODBC_x86.exe",$ProductOutputRoot.$_Slash."SimbaSFODBC_x86.exe");
            if ($res != 0)
            {
                LogWriteError("Failed to copy SimbaSFODBC_x86.exe");
                LogEndScript("DoCreateCustomerInstaller", -1);
                return -1; # we should return an error and not exit.
            }        
        }

        if($Build64BitDriver)
        {        
            chdir($StagingRoot);
            $res = 
                AuditExec("\"c:\\Program Files (x86)\\Inno Setup 5\\compil32\" /cc SFODBCInstaller_Win64.iss");
            if ($res != 0)
            {
                LogWriteError("Failed to create SimbaSFODBC_x64.exe.");
                LogEndScript("DoCreateCustomerInstaller", -1);
                return -1; # we should return an error and not exit.
            }

            $Res += CopyFile($StagingRoot.$_Slash."SimbaSFODBC_x64.exe",$ProductOutputRoot.$_Slash."SimbaSFODBC_x64.exe");
            if ($res != 0)
            {
                LogWriteError("Failed to copy SimbaSFODBC_x64.exe.");
                LogEndScript("DoCreateCustomerInstaller", -1);
                return -1; # we should return an error and not exit.
            }
        }
    }

    if ($BuildCustomerWiXInstaller)
    {
        # Build the WiX installer.
        my $WixInstallerDir = "$StagingRoot\\..\\..\\Installer\\WiX\\";
        chdir($WixInstallerDir);

        my $devenv = $ENV{'MSBUILD'};
        my $solution = $DriverName."Installer_VS2010.sln";
	    if($Build32BitDriver)
        {

            $res += AuditExec($devenv, $WixInstallerDir.$solution, "/p:Configuration=Release", "/p:Platform=x86", "/t:Clean");
            $res += AuditExec($devenv, $WixInstallerDir.$solution, "/p:Configuration=Release", "/p:Platform=x86", "/t:Build");
            if ($res != 0)
            {
                LogWriteError("Failed to create MSI installer");
                LogEndScript("DoCreateCustomerInstaller", -1);
                return -1; # we should return an error and not exit.
            }

            $res += CopyFile($DriverName."Installer\\bin\\x86\\Release\\SimbaOracleODBC.msi",$ProductOutputRoot."\\SimbaOracleODBC32.msi");
            if ($res != 0)
            {
                LogWriteError("Failed to copy MSI installer");
                LogEndScript("DoCreateCustomerInstaller", -1);
                return -1; # we should return an error and not exit.
            }
        }

	    if($Build64BitDriver)
        {

            $res += AuditExec($devenv, $WixInstallerDir.$solution, "/p:Configuration=Release", "/p:Platform=x64", "/t:Clean");
            $res += AuditExec($devenv, $WixInstallerDir.$solution, "/p:Configuration=Release", "/p:Platform=x64", "/t:Build");
            if ($res != 0)
            {
                LogWriteError("Failed to create MSI installer");
                LogEndScript("DoCreateCustomerInstaller", -1);
                return -1; # we should return an error and not exit.
            }

            $res += CopyFile($DriverName."Installer\\bin\\x64\\Release\\SimbaOracleODBC.msi",$ProductOutputRoot."\\SimbaOracleODBC64.msi");
            if ($res != 0)
            {
                LogWriteError("Failed to copy MSI installer");
                LogEndScript("DoCreateCustomerInstaller", -1);
                return -1; # we should return an error and not exit.
            }
        }
    }

    LogEndScript("CreateCustomerInstaller", $res);
    return $res;

} # DoCreateCustomerInstaller

1;
