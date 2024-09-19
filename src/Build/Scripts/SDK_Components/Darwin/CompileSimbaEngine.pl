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
    
    
  	$res += AuditExec(@make, "-f", "SimbaEngine.mak", "clean", "ARCH=universal");
  	$res += AuditExec(@make, "-f", "SimbaEngine.mak", $target, "ARCH=universal");
	
 	if ($res != 0)
  	{
	    LogWriteError("Failed to compile SimbaEngine Release universal");
	    chdir($currdir);
	    return $res;
  	}
    
    chdir($curdir);
    LogEndScript("DoCompileSimbaEngine",$res);
    return $res;
}
