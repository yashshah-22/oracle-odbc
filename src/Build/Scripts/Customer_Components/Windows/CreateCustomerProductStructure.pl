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

# Copy error messages from a source path to a target path for a given locale.
sub CopyErrorMessages
{
    my $SDKSourceDir    = $_[0];
    my $DriverSourceDir = $_[1];
    my $TargetDir       = $_[2];
    my $Locale          = $_[3];
    
    my $Res = EnsureDirectoryExists($TargetDir.$_Slash.$Locale);
    $Res += CopyFile($DriverSourceDir.$_Slash.$Locale.$_Slash."ODBCMessages.xml", $TargetDir.$_Slash.$Locale.$_Slash."ODBCMessages.xml");
    $Res += CopyFile($SDKSourceDir.$_Slash.$Locale.$_Slash."ODBCMessages.xml", $TargetDir.$_Slash.$Locale.$_Slash."ODBCMessages.xml");
    $Res += CopyFile($SDKSourceDir.$_Slash.$Locale.$_Slash."SQLEngineMessages.xml", $TargetDir.$_Slash.$Locale.$_Slash."SQLEngineMessages.xml");
    
    return $Res;
}

sub DoCreateCustomerProductStructure
{
    LogBeginScript("DoCreateProductStructure");

    # Working directories
    $SenWorkingRoot       = $SimbaEngineWorkingRoot;
    $CustomerWorkingRoot  = $DriverWorkingRoot;
    $CustomerBinariesRelative = $CustomerWorkingRoot.$_Slash.$BinariesRelative;
    $CustomerInstallerRelative = $CustomerWorkingRoot.$_Slash."Installer";

    # Driver Output Directories
    $PayloadRootDir        = $StagingRoot.$_Slash."Payload";
    $DriverMessagesDir    = $DriverRootDir.$_Slash.$ErrorMessagesRelative;
    $DriverSetupDir       = $DriverRootDir.$_Slash.$SetupRelative;

    # Create the directory structure first.
    $Res=EnsureDirectoryExists($PayloadRootDir);
    $AllRes=$AllRes+$Res;

    $AllRes=$AllRes+$Res;

    if($BuildCustomerProductStructure)
    {
        # Copy files from working to staging

        # Copy binaries.
        $Res += EnsureDirectoryExists($DriverRootDir);
        $Res += EnsureDirectoryExists($DriverRootDir.$_Slash."lib");

        if($Build32BitDriver)
        {
            $Target32bitBinariesDir = $PayloadRootDir.$_Slash."lib".$_Slash."32";
            $Res += EnsureDirectoryExists($Target32bitBinariesDir);

            $Res += CopyFile($CustomerBinariesRelative.$_Slash."Win32".$_Slash."Release".$_Slash."OracleODBC.dll",   $Target32bitBinariesDir.$_Slash."OracleODBC.dll");
            $Res += CopyFile($CustomerBinariesRelative.$_Slash."Win32".$_Slash."Release".$_Slash."simbaicuin38_32.dll", $Target32bitBinariesDir.$_Slash."simbaicuin38_32.dll");
            $Res += CopyFile($CustomerBinariesRelative.$_Slash."Win32".$_Slash."Release".$_Slash."simbaicudt38_32.dll", $Target32bitBinariesDir.$_Slash."simbaicudt38_32.dll");
            $Res += CopyFile($CustomerBinariesRelative.$_Slash."Win32".$_Slash."Release".$_Slash."simbaicuuc38_32.dll", $Target32bitBinariesDir.$_Slash."simbaicuuc38_32.dll");
			$Res += CopyFile($CustomerBinariesRelative.$_Slash."Win32".$_Slash."Release".$_Slash."oci.dll", $Target32bitBinariesDir.$_Slash."oci.dll");
			$Res += CopyFile($CustomerBinariesRelative.$_Slash."Win32".$_Slash."Release".$_Slash."ocijdbc11.dll", $Target32bitBinariesDir.$_Slash."ocijdbc11.dll");
			$Res += CopyFile($CustomerBinariesRelative.$_Slash."Win32".$_Slash."Release".$_Slash."ociw32.dll", $Target32bitBinariesDir.$_Slash."ociw32.dll");
			$Res += CopyFile($CustomerBinariesRelative.$_Slash."Win32".$_Slash."Release".$_Slash."orannzsbb11.dll", $Target32bitBinariesDir.$_Slash."orannzsbb11.dll");
			$Res += CopyFile($CustomerBinariesRelative.$_Slash."Win32".$_Slash."Release".$_Slash."oraocci11.dll", $Target32bitBinariesDir.$_Slash."oraocci11.dll");
			$Res += CopyFile($CustomerBinariesRelative.$_Slash."Win32".$_Slash."Release".$_Slash."oraociei11.dll", $Target32bitBinariesDir.$_Slash."oraociei11.dll");
       #     $Res += CopyFile($CustomerBinariesRelative.$_Slash."Win32".$_Slash."Release".$_Slash."SimbaOracleODBC.did", $Target32bitBinariesDir.$_Slash."SimbaOracleODBC.did");
            
            # SASL Plugins
          #  $Res += CopyTree($CustomerBinariesRelative.$_Slash."Win32".$_Slash."Release", $Target32bitBinariesDir, "sasl2");
        }

        if($Build64BitDriver)
        {	
            $Target64bitBinariesDir = $PayloadRootDir.$_Slash."lib".$_Slash."64";
            $Res += EnsureDirectoryExists($Target64bitBinariesDir);

            $Res += CopyFile($CustomerBinariesRelative.$_Slash."x64".$_Slash."Release".$_Slash."OracleODBC.dll", $Target64bitBinariesDir.$_Slash."OracleODBC.dll");
            $Res += CopyFile($CustomerBinariesRelative.$_Slash."x64".$_Slash."Release".$_Slash."simbaicuin38_64.dll", $Target64bitBinariesDir.$_Slash."simbaicuin38_64.dll");
            $Res += CopyFile($CustomerBinariesRelative.$_Slash."x64".$_Slash."Release".$_Slash."simbaicudt38_64.dll", $Target64bitBinariesDir.$_Slash."simbaicudt38_64.dll");
            $Res += CopyFile($CustomerBinariesRelative.$_Slash."x64".$_Slash."Release".$_Slash."simbaicuuc38_64.dll", $Target64bitBinariesDir.$_Slash."simbaicuuc38_64.dll");
            $Res += CopyFile($CustomerBinariesRelative.$_Slash."x64".$_Slash."Release".$_Slash."oci.dll", $Target64bitBinariesDir.$_Slash."oci.dll");
			$Res += CopyFile($CustomerBinariesRelative.$_Slash."x64".$_Slash."Release".$_Slash."ocijdbc11.dll", $Target64bitBinariesDir.$_Slash."ocijdbc11.dll");
			$Res += CopyFile($CustomerBinariesRelative.$_Slash."x64".$_Slash."Release".$_Slash."ociw32.dll", $Target64bitBinariesDir.$_Slash."ociw32.dll");
			$Res += CopyFile($CustomerBinariesRelative.$_Slash."x64".$_Slash."Release".$_Slash."orannzsbb11.dll", $Target64bitBinariesDir.$_Slash."orannzsbb11.dll");
			$Res += CopyFile($CustomerBinariesRelative.$_Slash."x64".$_Slash."Release".$_Slash."oraocci11.dll", $Target64bitBinariesDir.$_Slash."oraocci11.dll");
			$Res += CopyFile($CustomerBinariesRelative.$_Slash."x64".$_Slash."Release".$_Slash."oraociei11.dll", $Target64bitBinariesDir.$_Slash."oraociei11.dll");
        #    $Res += CopyFile($CustomerBinariesRelative.$_Slash."x64".$_Slash."Release".$_Slash."SimbaOracleODBC.did", $Target64bitBinariesDir.$_Slash."SimbaOracleODBC.did");

            # SASL Plugins
           # $Res += CopyTree($CustomerBinariesRelative.$_Slash."x64".$_Slash."Release", $Target64bitBinariesDir, "sasl2");
        }

        # Copy error message files.
        $Res += CopyErrorMessages($SenWorkingRoot.$_Slash.$ErrorMessagesRelative, $CustomerWorkingRoot.$_Slash.$ErrorMessagesRelative, $PayloadRootDir.$_Slash.$ErrorMessagesRelative, "en-US");


        # Copy documentation.
      #  $Res += CopyFile($DriverWorkingRoot.$_Slash."Docs".$_Slash."External".$_Slash."Release Notes.pdf", $PayloadRootDir.$_Slash."Release Notes.pdf");
      #  $Res += CopyFile($DriverWorkingRoot.$_Slash."Docs".$_Slash."External".$_Slash."Simba ODBC Driver for Cloudera Impala Install Guide.pdf", $PayloadRootDir.$_Slash."Simba ODBC Driver for Cloudera Impala Install Guide.pdf");

        # Generate the WiX installer Config.DriverVersion.wxi file.
        open(WIXDRIVERVERSIONFILE, '>', $PayloadRootDir.$_Slash.$WiXDriverVersionWxiFileName) or die $!;
        
        print WIXDRIVERVERSIONFILE "<?xml version=\"1.0\" encoding=\"utf-8\"?>\n";
        print WIXDRIVERVERSIONFILE "<Include>\n";
        print WIXDRIVERVERSIONFILE "  <!-- The driver version number. -->\n";
        print WIXDRIVERVERSIONFILE "  <?define MajorVersion = \"$VersionMajor\"?>\n";
        print WIXDRIVERVERSIONFILE "  <?define MinorVersion = \"$VersionMinor\"?>\n";
        print WIXDRIVERVERSIONFILE "  <?define BuildNumber = \"$BuildNumber\"?>\n";
        print WIXDRIVERVERSIONFILE "  <?define HotFixNumver = \"$HotFixNumber\"?>\n";
        print WIXDRIVERVERSIONFILE "  <?define Version = \"\$(var.MajorVersion).\$(var.MinorVersion).\$(var.BuildNumber).\$(var.HotFixNumver)\"?>\n";
        print WIXDRIVERVERSIONFILE "  <?define MajorDotMinorVersion = \"\$(var.MajorVersion).\$(var.MinorVersion)\"?>\n";
        print WIXDRIVERVERSIONFILE "</Include>";
        
        close(WIXDRIVERVERSIONFILE);
    }

    return $Res + $Allres;

} # DoCreateProductStructure

1;
