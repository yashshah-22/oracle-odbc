#!/usr/bin/perl

use File::Copy;
use File::Path;
use File::Basename;
use Cwd;

# This script creates odbc.ini, odbcinst.ini, and simba.ini.


# write the three files, using your arguments.
# $driver_dir is where driver was installed, has lib and ErrorMessages subdirs.
# $driver_dir is often "$basedir/_driver".
# $bitness is usually 32 or 64.
# $libvar is _debug, when needed.
# $outdir is where the .ini files should be written, often '.'
# NOT indented, as the EOF trick would copy the indent.
sub addDrvContent {
	my($drv_bundle_dir) = @_;	
	CheckRequiredEnvironmentVariables('bamboo_ARCH','bamboo_COMPILER','bamboo_DSUPPORT_P4BRANCH');
	
	my $outdir = calculateOutdirFromArch($ENV{bamboo_ARCH},$ENV{bamboo_COMPILER});
	my $inst_bundle_dir = "./_inst_bundle";
	
	# Certificates 
	RecursiveGlobCopyWrapper("../Drivers/DriverShared/DriverSupport/$ENV{bamboo_DSUPPORT_P4BRANCH}/Certificates/cacerts.pem",
	"$drv_bundle_dir/lib");
	
	
	my $drv_thirdparty_dir = "../Drivers/OracleODBC/ThirdParty/OracleOCI/";
	#TODO : turn the two function calls into one to pull all .so and .so.11.1 libraries into the package (dll and dylib too)
	RecursiveGlobCopyWrapper("$drv_thirdparty_dir${outdir}/lib/*.{so,dll,dylib}",
		"$drv_bundle_dir/lib");
	RecursiveGlobCopyWrapper("$drv_thirdparty_dir${outdir}/lib/*.{so.11.1,dll.11.1,dylib.11.1}",
		"$drv_bundle_dir/lib");
return 0;
}
1;