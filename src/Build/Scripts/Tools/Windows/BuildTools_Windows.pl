#!/usr/local/bin/perl

# ==================================================================================================
# Script: BuildTools_Windows.pl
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

sub SetInstallerProperties
{
    require("$BuildScriptsRoot/Tools/Windows/SetInstallshieldProperties.pl");
    return DoSetInstallerProperties(@_);

} # SetInstallerProperties


sub CopyResultToProduct
{
    require("$BuildScriptsRoot/Tools/Windows/CopyInstallshieldInstallerToProduct.pl");
    return DoCopyResultToProduct(@_);

} # CopyResultToProduct


sub RenameFinalProduct
{
    require("$BuildScriptsRoot/Tools/Windows/RenameInstallshieldProduct.pl");
    return DoRenameFinalProduct(@_);

} # RenameFinalProduct


sub CreateInstaller
{
    require("$BuildScriptsRoot/Tools/Windows/CreateZipInstaller.pl");
    return DoCreateInstaller(@_);

} # CreateInstaller

sub CreateProductStructure
{
    require("$BuildScriptsRoot/Tools/Windows/CreateProductStructure.pl");
    return DoCreateProductStructure(@_);
}

sub CompileSimbaODBC
{
    require("$BuildScriptsRoot/Tools/Windows/CompileSimbaODBC.pl");
    return DoCompileSimbaODBC(@_);
    
} # CompileSimbaLib

sub CompileSimbaEngine
{
    require("$BuildScriptsRoot/Tools/Windows/CompileSimbaEngine.pl");
    return DoCompileSimbaEngine(@_);
    
} # CompileSimbaEngine

sub CompileSimbaClientServer
{
    require("$BuildScriptsRoot/Tools/Windows/CompileSimbaClientServer.pl");
    return DoCompileSimbaClientServer(@_);
    
} # CompileSimbaClientServer

sub CompileSimbaJDBCClient
{
    require("$BuildScriptsRoot/Tools/Windows/CompileSimbaJDBCClient.pl");
    return DoCompileSimbaJDBCClient(@_);
    
} # CompileSimbaJDBCClient

sub CompileSampleDSIIs
{
	require("$BuildScriptsRoot/Tools/Windows/CompileSampleDSIIs.pl");
	return DoCompileSampleDSIIs(@_);
} # CompileSampleDSIIs


sub CompileHardyDriver
{
    require("$BuildScriptsRoot/Tools/Windows/CompileHardyDriver.pl");
    return DoCompileHardyDriver(@_);
} # CompileHardyDriver


sub CompileHardyConfigDialog
{
    require("$BuildScriptsRoot/Tools/Windows/CompileHardyConfigDialog.pl");
    return DoCompileHardyConfigDialog(@_);
}

sub CompileSolution
{
    require("$BuildScriptsRoot/Tools/Windows/CompileSolution.pl");
    return DoCompileSolution(@_);
}

sub GenerateDoxygenAPIRef
{
    require("$BuildScriptsRoot/Tools/Windows/GenerateDoxygenAPIRef.pl");
    return DoGenerateDoxygenAPIRef(@_);
    
} # GenerateDoxygenAPIRef

sub UnzipInstaller
{
    require("$BuildScriptsRoot/Tools/Windows/UnzipInstaller.pl");
    return DoUnzipInstaller(@_);
}

sub SetInstallerGraphics
{
    require("$BuildScriptsRoot/Tools/Windows/SetInstallerGraphics.pl");
    return DoSetInstallerGraphics(@_);
}

sub CreateRebrandableClientInstaller
{
    require("$BuildScriptsRoot/Tools/Windows/CreateRebrandableClientInstaller.pl");
    return DoCreateRebrandableClientInstaller(@_);
}

1;
