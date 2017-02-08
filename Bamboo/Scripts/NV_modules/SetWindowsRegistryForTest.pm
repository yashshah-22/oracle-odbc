#!/usr/bin/perl


# Declare the module
package Driver::SetWindowsRegistryForTest;
use Exporter qw(import);  # This 'import' allows the module to export functions.

# This function sets up the windows registry for testing.  
# TODO: Notice that this is trashing the bamboo agent.

use Cwd;
use Win32::TieRegistry 0.20;
use warnings;
use v5.16; # includes use strict

use ATA::Bamboo::HelperFunctions;

sub setWindowsRegistry {
	say "==========Enter Driver::setWindowsRegistry==========";
	# arguments are a hashref.
	my ($hashRef) = @_;

	my $branding = $hashRef->{BAMBOO_DRV_BRAND};
	my $publicname = "Oracle";
	my $outdir = ATA::Bamboo::HelperFunctions::calculateOutdirFromArch($hashRef->{BAMBOO_ARCH},$hashRef->{BAMBOO_COMPILER});
	my $basedir = $hashRef->{baseDir};
	# Win32
 	$basedir =~ s#/#\\#g;
	
	say "the Branding name is ${branding} \n";
	say "the Driver's public name is ${publicname} \n";
	say "the Calcualted outdir is ${outdir} \n";
	say "the Basedir is ${basedir} \n";
	
	if (${outdir} eq "Win32"){
        $Registry->Delimiter("/");
        # Clean up all subkeys
        my $key = "HKEY_LOCAL_MACHINE/SOFTWARE/Wow6432Node/ODBC/ODBC.INI/Bamboo DSN";
        foreach my $subkey (keys %{$Registry->{$key}}) 
        {
          say "${subkey}";
          delete $Registry->{"${key}${subkey}"};
        }
        
		$Registry->{"HKEY_LOCAL_MACHINE/SOFTWARE/Wow6432Node/ODBC/ODBC.INI/Bamboo DSN"}= {
			"/Description" => "Sample ${branding} ${publicname} DSN",
			"/Driver" => "${branding} ${publicname} ODBC Driver",
			"/HOST" => "ora-11-ssl.c8uf5nto7odw.us-east-1.rds.amazonaws.com",
			"/PORT" => "1521",
			"/SVC" => "ORCL",
			"/USETNS" => "false",
			
		};
		
		$Registry->{"HKEY_LOCAL_MACHINE/SOFTWARE/Wow6432Node/ODBC/ODBC.INI/ODBC Data Sources"}= {
			"Bamboo DSN" => "${branding} ${publicname} ODBC Driver",
		};
		
		$Registry->{"HKEY_LOCAL_MACHINE/SOFTWARE/Wow6432Node/ODBC/ODBCINST.INI/ODBC Drivers"}= {
			"${branding} ${publicname} ODBC Driver" => "Installed",
		};

		$Registry->{"HKEY_LOCAL_MACHINE/SOFTWARE/Wow6432Node/ODBC/ODBCINST.INI/${branding} ${publicname} ODBC Driver"}= {
			"/Description" => "${branding} ${publicname} ODBC Driver",
			"Driver" => "${basedir}\\_driver32\\lib\\${branding}${publicname}ODBC_sb32.dll",
			"Setup" => "${basedir}\\_driver32\\lib\\${branding}${publicname}ODBC_sb32.dll",
		};
		
		$Registry->{"HKEY_LOCAL_MACHINE/SOFTWARE/Wow6432Node/${branding}/"} = {};
		$Registry->{"HKEY_LOCAL_MACHINE/SOFTWARE/Wow6432Node/${branding}/${branding} ${publicname} ODBC Driver/"} = {};
		$Registry->{"HKEY_LOCAL_MACHINE/SOFTWARE/Wow6432Node/${branding}/${branding} ${publicname} ODBC Driver/Driver/"} = {
			"/ErrorMessagesPath" => "${basedir}\\_driver32\\ErrorMessages",
		};
	}
	
	# Win64
	elsif (${outdir} eq "x64"){
        $Registry->Delimiter("/");
        # Clean up all subkeys        
        my $key = "HKEY_LOCAL_MACHINE/SOFTWARE/ODBC/ODBC.INI/Bamboo DSN";
        foreach my $subkey (keys %{$Registry->{$key}}) 
        {
          say "${subkey}";
          delete $Registry->{"${key}${subkey}"};
        }
        
		$Registry->{"HKEY_LOCAL_MACHINE/SOFTWARE/ODBC/ODBC.INI/Bamboo DSN"}= {
			"/Description" => "Sample ${branding} ${publicname} DSN",
			"/Driver" => "${branding} ${publicname} ODBC Driver",
			"/HOST" => "ora-11-ssl.c8uf5nto7odw.us-east-1.rds.amazonaws.com",
			"/PORT" => "1521",
			"/SVC" => "ORCL",
			"/USETNS" => "false",
		};
		$Registry->{"HKEY_LOCAL_MACHINE/SOFTWARE/ODBC/ODBC.INI/ODBC Data Sources"}= {
			"Bamboo DSN" => "${branding} ${publicname} ODBC Driver",
		};
		$Registry->{"HKEY_LOCAL_MACHINE/SOFTWARE/Wow6432Node/ODBC/ODBCINST.INI/ODBC Drivers"}= {
			"${branding} ${publicname} ODBC Driver" => "Installed",
		};
		$Registry->{"HKEY_LOCAL_MACHINE/SOFTWARE/ODBC/ODBCINST.INI/${branding} ${publicname} ODBC Driver"}= {
			"/Description" => "${branding} ${publicname} ODBC Driver",
			"Driver" => "${basedir}\\_driver64\\lib\\${branding}${publicname}ODBC_sb64.dll",
			"Setup" => "${basedir}\\_driver64\\lib\\${branding}${publicname}ODBC_sb64.dll",
		};

		$Registry->{"HKEY_LOCAL_MACHINE/SOFTWARE/${branding}/"} = {};
		$Registry->{"HKEY_LOCAL_MACHINE/SOFTWARE/${branding}/${branding} ${publicname} ODBC Driver/"} = {};
		$Registry->{"HKEY_LOCAL_MACHINE/SOFTWARE/${branding}/${branding} ${publicname} ODBC Driver/Driver/"} = {
			"/ErrorMessagesPath" => "${basedir}\\_driver64\\ErrorMessages",
		};
	}
	
	say "==========Successful completion of Driver::setWindowsRegistry========== \n";
	
	return 0;
}

# This 1 allows require to think it succeeded.
1;
