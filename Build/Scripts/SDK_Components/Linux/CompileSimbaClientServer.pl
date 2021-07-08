#!/usr/bin/perl

##########################################################################
# Script: CompileSimbaClientServer.pl
# Description:
# Compiles the SimbaClientServer
#
#
# Copyright (C) 1996-2010 Simba Technologies Incorporated
#
# History:
# DATE          Author      Comment
# 2010/08/26	MT  

##########################################################################

# Fixup order of log output, for sub-calls
$| = 1;

use Cwd;
use Cwd 'abs_path';

sub DoCompileSimbaClientServer
{
	LogBeginScript("DoCompileSimbaClientServer");
    $make = "gmake";
 
	LogWrite("Compiler: $Compiler\n");

	my $res = 0;
	my $path = abs_path("$SimbaEngineWorkingRoot/$MakefilesRelative");
	my $curdir = getcwd;

	# temporarily change cwd to the Makefiles folder
	chdir($path);

	$path =~ s/\\/\//g;
  
	$target = "release";

	if ($Build32BitClient or $Build32BitServer)
	{
		$res += AuditExec($make, "-f", "SimbaClientServer.mak", "clean", "ARCH=" . $Arch32);
		$res += AuditExec($make, "-f", "SimbaClientServer.mak", $target, "ARCH=" . $Arch32);
		$res += AuditExec($make, "-f", "SimbaClientServer.mak", $target ."_unixodbc", "ARCH=" . $Arch32);

		if ($res != 0)
		{
    		LogWriteError("Failed to compile SimbaClientServer Release 32-bit.");
    		chdir($currdir);
    		return $res;
		}
  	}

	if ($Build64BitClient or $Build64BitServer)
	{
		$res += AuditExec($make, "-f", "SimbaClientServer.mak", "clean", "ARCH=" . $Arch64);
		$res += AuditExec($make, "-f", "SimbaClientServer.mak", $target, "ARCH=" . $Arch64);
		$res += AuditExec($make, "-f", "SimbaClientServer.mak", $target ."_unixodbc", "ARCH=" . $Arch64);

		if ($res != 0)
		{
			LogWriteError("Failed to compile SimbaClientServer Release 64-bit.");
			chdir($currdir);
			return $res;
		}
	}
  
	chdir($curdir);
	LogEndScript("DoCompileSimbaClientServer",$res);
	return $res;
}


