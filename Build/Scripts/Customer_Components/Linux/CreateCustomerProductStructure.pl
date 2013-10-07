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
    
    if ($BuildCustomerProductStructure)
    {
        # Working directories
        $SenWorkingRoot       = $SimbaEngineWorkingRoot;
        $CustomerWorkingRoot  = $DriverWorkingRoot;
        $CustomerBinariesRelative = $CustomerWorkingRoot.$_Slash.$BinariesRelative;
        
        #$ICUDir32       = "$SenWorkingRoot/ThirdParty/icu/$Platform".$OSVersion."$Kernel"."_$Arch32".$CompilerLabel."/lib";
        #$ICUDir64       = "$SenWorkingRoot/ThirdParty/icu/$Platform".$OSVersion."$Kernel"."_$Arch64".$CompilerLabel."/lib";
        $OpenSSLDir32   = "$SenWorkingRoot/ThirdParty/openssl/Linux_x86/lib";
        $OpenSSLDir64   = "$SenWorkingRoot/ThirdParty/openssl/Linux_x8664/lib";
        
        $PlatformArch32 = $Platform.$OSVersion."_".$Arch32.$CompilerLabel;
        $PlatformArch64 = $Platform.$OSversion."_".$Arch64.$CompilerLabel;
        
        # Driver Output Directories
        $DriverRootDir        = $StagingRoot.$_Slash.$ProductName;
        $DriverBinDir         = $DriverRootDir.$_Slash.$BinariesRelative;
        $DriverMessagesDir    = $DriverRootDir.$_Slash.$ErrorMessagesRelative;
        $DriverSetupDir       = $DriverRootDir.$_Slash.$SetupRelative;
        $DriverLibDir         = $DriverRootDir.$_Slash."lib";
        $DriverLib32Dir       = $DriverLibDir.$_Slash."32";
        $DriverLib64Dir       = $DriverLibDir.$_Slash."64";
        
        # Create the directory structure first.
        $Res=EnsureDirectoryExists($DriverRootDir);
        $AllRes=$AllRes+$Res;
        
        $Res=EnsureDirectoryExists($DriverMessagesDir.$_Slash."en-US");
        $AllRes=$AllRes+$Res;
        
        $Res=EnsureDirectoryExists($DriverSetupDir);
        $AllRes=$Allres+$Res;
        
        # TODO: Copy the Readme file to Product root
       # CopyFile($DriverWorkingRoot.$_Slash."Readme_Linux.txt", $DriverRootDir.$_Slash."Readme.txt");
        
        # Copy binaries.
        $Res += EnsureDirectoryExists($DriverLibDir);
        $Res += EnsureDirectoryExists($DriverLib32Dir);
        $Res += CopyTree($CustomerBinariesRelative.$_Slash.$PlatformArch32, $DriverLib32Dir, "");
       # $Res += CopyFile($OpenSSLDir32.$_Slash."libcrypto.so", $DriverLib32Dir.$_Slash."libcrypto.so");
       # $Res += CopyFile($OpenSSLDir32.$_Slash."libcrypto.so.1.0.0", $DriverLib32Dir.$_Slash."libcrypto.so.1.0.0");
       # $Res += CopyFile($OpenSSLDir32.$_Slash."libssl.so", $DriverLib32Dir.$_Slash."libssl.so");
       # $Res += CopyFile($OpenSSLDir32.$_Slash."libssl.so.1.0.0", $DriverLib32Dir.$_Slash."libssl.so.1.0.0");
    #    $Res += CopyFile($DriverWorkingRoot.$_Slash."SimbaImpalaODBC.did", $DriverLib32Dir.$_Slash."SimbaImpalaODBC.did" );
        
        $Res += EnsureDirectoryExists($DriverLibDir);
        $Res += EnsureDirectoryExists($DriverLib64Dir);
        $Res += CopyTree($CustomerBinariesRelative.$_Slash.$PlatformArch64, $DriverLib64Dir, "");
      #  $Res += CopyFile($OpenSSLDir64.$_Slash."libcrypto.so", $DriverLib64Dir.$_Slash."libcrypto.so");
      #  $Res += CopyFile($OpenSSLDir64.$_Slash."libcrypto.so.1.0.0", $DriverLib64Dir.$_Slash."libcrypto.so.1.0.0");
      #  $Res += CopyFile($OpenSSLDir64.$_Slash."libssl.so", $DriverLib64Dir.$_Slash."libssl.so");
      #  $Res += CopyFile($OpenSSLDir64.$_Slash."libssl.so.1.0.0", $DriverLib64Dir.$_Slash."libssl.so.1.0.0");
    #    $Res += CopyFile($DriverWorkingRoot.$_Slash."SimbaImpalaODBC.did", $DriverLib64Dir.$_Slash."SimbaImpalaODBC.did" );
        
        # Selectively copy error message files.
        $Res += CopyFile($SenWorkingRoot.$_Slash.$ErrorMessagesRelative.$_Slash."en-US".$_Slash."ODBCMessages.xml", $DriverRootDir.$_Slash.$ErrorMessagesRelative.$_Slash."en-US".$_Slash."ODBCMessages.xml");
        $Res += CopyFile($SenWorkingRoot.$_Slash.$ErrorMessagesRelative.$_Slash."en-US".$_Slash."SQLEngineMessages.xml", $DriverRootDir.$_Slash.$ErrorMessagesRelative.$_Slash."en-US".$_Slash."SQLEngineMessages.xml");
        $Res += CopyFile($CustomerWorkingRoot.$_Slash.$ErrorMessagesRelative.$_Slash."en-US".$_Slash."ODBCMessages.xml", $DriverRootDir.$_Slash.$ErrorMessagesRelative.$_Slash."en-US".$_Slash."ODBCMessages.xml");
		$Res += CopyFile($CustomerWorkingRoot.$_Slash.$ErrorMessagesRelative.$_Slash."en-US".$_Slash."OCIMessages.xml", $DriverRootDir.$_Slash.$ErrorMessagesRelative.$_Slash."en-US".$_Slash."OCIMessages.xml");
        
        # Copy sample INI files.
        my $POSTFIX = "_Linux_RPM";
        $Res += CopyFile($DriverWorkingRoot.$_Slash."Setup".$_Slash."odbc.ini".$POSTFIX, $DriverSetupDir.$_Slash."odbc.ini");
        $Res += CopyFile($DriverWorkingRoot.$_Slash."Setup".$_Slash."odbcinst.ini".$POSTFIX, $DriverSetupDir.$_Slash."odbcinst.ini");
        $Res += CopyFile($DriverWorkingRoot.$_Slash."Setup".$_Slash."simba.oracleodbc.ini".$POSTFIX, $DriverSetupDir.$_Slash."simba.oracleodbc.ini");
    }
    
    $Allres += $Res;
    LogEndScript("DoCreateProductStructure", $Allres);
    return $Allres;
    
} # DoCreateProductStructure

1;
