#!/usr/bin/perl

# ==================================================================================================
# Script: BuildCustomerComponents.pl 
# Description:
#    Hardy Kit build specialization script
#
# Copyright (C) 1996-2010 Simba Technologies Incorporated
#
# History:
# DATE          Author      Comment
# --------------------------------------------------------------------------------------------------
# 2009/09/09    SL          Initial creation. Based off of
#                           Build_Windows_SimbaLibBinaryKit.pl from 2006 07 24
# 2009/09/22    JW          Adding Step "14. API reference generation by DoxyGen."
# 2009/09/23	SL			Added Steps 4e to compile sample drivers.  Added steps 1a, b, c
# 2010/03/25    SL          Fixed formatting: tabs -> 4 white spaces.
# 2010/03/25	MB	        Updates for 8.0.0.3 (addition of DSIIToODBC sample).  Step 1d.
# 2010/03/26    SL          Updates for 8.0.1
# 2010/05/12    JD          Rename CompileSimbaLib to CompileSimbaODBC
# 2010/08/25    VD          Adapted for customer drivers
# 2010/08/27    JD          Change script to skip building the Engine libs and to create the unix tarballs.
# 2010/09/02    JD          Scripts now call CreateProductStructure.
#
# ==================================================================================================

#use current directory functions
use Cwd;
use Cwd 'abs_path';

# Fixup order of log output, for sub-calls
$| = 1;
sub BuildCustomerComponents
{
    $FunctionName = "BuildCustomerComponents:BuildCustomerComponents";
    LogBeginScript( $FunctionName, @_);
    
    my $res = 0;
    
    if ($Platform eq $Platform_Windows)
    {
        require("$BuildScriptsRoot/Customer_Components/Windows/CompileCustomerComponents.pl");
    }
    elsif ($Platform eq $Platform_Darwin)
    {
        require("$BuildScriptsRoot/Customer_Components/Darwin/CompileCustomerComponents.pl");
    }    
    else
    {
        require("$BuildScriptsRoot/Customer_Components/Linux/CompileCustomerComponents.pl");
    }
    
    ##
    ## 1b. Copy Driver tree.
    ##
    $Res=EnsureDirectoryExists("$DriverWorkingRoot");
    $AllRes=$AllRes+$Res;    
    
    $res += CopyTree($DriverRoot, $DriverWorkingRoot, $ErrorMessagesRelative);
    $res += CopyTree($DriverRoot, $DriverWorkingRoot, $SourceRelative);
    $res += CopyTree($DriverRoot, $DriverWorkingRoot, $SetupRelative);
    $res += CopyTree($DriverRoot, $DriverWorkingRoot, $MakefilesRelative);
    $res += CopyTree($DriverRoot, $DriverWorkingRoot, "Docs");
    $res += CopyTree($DriverRoot, $DriverWorkingRoot, "Installer");
	
	LogWrite('director : $DriverRoot.$_SlashDotDot.$_SlashDotDot.$_SlashDotDot');
	LogWrite('working root : $DriverWorkingRoot.$_SlashDotDot.$_SlashDotDot.$_SlashDotDot');
	
    $res += CopyTree($DriverRoot.$_SlashDotDot.$_SlashDotDot.$_SlashDotDot, $DriverWorkingRoot.$_SlashDotDot.$_SlashDotDot.$_SlashDotDot, "ThirdParty");
	
 #   $res += CopyFile($DriverRoot.$_Slash."SimbaOracleODBC.did", $DriverWorkingRoot.$_Slash."SimbaOracleODBC.did");
    
    if ($res != 0)
    {
        LogWriteError("Copying Driver tree failed.");
        LogEndScript($FunctionName, $res);
        return 1;
    }
    
    ##
    ## 2. Set files writable
    ##

    $res = SetFilesWritable($Platform);
    if ($res != 0)
    { 
        LogWriteError("SetFilesWritable failed.");
        LogEndScript($FunctionName, $res);
        return 1;
    }
    
    ##
    ## 3. Update Version Number
    ##
    $res = UpdateVersion();
    if ($res != 0)
    {
        LogWriteError("UpdateVersion failed.");
        LogEndScript($FunctionName, $res);
        return 1;
    }
	
    ##
    ## 4. Build customer driver
    ##
    $res = CompileCustomerProject();
    if ($res != 0)
    {
        LogWriteError("CompileCustomerProject failed.");
        LogEndScript($FunctionName, $res);
        return 1;
    }
    
    ##
    ##5.a Generate Readme.pdf
    ##
    #$res = CreateReadme();
    #if ($res != 0)
    #{
    #    LogWriteError("CreateReadme failed.");
    #    LogEndScript($FunctionName, $res);
    #    return 1;
    #}
	
    ##
    ## 5.b Create output directory structure
    ##
    $res = CreateCustomerProductStructure();
    if ($res != 0)
    {
        LogWriteError("CreateCustomerProductStructure failed.");
        LogEndScript($FunctionName, $res);
        return 1;
    }
	

    ##
    ## 6. Build customer package
    ##
    $res = CreateCustomerPackage();
    if ($res != 0)
    {
        LogWriteError("CreateCustomerPackage failed.");
        LogEndScript($FunctionName, $res);
        return 1;
    }
	
    ##
    ## 7. Build customer installer
    ##
    $res = CreateCustomerInstaller();
    if ($res != 0)
    {
        LogWriteError("CreateCustomerInstaller failed.");
        LogEndScript($FunctionName, $res);
        return 1;
    }
	
    ##
    ## 9. Write Version File
    ##
 #   $res = WriteVersionFile();
    if ($res != 0)
    {
        LogWriteError("WriteVersionFile failed.");
        LogEndScript($FunctionName, $res);
        return 1;
    }

    # Calculate the MD5Sum.
    $MD5SumFile = $ProductOutputRoot.$_Slash.$OutputName.".md5sum.txt";
    WriteMD5SumsToFile($MD5SumFile, $ProductOutputRoot);

    LogEndScript($FunctionName, $res);
    return $res;	
}
