#!/usr/bin/perl
use File::Path;
use File::Glob;

# place the correct files in the install folder and create symlinks for the libraries 
# assuming caller already included require BambooHelperFunctions.pl
sub addDmgDarwin {
	
	my ($staging_dir,$version,$package_id) = @_;
	
	# Get some OracleODBC subroutines/functions.
	my $basedir = Cwd::getcwd();
	require "$basedir/_bs/BambooHelperFunctions.pl";
	require "$basedir/_bs/specific/MakeDarwinIniFiles.pl";
	
	print "Enter script $0, current directory $basedir\n";
	CheckRequiredEnvironmentVariables('bamboo_ARCH','bamboo_COMPILER','bamboo_DRV_REL_INSTALL_DIR',
	'bamboo_DRV_REL_BRAND_NAME','bamboo_DRV_PUBLICNAME');
	
	
	my $install_dir = "${staging_dir}/PKGRoot$ENV{bamboo_DRV_REL_INSTALL_DIR}";
	my $resource_dir = "${staging_dir}/Resources";
	my $driver_dir = "./_driver";
	my $instfiles_dir = "./_instfiles";
	my $outdir = calculateOutdirFromArch($ENV{bamboo_ARCH},$ENV{bamboo_COMPILER});
	my $bitness = getBitness($outdir);

	my $installguide = 
	
	#create directories
	File::Copy::Recursive::pathrmdir($install_dir);
	File::Path::mkpath($install_dir);
	File::Path::mkpath($resource_dir);

	#remove unused libraries
	unlink(glob("${driver_dir}/lib/*.a"));
	unlink(glob("${driver_dir}/lib/*.la"));
	
	unlink(glob("$driver_dir/lib_ssl/*.a"));
	unlink(glob("$driver_dir/lib_ssl/*.la"));
	
	#remove copied symlink
	unlink("${driver_dir}/lib_ssl/libcrypto.dylib");
	unlink("${driver_dir}/lib_ssl/libssl.dylib");
	unlink("${driver_dir}/lib/libz.1.dylib");
	unlink("${driver_dir}/lib/libz.dylib");
	
	#copy driver libraries, and did file
	RecursiveGlobCopyWrapper("./_instfiles/Branding/$ENV{bamboo_DRV_BRAND}/*.did","${install_dir}/lib/");
	RecursiveGlobCopyWrapper("./_driver/lib/*","${install_dir}/lib/");
	RecursiveGlobCopyWrapper("./_driver/ErrorMessages/en-US/*","${install_dir}/ErrorMessages/en-US/");
	
	#copy documents
	RecursiveCopyWrapper("./_instfiles/Branding/$ENV{bamboo_DRV_BRAND}/Docs/External/$ENV{bamboo_DRV_BRAND} ODBC Driver for Oracle Install Guide.pdf","${install_dir}/");
	RecursiveCopyWrapper("./_instfiles/Branding/$ENV{bamboo_DRV_BRAND}/Docs/External/Release Notes.pdf","${install_dir}/");
	RecursiveCopyWrapper("./_instfiles/Branding/$ENV{bamboo_DRV_BRAND}/Docs/External/Release Notes.txt","${install_dir}/");
	RecursiveCopyWrapper("./_instfiles/Branding/$ENV{bamboo_DRV_BRAND}/EULA/EULA.txt","${install_dir}/");

	# Grab branded postinstall script
	RecursiveCopyWrapper("./_instfiles/Branding/$ENV{bamboo_DRV_BRAND}/".
		"/Installer/Darwin/Tools/OSXDriverInstaller/postinstall",
		"${staging_dir}/scripts/postinstall");
		
	RecursiveCopyWrapper("./_instfiles/Branding/$ENV{bamboo_DRV_BRAND}/".
		"/Installer/Darwin/Tools/OSXDriverInstaller/DriverInstaller",
		"${install_dir}/Tools/");
	
	chmod 0777, "${staging_dir}/scripts/postinstall";
	chmod 0777, "${install_dir}/Tools/DriverInstaller";
		
		
	#change dir to avoid including the relative path in the symlinks 
	chdir("${install_dir}/lib");
	#recreate symlinks for the libraries
	symlink("libcrypto.1.0.0.dylib","libcrypto.dylib");		
	symlink("libssl.1.0.0.dylib","libssl.dylib");	
	chdir($basedir);

	#create ini files
	createIniFiles($ENV{bamboo_DRV_REL_INSTALL_DIR},"","","${install_dir}/Setup","dylib");
	
	#change branding for welcome page and EULA
	RecursiveCopyWrapper("./_instfiles/Branding/$ENV{bamboo_DRV_BRAND}/Installer/Darwin/$ENV{bamboo_DRV_BRAND}OracleODBC-Welcome.rtf",$resource_dir);
	RecursiveCopyWrapper("./_instfiles/Branding/$ENV{bamboo_DRV_BRAND}/EULA/EULA.rtf",$resource_dir);
	

	
	
	#create Distribution.xml file used by productbuild
	my $xml_file = "${staging_dir}/Distribution.xml";
	open($outfh, ">", $xml_file) or die "Open failed on $xml_file\n";
	
	print $outfh <<EOF;
<?xml version="1.0" encoding="utf-8"?>
<installer-gui-script minSpecVersion="1">
    <title>$ENV{bamboo_DRV_REL_BRAND_NAME} $ENV{bamboo_DRV_PUBLICNAME} ODBC Driver</title>
	<pkg-ref id="${package_id}"/>
    <options customize="never" require-scripts="false"/>
    <choices-outline>
        <line choice="default">
            <line choice="${package_id}"/>
        </line>
    </choices-outline>
    <choice id="default"/>
    <choice id="${package_id}" visible="false">
        <pkg-ref id="${package_id}"/>
    </choice>
    <license file="EULA.rtf" mime-type="text/rtf"/>
    <welcome file="$ENV{bamboo_DRV_BRAND}$ENV{bamboo_DRV_P4NAME}-Welcome.rtf" mime-type="text/rtf"/>
    <pkg-ref id="${package_id}" version="${version}" onConclusion="none">pkgbuild.pkg</pkg-ref>
</installer-gui-script>
EOF
#do not add tab to the EOF above
	close $outfh;
return 0;
}
# This 1 allows require to think it succeeded.
1;