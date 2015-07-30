#!/usr/bin/perl

#Checks out extra OracleODBC components from Perforce 
sub checkOutExtraContents {
	
	CheckRequiredEnvironmentVariables('bamboo_ARCH','bamboo_COMPILER',
	'bamboo_DSUPPORT_P4BRANCH','bamboo_ARCH','bamboo_COMPILER');
	
	my $outdir = calculateOutdirFromArch($ENV{bamboo_ARCH},$ENV{bamboo_COMPILER});
	my $bitness = getBitness($outdir);
	
	# make nice names for variables and test values
	my $dsuppbranch = "$ENV{bamboo_DSUPPORT_P4BRANCH}";

	my($p4args,$logbase,$syncmode,$p4label)  = @_;

    #The following components are required by Maintenance/1.0 branch

	ExecAndLog("p4 $p4args sync $syncmode //Drivers/DriverShared/DriverSupport/${dsuppbranch}/...\@$p4label",
	"$logbase/p4get_DriverSupport.log","p4 warning");

	ExecAndLog("p4 $p4args sync $syncmode //Drivers/OracleODBC/ThirdParty/...\@$p4label",
	"$logbase/p4get_Thirdparty.log","p4 warning");
	
	ExecAndLog("p4 $p4args sync $syncmode //ThirdParty/openssl/openssl-1.0.0/...\@$p4label",
	"$logbase/p4get_Thirdparty.log","p4 warning");
	
	ExecAndLog("p4 $p4args sync $syncmode //ThirdParty/icu/icu-3.8.1/...\@$p4label",
	"$logbase/p4get_Thirdparty.log","p4 warning");

return 0;
}
# This 1 allows require to think it succeeded.
1;