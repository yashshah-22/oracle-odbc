#!/usr/bin/perl
# Declare the module
package Driver::MakeWixTemplate;
use Exporter qw(import);  # This 'import' allows the module to export functions.

#Creates a Wix template for building the windows msi installer

use v5.16; # includes strict
use warnings;
use ATA::Common::Core;

sub AtaPerformAction {
	say "==========Enter MakeWixTemplate==========";

    my($hashRef, $PACKAGE_BASE_DIR, $PACKAGE_DBNAME, $PACKAGE_MAJORMINOR, $PACKAGE_WEBLINKNAME, $PACKAGE_WEBLINK, $PACKAGE_STARTMENU_GUID, $padFor64) = @_;
	say "PACKAGE_DBNAME is $PACKAGE_DBNAME";
	## trim the white space in $PACKAGE_DBNAME if this name is used in file names. For example: "Amazon Redshift" is trimmed to be "AmazonRedshift". 
	my $file_package_dbname = ATA::Common::Core::atrim($PACKAGE_DBNAME);
    say "file_package_dbname is $file_package_dbname";
    my $basedir = $hashRef->{baseDir};
    my $branding = $hashRef->{BAMBOO_DRV_BRAND};
    my $brandingfilename = $branding;
    my $lowerbrandingfilename = lc($branding);
    if ((defined $hashRef->{BAMBOO_BRAND_FILE_NAME})&& (!($hashRef->{BAMBOO_BRAND_FILE_NAME}=~ /DEFAULT_NAME/)))
    {
        say "Override default brand file name";
        $brandingfilename = $hashRef->{BAMBOO_BRAND_FILE_NAME};
        $lowerbrandingfilename = lc("$hashRef->{BAMBOO_BRAND_FILE_NAME}");
    }
    my $driverpublicname = $hashRef->{BAMBOO_DRV_PUBLICNAME};
    my $lowerdriverpublicname = lc($hashRef->{BAMBOO_DRV_PUBLICNAME});
    my $arch = $hashRef->{BAMBOO_ARCH};
    my $bitness = ATA::Bamboo::HelperFunctions::deriveBitness($arch); 
    my $vendor = $hashRef->{BAMBOO_DRV_REL_PACKAGE_VENDOR};
    my $registry_name = "${brandingfilename} ${PACKAGE_DBNAME} ODBC Driver";
    my $start_menu_name = "${brandingfilename} ${PACKAGE_DBNAME} ODBC Driver ${PACKAGE_MAJORMINOR} (${bitness}-bit)";


    my $platform;
    if($bitness eq 32)
    {
        $platform = "x86";
    }
    else
    {
        $platform = "x64";
    }
    
    my $guide_name = '';
    my $install_guide_shortcut = '';
    my $release_notes_shortcut = '';
    my $install_guide_reference = '';
    my $documentation_start_tag = '';
    my $documentation_close_tag = '';

    if ($branding eq "Amazon"){
      $guide_name = "Amazon ${driverpublicname} ODBC Driver Install Guide";
      $registry_name = "${brandingfilename} ${PACKAGE_DBNAME} (${platform})";
      $start_menu_name = "Amazon ${driverpublicname} ODBC Driver (${bitness}-bit)";   
    }
    elsif ($branding eq "Simba"){
      $guide_name = "Simba ODBC Driver for Amazon ${driverpublicname} Install Guide";    
      $documentation_start_tag = '<Component Id="Documentation" Guid="35CFDB11-02DC-4663-9718-72F4DCC1CE5D" Directory="INSTALL_ROOT">';
      $documentation_close_tag = '</Component>';
      $install_guide_shortcut = "<Shortcut Id=\"ManualShortcut\"    Target=\"[\$(var.PlatformProgramFilesFolder)]${brandingfilename} ${driverpublicname} ODBC Driver\\${guide_name}.pdf\" Name=\"${guide_name}\" Description=\"Opens the ${guide_name}\" WorkingDirectory=\"ProgramFilesFolder\"/>";   
      $release_notes_shortcut = "<Shortcut Id=\"ReleaseNotesShortcut\"    Target=\"[\$(var.PlatformProgramFilesFolder)]${brandingfilename} ${driverpublicname} ODBC Driver\\Release Notes.pdf\" Name=\"Release Notes\" Description=\"Opens the Release Notes\" WorkingDirectory=\"ProgramFilesFolder\"/>";   
      $install_guide_reference = "<RegistryValue Root=\"HKCU\" Key=\"Software\\${brandingfilename}\\${brandingfilename} ${PACKAGE_DBNAME} Driver\" Type=\"string\" Value=\"\" KeyPath=\"yes\" />";
    }
    elsif ($branding eq "SimbaPostgres"){
      #$guide_name = "Simba ODBC Driver for Amazon ${driverpublicname} Install Guide";    
      #$documentation_start_tag = '<Component Id="Documentation" Guid="35CFDB11-02DC-4663-9718-72F4DCC1CE5D" Directory="INSTALL_ROOT">';
      #$documentation_close_tag = '</Component>';
      #$install_guide_shortcut = "<Shortcut Id=\"ManualShortcut\"    Target=\"[\$(var.PlatformProgramFilesFolder)]${brandingfilename} ${driverpublicname} ODBC Driver\\${guide_name}.pdf\" Name=\"${guide_name}\" Description=\"Opens the ${guide_name}\" WorkingDirectory=\"ProgramFilesFolder\"/>";   
      #$release_notes_shortcut = "<Shortcut Id=\"ReleaseNotesShortcut\"    Target=\"[\$(var.PlatformProgramFilesFolder)]${brandingfilename} ${driverpublicname} ODBC Driver\\Release Notes.pdf\" Name=\"Release Notes\" Description=\"Opens the Release Notes\" WorkingDirectory=\"ProgramFilesFolder\"/>";   
      #$install_guide_reference = "<RegistryValue Root=\"HKCU\" Key=\"Software\\${brandingfilename}\\${brandingfilename} ${PACKAGE_DBNAME} Driver\" Type=\"string\" Value=\"\" KeyPath=\"yes\" />";
    }

    my $vwx_file = "variables.wxi";
	open(my $outfh, ">", $vwx_file) or die "Open failed on $vwx_file\n";
	print $outfh <<EOF;
<?xml version="1.0" encoding="utf-8"?>
<Include>
  <!-- Defines common build variables used for handling platform dependencies. -->
  <?define DriverRegistryEntryName="${registry_name}"?> 
  <?define SampleDSN="${brandingfilename} ${PACKAGE_DBNAME} ODBC DSN"?>
  <?define DSNDescription="${brandingfilename} ${PACKAGE_DBNAME} ODBC DSN"?>
  <?define MergeModules="${PACKAGE_BASE_DIR}\\_resource"?>
  <?define Platform="${platform}"?>
  <?define PlatformProgramFilesFolder = "ProgramFiles${padFor64}Folder" ?>
  <?define MajorDotMinorVersion = "${PACKAGE_MAJORMINOR}" ?>
  <?define StartMenuName = "${start_menu_name}" ?>
  <?define SoftwareSubKey = "Software" ?>
  <?define OdbcAdminExe = "odbcad32.exe"?>
  <?define OdbcAdminPath = "[System${padFor64}Folder]\$(var.OdbcAdminExe)"?>
  <?define OdbcAdminBitness = "${bitness}-bit ODBC Administrator"?>
  <?define UninstallerExe = "msiexec.exe"?>
  <?define UninstallerPath = "[System${padFor64}Folder]\$(var.UninstallerExe)"?>
  <?define PlatformSystemFolder = "System${padFor64}Folder" ?>
  <?define DriverDescription = "${brandingfilename} ${PACKAGE_DBNAME} ODBC Driver \$(var.MajorDotMinorVersion)" ?>
  <?define DriverDLL = "${brandingfilename}${file_package_dbname}ODBC${bitness}.dll" ?>
  <?define AdvancedProperties = "HandshakeTimeout=5;QueryTimeout=180;TimestampTZDisplayTimezone=utc;ExcludedSchemas=sys,INFORMATION_SCHEMA" ?>
  <?define Vendor = "${vendor}" ?>
  
  <!-- The name of the web url shortcut. -->
  <?define WebLinkName = "${PACKAGE_WEBLINKNAME}"?>

  <!-- The target of the web url shortcut. -->
  <?define WebLinkTarget = "${PACKAGE_WEBLINK}"?>
 </Include>

EOF
	close $outfh;

	my $gwt_file = "GeneratedWixTemplate.in";
	open($outfh, ">", $gwt_file) or die "Open failed on ${gwt_file}\n";
	print $outfh <<EOF;
<?xml version="1.0" encoding="UTF-8"?>

<?include "cpack_variables.wxi"?>
<?include "${basedir}/variables.wxi"?>

<Wix xmlns="http://schemas.microsoft.com/wix/2006/wi"
    RequiredVersion="3.6.3303.0"
	xmlns:util="http://schemas.microsoft.com/wix/UtilExtension">

    <Product Id="\$(var.CPACK_WIX_PRODUCT_GUID)"
        Name="\$(var.CPACK_PACKAGE_NAME)"
        Language="1033"
        Version="\$(var.CPACK_PACKAGE_VERSION)"
        Manufacturer="\$(var.CPACK_PACKAGE_VENDOR)"
        UpgradeCode="\$(var.CPACK_WIX_UPGRADE_GUID)">

        <!-- Note: InstallerVersion is 405 because VC12 is 405. 200 is the default value though -->
        <Package InstallerVersion="405" Compressed="yes" InstallScope="perMachine" InstallPrivileges="elevated"/>

        <!-- Merge the .cab file with the .msi file and set the compression level to high. -->
		<Media Id="1" Cabinet="cab1.cab" CompressionLevel="high" EmbedCab="yes" />

        <MajorUpgrade DowngradeErrorMessage="A newer version of [ProductName] is already installed." />

        <WixVariable Id="WixUILicenseRtf" Value="\$(var.CPACK_WIX_LICENSE_RTF)"/>
        <Property Id="WIXUI_INSTALLDIR" Value="INSTALL_ROOT"/>

        <?ifdef CPACK_WIX_PRODUCT_ICON?>
        <Property Id="ARPPRODUCTICON">ProductIcon.ico</Property>
        <Icon Id="ProductIcon.ico" SourceFile="\$(var.CPACK_WIX_PRODUCT_ICON)"/>
        <?endif?>

        <?ifdef CPACK_WIX_UI_BANNER?>
        <WixVariable Id="WixUIBannerBmp" Value="\$(var.CPACK_WIX_UI_BANNER)"/>
        <?endif?>

		<?ifdef CPACK_WIX_UI_BANNER?>
        <WixVariable Id="WixUIDialogBmp" Value="\$(var.CPACK_WIX_UI_DIALOG)"/>
        <?endif?>

        <FeatureRef Id="ProductFeature"/>
		
        <UIRef Id="WixUI_InstallDir" />
   
		<Feature Id="DriverFeature" Title="\$(var.DriverRegistryEntryName)" Level="1">
			<ComponentGroupRef Id="ProductComponents" />
			<ComponentRef Id="ProgramMenuDir" />
			<MergeRef Id="VCRedist" />
		</Feature>
		
        <Feature Id="VCRedist" Title="Visual C++ 12.0 Runtime" AllowAdvertise="no" Display="hidden" Level="1">
            <MergeRef Id="VCRedist" />
        </Feature> 
	
	</Product>
	
	<Fragment>

		<DirectoryRef Id="TARGETDIR">
            <Merge Id="VCRedist" SourceFile="\$(var.MergeModules)\\VC12\\Microsoft_VC120_CRT_\$(var.Platform).msm" DiskId="1" Language="0"/>
			
            <!-- Start Menu -->
			<Directory Id="ProgramMenuFolder" Name="Programs">
				<Directory Id="ProgramMenuDir" Name="\$(var.StartMenuName)">
					<Component Id="ProgramMenuDir" Guid="${PACKAGE_STARTMENU_GUID}">
						<RemoveFolder Id="ProgramMenuDir" On="uninstall" />
						<RegistryValue Root="HKCU" Key="Software\\${brandingfilename}\\${brandingfilename} ${PACKAGE_DBNAME} Driver" Type="string" Value="" KeyPath="yes" />
						<Shortcut Id="ODBCAdminShortcut" Target="\$(var.OdbcAdminPath)" Name="\$(var.OdbcAdminBitness)" Description="Opens the \$(var.OdbcAdminBitness)" WorkingDirectory="SystemFolder" />
						<?ifdef var.WebLinkTarget?>
						<?ifdef var.WebLinkName?>
						<!-- <util:InternetShortcut Id="WebLink" Target="\$(var.WebLinkTarget)" Name="\$(var.WebLinkName)" Type="url"/> -->
						<?endif?>
						<?endif?>
						<Shortcut Id="UninstallShortcut" Target="\$(var.UninstallerPath)" Name="Uninstall \$(var.DriverRegistryEntryName)" Arguments="/x [ProductCode]" />
					</Component>
				</Directory>
			</Directory>
            
            <!-- System Directories -->
            <Directory Id="\$(var.PlatformSystemFolder)" />

        </DirectoryRef>
	</Fragment>	
	
	<Fragment>
		<ComponentGroup Id="ProductComponents">
			<!-- TODO: Insert files, registry keys, and other resources here. -->
			<Component Id="ODBCDriver" Guid="*" Directory="INSTALL_ROOT">
				<RegistryValue Root="HKCU" Key="Software\\${brandingfilename}\\${brandingfilename} ${PACKAGE_DBNAME} ODBC Driver" Type="string" Value="" KeyPath="yes" />
			</Component>       
			
            ${documentation_start_tag}
            ${install_guide_reference}
			${documentation_close_tag}
            
			<Component Id="RegistryEntries" Guid="*" Directory="INSTALL_ROOT">
			
				<!-- Simba INI -->
				<RegistryKey Id="OracleKey" Root="HKLM" Key="Software\\${brandingfilename}\\\$(var.DriverRegistryEntryName)\\Driver" ForceCreateOnInstall="yes" ForceDeleteOnUninstall="yes">
					<RegistryValue Id="DMEncoding" Name="DriverManagerEncoding" Value="UTF-16" Type="string" KeyPath="yes"/>
					<RegistryValue Id="EMPath" Name="ErrorMessagesPath" Value="[INSTALL_ROOT]ErrorMessages" Type="string" />
					<RegistryValue Id="LogLevel" Name="LogLevel" Value="0" Type="string" />
					<RegistryValue Id="LogNamespace" Name="LogNamespace" Value="" Type="string" />
					<RegistryValue Id="LogPath" Name="LogPath" Value="" Type="string" />
				</RegistryKey>
			
				<!-- ODBC INI -->
				<RegistryKey Id="OdbcIni" Root="HKLM" Key="Software\\ODBC\\ODBC.INI" ForceCreateOnInstall="yes" ForceDeleteOnUninstall="no">
					<RegistryKey Id="OdbcDataSources" Key="ODBC Data Sources" ForceCreateOnInstall="yes" ForceDeleteOnUninstall="no">
						<RegistryValue Id="OdbcDsnEntry" Name="\$(var.SampleDSN)" Value="\$(var.DriverRegistryEntryName)" Type="string" />
					</RegistryKey>
					<RegistryKey Id="${brandingfilename}${file_package_dbname}ODBCDSN" Key="\$(var.SampleDSN)" ForceCreateOnInstall="yes" ForceDeleteOnUninstall="yes" >
                        <RegistryValue Id="Description" Name="Description" Value="\$(var.DSNDescription)" Type="string" />
                        <RegistryValue Id="Driver" Name="Driver" Value="\$(var.DriverRegistryEntryName)" Type="string" />
                        <RegistryValue Id="Servername" Name="Servername" Value="your_${file_package_dbname}_server" Type="string" />
                        <RegistryValue Id="Port" Name="Port" Value="5439" Type="string" />
                        <RegistryValue Id="Database" Name="Database" Value="test" Type="string" />
                        <RegistryValue Id="UID" Name="UID" Value="your_user_id" Type="string" />
                        <RegistryValue Id="locale" Name="locale" Value="en-US" Type="string" />
                        <RegistryValue Id="KeepAlive" Name="KeepAlive" Value="1" Type="string" />
                        <RegistryValue Id="KeepAliveCount" Name="KeepAliveCount" Value="0" Type="string" />
                        <RegistryValue Id="KeepAliveTime" Name="KeepAlivesTime" Value="0" Type="string" />
                        <RegistryValue Id="KeepAliveInterval" Name="KeepAliveInterval" Value="0" Type="string" />
                        <RegistryValue Id="SingleRowMode" Name="SingleRowMode" Value="0" Type="string" />
                        <RegistryValue Id="UseDeclareFetch" Name="UseDeclareFetch" Value="0" Type="string" />
                        <RegistryValue Id="Fetch" Name="Fetch" Value="100" Type="string" />      
                        <RegistryValue Id="UseMultipleStatements" Name="UseMultipleStatements" Value="0" Type="string" />
                        <RegistryValue Id="UseUnicode" Name="UseUnicode" Value="1" Type="string" />
                        <RegistryValue Id="BoolsAsChar" Name="BoolsAsChar" Value="1" Type="string" />
                        <RegistryValue Id="TextAsLongVarchar" Name="TextAsLongVarchar" Value="1" Type="string" />
                        <RegistryValue Id="MaxVarchar" Name="MaxVarchar" Value="255" Type="string" />
                        <RegistryValue Id="MaxLongVarchar" Name="MaxLongVarchar" Value="8190" Type="string" />
                        <RegistryValue Id="MaxBytea" Name="MaxBytea" Value="255" Type="string" />                      
                        <RegistryValue Id="ProxyHost" Name="ProxyHost" Value="" Type="string" />                      
                        <RegistryValue Id="ProxyPort" Name="ProxyPort" Value="" Type="string" />                      
					</RegistryKey>
				</RegistryKey>
				
				<!-- ODBCINST INI -->
				<RegistryKey Id="OdbcInst" Root="HKLM" Key="Software\\ODBC\\ODBCINST.INI" ForceCreateOnInstall="yes" ForceDeleteOnUninstall="no">
					<RegistryKey Id="OdbcDrivers" Key="ODBC Drivers" ForceCreateOnInstall="yes" ForceDeleteOnUninstall="no">
						<RegistryValue Id="OdbcDriversEntry" Name="\$(var.DriverRegistryEntryName)" Value="Installed" Type="string" />
					</RegistryKey>
					<RegistryKey Id="DriversEntry" Key="\$(var.DriverRegistryEntryName)" ForceCreateOnInstall="yes" ForceDeleteOnUninstall="yes" >
						<RegistryValue Id="DriversDesc" Name="Description" Value="\$(var.DriverDescription)" Type="string" />
						<RegistryValue Id="DriverDriver" Name="Driver" Value="[INSTALL_ROOT]lib\\${brandingfilename}${file_package_dbname}ODBC${bitness}.dll" Type="string" />
						<RegistryValue Id="DriverSetup" Name="Setup" Value="[INSTALL_ROOT]lib\\${brandingfilename}${file_package_dbname}ODBC${bitness}.dll" Type="string" />
					</RegistryKey>
				</RegistryKey>
				
			</Component>
		</ComponentGroup>
	</Fragment>
</Wix>

EOF
	close $outfh;

	my $wxl_file = "WixUI_en-US.wxl";
	open($outfh, ">", $wxl_file) or die "Open failed on ${wxl_file}\n";
	print $outfh <<EOF;
<?xml version="1.0" encoding="utf-8"?>
<WixLocalization Culture="en-US" xmlns="http://schemas.microsoft.com/wix/2006/localization">
	<String Id="InstallDirDlgDescription">Please select your preferred install directory</String>
</WixLocalization>
EOF
	close $outfh;
	
	say "==========Successful completion of MakeWixTemplate==========";
	return 0;
}
# This 1 allows require to think it succeeded.
1;