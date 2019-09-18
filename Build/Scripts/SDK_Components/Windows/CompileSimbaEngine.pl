#!/usr/local/bin/perl

##########################################################################
# Script: CompileSimbaEngine.pl
# Description:
# Compiles the SimbaEngine VisualStudio solutions
#
# Copyright (C) 1996-2009 Simba Technologies Incorporated
#
# History:
# DATE          Author      Comment
# 2009/09/03	SL			Initial creation - based off of 
#							CompileVisualStudio.pl (2004/02/16)
# 2009/09/23	SL			Updates to compile both 32- and 64-bit libs.
# 2009/10/22	SL			Add compilation for .net2008.
# 
##########################################################################

# Fixup order of log output, for sub-calls
$| = 1;

use Cwd;
use Cwd 'abs_path';

sub DoCompileSimbaEngine
{
    LogBeginScript("DoCompileSimbaEngine");
    print "DoCompileSimbaEngine...\n";
	
	my $res = 0;
    my $path = abs_path("$SimbaEngineWorkingRoot\\$SolutionsRelative");
    $path =~ s/\//\\/g;
      
    if($Compiler eq "Net2005")
    {
	   $devenv = $ENV{'DEVENV2005'};
	   $path=$path.$_Slash."Dot$Compiler".$_Slash."SimbaEngine.sln";
    }
    elsif($Compiler eq "Net2008")
    {
	   $devenv = $ENV{'DEVENV2008'};
	   $path=$path.$_Slash."Dot$Compiler".$_Slash."SimbaEngine.sln";
    }
    elsif($Compiler eq "VS2010")
    {
	   $devenv = $ENV{'DEVENV2010'};
	   $path=$path.$_Slash."$Compiler".$_Slash."SimbaEngine.sln";
    }
    LogWrite("Compiler: $Compiler\n");
	LogWrite("sln_path: $path\n");

    $targetDLL = "Release";
      
    if ($Build32BitEngine)
    {
        $res += CompileSolution($path, $targetDLL, "Win32");
        if ($res != 0)
        {
            LogWriteError("Failed to compile SimbaEngine Release 32-bit.");
        }
    }

      
    if ($Build64BitEngine)
    {      
        $res += CompileSolution($path, $targetDLL, "x64");
        if ($res != 0)
        {
            LogWriteError("Failed to compile SimbaEngine Release 64-bit.");
        }
    }
    print "done\n";    
    LogEndScript("DoCompileSimbaEngine",$res);
    return $res;
}

