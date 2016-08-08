#!/usr/bin/perl
# Declare the module
package Driver::MakeLinuxIniFiles;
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
# $bitness is usually 32 or 64.
# $libvar is _debug, when needed.
# $out_dir is where the .ini files should be written, often '.'
# $libext is the library extension, "so" or "dylib".
# NOT indented, as the EOF trick would copy the indent.
sub AtaPerformAction {
    say "==========Enter MakeLinuxIniFiles==========";
    
	my ($installation_root,$bitness,$libvar,$out_dir,$libext,$branding,$brandingfilename,$lowerbrandingfilename,$driverpublicname) = @_;
	my $trimmeddriverpublicname = ATA::Common::Core::atrim($driverpublicname);
    my $lowertrimmeddriverpublicname = lc($trimmeddriverpublicname);
    
	# 32 bit variables
	my $dsnname32 = "${brandingfilename} ${driverpublicname} DSN 32";
	my $dsn_description32 = "${brandingfilename} ${driverpublicname} ODBC Driver (32-bit) DSN";
	my $drivername32 = "${brandingfilename} ${driverpublicname} ODBC Driver 32-bit";
	if ($branding eq "Amazon"){
		$drivername32 = "${brandingfilename} ${driverpublicname} (x86)";
	}
	my $driver_description32 = "${brandingfilename} ${driverpublicname} ODBC Driver(32-bit)";
	my $libdir32 = "lib/32";

	# 64 bit variables
	my $dsnname64 = "${brandingfilename} ${driverpublicname} DSN 64";
	my $dsn_description64 = "${brandingfilename} ${driverpublicname} ODBC Driver (64-bit) DSN";
	my $drivername64 = "${brandingfilename} ${driverpublicname} ODBC Driver 64-bit";
	if ($branding eq "Amazon"){
		$drivername64 = "${brandingfilename} ${driverpublicname} (x64)";
	}
	my $driver_description64 = "${brandingfilename} ${driverpublicname} ODBC Driver(64-bit)";
	my $libdir64 = "lib/64";

	# If $out_dir equals ".", the configuration is setup for Bamboo testing
	if($out_dir eq ".")
	{	
		# Overwrite the dsn name for the current bitness to the Bamboo testing names
		if ($bitness eq "32")
		{
			$dsnname32 = "Bamboo DSN";
			$drivername32 = "${brandingfilename} ${driverpublicname} ODBC Driver";
			$libdir32 = "lib";
		}
		else 
		{
			$dsnname64 = "Bamboo DSN";
			$drivername64 = "${brandingfilename} ${driverpublicname} ODBC Driver";
			$libdir64 = "lib";
		}
	}

	# Create dir, if needed.
	if($out_dir ne ".") {
		File::Path::mkpath($out_dir);
	}


	# Write simba.ini file
	open(my $outfh, ">", "${out_dir}/${lowerbrandingfilename}.${lowertrimmeddriverpublicname}odbc.ini") or die "Open failed on ${lowerbrandingfilename}.${lowertrimmeddriverpublicname}odbc.ini\n";
	print $outfh <<EOF;
## - Note that this default DriverManagerEncoding of UTF-32 is for iODBC.
## - unixODBC uses UTF-16 by default.
## - If unixODBC was compiled with -DSQL_WCHART_CONVERT, then UTF-32 is the correct value.
##   Execute 'odbc_config --cflags' to determine if you need UTF-32 or UTF-16 on unixODBC
## - SimbaDM can be used with UTF-8 or UTF-16.
##   The DriverUnicodeEncoding setting will cause SimbaDM to run in UTF-8 when set to 2 or UTF-16 when set to 1.

[Driver]
DriverManagerEncoding=UTF-32
ErrorMessagesPath=${installation_root}/ErrorMessages
LogPath=[LogPath]
SwapFilePath=/tmp

## - Uncomment the ODBCInstLib corresponding to the Driver Manager being used.
## - Note that the path to your ODBC Driver Manager must be specified in LD_LIBRARY_PATH.

# Generic ODBCInstLib
#   iODBC
ODBCInstLib=libiodbcinst.${libext}

#   SimbaDM / unixODBC
#ODBCInstLib=libodbcinst.${libext}

# AIX specific ODBCInstLib
#   iODBC
#ODBCInstLib=libiodbcinst.a(libiodbcinst.${libext}.2)

#   SimbaDM
#ODBCInstLib=libodbcinst.a(odbcinst.${libext})

#   unixODBC
#ODBCInstLib=libodbcinst.${libext}.2
EOF
	close $outfh;

	# write odbc.ini file
	open(my $outfh, ">", "${out_dir}/odbc.ini") or die "Open failed on odbc.ini\n";
	print $outfh <<EOF;
[ODBC]
Trace=no

[ODBC Data Sources]
${dsnname32}=${drivername32}
${dsnname64}=${drivername64}

[${dsnname32}]
# This key is not necessary and is only to give a description of the data source.
Description=${dsn_description32}

# Driver: The location where the ODBC driver is installed to.
Driver=${installation_root}/${libdir32}/lib${lowerbrandingfilename}${lowertrimmeddriverpublicname}odbc32${libvar}.so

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

[${dsnname64}]
# This key is not necessary and is only to give a description of the data source.
Description=${dsn_description64}

# Driver: The location where the ODBC driver is installed to.
Driver=${installation_root}/${libdir64}/lib${lowerbrandingfilename}${lowertrimmeddriverpublicname}odbc64${libvar}.so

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
# MaxLongVarchar
# ProxyHost=
# ProxyPort=

EOF
	close $outfh;

	# write odbcinst.ini file
	open(my $outfh, ">", "${out_dir}/odbcinst.ini") or die "Open failed on odbcinst.ini\n";
	print $outfh <<EOF;
[ODBC Drivers]
${drivername32}=Installed
${drivername64}=Installed

[${drivername32}]
Description=${driver_description32}
Driver=${installation_root}/${libdir32}/lib${lowerbrandingfilename}${lowertrimmeddriverpublicname}odbc32${libvar}.so

[${drivername64}]
Description=${driver_description64}
Driver=${installation_root}/${libdir64}/lib${lowerbrandingfilename}${lowertrimmeddriverpublicname}odbc64${libvar}.so
EOF
	close $outfh;

	say "==========Successful completion of MakeLinuxIniFiles==========";
	return 0;
}

1;
