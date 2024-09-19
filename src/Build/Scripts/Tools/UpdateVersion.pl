#!/usr/bin/perl

########################################################################
# Script: AuditExec.pl
# Description:
# This script runs the program as specified by the input parameters
#
# Written By: Vladimir Samokhin
#
# Copyright (C) 1996-2004 Simba Technologies Incorporated
#
# History:
# DATE          Author      Comment
# 2004/02/06    ST          Update header, fix call to AuditExec
#                           when passing in a command with no args
# 2004/02/10    VS          Fixed command args - passed as an array 
# 2004/02/13    ST          Redo layout and remove package usage
# 2006/07/21    BT          Changes for Radicle
# 
#######################################################################

# Fixup order of log output, for sub-calls
$| = 1;

sub DoUpdateVersion
{

  LogBeginScript("DoUpdateVersion");
  my $res=0;
  my $path="";
  
 
  

 
  LogEndScript("DoUpdateVersion",$res);
  return $res;

} # AuditExec

1;
