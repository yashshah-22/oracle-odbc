#!/usr/local/bin/perl

##########################################################################
# Script: CompileSimbaJDBCClient.pl
# Description:
# Compiles the SimbaJDBClient jar file.
# Compiles the JDBCSample test program.
#
#
# Copyright (C) 1996-2010 Simba Technologies Incorporated
#
# History:
# DATE          Author      Comment
# 2009/09/10	SL			Initial creation.
# 2010/03/25    SL          Fixed compilation of JDBCSample.java.
##########################################################################

# Fixup order of log output, for sub-calls
$| = 1;

use Cwd;
use Cwd 'abs_path';

sub DoCompileSimbaJDBCClient
{
    $AllRes = 0;
    print "DoCompileSimbaJDBCClient...\n";
    if ($BuildJdbcClient)
    {
	
        LogBeginScript("DoCompileSimbaJDBCClient");

        #$SourceRootRelative	  = "..\\..\\..\\Working\\SimbaEngine\\Source";
        $SourceRootRelative	  = "$SimbaEngineWorkingRoot\\Source";    
        $JavaDSIRoot		  = "$SourceRootRelative\\DSI\\Java\\com\\simba\\dsi";
        $JDBCRoot			  = "$SourceRootRelative\\JDBC\\com\\simba";	
        $ClientServerRoot     = "$SourceRootRelative\\ClientServer";
        $JDBCClientRoot		  = "$ClientServerRoot\\JDBCClient\\com\\simba\\client";
        $SampleRoot			  = "$SourceRootRelative\\JDBC";
        
        $res = AuditExec("ant", "-f", "$ClientServerRoot\\JDBCClient\\JDBCClientDSIIIBuilder.xml", "release");
        $AllRes += $res;
        print "done\n";   
        LogEndScript("CompileSimbaJDBCClient.pl", $AllRes);
    }
    
    return $AllRes;
}

