 #!/usr/bin/perl

# Declare the module
package Driver::DriverOdbcFunctionalTestExtra;
use Exporter qw(import);  # This 'import' allows the module to export functions.

use v5.16; # includes strict
use warnings;
use File::Basename;

use ATA::Common::Core;
use ATA::Common::File;

use File::Copy;
use File::Path;

sub AtaPerformAction {
	say "==========Enter Driver::DriverOdbcFunctionalTestExtra::AtaPerformAction==========";

	# arguments are a hashref.
	my ($hashRef) = @_;
	
	my $basedir = $hashRef->{baseDir};
    my $arch = $hashRef->{BAMBOO_ARCH};
    my $bitness = ATA::Bamboo::HelperFunctions::deriveBitness($arch);
	ATA::Common::Core::CheckRequiredKeys($hashRef,
			'BAMBOO_VS_PROPS_FILE',
			'BAMBOO_CAPABILITY_ORG_HOSTNAME',
			'BAMBOO_AGENTWORKINGDIRECTORY',
			'BAMBOO_DRV_BUILD_RESULT_DIR',
			'BAMBOO_ARCH',
			'BAMBOO_TARGET',
			'BAMBOO_SEN_LABEL',
			'BAMBOO_DRV_LABEL',
			'BAMBOO_DRV_P4NAME',
			'BAMBOO_DRV_P4BRANCH',
	);
	my $drv_bundle_dir = "${basedir}/_driver${bitness}";
	ATA::Bamboo::HelperFunctions::RecursiveGlobCopyWrapper("${drv_bundle_dir}/lib/libclntshcore.so.12.1", "${basedir}/lib");
	ATA::Bamboo::HelperFunctions::RecursiveGlobCopyWrapper("${drv_bundle_dir}/lib/libclntsh.so.12.1", "${basedir}/lib");
	ATA::Bamboo::HelperFunctions::RecursiveGlobCopyWrapper("${drv_bundle_dir}/lib/libocci.so.12.1", "${basedir}/lib");
	ATA::Bamboo::HelperFunctions::RecursiveGlobCopyWrapper("${drv_bundle_dir}/lib/libnnz12.so", "${basedir}/lib");
	ATA::Bamboo::HelperFunctions::RecursiveGlobCopyWrapper("${drv_bundle_dir}/lib/libociei.so", "${basedir}/lib");
	ATA::Bamboo::HelperFunctions::RecursiveGlobCopyWrapper("${drv_bundle_dir}/lib/libons.so", "${basedir}/lib");
	ATA::Bamboo::HelperFunctions::RecursiveGlobCopyWrapper("${drv_bundle_dir}/lib/libipc1.so", "${basedir}/lib");
	ATA::Bamboo::HelperFunctions::RecursiveGlobCopyWrapper("${drv_bundle_dir}/lib/libmql1.so", "${basedir}/lib");
	ATA::Bamboo::HelperFunctions::RecursiveGlobCopyWrapper("${drv_bundle_dir}/lib/libclntshcore.dylib.12.1", "${basedir}/lib");
	ATA::Bamboo::HelperFunctions::RecursiveGlobCopyWrapper("${drv_bundle_dir}/lib/libclntsh.dylib.12.1", "${basedir}/lib");
	ATA::Bamboo::HelperFunctions::RecursiveGlobCopyWrapper("${drv_bundle_dir}/lib/libocci.dylib.12.1", "${basedir}/lib");
	ATA::Bamboo::HelperFunctions::RecursiveGlobCopyWrapper("${drv_bundle_dir}/lib/libnnz12.dylib", "${basedir}/lib");
	ATA::Bamboo::HelperFunctions::RecursiveGlobCopyWrapper("${drv_bundle_dir}/lib/libociei.dylib", "${basedir}/lib");
	ATA::Bamboo::HelperFunctions::RecursiveGlobCopyWrapper("${drv_bundle_dir}/lib/libons.dylib", "${basedir}/lib");
	
	say "==========Successful completion of Driver::DriverOdbcFunctionalTestExtra::AtaPerformAction==========";
	return 0;
}

1;