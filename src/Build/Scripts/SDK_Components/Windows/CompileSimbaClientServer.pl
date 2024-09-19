#!/usr/local/bin/perl

##########################################################################
# Script: CompileSimbaClientServer.pl
# Description:
# Compiles the SimbaClientServer VisualStudio solutions
#
#
# Copyright (C) 1996-2010 Simba Technologies Incorporated
#
# History:
# DATE          Author      Comment
# 2009/09/03	SL			Initial creation - based off of 
#							CompileVisualStudio.pl (2004/02/16)
# 2009/09/23	SL			Updates to compile both 32- and 64-bit libs.
# 2009/10/22	SL			Add compilation for .net2008.
# 2010/05/12	JD      Only compile the release version.
# 2010/05/13  JD      Compile client and server with separate solutions.
#                     Compile all configurations for server.
#
##########################################################################

# Fixup order of log output, for sub-calls
$| = 1;

use Cwd;
use Cwd 'abs_path';

sub DoCompileSimbaClientServer
{
    LogBeginScript("DoCompileSimbaClientServer");
	print "DoCompileSimbaClientServer...\n";

	my $res = 0;
	$res += DoCompileSimbaClient();
	$res += DoCompileSimbaServer();
	print "done\n";
	LogEndScript("DoCompileSimbaClientServer",$res);
	return $res;
}

sub DoCompileSimbaClient
{
    LogBeginScript("DoCompileSimbaClient");
	
	my $res = 0;
    my $path = abs_path("$SimbaEngineWorkingRoot\\$SolutionsRelative");
    $path =~ s/\//\\/g;
	
	if($Compiler eq "Net2005")
    {
	  $devenv = $ENV{'DEVENV2005'};
	  $path=$path.$_Slash."Dot$Compiler".$_Slash."SimbaClient.sln";
    }
    elsif($Compiler eq "Net2008")
    {
	  $devenv = $ENV{'DEVENV2008'};
	  $path=$path.$_Slash."Dot$Compiler".$_Slash."SimbaClient.sln";
    }
    elsif($Compiler eq "VS2010")
    {
	  $devenv = $ENV{'DEVENV2010'};
	  $path=$path.$_Slash."$Compiler".$_Slash."SimbaClient.sln";
    }
     
    LogWrite("Compiler: $Compiler\n");
    LogWrite("sln_path: $path\n");
      
    $targetDLL = "Release";
      
    if ($Build32BitClient)
    {
        $res = AuditExec($devenv, $path, "/clean", "$targetDLL|Win32", "2>>&1");
        $res += AuditExec($devenv, $path, "/build", "$targetDLL|Win32", "2>>&1");
        if ($res != 0)
        {
            LogWriteError("Failed to compile SimbaClient Release 32-bit.");
        }
    }

      
    if ($Build64BitClient)
    {      
        $res = AuditExec($devenv, $path, "/clean", "$targetDLL|x64", "2>>&1");
        $res += AuditExec($devenv, $path, "/build", "$targetDLL|x64", "2>>&1");

        if ($res != 0)
        {
            LogWriteError("Failed to compile SimbaClient Release 64-bit.");
        }
    }
        
    LogEndScript("DoCompileSimbaClient",$res);
    return $res;
}

sub DoCompileSimbaServer
{
    LogBeginScript("DoCompileSimbaServer");
	
    my $res = 0;
    my $path = abs_path("$SimbaEngineWorkingRoot\\$SolutionsRelative");
    $path =~ s/\//\\/g;
	
	if($Compiler eq "Net2005")
    {
	  $devenv = $ENV{'DEVENV2005'};
	  $path=$path.$_Slash."Dot$Compiler".$_Slash."SimbaServer.sln";
    }
    elsif($Compiler eq "Net2008")
    {
	  $devenv = $ENV{'DEVENV2008'};
	  $path=$path.$_Slash."Dot$Compiler".$_Slash."SimbaServer.sln";
    }
    elsif($Compiler eq "VS2010")
    {
	  $devenv = $ENV{'DEVENV2010'};
	  $path=$path.$_Slash."$Compiler".$_Slash."SimbaServer.sln";
    }
     
    LogWrite("Compiler: $Compiler\n");
	LogWrite("sln_path: $path\n");
      
    $targetDLL = "Release";
      
    if ($Build32BitServer)
    {
        $res = AuditExec($devenv, $path, "/clean", "$targetDLL|Win32", "2>>&1");
        $res += AuditExec($devenv, $path, "/build", "$targetDLL|Win32", "2>>&1");
        if ($res != 0)
        {
            LogWriteError("Failed to compile SimbaServer Release 32-bit.");
        }
    }

      
    if ($Build64BitServer)
    {      
        $res = AuditExec($devenv, $path, "/clean", "$targetDLL|x64", "2>>&1");
        $res += AuditExec($devenv, $path, "/build", "$targetDLL|x64", "2>>&1");

        if ($res != 0)
        {
            LogWriteError("Failed to compile SimbaServer Release 64-bit.");
        }
    }
        
    LogEndScript("DoCompileSimbaServer",$res);
    return $res;
}

