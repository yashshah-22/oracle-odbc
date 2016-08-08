#!/usr/bin/perl
# Declare the module
package Driver::MakeDarwinIniFiles;
use Exporter qw(import);  # This 'import' allows the module to export functions.

use v5.16; # includes strict
use File::Copy;
use File::Path;
use File::Basename;
use Cwd;
use ATA::Common::Core;


# This script creates odbc.ini, odbcinst.ini, and simba.ini.

# write the three files, using your arguments.
# $installation_root is where driver was installed, has lib and ErrorMessages subdirs.
# $libvar is _debug, when needed.
# $out_dir is where the .ini files should be written, often '.'
# $libext is the library extension, "so" or "dylib".
# NOT indented, as the EOF trick would copy the indent.
sub AtaPerformAction {
    say "==========Enter MakeDarwinIniFiles==========";
    
	my ($installation_root,$bitness,$libvar,$out_dir,$libext,$branding,$brandingfilename,$lowerbrandingfilename,$driverpublicname) = @_;
    my $trimmeddriverpublicname = ATA::Common::Core::atrim($driverpublicname);
    my $lowertrimmeddriverpublicname = lc($trimmeddriverpublicname);

	my $dsnname = "${brandingfilename} ${driverpublicname} ODBC DSN";
    my $dsn_description = "${brandingfilename} ${driverpublicname} ODBC Driver DSN";
    my $drivername = "${brandingfilename} ${driverpublicname} ODBC Driver";
    my $driver_description = "${brandingfilename} ${driverpublicname} ODBC Driver";
    
	if ($branding eq "Amazon"){
		$drivername = "${brandingfilename} ${driverpublicname}";
	}

    if($out_dir eq ".")   
    {
        $dsnname = "Bamboo DSN";
    }

	# Create dir, if needed.
	if($out_dir ne ".") {
		File::Path::mkpath($out_dir);
	}

    # Write simba.ini file
    open(my $outfh, ">", "${out_dir}/${lowerbrandingfilename}.${lowertrimmeddriverpublicname}odbc.ini") or die "Open failed on ${lowerbrandingfilename}.${lowertrimmeddriverpublicname}odbc.ini\n";
    print $outfh <<EOF;

[Driver]
## - Note that this default DriverManagerEncoding of UTF-32 is for iODBC.
DriverManagerEncoding=UTF-32
ErrorMessagesPath=${installation_root}/ErrorMessages
LogPath=[LogPath]
SwapFilePath=/tmp

#   iODBC
ODBCInstLib=libiodbcinst.dylib

EOF
	close $outfh;

	# write odbc.ini file
	open(my $outfh, ">", "${out_dir}/odbc.ini") or die "Open failed on odbc.ini\n";
	print $outfh <<EOF;
[ODBC]
# Specify any global ODBC configuration here such as ODBC tracing.

[ODBC Data Sources]
${dsnname}=${drivername}

[${dsnname}]
# This key is not necessary and is only to give a description of the data source.
Description=${dsn_description}

# Driver: The location where the ODBC driver is installed to.
Driver=${installation_root}/lib/lib${lowerbrandingfilename}${lowertrimmeddriverpublicname}odbc${libvar}.dylib

# Required: These values can also be specified in the connection string.
Server=[Server]
Port=[Port]
Database=[Database]
locale=en-US

# Optional: These values can also be specified in the connection string.
# sslmode=
# KeepAlive=1
# KeepAliveCount=0
# KeepAliveTime=0
# KeepAliveInterval=0
# SingleRowMode=0
# UseDeclareFetch=0
# Fetch=100
# UseMultipleStatements=0	
# UseUnicode=1
# BoolsAsChar=1
# TextAsLongVarchar=1
# MaxVarchar=255
# MaxLongVarchar=8190
# MaxBytea=255
# ProxyHost=
# ProxyPort=

EOF
	close $outfh;

	# write odbcinst.ini file
	open(my $outfh, ">", "${out_dir}/odbcinst.ini") or die "Open failed on odbcinst.ini\n";
	print $outfh <<EOF;

[ODBC Drivers]
${drivername}=Installed

[${drivername}]
Description=${driver_description}
Driver=${installation_root}/lib/lib${lowerbrandingfilename}${lowertrimmeddriverpublicname}odbc${libvar}.dylib
EOF
	close $outfh;

    say "==========Successful completion of MakeDarwinIniFiles==========";
    return 0;
}

1;
