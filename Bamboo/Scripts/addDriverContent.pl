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
	my($drv_bundle_dir)  = @_;
	
	CheckRequiredEnvironmentVariables('bamboo_ARCH','bamboo_COMPILER');
	
	my $outdir = calculateOutdirFromArch($ENV{bamboo_ARCH},$ENV{bamboo_COMPILER});
	my $drv_thirdparty_dir = "../Drivers/OracleODBC/ThirdParty/OracleOCI/";
    my $inst_bundle_dir = "./_inst_bundle";
	
	
	# copy third party library form $drv_thirdparty_dir
	RecursiveGlobCopyWrapper("$drv_thirdparty_dir${outdir}/lib/*.{so,dll,dylib}",
		"$drv_bundle_dir/lib");
	RecursiveGlobCopyWrapper("$drv_thirdparty_dir${outdir}/lib/*.{so.11.1,dll.11.1,dylib.11.1}",
		"$drv_bundle_dir/lib");
		

	if($ENV{bamboo_ARCH} eq "Win32")
	{
		unlink("${drv_bundle_dir}/lib/mfc71.dll");
		unlink("${drv_bundle_dir}/lib/msvcr71.dll");
		unlink("${drv_bundle_dir}/lib/ocijdbc11.dll");
	}

	if($ENV{bamboo_ARCH} eq "x64")
	{
		unlink("${drv_bundle_dir}/lib/ocijdbc11.dll");
	}
	
		# Remove one of the install guides based on whether it's a retail build.
    if ($ENV{bamboo_RETAIL_SUFFIX} eq "_RTU")
    {
        print "Removing imba ODBC Driver for Oracle Install Guide.pdf for retail build.";
        unlink("$inst_bundle_dir/doc_pdf/Simba ODBC Driver for Oracle Install Guide.pdf");
        rename ("$inst_bundle_dir/doc_pdf/Simba ODBC Driver for Oracle Install Guide - Retail.pdf", "$inst_bundle_dir/doc_pdf/Simba ODBC Driver for Oracle Install Guide.pdf");
    }
    else
    {
        print "Removing imba ODBC Driver for Oracle Install Guide - Retail.pdf for non-retail build.";
        unlink("$inst_bundle_dir/doc_pdf/Simba ODBC Driver for Oracle Install Guide - Retail.pdf");
    }
return 0;
}
1;