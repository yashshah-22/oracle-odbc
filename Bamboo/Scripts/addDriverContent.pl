#!/usr/bin/perl

use File::Copy;



#Copies additional content to the driver bundle directory
#Assume caller already included the require for RecursiveGlobCopyWrapper
sub addDrvContent {
	my($drv_bundle_dir)  = @_;
	
	CheckRequiredEnvironmentVariables('bamboo_ARCH','bamboo_COMPILER');
	
	my $outdir = calculateOutdirFromArch($ENV{bamboo_ARCH},$ENV{bamboo_COMPILER});
	my $drv_thirdparty_dir = "../Drivers/OracleODBC/ThirdParty/OracleOCI/";
	my $thirdparty_dir = $ENV{SIMBAENGINE_THIRDPARTY_DIR};
    my $inst_bundle_dir = "./_inst_bundle";
	
	
	# copy third party library form $drv_thirdparty_dir
	RecursiveGlobCopyWrapper("$drv_thirdparty_dir${outdir}/lib/*.{so,dll,dylib}",
		"$drv_bundle_dir/lib");
	RecursiveGlobCopyWrapper("$drv_thirdparty_dir${outdir}/lib/*.{so.11.1,dll.11.1,dylib.11.1}",
		"$drv_bundle_dir/lib");
	RecursiveGlobCopyWrapper("$ $thirdparty_dir/openssl/openssl-1.0.0/Darwin_universal/lib/*.dylib",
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