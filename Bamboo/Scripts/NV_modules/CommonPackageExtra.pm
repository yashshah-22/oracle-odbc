#!/usr/bin/perl
# Declare the module
package Driver::CommonPackageExtra;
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
    say "==========Enter CommonPackageExtra==========";
    my ($hashRef) = @_;

    my $basedir = $hashRef->{baseDir};
    my $logbase = "${basedir}/_log";
    my $inst_bundle_dir = "${basedir}/_instfiles";
    my $arch = $hashRef->{BAMBOO_ARCH};
    my $os = ATA::Bamboo::HelperFunctions::getOSName();
    my $bitness = ATA::Bamboo::HelperFunctions::deriveBitness($arch);
    my $drv_bundle_dir = "${basedir}/_driver${bitness}";
    # Set the bitness to 64 for OSX.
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
	my $trimmeddriverpublicname = ATA::Common::Core::atrim($driverpublicname);
    my $lowerdriverpublicname = lc($trimmeddriverpublicname);

    #staging directories
    my $staging_root = "${basedir}/_staging";
    my $resource_root = "${basedir}/_resource";
    my $vendor_dir = $lowerbrandingfilename;
    my $driver_dir = "${staging_root}/${vendor_dir}/${lowerdriverpublicname}odbc";

    my $lib_root_dir = "${driver_dir}/lib";
    my $lib_dir = "${lib_root_dir}/${bitness}";
    my $error_messages_dir = "${driver_dir}/ErrorMessages";
	
    # Copy the TDC file. Only applicable for Windows.
    if ($os eq "windows")
    {
        ATA::Bamboo::HelperFunctions::RecursiveGlobCopyWrapper("${inst_bundle_dir}/Branding/${branding}/*.tdc", "${driver_dir}/");
    }
    
    ATA::Bamboo::HelperFunctions::RecursiveGlobCopyWrapper("${drv_bundle_dir}/lib_icu/*", "${driver_dir}/lib/${bitness}");
    
    say "==========Successful completion of CommonPackageExtra==========";

    return 0;

}
# This 1 allows require to think it succeeded.
1;
