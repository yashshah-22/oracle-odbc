###################################################################################################
# Script: CompileSolution.pl
# This script compiles a Visual Studio.NET solution
#
# Author: Vahid Dastpak
#
# Copyright (C) 2011 Simba Technologies Incorporated
#
# History:
# DATE			Author		Comment
# 2011/01/20		VD		Initial creation. Main function to run compiler. Writes error log
#
###################################################################################################

#!/usr/bin/perl

# Fixup order of log output, for sub-calls
$| = 1;

use Cwd;
use Cwd 'abs_path';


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


sub DoCompileSolution
{
	my $functionName = "CompileSolution";
	LogBeginScript( $functionName);
	LogWrite("Compiler : $Compiler");
	LogWrite("devenv : $ENV('DEVENV2010')");
	
	
	if (scalar( @_ ) != 3)
	{
		LogWriteError( "$functionName called with wrong number of parameters." );
		LogEndScript( "$functionName", -1 );
		return -1
	}
	
	my $solutionFile	= $_[0];
	my $configuration	= $_[1];
	my $platform		= $_[2];
    my $errorFile       = $solutionFile."_error.log";
    
    my @solutionPath    = split(/\\/, $solutionFile);
    LogWrite("Solution = ".@solutionPath[-1]);
    LogWrite("Configuration = $configuration|$platform");
    
	if ($platform eq "Win32")
	{
	
		my $resultClean = AuditExec("\"$devenv\"", "$solutionFile \/out $errorFile \/clean \"$configuration|$platform\" ");
	 
		if ($resultClean != 0)
		{
			LogWriteError( "Failed to clean Solution $solutionFile for $configuration|$platform."); 
			LogWrite("See the detailed build log: $errorFile");        
		}
	}	
    
    
    my $resultBuild = AuditExec("\"$devenv\"", "$solutionFile  \/out $errorFile \/build \"$configuration|$platform\" ");
    if ($resultBuild != 0)
	{
		LogWrite( "Failed to build Solution $solutionFile for $configuration|$platform.");
		LogWrite("See the detailed build log: $errorFile");        
		
		# Try to build again:
		LogWrite("First attempt to build failed. Trying again.");
		$resultBuild = AuditExec("\"$devenv\"", "$solutionFile  \/out $errorFile \/build \"$configuration|$platform\" ");
		if ($resultBuild != 0)
		{
			LogWriteError( "Failed to build Solution $solutionFile for $configuration|$platform.");
			LogWrite("See the detailed build log: $errorFile");
		}
	}
	
    my $result = $resultClean+$resultBuild;
    
	LogEndScript( $functionName, $result );
	return $result;
}


1;
