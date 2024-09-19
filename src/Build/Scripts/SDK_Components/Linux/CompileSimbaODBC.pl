#!/usr/bin/perl

##########################################################################
# Script: CompileSimbaODBC.pl
# Description:
# Compiles the SimbaODBC projects.
#
# Copyright (C) 1996-2010 Simba Technologies Incorporated
#
# History:
# DATE          Author      Comment
# 2010/04/21	JD			Initial creation - based off Windows
#							CompileSimbaLib.pl (2009/10/22)
##########################################################################

# Fixup order of log output, for sub-calls
$| = 1;

use Cwd;
use Cwd 'abs_path';

sub DoCompileSimbaODBC
{
  LogBeginScript("DoCompileSimbaODBC");
  $make = "gmake";
 
  LogWrite("Compiler: $Compiler\n");

  my $res = 0;
  my $path = abs_path("$SimbaEngineWorkingRoot/$MakefilesRelative");
  my $curdir = getcwd;

  # temporarily change cwd to the Makefiles folder
  chdir($path);

  $path =~ s/\\/\//g;
  
  $target = "release";
 

 
  if ($Build32BitOdbc)
  { 
  	$res += AuditExec($make, "-f", "SimbaODBC.mak", "clean", "ARCH=" . $Arch32);
  	$res += AuditExec($make, "-f", "SimbaODBC.mak", $target . $evalFlag, "ARCH=" . $Arch32);
  	#$res += AuditExec($make, "-f", "SimbaODBC.mak", $target . "_unixodbc" . $evalFlag, "ARCH=" . $Arch32);

 	 if ($res != 0)
  	{
      		LogWriteError("Failed to compile SimbaODBC Release 32-bit.");
      		chdir($currdir);
      		return $res;
  	}
  }

  if ($Build64BitOdbc)
  {
	  $res += AuditExec($make, "-f", "SimbaODBC.mak", "clean", "ARCH=" . $Arch64);
	  $res += AuditExec($make, "-f", "SimbaODBC.mak", $target . $evalFlag, "ARCH=" . $Arch64);
	  #$res += AuditExec($make, "-f", "SimbaODBC.mak", $target . "_unixodbc" . $evalFlag, "ARCH=" . $Arch64);

	  if ($res != 0)
	  {
		  LogWriteError("Failed to compile SimbaODBC Release 64-bit.");
		  chdir($currdir);
		  return $res;
	  }
  }
  
  chdir($curdir);
  LogEndScript("DoCompileSimbaODBC",$res);
  return $res;
}

