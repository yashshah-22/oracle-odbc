#!/usr/bin/perl
# Declare the module
package Driver::CommonPackageExtra;
use Exporter qw(import);  # This 'import' allows the module to export functions.

use v5.16; # includes strict
use warnings;
use File::Copy;
use File::Path;
use File::Glob;
use ATA::Common::Core;

sub AtaPerformAction {

	say "==========Enter CommonPackageExtra==========";
    
    my($hashRef) = @_;
    
    my $basedir = $hashRef->{baseDir};
    my $bitness = ATA::Bamboo::HelperFunctions::deriveBitness($hashRef->{BAMBOO_ARCH});
    my $drv_bundle_dir = "${basedir}/_driver${bitness}";
    my $inst_bundle_dir = "${basedir}/_instfiles";
    my $branding = $hashRef->{BAMBOO_DRV_BRAND};
    my $brandingfilename = $branding;
    my $lowerbrandingfilename = lc($branding);        
	say "braning is $branding";
	
    if ((defined $hashRef->{BAMBOO_BRAND_FILE_NAME})&& (!($hashRef->{BAMBOO_BRAND_FILE_NAME}=~ /DEFAULT_NAME/)))
    {
        say "Override default brand file name";
        $brandingfilename = $hashRef->{BAMBOO_BRAND_FILE_NAME};
        $lowerbrandingfilename = lc("$hashRef->{BAMBOO_BRAND_FILE_NAME}");
    }
    my $publicname = ATA::Common::Core::atrim($hashRef->{BAMBOO_DRV_PUBLICNAME});     
	say "publicname is $publicname";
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
    
	 if ($os eq "windows")
    {
		# rename libraries
		say "Rename ${lib_dir}/PostgreSQLODBC${bitness}.dll to ${lib_dir}/${lib_branding}${lib_publicname}ODBC${bitness}.dll";
		rename "${lib_dir}/PostgreSQLODBC${bitness}.dll","${lib_dir}/${lib_branding}${lib_publicname}ODBC${bitness}.dll";
	}

    if ($os eq "centos")
    {
	    say "Rename ${lib_dir}/libsimbapostgresqlodbc${bitness}.so to ${lib_dir}/lib${lowerbrandingfilename}${lowerdriverpublicname}odbc${bitness}.so";
        rename "${lib_dir}/libsimbapostgresqlodbc${bitness}.so","${lib_dir}/lib${lowerbrandingfilename}${lowerdriverpublicname}odbc${bitness}.so";
		say "move ${setup_dir}/simba.postgresqlodbc.ini to ${lib_dir}";
		File::Copy::move("${setup_dir}/simba.postgresqlodbc.ini","${lib_dir}/");
    }
    
	if ($os eq "osx")
    {
        say "Rename ${lib_dir}/libsimbapostgresqlodbc${bitness}.dylib to ${lib_dir}/lib${lowerbrandingfilename}${lowerdriverpublicname}odbc${bitness}.dylib";
        rename "${lib_dir}/libsimbapostgresqlodbc${bitness}.dylib","${lib_dir}/lib${lowerbrandingfilename}${lowerdriverpublicname}odbc${bitness}.dylib";
		File::Copy::move("${setup_dir}/simba.postgresqlodbc.ini","${lib_dir}/");
    }
    
    say "=========Successful completion of CommonPackageExtra==========";
    return 0;
}
# This 1 allows require to think it succeeded.
1;
