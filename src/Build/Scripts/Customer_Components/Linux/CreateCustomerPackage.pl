#!/usr/bin/perl

#####################################################################
# Script: CreateZipInstaller.pl
# Description:
#
# Written By: Vladimir Samokhin
#
# Copyright (C) 1996-2010 Simba Technologies Incorporated
#
# History:
# DATE          Author        Comment
# 2004/03/19    VS            Initial creation.
# 2006/07/24    BT            Changes for Radicle
# 2007/08/10    HT            Allowed space character in $ProductName
# 2008/07/07    SL            Modifications for AIX
# 2008/08/15    SL            Modifications for HPUX
# 2010/04/26    JD            Update for SEN8 kit.
# 2010/08/27    JD            Repurpose for RainStor.
#
#####################################################################

#use current directory functions
use Cwd;
use Cwd 'abs_path';

# Fixup order of log output, for sub-calls
$| = 1;

sub DoCreateCustomerPackage
{

    my $res = 0;
    
    my $directoryName = "";
    my $currentDir = getcwd;
    
    LogBeginScript("CreateCustomerPackage.pl");
    LogWrite("Current directory: $currentDir");

    if ($BuildCustomerPackage)
    {
        if ($res != 0) { # ??
            LogEndScript("CreateCustomerPackage.pl", $res);
            return $res;
        }
        
        chdir "$StagingRoot";

        # TEMP: move this stuff into simba/OracleODBC product structure.
        $res += AuditExec('rm -rf simba && mkdir simba');
        $res += AuditExec('mv', '--', $ProductName, 'simba/OracleODBC');

        $res += AuditExec("tar", "czvhf", "$ProductOutputRoot/$OutputName" . "_".$Platform.".tar.gz",
                          'simba');
    }
    
    chdir "$currentDir";
    LogEndScript("CreateCustomerPackage.pl", $res);
    return $res;
}

1;
