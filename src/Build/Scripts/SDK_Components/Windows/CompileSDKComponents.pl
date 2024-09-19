#!/usr/local/bin/perl

# ==================================================================================================
# Script: CompileSDKComponents.pl
# Description:
#   Wrapper functions to create layer in case we want to
#   change the underlying calls.
#
# Written By: Siuwing Tam
#
# Copyright (C) 1996-2004 Simba Technologies Incorporated
#
# History:
# DATE          Author      Comment
# --------------------------------------------------------------------------------------------------
# 2004/02/16    ST          Initial creation.
# 2005/10/06    CS          Added GetOdysseyBinaryKitBuildTimeFiles
# 2006/07/24    BT          Changes for Radicle
# 2009/09/03    SL          Updates for SQLEngineSDK 8.0
# 2009/09/22    JW          Adding GenerateDoxygenAPIRef().
# 2009/09/23	SL			Added CompileSampleDSIIs().
# 2010/05/12    JD          Renamed CompileSimbaLib to CompileSimbaODBC.
# 2010/08/25    VD          Adapted for customer drivers
# ==================================================================================================

#use current directory functions
use Cwd;
use Cwd 'abs_path';

# Fixup order of log output, for sub-calls
$| = 1;


sub CompileSimbaODBC
{
    require("$BuildScriptsRoot/SDK_Components/Windows/CompileSimbaODBC.pl");
    return DoCompileSimbaODBC(@_);
    
} # CompileSimbaODBC

sub CompileSimbaEngine
{
    require("$BuildScriptsRoot/SDK_Components/Windows/CompileSimbaEngine.pl");
    return DoCompileSimbaEngine(@_);
    
} # CompileSimbaEngine

sub CompileSimbaDotNet
{
    require("$BuildScriptsRoot/SDK_Components/Windows/CompileSimbaDotNet.pl");
    return DoCompileSimbaDotNet(@_);   
} # CompileSimbaDotNet

sub CompileSimbaCLIDSI
{
    require("$BuildScriptsRoot/SDK_Components/Windows/CompileSimbaCLIDSI.pl");
    return DoCompileSimbaCLIDSI(@_);   

} #CompileSimbaCLIDSI


sub CompileSimbaClientServer
{
    require("$BuildScriptsRoot/SDK_Components/Windows/CompileSimbaClientServer.pl");
    return DoCompileSimbaClientServer(@_);
    
} # CompileSimbaClientServer

sub CompileSimbaJDBCClient
{
    require("$BuildScriptsRoot/SDK_Components/Windows/CompileSimbaJDBCClient.pl");
    return DoCompileSimbaJDBCClient(@_);
    
} # CompileSimbaJDBCClient

sub CompileHardyConfigDialog
{
    require("$BuildScriptsRoot/SDK_Components/Windows/CompileHardyConfigDialog.pl");
    return DoCompileHardyConfigDialog(@_);
    
} # CompileSimbaJDBCClient


1;
