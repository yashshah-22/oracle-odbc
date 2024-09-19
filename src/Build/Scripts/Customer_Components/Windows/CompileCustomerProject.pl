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
    print "DoCompileCustomerProject...\n";

    if($Compiler eq "Net2005")
    {
        $devenv = $ENV{'DEVENV2005'};
    }
    elsif($Compiler eq "Net2008")
    {
        $devenv = $ENV{'DEVENV2008'};
    }
    elsif($Compiler eq "VS2010")
    {
        $devenv = $ENV{'DEVENV2010'};
    }

    my $res = 0;
    my $target = "Release";

    if ($ReleaseType eq "RTU")
    {
        $target = $target."_RTU";
    }


    my $driver_path = abs_path($DriverWorkingRoot.$_Slash.$SourceRelative);
    $driver_path =~ s/\//\\/g;
    my $driver_solution = $driver_path.$_Slash.$DriverName."_$Compiler.sln";

    LogWriteArgument("solution", $driver_solution);

    if($Build32BitDriver)
    {
        $res += CompileSolution($driver_solution, $target, "Win32");
        if ($res != 0)
        {
            LogWriteError("Failed to compile $DriverName Release 32-bit driver.");
        } 
    }

    if($Build64BitDriver)
    {
        $res += CompileSolution($driver_solution, $target, "x64");
        if ($res != 0)
        {
            LogWriteError("Failed to compile $DriverName Release 64-bit driver.");
        } 
    }
    print "done\n";
    LogEndScript("DoCompileCustomerProject",$res);

    return $res;
} # DoCompileCustomerProject


