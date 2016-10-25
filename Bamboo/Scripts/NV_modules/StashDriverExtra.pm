package Driver::StashDriverExtra;
use Exporter qw(import);  # This 'import' allows the module to export functions.

use v5.16; # includes strict
use warnings;
use ATA::Bamboo::HelperFunctions;
use File::Path;

sub AtaPerformAction {
	say "==========Enter Driver::StashDriverExtra::AtaPerformAction==========";
	my ($hashRef) = @_;
	
	my $basedir = $hashRef->{baseDir};
	my $drv_name = $hashRef->{BAMBOO_DRV_P4NAME};
	my $drv_label = $hashRef->{BAMBOO_DRV_LABEL};
	my $drv_branch = $hashRef->{BAMBOO_DRV_P4BRANCH};
	my $sen_label = $hashRef->{BAMBOO_SEN_LABEL};
	my $test_bundle_dir = "./_test_bundle";
	my $drv_dir = "../Drivers/${drv_name}/${drv_branch}";
	my $dspecific_dir = "${drv_dir}/Bamboo";
	my $arch = $hashRef->{BAMBOO_ARCH};
	my $drv_bundle_dir = "./_drv_bundle";
	my ($os_ver,$os_name,$os_family) = ATA::Bamboo::HelperFunctions::getOSVersion();
	my $bitness = ATA::Bamboo::HelperFunctions::deriveBitness($arch);
    my $library_type = "dll";
	if ($os_name eq "centos") {
        $library_type = "so"
    }
    if ($os_name eq "osx") {
		$bitness = "3264";
        $library_type = "dylib"
	}
	my $oci_dir = "${basedir}/../Drivers/OracleODBC/ThirdParty/OracleOCI/12.1.0.2.0/${os_ver}/$ENV{BAMBOO_COMPILER}/release${bitness}mt/lib";
    my $icu_dir = "${basedir}/../ThirdParty/icu/53.1/${os_ver}/$ENV{BAMBOO_COMPILER}/release${bitness}mt/lib";
	
	# copy the OCI library files for packaging
    say "Letting the days go ${os_name}";
	say "Stashing OCI library files ...";
    ATA::Bamboo::HelperFunctions::RecursiveCopyWrapper("${oci_dir}/*.${library_type}","${drv_bundle_dir}/lib");
    # copy the icu library files for packaging
    say "Stashing icu library files ...";
    ATA::Bamboo::HelperFunctions::RecursiveCopyWrapper("${icu_dir}/*.${library_type}","${drv_bundle_dir}/lib");
	
	say "==========Successful completion of Driver::StashDriverExtra::AtaPerformAction==========";
    return 0;
}
# This 1 allows require to think it succeeded.
1;