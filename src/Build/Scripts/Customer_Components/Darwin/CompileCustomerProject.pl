#!/usr/local/bin/perl

#####################################################################
# Script: CompileCustomerDriver.pl
# Description:
# Compiles the customer driver .
# Update this script as more sample DSIIs are implemented. 
# Currently, we ship the following sample DSIIs
#
# Copyright (C) 1996-2010 Simba Technologies Incorporated
#
# History:
# DATE          Author      Comment
# 2010/08/25	VD			Initial creation.
#
#####################################################################

# Fixup order of log output, for sub-calls
$| = 1;

use Cwd;
use Cwd 'abs_path';

sub DoCompileCustomerProject
{
    LogBeginScript("DoCompileCustomerProject");
    my @make = ('gmake', '-j2');
    
    LogWrite("Compiler: $Compiler\n");
    
    my $res = 0;
    my $path = abs_path("$DriverWorkingRoot/$MakefilesRelative");
    my $curdir = getcwd;
    
    # temporarily change cwd to the Makefiles folder
    chdir($path);
    
    $path =~ s/\\/\//g;
    
    $target = "release";
    
	$path= $DriverWorkingRoot.$_Slash."Source".$_Slash."Setup".$_Slash."ConfigDialog.rc";
	$res=$res+AuditExec("perl -pi.bak -e \"s/xx-bit/32-bit/gi\" $path");
	$res=$res+AuditExec("rm -f $path.\"bak\"");	
	
  	$res += AuditExec(@make, "-f", "Impala.mak", "clean", "ARCH=universal");
  	$res += AuditExec(@make, "-f", "Impala.mak", $target . $evalFlag, "ARCH=universal");
	
	$path= $DriverWorkingRoot.$_Slash."Source".$_Slash."Setup".$_Slash."ConfigDialog.rc";
	$res=$res+AuditExec("perl -pi.bak -e \"s/32-bit/xx-bit/gi\" $path");
	$res=$res+AuditExec("rm -f $path.\"bak\"");
	
	if ($res != 0)
  	{
	    LogWriteError("Failed to compile Impala Release Universal.");
	    chdir($currdir);
	    return $res;
  	}
	
    chdir($curdir);
    LogEndScript("DoCompileCustomerProject",$res);
    return $res;
} # DoCompileCustomerProject


