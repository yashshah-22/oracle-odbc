#!/usr/bin/perl

#####################################################################
# Script: Platform.pl
# Description:
#   Routines related to getting and setting the platform type
#   Need to call this before logging takes place because the
#   log file depends on the $Platform setting.
#
# Written By: Siuwing Tam
#
# Copyright (C) 1996-2004 Simba Technologies Incorporated
#
# History:
# DATE          Author        Comment
# 2004/02/16    ST            Initial creation.
# 2004/11/15    CS            Added Solaris Checking
# 2008/07/07    SL	      Added AIX Checking
# 2008/08/15	SL	      Added HPUX Checking
# 2013/09/27    EZ        Modifications specific to the Oracle driver
#
#####################################################################

#use current directory functions
use Cwd;
use Cwd 'abs_path';
use File::Spec;
use POSIX;

# Fixup order of log output, for sub-calls
$| = 1;


##############################################################################
#   Parameters:
#     <Product_Name> <ComponentName> <Version> [{<Build_Settings>}]
#      
##############################################################################.

# Test to see if we have correct parameters
if (!defined($ARGV[4]))  #Compiler=VS2010
{
    print ("**** ERROR, Incorrect Parameters ****\n");
    print ("Usage:\n");
    print ("   <Product_Name> <ComponentName> <Build_Label> [{<Build_Settings>}]\n");
    print ("\n");
    print ("<Product_Name>     : The name to apply to the build product. This value will also appear in the installshield installer. \n");
    print ("<ComponentName>    : The ComponentName to use: Driver.\n");
    print ("<Build_Label>      : Specifies the Perforce label to use for this build\n");
    print ("<Build_Settings>   : Key-value pairs separated by an equal sign for build settings. Separate pairs by spaces.\n");
    print ("                     Valid options include:\n");
    print ("                       * Compiler : specifies compiler. Values: Net2005, Net2008, VS2010\n");
    print ("                       * Eval  : specifies an evaluation build. Value: Eval\n");
    die(-1);
}

if ($ARGV[4] ne "Release" &&
    $ARGV[4] ne "RTU")
{
    die "Invalid release type. Should be 'Release' or 'RTU'.";
}    

#####################################################################
# Helper function for adding an environment variable and
# printing it to the screen.
# Param 0: environment variable name.
# Param 1: environment variable value.
#####################################################################
sub AddEnvironmentVariable
{
    my $envVariableName = $_[0];
    my $envVariableValue = $_[1];
    
    # Set the environment variable 'SIMBAENGINE_DIR' to use the source from the label.
    $ENV{$envVariableName} = $envVariableValue;

    if ($Platform ne $Platform_Windows)
    {
        #Escape spaces so that make will work. 
        $ENV{$envVariableName} =~ s/ /\\ /g;
    }   

    print "$envVariableName is: $ENV{$envVariableName}\n";
}

#####################################################################
#
# Define initial globals
#
#####################################################################

$ProductName        = $ARGV[0];   #OracleODBCDriver
$ComponentName      = $ARGV[1];   #Driver
$BuildLabel         = $ARGV[2];   #
$Compiler           = $ARGV[3];
$ReleaseType        = $ARGV[4];


#$DescriptiveComponentName = $ComponentName;
#$DescriptiveComponentName =~ s/SimbaEngineSDK//;


#####################################################################
#
# Build Build_Settings hash
#
#####################################################################

%BuildSettings = ();
$BuildSettingsString = "";

sub ParseArg
{
  my @list = split(/=/, "@_");
  $BuildSettings{$list[0]} = $list[1];
}

