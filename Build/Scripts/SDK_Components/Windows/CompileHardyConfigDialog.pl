#!/usr/local/bin/perl

#####################################################################
# Script: CompileRainStorConfigDialog.pl
# Description:
# Compiles the RainStor client configuration dialog.
#
# Copyright (C) 1996-2010 Simba Technologies Incorporated
#
# History:
# DATE          Author      Comment
# 2010/11/02	JD			Initial creation.
#
#####################################################################

# Fixup order of log output, for sub-calls
$| = 1;

use Cwd;
use Cwd 'abs_path';

#####################################################################
# Variable definitions
#####################################################################


sub DoCompileHardyConfigDialog
{
     LogBeginScript("DoCompileHardyConfigDialog");
	 
	 print "DoCompileHardyConfigDialog...\n";
	 
     my $res = 0;
  
     my $path = abs_path("$DriverWorkingRoot.$_Slash.$SolutionsRelative");
     $path =~ s/\//\\/g;
     $path=path."";###############################################################
	
    if($Compiler eq "Net2005")
    {
	      $devenv = $ENV{'DEVENV2005'};
		  #$path=$path.$_Slash."Dot$Compiler".$_Slash."SimbaCLIDSI.sln";
    }
    elsif($Compiler eq "Net2008")
    {
	      $devenv = $ENV{'DEVENV2008'};
		  #$path=$path.$_Slash."Dot$Compiler".$_Slash."SimbaCLIDSI.sln";
    }
    elsif($Compiler eq "VS2010")
    {
	      $devenv = $ENV{'DEVENV2010'};
		  #$path=$path.$_Slash."$Compiler".$_Slash."SimbaCLIDSI.sln";
    }
  
    LogWriteArgument("sln_path:", $path);
  
   my $debug				= "Debug";
   my $debugMtdll			= "Debug_MTDLL";
   my $release			    = "Release";
   my $releaseMtdll		    = "Release_MTDLL";
   my $debugMtdllServer	    = "Debug_MTDLL_Server";
   my $releaseMtdllServer	= "Release_MTDLL_Server";
   
   
   if($BuildConfigDialog)
   {
   # Clean the Debug_MTDLL/Debug_MTDLL_Server/Debug/Release versions.
   $res += AuditExec("\"$devenv\"", "\"$path\"  \/clean \"$debugMtdll|x64\" 2>>&1");
   $res += AuditExec("\"$devenv\"", "\"$path\"  \/clean \"$releaseMtdll|x64\" 2>>&1");
   $res += AuditExec("\"$devenv\"", "\"$path\"  \/clean \"$debug|x64\" 2>>&1");
   $res += AuditExec("\"$devenv\"", "\"$path\"  \/clean \"$release|x64\" 2>>&1");

   $res += AuditExec("\"$devenv\"", "\"$path\"  \/clean \"$debugMtdll|Win32\" 2>>&1");
   $res += AuditExec("\"$devenv\"", "\"$path\"  \/clean \"$releaseMtdll|Win32\" 2>>&1");
   $res += AuditExec("\"$devenv\"", "\"$path\"  \/clean \"$debug|Win32\" 2>>&1");
   $res += AuditExec("\"$devenv\"", "\"$path\"  \/clean \"$release|Win32\" 2>>&1");
  
   # Part 1: Compile the 32-bit Release version.
   $res += AuditExec("\"$devenv\"", "\"$path\"  \/clean \"$release|Win32\" 2>>&1");
   $res += AuditExec("\"$devenv\"", "\"$path\"  \/build \"$release|Win32\" 2>>&1");
   if ($res != 0)
   {
      LogWriteError("Failed to compile RainStorDSII $release 32-bit configuration dialog.");
   }
  
   # Part 2: Compile the 64-bit Release version.
   $res += AuditExec("\"$devenv\"", "\"$path\"  \/clean \"$release|x64\" 2>>&1");
   $res += AuditExec("\"$devenv\"", "\"$path\"  \/build \"$release|x64\" 2>>&1");
   if ($res != 0)
   {
      LogWriteError("Failed to compile RainStorDSII $release 64-bit configuration dialog.");
   }
   }
   print "done\n";   
   LogEndScript("DoCompileRainStorConfigDialog",$res);
   return $res;
}  # DoCompileHardyConfigDialog


