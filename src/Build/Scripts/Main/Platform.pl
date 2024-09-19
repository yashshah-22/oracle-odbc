#!/usr/bin/perl


#####################################################################
# Script: Platform.pl
# Description:
#   Routines related to getting and setting the platform type
#   Need to call this before logging takes place because the
#   log file depends on the $Platform setting.
#
# Written By: Siuwing Tam
#
# Copyright (C) 1996-2004 Simba Technologies Incorporated
#
# History:
# DATE          Author        Comment
# 2004/02/16    ST            Initial creation.
# 2004/11/15    CS            Added Solaris Checking
# 2008/07/07    SL	      Added AIX Checking
# 2008/08/15	SL	      Added HPUX Checking
#
#####################################################################

#use current directory functions
use Cwd;
use Cwd 'abs_path';

# Fixup order of log output, for sub-calls
$| = 1;

sub DoSetPlatform
{
    my $result = 0;

    # Standard Platform types we understand
    $Platform_Windows = "Windows";
    $Platform_Linux   = "Linux";
    $Platform_Solaris = "Solaris";
    $Platform_AIX     = "AIX";
    $Platform_Darwin = "Darwin";
    $Platform_HPUX    = "HPUX";
    $Platform         = "";
    $Kernel           = "";
    $OSVersion        = "";

    # Standard architecture build names for *NIX platforms.
    $Arch32 = "x86";
    $Arch64 = "x8664";

    my $SystemPlatform = $^O;
    
    if ($SystemPlatform eq "MSWin32")
    {
        $Platform = $Platform_Windows;
    }
    elsif ($SystemPlatform eq "linux")
    {
        $Platform = $Platform_Linux;

	my $kernelInfo = `uname -r`;
	
	if ($kernelInfo =~ "2.6.9")
	{
		$Kernel = "2.6.9";
	}
	print("Kernel Detected = $Kernel \n");
    }
    elsif ($SystemPlatform eq "solaris")
    {
	$Platform = $Platform_Solaris;

	my $SolarisVersion = `uname -r`;
	
	if ($SolarisVersion eq "5.9")
	{
		$OSVersion = "9";
	}
	
         # Detect if this is being built on SPARC.
        $result = open(OSINFO, "isainfo -n |");
        while (<OSINFO>)
        {
            $cpu = $_;
        }
        if ($cpu =~ m/sparc/)
        {
            $Arch32 = "sparc";
            $Arch64 = "sparc64";
        }
    }
    elsif ($SystemPlatform eq "aix")
    {
        $Platform = $Platform_AIX;
		$Arch32 = "powerpc";
		$Arch64 = "powerpc64";
    }
    elsif ($SystemPlatform eq "darwin")
    {
	    $Platform = $Platform_Darwin;
    }
    elsif ($SystemPlatform eq "hpux")
    {
        $Platform = $Platform_HPUX;
    }
    else
    {
        print ("Do not understand platform $SystemPlatform.\n");
        print ("See Platform.pl.\n");
        return -1;
    }

    print "Platform detected: $Platform\n";
    print "Arch32 detected: $Arch32\n";
    print "Arch64 detected: $Arch64\n";

    return $result;
} # DoSetPlatform

