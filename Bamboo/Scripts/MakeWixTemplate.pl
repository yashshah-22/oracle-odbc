

sub makeWixTemplate {

my($BI_DBNAME, $BI_inst_DIR, $BI_majorminor, $BI_inst_WDIR, $BI_WEBLINKNAME, $BI_WEBLINK, $basedir, $bitness, $padFor64) = @_;



my $vwx_file = "variables.wxi";
open($outfh, ">", $vwx_file) or die "Open failed on $vwx_file\n";
print $outfh <<EOF;
<?xml version="1.0" encoding="utf-8"?>
<Include>
  <!-- Defines common build variables used for handling platform dependencies. -->
  <?define DriverRegistryEntryName="Simba ${BI_DBNAME} ODBC Driver"?>
  <?define SampleDSN="Sample Simba ${BI_DBNAME} DSN"?>
  <?define DSNDescription="Sample Simba ${BI_DBNAME} DSN"?>
  <?define MergeModules="${BI_inst_DIR}\\WIX\\MergeModules"?>
  <?define Platform="x86"?>
  <?define PlatformProgramFilesFolder = "ProgramFilesFolder" ?>
  <?define MajorDotMinorVersion = "${BI_majorminor}" ?>
  <?define StartMenuName = "\$(var.DriverRegistryEntryName) \$(var.MajorDotMinorVersion) (${bitness}-bit)"?>
  <?define SoftwareSubKey = "Software" ?>
  <?define OdbcAdminExe = "odbcad32.exe"?>
  <?define OdbcAdminPath = "[System${padFor64}Folder]\$(var.OdbcAdminExe)"?>
  <?define OdbcAdminBitness = "${bitness}-bit ODBC Administrator"?>
  <?define UninstallerExe = "msiexec.exe"?>
  <?define UninstallerPath = "[System${padFor64}Folder]\$(var.UninstallerExe)"?>
  <?define PlatformSystemFolder = "System${padFor64}Folder" ?>
  <?define DriverDescription = "Simba ${BI_DBNAME} ODBC Driver \$(var.MajorDotMinorVersion)" ?>
  <?define DriverDLL = "Simba${BI_DBNAME}ODBC${bitness}.dll" ?>
  <?define Vendor = "Simba" ?>
  
  <!-- The name of the web url shortcut. -->
  <?define WebLinkName = "${BI_WEBLINKNAME}"?>

  <!-- The target of the web url shortcut. -->
  <?define WebLinkTarget = "${BI_WEBLINK}"?>
  
 </Include>

EOF
close $outfh;

# Footnotes for variables.wxi:
# = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = = 
# - OdbcAdminExe is always called odbcad32.exe, even for 64 bit version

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
        Manufacturer="\$(var.Vendor)"
        UpgradeCode="\$(var.CPACK_WIX_UPGRADE_GUID)">

        <!-- Note: InstallerVersion is 300 because VC10 is 300. 200 is the default value though -->
		<Package InstallerVersion="300" Compressed="yes" InstallScope="perMachine" InstallPrivileges="elevated"/>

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

        <WixVariable Id="WixUIDialogBmp" Value="${BI_inst_DIR}/WIX/Images/left_bg.bmp"/>


        <FeatureRef Id="ProductFeature"/>
		

        <UIRef Id="WixUI_InstallDir" />
   
	
	<Feature Id="DriverFeature" Title="\$(var.DriverRegistryEntryName)" Level="1">
		<ComponentGroupRef Id="ProductComponents" />
        <ComponentRef Id="ProgramMenuDir" />
        <MergeRef Id="VCRedist" />
	</Feature>
	
	</Product>
	
	<Fragment>
    
    

		<DirectoryRef Id="TARGETDIR">
			<Merge Id="VCRedist" SourceFile="\$(var.MergeModules)\\VC10\\Microsoft_VC100_CRT_\$(var.Platform).msm" DiskId="1" Language="0"/>
            
           
			
            <!-- Start Menu -->
            <Directory Id="ProgramMenuFolder" Name="Programs">
                <Directory Id="ProgramMenuDir" Name="\$(var.StartMenuName)">
                    <Component Id="ProgramMenuDir" Guid="4F614E1D-8B27-4DA2-B24D-DC698DFB9996">
                        <RemoveFolder Id="ProgramMenuDir" On="uninstall" />
                        <RegistryValue Root="HKCU" Key="Software\\Simba\\Simba ${BI_DBNAME} ODBC Driver" Type="string" Value="" KeyPath="yes" />
                        <Shortcut Id="ODBCAdminShortcut" Target="\$(var.OdbcAdminPath)" Name="\$(var.OdbcAdminBitness)" Description="Opens the \$(var.OdbcAdminBitness)" WorkingDirectory="SystemFolder" />
						
						<?ifdef var.WebLinkTarget?>
						  <?ifdef var.WebLinkName?>
							<util:InternetShortcut Id="WebLink" Target="\$(var.WebLinkTarget)" Name="\$(var.WebLinkName)" Type="url"/>
						  <?endif?>
						<?endif?>
						
						<!-- TODO: Uncomment Install Guide reference below when Oracle driver has such documentation -->
						<!-- <File Id="Manual" Name="Simba ODBC Driver for ${BI_DBNAME} Install Guide.pdf" Source="${BI_inst_WDIR}\\doc_pdf\\Simba ODBC Driver for ${BI_DBNAME} Install Guide.pdf"> 
						 <Shortcut Id="ManualShortcut" Directory="ProgramMenuDir" Name="Simba ODBC Driver for ${BI_DBNAME} Install Guide" Description="Opens the Simba ODBC Driver for ${BI_DBNAME} Install Guide" WorkingDirectory="INSTALLFOLDER"/>
						
						</File> -->
						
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
            <RegistryValue Root="HKCU" Key="Software\\Simba\\Simba ${BI_DBNAME} ODBC Driver" Type="string" Value="" KeyPath="yes" />
        </Component>       
        
        <Component Id="Documentation" Guid="CC39B553-05F4-43CF-8446-AEF2F822DF1F" Directory="INSTALL_ROOT">
        <RegistryValue Root="HKCU" Key="Software\\Simba\\Simba ${BI_DBNAME} ODBC Driver" Type="string" Value="" KeyPath="yes" />
		  <!-- ToDo: Provide option for JDBC in the install guide name -->
          
          <!--        <File Id="ReleaseNotes" Name="\$(var.ReleaseNotesFile)" Source="\$(var.ProductDirectory)\$(var.ReleaseNotesFile)"/> -->
        <?include "${BI_inst_WDIR}\\WIX\\Branding.ExtraDocumentation.wxi"?>
      </Component>
		
		<Component Id="RegistryEntries" Guid="*" Directory="INSTALL_ROOT">
        
        <!-- Simba INI -->
        <RegistryKey Id="OracleKey" Root="HKLM" Key="Software\\Simba\\Simba ${BI_DBNAME} ODBC Driver\\Driver" ForceCreateOnInstall="yes" ForceDeleteOnUninstall="yes">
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
				  <RegistryKey Id="SampleDSN" Key="\$(var.SampleDSN)" ForceCreateOnInstall="yes" ForceDeleteOnUninstall="yes" >
					<RegistryValue Id="Description" Name="Description" Value="\$(var.DSNDescription)" Type="string" />
					<RegistryValue Id="Driver" Name="Driver" Value="\$(var.DriverRegistryEntryName)" Type="string" />
					<RegistryValue Id="HOST" Name="HOST" Value="" Type="string" />
					<RegistryValue Id="PORT" Name="PORT" Value="" Type="string" />
					<RegistryValue Id="SVC" Name="SVC" Value="" Type="string" />
                    <RegistryValue Id="UID" Name="UID" Value="user" Type="string" />
					<RegistryValue Id="PWD" Name="PWD" Value="password" Type="string" />
					<RegistryValue Id="MEMLIM" Name="MEMLIM" Value="" Type="string" />						
				  </RegistryKey>
		</RegistryKey>
        
        <!-- ODBCINST INI -->
        <RegistryKey Id="OdbcInst" Root="HKLM" Key="Software\\ODBC\\ODBCINST.INI" ForceCreateOnInstall="yes" ForceDeleteOnUninstall="no">
          <RegistryKey Id="OdbcDrivers" Key="ODBC Drivers" ForceCreateOnInstall="yes" ForceDeleteOnUninstall="no">
            <RegistryValue Id="OdbcDriversEntry" Name="\$(var.DriverRegistryEntryName)" Value="Installed" Type="string" />
          </RegistryKey>
          <RegistryKey Id="DriversEntry" Key="\$(var.DriverRegistryEntryName)" ForceCreateOnInstall="yes" ForceDeleteOnUninstall="yes" >
            <RegistryValue Id="DriversDesc" Name="Description" Value="\$(var.DriverDescription)" Type="string" />
            <RegistryValue Id="DriverDriver" Name="Driver" Value="[INSTALL_ROOT]lib\\Simba${BI_DBNAME}ODBC${bitness}.dll" Type="string" />
            <RegistryValue Id="DriverSetup" Name="Setup" Value="[INSTALL_ROOT]lib\\Simba${BI_DBNAME}ODBC${bitness}.dll" Type="string" />
          </RegistryKey>
        </RegistryKey>
        
        
		</Component>
		
	</ComponentGroup>
	</Fragment>
	
	
	
</Wix>

EOF
close $outfh;
}

1;