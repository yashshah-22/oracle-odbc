#!/usr/bin/perl

use File::Copy;
use File::Path;
use File::Basename;
use Cwd;

# This script creates odbc.ini, odbcinst.ini, and simba.ini.


# write the three files, using your arguments.
# $driver_dir is where driver was installed, has lib and ErrorMessages subdirs.
# $driver_dir is often "$basedir/_driver".
# $libvar is _debug, when needed.
# $outdir is where the .ini files should be written, often '.'
# $libext is the library extension, "so" or "dylib".
# NOT indented, as the EOF trick would copy the indent.
sub createDarwinIniFiles {
my ($driver_dir,$libvar,$out_dir) = @_;

print "Ini files, creatin with $driver_dir, $libvar in $out_dir\n";

my $dsnname;
if($out_dir ne ".") {
	$dsnname = "Sample Simba MongoDB DSN";
} else {
	$dsnname = "Bamboo DSN";
}

# Create dir, if needed.
if($out_dir ne ".") {
	File::Path::mkpath($out_dir);
}

# Write simba.ini file
open(my $outfh, ">", "${out_dir}/simba.mongodbodbc.ini") or die "Open failed on simba.mongodbodbc.ini\n";
print $outfh <<EOF;
## If you did not install in the default directory, replace '$driver_dir' 
## with the correct location.

## - Note that this default DriverManagerEncoding of UTF-32 is for iODBC.
## - unixODBC uses UTF-16 by default.
## - If unixODBC was compiled with -DSQL_WCHART_CONVERT, then UTF-32 is the correct value.
##   Execute 'odbc_config --cflags' to determine if you need UTF-32 or UTF-16 on unixODBC
## - SimbaDM can be used with UTF-8 or UTF-16.
##   The DriverUnicodeEncoding setting will cause SimbaDM to run in UTF-8 when set to 2 or UTF-16 when set to 1.

[Driver]
DriverManagerEncoding=UTF-32
DSILogging=0
ErrorMessagesPath=${driver_dir}/ErrorMessages
LogLevel=0
LogPath=[LogPath]

## - Uncomment the ODBCInstLib corresponding to the Driver Manager being used.
## - Note that the path to your ODBC Driver Manager must be specified in LD_LIBRARY_PATH.

# Generic ODBCInstLib
#   iODBC
ODBCInstLib=libiodbcinst.dylib

#   SimbaDM / unixODBC
#ODBCInstLib=libodbcinst.dylib

# AIX specific ODBCInstLib
#   iODBC
#ODBCInstLib=libiodbcinst.a(libiodbcinst.dylib.2)

#   SimbaDM
#ODBCInstLib=libodbcinst.a(odbcinst.dylib)

#   unixODBC
#ODBCInstLib=libodbcinst.a(libodbcinst.dylib.1)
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
${dsnname}=${dsnname}

[${dsnname}]
# This key is not necessary and is only to give a description of the data source.
Description=Simba Oracle ODBC Driver DSN

# Driver: The location where the ODBC driver is installed to.
Driver=${driver_dir}/lib/libsimbaoracleodbc${libvar}.dylib

# The DriverUnicodeEncoding setting is only used for SimbaDM
# When set to 1, SimbaDM runs in UTF-16 mode.
# When set to 2, SimbaDM runs in UTF-8 mode.
#DriverUnicodeEncoding=2

# Values for HOST, PORT, KrbFQDN, and KrbServiceName should be set here.
# They can also be specified on the connection string.
DSN=Sample Simba Oracle DSN 32
HOST=192.168.222.213
PORT=1521
PWD=faa
SVC=oracle11gr2.woods.ad
MEMLIM=2179000
UID=faa
DriverUnicodeEncoding=2

EOF
close $outfh;

# write odbcinst.ini file
open(my $outfh, ">", "${out_dir}/odbcinst.ini") or die "Open failed on odbcinst.ini\n";
print $outfh <<EOF;
## If you did not install in the default directory, replace '${driver_dir}' 
## with the correct location.

[ODBC Drivers]
${dsnname}=Installed

[${dsnname}]
Driver=${driver_dir}/lib/libsimbaoracleodbc${libvar}.dylib
EOF
close $outfh;

return 0;
}

1;
