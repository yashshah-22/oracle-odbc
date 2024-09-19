#!/usr/bin/perl

# ==================================================================================================
# Script: BuildSDKComponents.pl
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

sub BuildSDKComponents
{
    $FunctionName = "BuildSDKComponents:BuildSDKComponents";
    LogBeginScript( $FunctionName, @_);

    my $res = 0;
        
    if ($Platform eq $Platform_Windows)
    {
        require("$BuildScriptsRoot/SDK_Components/Windows/CompileSDKComponents.pl");
    }
    elsif ($Platform eq $Platform_Darwin)
    {
        require("$BuildScriptsRoot/SDK_Components/Darwin/CompileSDKComponents.pl");
    }
    else
    {
        require("$BuildScriptsRoot/SDK_Components/Linux/CompileSDKComponents.pl");
    }

 

	
    ##
    ## 1. Copy SimbaEngine tree. 
    ##
    $Res=EnsureDirectoryExists("$SimbaEngineWorkingRoot");
    $AllRes=$AllRes+$Res;
    if($CopySimbaEngine)
	{
    $res = CopyTree($SimbaEngineRoot, $SimbaEngineWorkingRoot, $ErrorMessagesRelative);
    $res = CopyTree($SimbaEngineRoot, $SimbaEngineWorkingRoot, $SolutionsRelative);
    $res = CopyTree($SimbaEngineRoot, $SimbaEngineWorkingRoot, $IncludeRelative);
    $res = CopyTree($SimbaEngineRoot, $SimbaEngineWorkingRoot, $LibRelative);
    $res = CopyTree($SimbaEngineRoot, $SimbaEngineWorkingRoot, $SourceRelative);
    $res = CopyTree($SimbaEngineRoot, $SimbaEngineWorkingRoot, $ThirdPartyRelative);
    $res = CopyTree($SimbaEngineRoot, $SimbaEngineWorkingRoot, $MakefilesRelative);
	$res = CopyTree($SimbaEngineRoot, $SimbaEngineWorkingRoot, $BinariesRelative);
	$res = CopyTree($SimbaEngineRoot, $SimbaEngineWorkingRoot, "bamboo");
	$res = CopyTree($SimbaEngineRoot, $SimbaEngineWorkingRoot, "TestTools");
    }
    if ($res != 0)
    {
        LogWriteError("Copying SimbaEngine tree failed.");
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
    ## 3. Compile SimbaODBC
    ##

    $res = CompileSimbaODBC();
    if ($res != 0)
    { 
        LogWriteError("CompileSimbaODBC failed.");
        LogEndScript($FunctionName, $res);
        return 1;
    }
  
    ## 
    ## 4. Compile SimbaEngine
    ##
  
    $res = CompileSimbaEngine();
    if ($res != 0)
    {
        LogWriteError("CompileSimbaEngine failed.");
        LogEndScript($FunctionName, $res);
        return 1;
    }
   
    LogEndScript($FunctionName, $res);
    return $res;
}

      

