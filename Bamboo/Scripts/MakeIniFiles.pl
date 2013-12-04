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
# NOT indented, as the EOF trick would copy the indent.
sub createIniFiles {
my ($driver_dir,$bitness,$libvar,$out_dir) = @_;

print "Ini files, creating with $driver_dir, $bitness, $libvar in $out_dir\n";

# Create dir, if needed.
if($out_dir ne ".") {
	File::Path::mkpath($out_dir);
}

# Write simba.ini file
open(my $outfh, ">", "$out_dir/simba.oracleodbc.ini") or die "Open failed on simba.ini\n";
print $outfh <<EOF;
[Driver]

## - Note that this default DriverManagerEncoding of UTF-32 is for iODBC.
## - unixODBC uses UTF-16 by default.
## - If unixODBC was compiled with -DSQL_WCHART_CONVERT, then UTF-32 is the correct value.
##   Execute 'odbc_config --cflags' to determine if you need UTF-32 or UTF-16 on unixODBC
## - SimbaDM can be used with UTF-8 or UTF-16.
##   The DriverUnicodeEncoding setting will cause SimbaDM to run in UTF-8 when set to 2 or UTF-16 when set to 1.

DriverManagerEncoding=UTF-32
ErrorMessagesPath=/opt/simba/oracleodbc/ErrorMessages/
LogLevel=0
LogPath=


## - Uncomment the ODBCInstLib corresponding to the Driver Manager being used.
## - Note that the path to your ODBC Driver Manager must be specified in LD_LIBRARY_PATH (LIBPATH for AIX).
## - Note that AIX has a different format for specifying its shared libraries.

# Generic ODBCInstLib
#   iODBC
ODBCInstLib=libiodbcinst.so

#   SimbaDM / unixODBC
#ODBCInstLib=libodbcinst.so

# AIX specific ODBCInstLib
#   iODBC
#ODBCInstLib=libiodbcinst.a(libiodbcinst.so.2)

#   SimbaDM
#ODBCInstLib=libodbcinst.a(odbcinst.so)

#   unixODBC
#ODBCInstLib=libodbcinst.a(libodbcinst.so.1)

EOF
close $outfh;

# write odbc.ini file
open(my $outfh, ">", "$out_dir/odbc.ini") or die "Open failed on odbc.ini\n";
print $outfh <<EOF;
[ODBC]
# Specify any global ODBC configuration here such as ODBC tracing.

[ODBC Data Sources]
Sample Simba Oracle DSN 32=Simba Oracle ODBC Driver 32-bit
Sample Simba Oracle DSN 64=Simba Oracle ODBC Driver 64-bit

[Sample Simba Oracle DSN 32]

# Description: DSN Description.
# This key is not necessary and is only to give a description of the data source.
Description=Simba Oracle ODBC Driver (32-bit) DSN

# Driver: The location where the ODBC driver is installed to.
Driver=/opt/simba/oracleodbc/lib/32/libOracleODBC32.so

# The DriverUnicodeEncoding setting is only used for SimbaDM
# When set to 1, SimbaDM runs in UTF-16 mode.
# When set to 2, SimbaDM runs in UTF-8 mode.
#DriverUnicodeEncoding=2

# Values for HOST, PORT, KrbFQDN, and KrbServiceName should be set here.
# They can also be specified on the connection string.
DSN=Sample Simba Oracle DSN 32
HOST=[HOST]
PORT=[PORT]
PWD=[PASSWORD]
SVC=[SERVICE NAME]
UID=[USERNAME]
DriverUnicodeEncoding=2

[Sample Simba Oracle DSN 64]

# Description: DSN Description.
# This key is not necessary and is only to give a description of the data source.
Description=Simba Oracle ODBC Driver (64-bit) DSN

# Driver: The location where the ODBC driver is installed to.
Driver=/opt/simba/oracleodbc/lib/64/libOracleODBC64.so

# The DriverUnicodeEncoding setting is only used for SimbaDM
# When set to 1, SimbaDM runs in UTF-16 mode.
# When set to 2, SimbaDM runs in UTF-8 mode.
#DriverUnicodeEncoding=2

# Values for HOST, PORT, KrbFQDN, and KrbServiceName should be set here.
# They can also be specified on the connection string.
DSN=Sample Simba Oracle DSN 64
HOST=[HOST]
PORT=[PORT]
PWD=[PASSWORD]
SVC=[SERVICE NAME]
UID=[USERNAME]
DriverUnicodeEncoding=2
EOF
close $outfh;

# write odbc.ini file
open(my $outfh, ">", "$out_dir/odbcinst.ini") or die "Open failed on odbcinst.ini\n";
print $outfh <<EOF;
[ODBC Drivers]
Simba Oracle ODBC Driver 32-bit=Installed
Simba Oracle ODBC Driver 64-bit=Installed

[Simba Oracle ODBC Driver 32-bit]
Description=Simba Oracle ODBC Driver (32-bit)
Driver=/opt/simba/oracleodbc/lib/32/libOracleODBC32.so

[Simba Oracle ODBC Driver 64-bit]
Description=Simba Oracle ODBC Driver (64-bit)
Driver=/opt/simba/oracleodbc/lib/64/libOracleODBC64.so

## The option below is for using unixODBC when compiled with -DSQL_WCHART_CONVERT.
## Execute 'odbc_config --cflags' to determine if you need to uncomment it.
# IconvEncoding=UCS-4LE
EOF
close $outfh;

return 0;
}

1;
