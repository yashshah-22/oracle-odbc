#!/usr/bin/perl
# Declare the module
package Driver::UpdateVersion;
use Exporter qw(import);  # This 'import' allows the module to export functions.

use v5.16; # includes strict
use warnings;
use Cwd;
use File::Basename;

#This script updates the version number of the build

sub AtaPerformAction {
	say "==========Enter Driver::UpdateVersion::AtaPerformAction==========";

	my ($hashRef) = @_;

	my ($BI_VERSIONS,$BI_BUILD_NUM) = ATA::Bamboo::HelperFunctions::deriveBuildVersions($hashRef->{BAMBOO_DRV_LABEL});

	my $bitness = ATA::Bamboo::HelperFunctions::deriveBitness($hashRef->{BAMBOO_ARCH});

	my $version_dot_str = join('.',$BI_VERSIONS,$BI_BUILD_NUM); 	
	my @versionArr = split(/\./,$version_dot_str);
	my $major_ver = $versionArr[0];
	my $minor_ver = $versionArr[1];
	my $hotfix_ver = $versionArr[2];
	my $build_ver = $versionArr[3];
	my $version_comma_str = join(',', $major_ver,$minor_ver,$hotfix_ver,$build_ver);

	# file path for the file version
	my $product_version_path = "../Drivers/$hashRef->{BAMBOO_DRV_P4NAME}/$hashRef->{BAMBOO_DRV_P4BRANCH}/Source/Resources/OracleODBCProductVersion.h"; 
	my $configdialog_path = "../Drivers/$hashRef->{BAMBOO_DRV_P4NAME}/$hashRef->{BAMBOO_DRV_P4BRANCH}/Source/Resources/OracleOCI.rc"; 



	say "*******************";
	#say "first file:  ../Drivers/$BI_DRIVERNAME/$BI_DRIVER_P4BRANCH/Installer/${BI_DRIVERNAME}Installer_universal.iss";
	say "$configdialog_path ";
	say "$product_version_path ";

	say "Version comma str";
	say "$version_comma_str";


	my $configdialog_str = ATA::Bamboo::HelperFunctions::ReadEntireFile($configdialog_path);
	# replace the default version with the current version
	$configdialog_str =~ s#\(xx-bit\)#($bitness-bit)#g;
	# remove read only attribute
	chmod 0777, $configdialog_path;
	ATA::Bamboo::HelperFunctions::WriteEntireFile($configdialog_str,$configdialog_path);

	# say "config dialog: $configdialog_str";

	my $ddbversion_str = ATA::Bamboo::HelperFunctions::ReadEntireFile($product_version_path);
	#replace the default version with the current version
	$ddbversion_str =~ s/\d+([.,])\d+\1\d+\1\d+/$major_ver$1$minor_ver$1$hotfix_ver$1$build_ver/g;
	# remove read only attribute
	chmod 0777, $product_version_path;
	ATA::Bamboo::HelperFunctions::WriteEntireFile($ddbversion_str,$product_version_path);

	say "==========Successful Driver::UpdateVersion::AtaPerformAction==========";
	return 0;
}
# This 1 allows require to think it succeeded.
1;



