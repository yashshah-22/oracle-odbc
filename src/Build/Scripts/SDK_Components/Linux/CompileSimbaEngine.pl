#!/usr/bin/perl

##########################################################################
# Script: CompileSimbaEngine.pl
# Description:
# Compiles the SimbaEngine VisualStudio solutions
#
# Copyright (C) 1996-2009 Simba Technologies Incorporated
#
# History:
# DATE          Author      Comment
# 2010/10/04	JD			Initial creation - based off of Windows
#							CompileSimbaEngine.pl (2009/10/22)
# 
##########################################################################

# Fixup order of log output, for sub-calls
$| = 1;

use Cwd;
use Cwd 'abs_path';

sub DoCompileSimbaEngine
{
    LogBeginScript("DoCompileSimbaEngine");
    my @make = ("gmake", '-j2');
    
    
    LogWrite("Compiler: $Compiler\n");
    
    my $res = 0;
    my $path = abs_path("$SimbaEngineWorkingRoot/$MakefilesRelative");
    my $curdir = getcwd;
    
    # temporarily change cwd to the Makefiles folder
    chdir($path);
    
    $path =~ s/\\/\//g;  
    
    $target = "release";
    
    
    if ($Build32BitEngine)
    {
  	$res += AuditExec(@make, "-f", "SimbaEngine.mak", "clean", "ARCH=" . $Arch32);
  	$res += AuditExec(@make, "-f", "SimbaEngine.mak", $target, "ARCH=" . $Arch32);
  	#$res += AuditExec($make, "-f", "SimbaEngine.mak", $target ."_unixodbc", "ARCH=" . $Arch32);
	
 	if ($res != 0)
  	{
	    LogWriteError("Failed to compile SimbaEngine Release 32-bit.");
	    chdir($currdir);
	    return $res;
  	}
    }
    
    if ($Build64BitEngine)
    {
	$res += AuditExec(@make, "-f", "SimbaEngine.mak", "clean", "ARCH=" . $Arch64);
	$res += AuditExec(@make, "-f", "SimbaEngine.mak", $target, "ARCH=" . $Arch64);
	#$res += AuditExec($make, "-f", "SimbaEngine.mak", $target ."_unixodbc", "ARCH=" . $Arch64);
	
	if ($res != 0)
	{
	    LogWriteError("Failed to compile SimbaEngine Release 64-bit.");
	    chdir($currdir);
	    return $res;
	}
    }
    
    chdir($curdir);
    LogEndScript("DoCompileSimbaEngine",$res);
    return $res;
}
