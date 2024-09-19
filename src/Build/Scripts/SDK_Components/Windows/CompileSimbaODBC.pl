#!/usr/local/bin/perl

##########################################################################
# Script: CompileSimbaODBC.pl
# Description:
# Compiles the SimbaODBC visual studio solutions.
#
# Copyright (C) 1996-2009 Simba Technologies Incorporated
#
# History:
# DATE          Author      Comment
# 2009/09/03	SL			Initial creation - based off 
#							CompileVisualStudio.pl (2004/02/16)
# 2009/09/23	SL			Updates to compile both 32- and 64-bit libs.
# 2009/10/22	SL			Add compilation for .net2008.
# 2010/05/12	JD      Renamed to CompileSimbaODBC
##########################################################################

# Fixup order of log output, for sub-calls
$| = 1;

use Cwd;
use Cwd 'abs_path';

sub DoCompileSimbaODBC
{
    LogBeginScript("DoCompileSimbaODBC");
	
	print "DoCompileSimbaODBC...\n";
	
    my $res = 0;
    my $path = abs_path("$SimbaEngineWorkingRoot\\$SolutionsRelative");
    $path =~ s/\//\\/g;
	
    if($Compiler eq "Net2005")
    {
	      $devenv = $ENV{'DEVENV2005'};
		  $path=$path.$_Slash."Dot$Compiler".$_Slash."SimbaODBC.sln";
    }
    elsif($Compiler eq "Net2008")
    {
	      $devenv = $ENV{'DEVENV2008'};
		  $path=$path.$_Slash."Dot$Compiler".$_Slash."SimbaODBC.sln";
    }
    elsif($Compiler eq "VS2010")
    {
	      $devenv = $ENV{'DEVENV2010'};
		  $path=$path.$_Slash."$Compiler".$_Slash."SimbaODBC.sln";
    }

    LogWrite("Compiler: $Compiler\n");
    LogWrite("sln_path: $path\n");
	
    $targetDLL = "Release";
      
    if ($Build32BitOdbc)
    {
        $res += CompileSolution($path, $targetDLL, "Win32");
        if ($res != 0)
        {
            LogWriteError("Failed to compile SimbaODBC Release 32-bit.");
        }
    }

    if ($Build64BitOdbc)
    {
        $res += CompileSolution($path, $targetDLL, "x64");
        if ($res != 0)
        {
            LogWriteError("Failed to compile SimbaODBC Release 64-bit.");
        }
    }
    print "done\n";  
	
    LogEndScript("DoCompileSimbaODBC",$res);
    return $res;
}
