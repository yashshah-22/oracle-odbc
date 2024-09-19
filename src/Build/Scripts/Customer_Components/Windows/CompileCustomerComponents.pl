#!/usr/local/bin/perl

# ==================================================================================================
# Script: CompileCustomerComponents.pl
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


sub CompileCustomerProject
{
    require("$BuildScriptsRoot/Customer_Components/Windows/CompileCustomerProject.pl");
    return DoCompileCustomerProject(@_);

} # CompileCustomerProject

sub CreateCustomerPackage
{
    require("$BuildScriptsRoot/Customer_Components/Windows/CreateCustomerPackage.pl");
    return DoCreateCustomerPackage(@_);

} # CreateCustomerPackage

sub CreateCustomerProductStructure
{
    require("$BuildScriptsRoot/Customer_Components/Windows/CreateCustomerProductStructure.pl");
    return DoCreateCustomerProductStructure(@_);

} # CreateCustomerProductStructure

sub CreateCustomerInstaller
{
    require("$BuildScriptsRoot/Customer_Components/Windows/CreateCustomerInstaller.pl");
    return DoCreateCustomerInstaller(@_);

} # CreateCustomerInstaller

sub WriteVersionFile
{
    require("$BuildScriptsRoot/Customer_Components/Windows/WriteVersionFile.pl");
    return DoWriteVersionFile(@_);

} # CreateCustomerInstaller

sub CreateReadme
{
    require("$BuildScriptsRoot/Customer_Components/Windows/CreateReadme.pl");
    return DoCreateReadme(@_);
} # CreateReadme

1;
