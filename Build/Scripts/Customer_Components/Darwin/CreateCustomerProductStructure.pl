#!/usr/bin/perl

#####################################################################
# Script: CreateProductStructure.pl
# Description:
#   Creates the RainStor Product Structure
#
# Written By: James Duong
#
# Copyright (C) 2010 Simba Technologies Incorporated
#
# History:
# DATE          Author      Comment
# 2010/09/02    JD          Initial creation. Repurposed for RainStor.
# 2010/09/14    VD          Added RainStor Server.
#
#####################################################################

#use current directory functions
use Cwd;
use Cwd 'abs_path';

# Fixup order of log output, for sub-calls
$| = 1;

sub DoCreateCustomerProductStructure
{
    LogBeginScript("DoCreateProductStructure");
    
    $Res=0;
    $AllRes=0;
    
	# Working directories
	$SenWorkingRoot       = $SimbaEngineWorkingRoot;
	$CustomerWorkingRoot  = $DriverWorkingRoot;
	$CustomerBinariesRelative = $CustomerWorkingRoot.$_Slash.$BinariesRelative;
	
	$OpenSSLDir   = "$SenWorkingRoot/ThirdParty/openssl/Darwin_universal/lib";
	
	# Driver Output Directories
	$DriverRootDir        = $StagingRoot.$_Slash.$I_VendorDirRelative.$_Slash.$I_DriverDirRelative;
	$DriverBinDir         = $DriverRootDir.$_Slash.$BinariesRelative;
	$DriverMessagesDir    = $DriverRootDir.$_Slash.$ErrorMessagesRelative;
	$DriverSetupDir       = $DriverRootDir.$_Slash.$SetupRelative;
	$DriverLibDir         = $DriverRootDir.$_Slash."lib";
	
	# Create the directory structure first.
	$Res=EnsureDirectoryExists($DriverRootDir);
	$AllRes=$AllRes+$Res;
	
	$Res=EnsureDirectoryExists($DriverMessagesDir.$_Slash."en-US");
	$AllRes=$AllRes+$Res;
	
	$Res=EnsureDirectoryExists($DriverSetupDir);
	$AllRes=$Allres+$Res;
	
	# TODO: Copy the Readme file to Product root
	CopyFile($DriverWorkingRoot.$_Slash."Readme_Linux.txt", $DriverRootDir.$_Slash."Readme.txt");
	
	# Copy binaries.
	$Res += EnsureDirectoryExists($DriverLibDir);
	$Res += CopyTree($CustomerBinariesRelative.$_Slash."Darwin_universal", $DriverLibDir, "");
	$Res += CopyFile($OpenSSLDir.$_Slash."libcrypto.dylib", $DriverLibDir.$_Slash."libcrypto.dylib");
	$Res += CopyFile($OpenSSLDir.$_Slash."libcrypto.1.0.0.dylib", $DriverLibDir.$_Slash."libcrypto.1.0.0.dylib");
	$Res += CopyFile($OpenSSLDir.$_Slash."libssl.dylib", $DriverLibDir.$_Slash."libssl.dylib");
	$Res += CopyFile($OpenSSLDir.$_Slash."libssl.1.0.0.dylib", $DriverLibDir.$_Slash."libssl.1.0.0.dylib");
#	$Res += CopyFile($DriverWorkingRoot.$_Slash."SimbaOracleODBC.did", $DriverLibDir.$_Slash."SimbaOracleODBC.did" );
	
	# Selectively copy error message files.
	$Res += CopyFile($SenWorkingRoot.$_Slash.$ErrorMessagesRelative.$_Slash."en-US".$_Slash."ODBCMessages.xml", $DriverRootDir.$_Slash.$ErrorMessagesRelative.$_Slash."en-US".$_Slash."ODBCMessages.xml");
	$Res += CopyFile($SenWorkingRoot.$_Slash.$ErrorMessagesRelative.$_Slash."en-US".$_Slash."SQLEngineMessages.xml", $DriverRootDir.$_Slash.$ErrorMessagesRelative.$_Slash."en-US".$_Slash."SQLEngineMessages.xml");
	$Res += CopyFile($CustomerWorkingRoot.$_Slash.$ErrorMessagesRelative.$_Slash."en-US".$_Slash."ODBCMessages.xml", $DriverRootDir.$_Slash.$ErrorMessagesRelative.$_Slash."en-US".$_Slash."ODBCMessages.xml");
	
	# Copy sample INI files.
	my $POSTFIX = "_Darwin_TarBall";
	$Res += CopyFile($DriverWorkingRoot.$_Slash."Setup".$_Slash."odbc.ini".$POSTFIX, $DriverSetupDir.$_Slash."odbc.ini");
	$Res += CopyFile($DriverWorkingRoot.$_Slash."Setup".$_Slash."odbcinst.ini".$POSTFIX, $DriverSetupDir.$_Slash."odbcinst.ini");
	$Res += CopyFile($DriverWorkingRoot.$_Slash."Setup".$_Slash."simba.OracleODBC.ini".$POSTFIX, $DriverSetupDir.$_Slash."simba.OracleODBC.ini");
    
    $Allres += $Res;
    LogEndScript("DoCreateProductStructure", $Allres);
    return $Allres;
    
} # DoCreateProductStructure

1;
