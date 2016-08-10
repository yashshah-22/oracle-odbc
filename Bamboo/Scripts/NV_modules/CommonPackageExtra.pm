#!/usr/bin/perl
# Declare the module
package Driver::CommonPackageExtra;
use Exporter qw(import);  # This 'import' allows the module to export functions.

use v5.16; # includes strict
use warnings;
use File::Copy;
use File::Path;
use File::Glob;

sub AtaPerformAction {
	say "==========Enter CommonPackageExtra==========";
	my ($hashRef) = @_;

    my $basedir = $hashRef->{baseDir};
    my $logbase = "${basedir}/_log";
    my $inst_bundle_dir = "${basedir}/_inst_bundle";
    my $arch = $hashRef->{BAMBOO_ARCH};
	my $os = ATA::Bamboo::HelperFunctions::getOSName();
    my $bitness = ATA::Bamboo::HelperFunctions::deriveBitness($arch);
    my $drv_bundle_dir = "${basedir}/_drv_bundle";
	my $oci_dir = "${basedir}/../Drivers/OracleODBC/ThirdParty/OracleOCI/12.1.0.2.0/centos5/gcc4_4/release${bitness}/lib/";
    # Set the bitness to 64 for OSX, in order to properly find the SchemaEditor zip file
    if ( $bitness eq "" )
    {
        $bitness = "64";
    }

	my $drv_build_result_dir = $hashRef->{BAMBOO_DRV_BUILD_RESULT_DIR};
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

    # Copy OCI library
    if ($os eq "centos")
    {
        ATA::Bamboo::HelperFunctions::RecursiveGlobCopyWrapper("${oci_dir}/SchemaEditor/*","${drv_bundle_dir}/lib");
    }

    say "==========Successful completion of CommonPackageExtra==========";
    return 0;

}
# This 1 allows require to think it succeeded.
1;
