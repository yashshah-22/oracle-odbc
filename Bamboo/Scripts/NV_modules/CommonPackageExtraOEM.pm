#!/usr/bin/perl
# Declare the module
package Driver::CommonPackageExtraOEM;
# This 'import' allows the module to export functions.
use Exporter qw(import);

# includes strict
use v5.16;
use warnings;
use File::Copy;
use File::Path;
use File::Glob;
use ATA::Common::Core;

sub AtaPerformAction {

    say "==========Enter CommonPackageExtraOEM==========";

    my($hashRef) = @_;

    my $basedir = $hashRef->{baseDir};
    my $bitness = ATA::Bamboo::HelperFunctions::deriveBitness($hashRef->{BAMBOO_ARCH});
    my $drv_bundle_dir = "${basedir}/_driver${bitness}";
    my $inst_bundle_dir = "${basedir}/_instfiles";
    my $branding = $hashRef->{BAMBOO_DRV_BRAND};
    my $brandingfilename = $branding;
    my $lowerbrandingfilename = lc($branding);
    my $label = $hashRef->{BAMBOO_DRV_LABEL};
    my ($version_num,$build_num) = ATA::Bamboo::HelperFunctions::GetPackageVersion($label);

    # Because our branding file name contains things like: MicrosoftGreenplum or AmazonPostgres
    # We need to extra the correct branding name, for instance: Microsoft or Amazon
    my $brandingfilename_final = "simba";
    my @branding_list = ("microsoft", "amazon", "acl", "sap", "simba");

    foreach my $candidate (@branding_list)
    {
        if (index($lowerbrandingfilename, $candidate) != -1)
        {
            $brandingfilename_final = $candidate;
            last;
        }
    }

    say "Branding finalized: $brandingfilename_final";
    say "Letting the days go by... ...";

    say "branding is $branding";

    if ((defined $hashRef->{BAMBOO_BRAND_FILE_NAME})&& (!($hashRef->{BAMBOO_BRAND_FILE_NAME}=~ /DEFAULT_NAME/)))
    {
        say "Override default brand file name";
        $brandingfilename = $hashRef->{BAMBOO_BRAND_FILE_NAME};
        $lowerbrandingfilename = lc("$hashRef->{BAMBOO_BRAND_FILE_NAME}");
    }
    my $publicname = ATA::Common::Core::atrim($hashRef->{BAMBOO_DRV_PUBLICNAME});
    say "publicname is $publicname";
    my $driverpublicname = $publicname;
    my $lowerdriverpublicname = lc($publicname);
    my $lib_branding = $brandingfilename;
    my $lib_publicname = $publicname;
    my $os = ATA::Common::Core::GetOSName();
    say "os is $os";

     #staging directories
    my $staging_root = "${basedir}/_staging";
    my $resource_root = "${basedir}/_resource";
    my $vendor_dir = $lowerbrandingfilename;
    my $driver_dir = "${staging_root}/${vendor_dir}/${lowerdriverpublicname}odbc";
    my $lib_root_dir = "${driver_dir}/lib";
    my $lib_dir = "${lib_root_dir}/${bitness}";
    my $setup_dir = "${driver_dir}/Setup";

    my $lowercasebranding = lc($branding);
    say "Checking Branding: $lowercasebranding";

    if ($os eq "windows")
    {
        my $package_name = "${brandingfilename}${driverpublicname}ODBC_${version_num}.${build_num}_Windows";
        my $package32 = "Simba${driverpublicname}ODBC32_${version_num}.${build_num}";
        my $package64 = "Simba${driverpublicname}ODBC64_${version_num}.${build_num}";
        my $staging_root = "${basedir}/_staging/${package_name}";
        my $pkg32_root_dir = "${staging_root}/${package32}/${package32}";
        my $pkg64_root_dir = "${staging_root}/${package64}/${package64}";
        my $errormsg32_dir = "${pkg32_root_dir}/ErrorMessages";
        my $errormsg64_dir = "${pkg64_root_dir}/ErrorMessages";
        my $lib32_dir = "${pkg32_root_dir}/lib";
        my $lib64_dir = "${pkg64_root_dir}/lib";
        my $setup_dir = "${staging_root}/setup";
        my $doc_dir = "${staging_root}/docs";
		
		#Copy docs
		ATA::Bamboo::HelperFunctions::RecursiveGlobCopyWrapper("${inst_bundle_dir}/Branding/${branding}/Docs/*", "${doc_dir}/");
		
		#Copy third-party-licenses.txt to both package bitnesses
		ATA::Bamboo::HelperFunctions::RecursiveGlobCopyWrapper("${inst_bundle_dir}/Branding/${branding}/third-party-licenses.txt", "${pkg32_root_dir}/");
		ATA::Bamboo::HelperFunctions::RecursiveGlobCopyWrapper("${inst_bundle_dir}/Branding/${branding}/third-party-licenses.txt", "${pkg32_root_dir}/");
		
		#TODO: Copy ICU libs
		
		#Remove OCI libs 32-bit
		while ($lib_file = glob("$(lib32_dir)/*") 
		{
			if ($lib_file != "OracleODBC_sb32.dll" && $lib_file != "libeay32.dll") {
				unlink($lib_file);
			}
		}

		#Remove OCI libs 64-bit
		while ($lib_file = glob("$(lib64_dir)/*") 
		{
			if ($lib_file != "OracleODBC_sb64.dll" && $lib_file != "libeay32.dll") {
				unlink($lib_file);
			}
		}
	}

    if ($os eq "centos")
    {
        my $package_name = "${brandingfilename}${driverpublicname}ODBC-${version_num}.${build_num}-Linux";
        my $package32 = "Simba${driverpublicname}ODBC32-${version_num}.${build_num}";
        my $package64 = "Simba${driverpublicname}ODBC64-${version_num}.${build_num}";
        my $staging_root = "${basedir}/_staging/${package_name}";
        my $pkg32_root_dir = "${staging_root}/${package32}/${package32}";
        my $pkg64_root_dir = "${staging_root}/${package64}/${package64}";
        my $errormsg32_dir = "${pkg32_root_dir}/ErrorMessages";
        my $errormsg64_dir = "${pkg64_root_dir}/ErrorMessages";
        my $lib32_dir = "${pkg32_root_dir}/lib";
        my $lib64_dir = "${pkg64_root_dir}/lib";
        my $setup_dir = "${staging_root}/setup";
        my $doc_dir = "${staging_root}/docs";

		#Copy docs
		ATA::Bamboo::HelperFunctions::RecursiveGlobCopyWrapper("${inst_bundle_dir}/Branding/${branding}/Docs/*", "${doc_dir}/");
		
		#Copy third-party-licenses.txt to both package bitnesses
		ATA::Bamboo::HelperFunctions::RecursiveGlobCopyWrapper("${inst_bundle_dir}/Branding/${branding}/third-party-licenses.txt", "${pkg32_root_dir}/");
		ATA::Bamboo::HelperFunctions::RecursiveGlobCopyWrapper("${inst_bundle_dir}/Branding/${branding}/third-party-licenses.txt", "${pkg32_root_dir}/");		
    }

    if ($os eq "osx")
    {
        my $package_name = "${brandingfilename}${driverpublicname}ODBC-${version_num}.${build_num}-OSX";
        my $package = "Simba${driverpublicname}ODBC-${version_num}.${build_num}";
        my $staging_root = "${basedir}/_staging/${package_name}";
        my $pkg_root_dir = "${staging_root}/${package}/${package}";
        my $lib_dir = "${pkg_root_dir}/lib";
        my $errormsg_dir = "${pkg_root_dir}/ErrorMessages";
        my $setup_dir = "${staging_root}/setup";
        my $doc_dir = "${staging_root}/docs";

		#Copy docs
		ATA::Bamboo::HelperFunctions::RecursiveGlobCopyWrapper("${inst_bundle_dir}/Branding/${branding}/Docs/*", "${doc_dir}/");
		
		#Copy third-party-licenses.txt
		ATA::Bamboo::HelperFunctions::RecursiveGlobCopyWrapper("${inst_bundle_dir}/Branding/${branding}/third-party-licenses.txt", "${pkg_root_dir}/");
    }

    say "=========Successful completion of CommonPackageExtraOEM==========";
    return 0;
}
# This 1 allows require to think it succeeded.
1;
