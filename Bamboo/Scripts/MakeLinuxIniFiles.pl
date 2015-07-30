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

my $dsnname = "Sample Simba Oracle DSN";
my $drivername = "Simba Oracle ODBC Driver";

# Create dir, if needed.
if($out_dir ne ".") {
	File::Path::mkpath($out_dir);
}

my $lib_dir = "lib";
my $lib_dir64 = $lib_dir;
my $lib_dir32 = $lib_dir;
if ($ENV{bamboo_RETAIL_SUFFIX} ne "_RTU")
{
	$lib_dir64 = $lib_dir64."/64";
	$lib_dir32 = $lib_dir32."/32";
}

# Write simba.ini file
open(my $outfh, ">", "${out_dir}/simba.oracleodbc.ini") or die "Open failed on simba.oracleodbc.ini\n";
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
ODBCInstLib=libiodbcinst.${libext}

#   SimbaDM / unixODBC
#ODBCInstLib=libodbcinst.${libext}

# AIX specific ODBCInstLib
#   iODBC
#ODBCInstLib=libiodbcinst.a(libiodbcinst.${libext}.2)

#   SimbaDM
#ODBCInstLib=libodbcinst.a(odbcinst.${libext})

#   unixODBC
#ODBCInstLib=libodbcinst.a(libodbcinst.${libext}.1)
EOF
close $outfh;

# write odbc.ini file
open(my $outfh, ">", "${out_dir}/odbc.ini") or die "Open failed on odbc.ini\n";

if ($ENV{bamboo_RETAIL_SUFFIX} ne "_RTU")
{
print $outfh <<EOF;
## If you did not install in the default directory, replace '$driver_dir' 
## with the correct location.

[ODBC]
Trace=no

[ODBC Data Sources]
${dsnname} 32-bit=${drivername} 32-bit
${dsnname} 64-bit=${drivername} 64-bit

[${dsnname} 32-bit]
# This key is not necessary and is only to give a description of the data source.
Description=${drivername}(32-bit) DSN

# Driver: The location where the ODBC driver is installed to.
Driver=${driver_dir}/${lib_dir32}/libsimbaoracleodbc32.so

# Required: These values can also be specified in the connection string.
HOST=[HOST]
PORT=1521
SVC=ORCL
UID=[USERNAME]
PWD=[PASSWORD]
MEMLIM=104857600

[${dsnname} 64-bit]
# This key is not necessary and is only to give a description of the data source.
Description=${drivername}(64-bit) DSN

# Driver: The location where the ODBC driver is installed to.
Driver=${driver_dir}/${lib_dir64}/libsimbaoracleodbc64.so

# Required: These values can also be specified in the connection string.
HOST=[HOST]
PORT=1521
SVC=ORCL
UID=[USERNAME]
PWD=[PASSWORD]
MEMLIM=104857600

EOF
}
else
{
print $outfh <<EOF;
## If you did not install in the default directory, replace '$driver_dir' 
## with the correct location.

[ODBC]
Trace=no

[ODBC Data Sources]
${dsnname}=${drivername}

[${dsnname}]
# This key is not necessary and is only to give a description of the data source.
Description=${drivername} DSN

# Driver: The location where the ODBC driver is installed to.
Driver=${driver_dir}/${lib_dir}/libsimbaoracleodbc${bitness}.so

# Required: These values can also be specified in the connection string.
HOST=[HOST]
PORT=1521
SVC=ORCL
UID=[USERNAME]
PWD=[PASSWORD]
MEMLIM=104857600

EOF
}
close $outfh;

# write odbcinst.ini file
open(my $outfh, ">", "${out_dir}/odbcinst.ini") or die "Open failed on odbcinst.ini\n";

if ($ENV{bamboo_RETAIL_SUFFIX} ne "_RTU")
{
print $outfh <<EOF;
## If you did not install in the default directory, replace '${driver_dir}' 
## with the correct location.

[ODBC Drivers]
${drivername} 32-bit=Installed
${drivername} 64-bit=Installed

[${drivername} 32-bit]
Description=${drivername}(32-bit)
Driver=${driver_dir}/${lib_dir32}/libsimbaoracleodbc32.so

[${drivername} 64-bit]
Description=${drivername}(64-bit)
Driver=${driver_dir}/${lib_dir64}/libsimbaoracleodbc64.so

EOF
}
else
{
print $outfh <<EOF;
## If you did not install in the default directory, replace '${driver_dir}' 
## with the correct location.

[ODBC Drivers]
${drivername}=Installed

[${drivername}]
Description=${drivername}
Driver=${driver_dir}/${lib_dir}/libsimbaoracleodbc${bitness}.so

EOF
}
close $outfh;

return 0;
}

1;