for($i = 2; $i <= $#ARGV; $i++)
{
  ParseArg($ARGV[$i]);
  $BuildSettingsString = $BuildSettingsString . "_" . $ARGV[$i];
}

$BuildSettingsString =~ s/=/-/g;


#####################################################################
#
# Define Build Types
#
#####################################################################
$Build_SERVER       = "Server";
$Build_CLIENT       = "Client";
$Build_SERVER       = "Driver";


#####################################################################
#
# Check for Valid Build Types
#
#####################################################################
if (!(($ComponentName eq $Build_SERVER) ||
      ($ComponentName eq $Build_CLIENT) ||
      ($ComponentName eq $Build_DRIVER)) )
{
    die "**** ERROR, Build type must be:\n   \t $Build_SERVER        \t (Server)\n" .
                                             "\t $Build_CLIENT    \t (Client)\n";
}


#####################################################################
# Set the platform type
# Must set the platform before logging takes
# place since logging makes use of $Platform
#####################################################################
require('Platform.pl');
my $platform_result = DoSetPlatform();
if ($platform_result < 0)
  {
    die "Failed to set the platform type.\n";
  }
  
#####################################################################
# Define Initial Oracle-specific globals.
#####################################################################

$I_Vendor = 'Simba';
$I_VendorDirRelative = 'simba';
$I_DriverDirRelative = 'oracleodbc';
$I_ProductName = "${I_Vendor} Oracle ODBC Driver";
$I_ProductFileName = "${I_Vendor}OracleODBC";

$I_DriverIDFilename = 'SimbaOracleODBC.did';
$I_DriverMessagesFilename = 'ODBCMessages.xml';


#####################################################################
# Set the Compiler and Compiler Label (for output file name and 3rd party libs)
#####################################################################
$Compiler = $BuildSettings{'Compiler'};  
$CompilerLabel = "";
$ENV{'USE_GCC'} = 0;
if ($Compiler eq "gcc" )
{
    $ENV{'USE_GCC'} = 1;
    if (($Platform eq $Platform_AIX) || ($Platform eq $Platform_Solaris))
    {
        $CompilerLabel = "_$Compiler";
    }
}   

if ($Platform eq $Platform_Windows) 
{
    $CompilerLabel = "_$Compiler";
}

    


#$VersionString = "$VersionMajor.$VersionMinor.$VersionRevision.$VersionHotFix";
#$ShortVersionString = "$VersionMajor.$VersionMinor";
#$MediumVersionString = "$VersionMajor.$VersionMinor.$VersionRevision";


# Relative Paths
#
$BinariesRelative       = "Bin";
$CppUnitsRelative       = "CPPUnits";
$ErrorMessagesRelative  = "ErrorMessages";
$IncludeRelative        = "Include";
$LibRelative            = "Lib";
$MakefilesRelative      = "Makefiles";
$SolutionsRelative      = "Solutions";
$SourceRelative         = "Source";
$ThirdPartyRelative     = "ThirdParty";
$DocumentationRelative  = "Documentation";
$SetupRelative          = "Setup";

$_Slash = "/";


$BuildStartPath = getcwd();
if ($Platform eq $Platform_Windows) 
{
    $BuildStartPath =~ s/\//\\/g;
    $_Slash         = "\\";
}
$_SlashDotDot = $_Slash."..";

$BuildRoot          = File::Spec->rel2abs(abs_path($BuildStartPath.$_SlashDotDot.$_SlashDotDot));
$BuildScriptsRoot   = $BuildRoot.$_Slash."Scripts";

$SimbaEngineDepot   = $BuildRoot.$_SlashDotDot.$_SlashDotDot.$_SlashDotDot.$_SlashDotDot.$_SlashDotDot.$_SlashDotDot.$_Slash."SimbaEngine";
$DriverDepot        = $BuildRoot.$_SlashDotDot.$_SlashDotDot.$_SlashDotDot.$_SlashDotDot.$_SlashDotDot.$_SlashDotDot.$_Slash."Drivers";
$LicenseDepot       = $BuildRoot.$_SlashDotDot.$_SlashDotDot.$_SlashDotDot.$_SlashDotDot.$_SlashDotDot.$_SlashDotDot.$_Slash."SimbaShared".$_Slash."Licensing";
$ThirdPartyDepot    = $BuildRoot.$_SlashDotDot.$_SlashDotDot.$_SlashDotDot.$_SlashDotDot.$_SlashDotDot.$_SlashDotDot.$_Slash."ThirdParty";


# These variables may change from one build to the other. 
$DriverName             = "OracleODBC";
$SimbaEngineBranch      = "Maintenance".$_Slash."9.1";
#########################################################################################################
$DriverBranch           = $DriverName.$_Slash."Maintenance".$_Slash."1.0".$_Slash."Product";
                                                                  #
                                                                                                                                                                                                                                                                      #
$SimbaEngineRoot        = $SimbaEngineDepot.$_Slash.$SimbaEngineBranch.$_Slash."Product";                                                                        #
$DriverRoot             = $DriverDepot.$_Slash.$DriverBranch;           
$SoqlEngineRoot         =  $DriverDepot.$_Slash.$SoqlEngineBranch;                                                                                                   # 
                                                                                                                                                               #                                                                                             #
$StagingRoot            = $BuildRoot.$_Slash."Staging";                                                                                                    #
$WorkingRoot            = $BuildRoot.$_Slash."Working";                                                                                                    #
                                                                                                 
$SimbaEngineWorkingRoot = $WorkingRoot.$_Slash."SimbaEngine";                                                                                              #
$DriverWorkingRoot      = $WorkingRoot.$_Slash."Drivers".$_Slash.$DriverName;                                                                              #
                                                                                                                                                               #
$InstallerRoot              = $BuildRoot.$_Slash."Installer";                                                                                                      #
$ProductOutputRoot          = $BuildRoot.$_Slash."Product";                                                                                                        #
$DocumentationRoot          = $BuildRoot.$_Slash."Documentation";                                                                                                  #
$ProductDocumentationRoot   = $WorkingRoot.$_Slash."Documentation";                                                                                              #

$LicenseBranch          = "Trunk";
$LicenseRoot            = $LicenseDepot.$_Slash.$LicenseBranch;

################################################################################################################################################################


#####################################################################
#
# Variable Definitions
#
#####################################################################

# Build version
#
$version_file_path=$DriverDepot.$_Slash.$DriverBranch.$_Slash."$DriverName-version.txt";
print "version file: $version_file_path";
open(VERSION_FILE,"$version_file_path")|| die "Can not open version file\n";
my @temp=split(/ /,<VERSION_FILE>);
my $temp=$temp[1];
chomp($temp);
$VersionNumber=$temp;
my @version=split(/\./,$VersionNumber);
$VersionMajor=$version[0];       
$VersionMinor=$version[1];
$BuildNumber=$version[2];
$HotFixNumber=$version[3];         
print "$v\n";
$temp=~s/\./\,/g;
$VersionNumberWithComma=$temp;
print "$w\n";

@temp=split(/ /,<VERSION_FILE>);
$Release=$temp[1];
chomp($Release);
print "Release: $Release\n";

close VERSION_FILE;

$WiXDriverVersionWxiFileName = "Config.DriverVersion.wxi";

print "BuildRoot is: $BuildRoot \n";
print "SimbaEngineDepot is: $SimbaEngineDepot \n";
print "DriverDepot is: $DriverDepot \n";
print "SimbaEngineRoot is: $SimbaEngineRoot \n";
print "ThirdPartyDepot is: $ThirdPartyDepot \n";
print "LicenseDepot is: $LicenseDepot \n";
print "LicenseRoot is: $LicenseRoot \n";
print "DriverRoot is: $DriverRoot \n";
print "CompilerLabel is: $Compilerlabel \n";
print "Product Version is $VersionNumber \n";
print "Product Version is $VersionNumberWithComma \n";
print "Product VersionMajor is $VersionMajor \n";
print "Product VersionMinor is $VersionMinor \n";


# Determine which components to build###########################################################################################################################
#$Build32BitClient   = 0;                                                                                                                                       #
#$Build64BitClient   = 0;                                                                                                                                       #
#$Build32BitServer   = 0;  
#$Build64BitServer   = 0;                                                                                                                                       #
$Build32BitEngine   = 1;                               
$Build64BitEngine   = 1;                                
$Build32BitOdbc     = 1;                                
$Build64BitOdbc     = 1; 
$Build32BitDriver   = 1;
$Build64BitDriver   = 1;                          
$BuildCustomerProductStructure = 1;
$BuildCustomerPackage = 1;
$BuildCustomerInstaller = 1;  
$BuildCustomerExeInstaller = 0;  
$BuildCustomerWiXInstaller = 1;  
$WriteVersionFile = 1;
$CopySimbaEngine = 1;
$CopySalesforce = 1;  
#$BuildJdbcClient    = 0;                                
#$BuildConfigDialog  = 0;                 
#$BuildParserGen     = 0;                                

if (($Platform ne $Platform_Windows) and
    ($Platform ne $Platform_Linux) and
    ($Platform ne $Platform_Darwin))    
{
    print "Unsupported platform. Only Windows, Linux, and Darwin are supported for the Salesforce project.\n";
    exit -1;
}

 
# Set the environment variable 'SIMBAENGINE_DIR' to use the source from the label.
AddEnvironmentVariable('SIMBAENGINE_DIR', $SimbaEngineWorkingRoot);
$ArchiveRoot = "$SimbaEngineWorkingRoot";  

AddEnvironmentVariable('THIRDPARTY_DIR', $ThirdPartyDepot);

# Set the licensing directory if applicable
if ($ReleaseType eq "RTU")
{
    AddEnvironmentVariable('SIMBALICENSE_DIR', $LicenseRoot);
}
  
if ($Platform eq $Platform_Windows) 
{ 
# Include GNUWin32 directory in the path
$ENV{'PATH'} = "$WorkingRoot\\SimbaEngine\\ThirdParty\\BuildTools\\GnuWin32\\bin;".$ENV{'PATH'};
}




#####################################
#
# Variables that depend on $Platform
#
#####################################

$BuildDateTime = POSIX::strftime("%Y_%m_%d_%H_%M_%S", localtime);

$BuildFlavour = $Platform . "_" . $ComponentName;

if ($ReleaseType eq "RTU")
{
    $RelSuffix = "_RTU";
}
else
{
    $RelSuffix = "";
}

if ($Platform eq $Platform_Windows) 
{
    $OutputName = $ProductName . "_" . $Platform . $CompilerLabel . "_" . $VersionNumber  . $RelSuffix. "[" . $BuildLabel . "_" . $BuildDateTime . "]";
}
# special case for *NIX kits with custom kernels.
elsif ($Kernel)
{
    $OutputName = $ProductName . "_" . $Platform . "-" . $Kernel . "-" . $CompilerLabel. "_" . $VersionNumber  . $RelSuffix. "[" . $BuildLabel . "_" . $BuildDateTime . "]";
}
else
{
    $OutputName = $ProductName . "_" . $Platform . $OSVersion . "-" . $CompilerLabel . "_" . $VersionNumber  . $RelSuffix. "[" . $BuildLabel . "_" . $BuildDateTime . "]";
}

print "OutputName is: $OutputName \n";

#####################################################################
#
# Log File Settings
#
#####################################################################

if ($Platform eq $Platform_Windows) 
{
  $LogFile = "$ProductOutputRoot\\$OutputName.log";
  $OutputFile = "$ProductOutputRoot\\$OutputName.exe";
}
else 
{
  $LogFile = "$ProductOutputRoot/$OutputName.log";
  $OutputFile = "$ProductOutputRoot/$OutputName.tar.gz";
}


#####################################################################
#
# Create required directories
#
#####################################################################

require("$BuildScriptsRoot/Tools/BuildTools.pl");
$AllRes = 0;
$Res = CreateRequiredDirectories();
$AllRes=$AllRes+$Res;


#####################################################################
#
# Open log file
#
#####################################################################

$LogOutputToScreen = "NO"; # YES to have logging sent to the screen instead of a file or NO.
require("LogOutput.pl");
OpenLog($LogFile);
LogBeginScript("Build.pl", @ARGV);

print "CompilerLabel is $Compilerlabel \n";
LogWriteArgument("Compilerlabel", $Compilerlabel);

#####################################################################
#
# BeginBuild call
# BeginBuild function exists in each BuildComponentName 
#   (eg: Build_Windows_SimbaEngineSDK.pl) file,
#   and is different in each one.
#
#####################################################################

#require("$BuildScriptsRoot/Main/Build_".$ProductName.".pl");
#BeginBuild();

require("$BuildScriptsRoot/SDK_Components/BuildSDKComponents.pl");
BuildSDKComponents();

require("$BuildScriptsRoot/Customer_Components/BuildCustomerComponents.pl");
BuildCustomerComponents();


LogEndScript("Build.pl", 0);
CloseLog();
