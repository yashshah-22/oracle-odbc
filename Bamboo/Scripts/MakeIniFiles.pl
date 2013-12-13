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

if($out_dir ne ".") 
{
    # universal builds don't need bitness in the name
	if($libext eq "dylib")
	{
		$dsnname = "Sample Simba Oracle DSN";
		$drivername = "Simba Oracle ODBC Driver";
		$dsn_description = "Simba Oracle ODBC Driver DSN";
		$driver_description = "Simba Oracle ODBC Driver";
		
	}
	# else it should be "so" for linux
	elsif($libext eq "so")	
    {
		$dsnname = "Sample Simba Oracle DSN ${bitness}-bit";
		$drivername = "Simba Oracle ODBC Driver ${bitness}-bit";
		$dsn_description = "Simba Oracle ODBC Driver(${bitness}-bit) DSN";
		$driver_description = "Simba Oracle ODBC Driver(${bitness}-bit)";
    }
} else {
	#TODO: Fix this its broken
	$dsnname = "Bamboo DSN";
}

# Create dir, if needed.
if($out_dir ne ".") {
	File::Path::mkpath($out_dir);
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
Driver=${driver_dir}/lib/libsimbaoracleodbc${bitness}${libvar}.${libext}

# Required: These values can also be specified in the connection string.
HOST=[HOST]
PORT=[PORT]
PWD=[PASSWORD]
SVC=[SERVICE NAME]
UID=[USERNAME]
MEMLIM=[DATA BUFFER MEMORY LIMIT]
DriverUnicodeEncoding=2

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
Driver=${driver_dir}/lib/libsimbaoracleodbc${bitness}${libvar}.${libext}
EOF
close $outfh;

return 0;
}

1;
