#!/usr/bin/perl

use File::Copy;
use File::Path;
use File::Basename;
use Cwd;

# This script creates odbc.ini, odbcinst.ini, and simba.ini.


# write the three files, using your arguments.
# $driver_dir is where driver was installed, has lib and ErrorMessages subdirs.
# $driver_dir is often "$basedir/_driver".
# $bitness is usually 32 or 64.
# $libvar is _debug, when needed.
# $outdir is where the .ini files should be written, often '.'
# $libext is the library extension, "so" or "dylib".
# NOT indented, as the EOF trick would copy the indent.
sub createIniFiles {
my ($driver_dir,$bitness,$libvar,$out_dir,$libext) = @_;

print "Ini files, creating with $driver_dir, $bitness, $libvar in $out_dir\n";

my $dsnname;
my $dsn_description;
my $BI_DRIVERNAME = $ENV{bamboo_DRV_PUBLICNAME};

if($out_dir ne ".") 
{
		$dsnname = "Sample Simba ${BI_DRIVERNAME} DSN";
		$drivername = "Simba ${BI_DRIVERNAME} ODBC Driver";
		$dsn_description = "Simba ${BI_DRIVERNAME} ODBC Driver DSN";
		$driver_description = "Simba ${BI_DRIVERNAME} ODBC Driver";
		
} else {
	#TODO: Fix this its broken
	$dsnname = "Bamboo DSN";
}

# Create dir, if needed.
if($out_dir ne ".") {
	File::Path::mkpath($out_dir);
}

# Write simba.ini file
open(my $outfh, ">", "${out_dir}/simba.".lc($BI_DRIVERNAME)."odbc.ini") or die "Open failed on simba.".lc($BI_DRIVERNAME)."odbc.ini\n";
print $outfh <<EOF;
## If you did not install in the default directory, replace '$driver_dir' 
## with the correct location.

[Driver]
## - Note that this default DriverManagerEncoding of UTF-32 is for iODBC.
DriverManagerEncoding=UTF-32
ErrorMessagesPath=${driver_dir}/ErrorMessages
LogLevel=0
LogPath=[LogPath]

## - Note that the path to your ODBC Driver Manager must be specified in DYLD_LIBRARY_PATH.

# Generic ODBCInstLib
#   iODBC
ODBCInstLib=libiodbcinst.dylib
EOF
close $outfh;

# write odbc.ini file
open(my $outfh, ">", "${out_dir}/odbc.ini") or die "Open failed on odbc.ini\n";
print $outfh <<EOF;
## If you did not install in the default directory, replace '$driver_dir' 
## with the correct location.

[ODBC]
Trace=no

[ODBC Data Sources]
${dsnname}=${drivername}

[${dsnname}]
# This key is not necessary and is only to give a description of the data source.
Description=${dsn_description}

# Driver: The location where the ODBC driver is installed to.
Driver=${driver_dir}/lib/universal/libsimbaoracleodbc${libvar}.dylib

# They can also be specified on the connection string.
DSN=Sample Simba Oracle DSN
HOST=[HOST]
PORT=1521
PWD=[PASSWORD]
SVC=ORCL
UID=[USERNAME]
MEMLIM=104857600

EOF
close $outfh;

# write odbcinst.ini file
open(my $outfh, ">", "${out_dir}/odbcinst.ini") or die "Open failed on odbcinst.ini\n";
print $outfh <<EOF;
## If you did not install in the default directory, replace '${driver_dir}' 
## with the correct location.

[ODBC Drivers]
${drivername}=Installed

[${drivername}]
Description=${driver_description}
Driver=${driver_dir}/lib/universal/libsimbaoracleodbc.dylib
EOF
close $outfh;

return 0;
}

1;
