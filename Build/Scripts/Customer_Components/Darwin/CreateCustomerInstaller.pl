#!/usr/local/bin/perl

#####################################################################
# Script: CreateCustomerInstaller.pl
# Description:
#   Create an RPM installer for 32 bit and 64 bit as requested.
#
# Written By: James Duong
#
# Copyright (C) 1996-2010 Simba Technologies Incorporated
#
# History:
# DATE          Author        Comment
# 2010/11/03    JD            Initial revision.
# 2012/09/25    HL            Adapted for Hardy.
# 
#####################################################################

#use current directory functions
use Cwd;
use Cwd 'abs_path';

# Fixup order of log output, for sub-calls
$| = 1;

sub DoCreateCustomerInstaller
{
    LogBeginScript("CreateCustomerInstaller::DoCreateCustomerInstaller");
    
    my $Res=0;
    
    if ($BuildCustomerInstaller)
    {
    
    my $PKG_InstallPath = "/opt/simba/OracleODBC";    
    my $PKG_Relative_PKGRoot = "PKGRoot";
    my $PKG_StagingRelative_BuildInstallerRoot = $ProductFileName."_BuildInstaller_".$Platform;
    
    my $PKG_WorkingPath_DriverLibDir = $DriverWorkingRoot.$_Slash.$BinRelative.$_Slash.$PlatformArchUniversalRelative;
    my $PKG_WorkingPath_DriverSetupDir = $DriverWorkingRoot.$_Slash.$SetupRelative;
    my $PKG_WorkingPath_SimbaEngineOpenSslDir = $Working_SimbaEngine_OpenSslDir.$_Slash.$PlatformArchUniversalRelative.$_Slash.$LibRelative;  
    my $PKG_WorkingPaht_InstallerDir = $DriverWorkingRoot.$_Slash.$InstallerRelative.$_Slash.$Platform;
    my $PKG_WorkingPaht_EULADir = $DriverWorkingRoot.$_Slash.$InstallerRelative.$_Slash."WiX/OracleODBCInstaller/EULA";
    my $PKG_Working_ExternalDocsDir = $DriverWorkingRoot.$_Slash.$DocsRelative.$_Slash.$ExternalRelative;
    
    my $PKG_WorkgingFileName_DriverDistributionXML = $ProductFileName."Distribution.xml";
    my $PKG_WorkgingFileName_EULA = "EULA.rtf";
    my $PKG_WorkgingFileName_Welcome = $ProductFileName."-Welcome.rtf";
    
    my $PKG_StagingPath_BuildInstallerRoot = $StagingRoot.$_Slash.$PKG_StagingRelative_BuildInstallerRoot;
    my $PKG_StagingPath_PKGRoot = $PKG_StagingPath_BuildInstallerRoot.$_Slash.$PKG_Relative_PKGRoot;
    my $PKG_Staging_InstallDir = $PKG_StagingPath_PKGRoot.$PKG_InstallPath;
    my $PKG_StagingPath_UniversalLibDir = $PKG_Staging_InstallDir.$_Slash.$LibRelative.$_Slash.$ArchUniversal;
    my $PKG_StagingPath_ErrorMessagesEnUsDir = $PKG_Staging_InstallDir.$_Slash.$ErrorMessagesRelative.$_Slash.$enUSRelative;
    my $PKG_StagingPath_SetupDir = $PKG_Staging_InstallDir.$_Slash.$SetupRelative;
    my $PKG_StagingPath_productbuild_ResourcesPath = $PKG_StagingPath_BuildInstallerRoot.$_Slash.$ProductFileName."PKGResources";
    
    my $PKG_StagingFileName_DriverDistributionXML = $PKG_WorkgingFileName_DriverDistributionXML;
    my $PKG_StagingFileName_EULA = $PKG_WorkgingFileName_EULA;
    my $PKG_StagingFileName_Welcome = $PKG_WorkgingFileName_Welcome;
    
    my @H_PKG_Staging_DirPaths = ($PKG_StagingPath_UniversalLibDir,
                                  $PKG_StagingPath_ErrorMessagesEnUsDir,
                                  $PKG_StagingPath_SetupDir,
                                  $PKG_StagingPath_productbuild_ResourcesPath);
                                                                    
    my @H_PKG_ArtifactSrcDir_ArtifactDestDir_Triples = ([$PKG_WorkingPath_DriverLibDir, $PKG_StagingPath_UniversalLibDir, ""]);
    
    my @H_PKG_ArtifactSrc_ArtifactDest_Tuples = ([$PKG_WorkingPath_SimbaEngineOpenSslDir.$_Slash.$libcryptoFileName, $PKG_StagingPath_UniversalLibDir.$_Slash.$libcryptoFileName],
                                                 [$PKG_WorkingPath_SimbaEngineOpenSslDir.$_Slash.$libcrypto1Dot0Dot0FileName, $PKG_StagingPath_UniversalLibDir.$_Slash.$libcrypto1Dot0Dot0FileName],
                                                 [$PKG_WorkingPath_SimbaEngineOpenSslDir.$_Slash.$libsslFileName, $PKG_StagingPath_UniversalLibDir.$_Slash.$libsslFileName],
                                                 [$PKG_WorkingPath_SimbaEngineOpenSslDir.$_Slash.$libssl1Dot0Dor0FileName, $PKG_StagingPath_UniversalLibDir.$_Slash.$libssl1Dot0Dor0FileName],
                                                 [$Working_SetupDir.$_Slash.$PKG_WorkingFileName_DriverConfig, $PKG_StagingPath_SetupDir.$_Slash.$PKG_StagingFileName_DriverConfig],
                                                 [$Working_SetupDir.$_Slash.$PKG_WorkingFileName_odbcinstini, $PKG_StagingPath_SetupDir.$_Slash.$PKG_StagingFileName_odbcinstini],
                                                 [$Working_SetupDir.$_Slash.$PKG_WorkingFileName_odbcini, $PKG_StagingPath_SetupDir.$_Slash.$PKG_StagingFileName_odbcini],
                                                 [$Working_Driver_ErrorMessagesEnUSDir.$_Slash.$DriverMessagesFileName, $PKG_StagingPath_ErrorMessagesEnUsDir.$_Slash.$DriverMessagesFileName],
                                                 [$Working_SimbaEngine_ErrorMessagesEnUSDir.$_Slash.$ODBCMessagesFileName, $PKG_StagingPath_ErrorMessagesEnUsDir.$_Slash.$ODBCMessagesFileName],
                                                 [$Working_SimbaEngine_ErrorMessagesEnUSDir.$_Slash.$SQLEngineMessagesFileName, $PKG_StagingPath_ErrorMessagesEnUsDir.$_Slash.$SQLEngineMessagesFileName],
                                                 [$PKG_WorkingPaht_InstallerDir.$_Slash.$PKG_WorkgingFileName_DriverDistributionXML, $PKG_StagingPath_BuildInstallerRoot.$_Slash.$PKG_StagingFileName_DriverDistributionXML],
                                                 [$PKG_WorkingPaht_InstallerDir.$_Slash.$PKG_WorkgingFileName_Welcome, $PKG_StagingPath_productbuild_ResourcesPath.$_Slash.$PKG_StagingFileName_Welcome],
                                                 [$PKG_WorkingPaht_EULADir.$_Slash.$PKG_WorkgingFileName_EULA, $PKG_StagingPath_productbuild_ResourcesPath.$_Slash.$PKG_StagingFileName_EULA],
                                                 [$PKG_Working_ExternalDocsDir.$_Slash.$UserGuideFileName, $PKG_Staging_InstallDir.$_Slash.$UserGuideFileName],
                                                 [$PKG_Working_ExternalDocsDir.$_Slash.$ReleaseNotesFileName, $PKG_Staging_InstallDir.$_Slash.$ReleaseNotesFileName]);
    
    my $PKG_Identifier = "simba.OracleODBC";
    my $PKG_InstallLocation = "/";    
    my $PKG_OutputPath_pkgbuild = $PKG_StagingPath_BuildInstallerRoot.$_Slash.$ProductFileName."_pkgbuild.pkg";    
    my $PKG_productbuild_DistributionXMLPath = $PKG_StagingPath_BuildInstallerRoot.$_Slash.$PKG_StagingFileName_DriverDistributionXML;
    my $PKG_productbuild_PackagePath = $PKG_StagingPath_BuildInstallerRoot;
    my $PKG_OutputPath_productbuild = $PKG_StagingPath_BuildInstallerRoot.$_Slash.$ProductFileName.".pkg";
    
    my $DMG_VolumnName = "Simba Impala ODBC Driver";
    my $DMG_OutputPath_hdiutil = $ProductOutputRoot.$_Slash.$ProductFileName;

    print "TODO: Simba branded installer package";
#    $Res += AuditExec("perl -pi.bak -e \"s/x.x.x.x/$VersionNumber/g\" $PKG_WorkingPaht_InstallerDir$_Slash$PKG_WorkgingFileName_DriverDistributionXML");
    
#    $Res = CreatePKG(\@H_PKG_Staging_DirPaths,
#                     \@H_PKG_ArtifactSrcDir_ArtifactDestDir_Triples,
#                     \@H_PKG_ArtifactSrc_ArtifactDest_Tuples,
#                     $PKG_StagingPath_PKGRoot,
#                     $PKG_Identifier,
#                     $VersionNumber, 
#                     $PKG_InstallLocation,
#                     $PKG_OutputPath_pkgbuild,
#                     $PKG_StagingPath_productbuild_ResourcesPath,
#                     $PKG_productbuild_DistributionXMLPath,
#                     $PKG_productbuild_PackagePath,
#                     $PKG_OutputPath_productbuild,
#                     $DMG_VolumnName,
#                     $DMG_OutputPath_hdiutil);    
    }

    LogEndScript("CreateCustomerInstaller::DoCreateCustomerInstaller", $res);
    
    return $Res;

} # DoCreateCustomerInstaller

sub CreatePKG
{
    my $Res = 0;
    
    my $PKG_Staging_DirPaths = $_[0];    
    my $PKG_ArtifactSrcDir_ArtifactDestDir_Triples = $_[1];
    my $PKG_ArtifactSrc_ArtifactDest_Tuples = $_[2];
    my $PKG_PKGRoot = $_[3];
    my $PKG_Identifier = $_[4];
    my $PKG_Version = $_[5];
    my $PKG_InstallLocation = $_[6];
    my $PKG_OutputPath_pkgbuild = $_[7];
    my $PKG_productbuild_ResourcesPath = $_[8];
    my $PKG_productbuild_DistributionXMLPath = $_[9];
    my $PKG_productbuild_PackagePath = $_[10];
    my $PKG_OutputPath_productbuild = $_[11];
    my $DMG_VolumnName = $_[12];
    my $DMG_OutputPath_hdiutil = $_[13];
    
    for my $PKG_Staging_DirPath (@$PKG_Staging_DirPaths)
    {
        $Res += EnsureDirectoryExists($PKG_Staging_DirPath);
    }
    
    for my $PKG_ArtifactSrcDir_ArtifactDestDir_Triple (@$PKG_ArtifactSrcDir_ArtifactDestDir_Triples)
    {
        $Res += CopyTree(@$PKG_ArtifactSrcDir_ArtifactDestDir_Triple[0], @$PKG_ArtifactSrcDir_ArtifactDestDir_Triple[1], @$PKG_ArtifactSrcDir_ArtifactDestDir_Triple[2]);
    }
    
    for my $PKG_ArtifactSrc_ArtifactDest_Tuple (@$PKG_ArtifactSrc_ArtifactDest_Tuples)
    {
        $Res += CopyFile(@$PKG_ArtifactSrc_ArtifactDest_Tuple[0], @$PKG_ArtifactSrc_ArtifactDest_Tuple[1]);
    }
    
    $Res += AuditExec("pkgbuild --root $PKG_PKGRoot --identifier $PKG_Identifier --version $PKG_Version --install-location $PKG_InstallLocation $PKG_OutputPath_pkgbuild");
    
    $Res += AuditExec("productbuild --identifier $PKG_Identifier --resources $PKG_productbuild_ResourcesPath --distribution $PKG_productbuild_DistributionXMLPath --package-path $PKG_productbuild_PackagePath $PKG_OutputPath_productbuild");
    
    $Res += AuditExec("hdiutil create -srcfolder $PKG_OutputPath_productbuild -volname \"$DMG_VolumnName\" $DMG_OutputPath_hdiutil");
}

1;
