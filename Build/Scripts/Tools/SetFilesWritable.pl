#!/usr/bin/perl


#####################################################################
# Script: SetFilesWritable.pl
# Description:
#   Sets all files in the $WorkingRoot tree to read-write
#
# Written By: Siuwing Tam
#
# Copyright (C) 1996-2004 Simba Technologies Incorporated
#
# History:
# DATE          Author        Comment
# 2004/02/06    ST            Initial creation.
# 2004/02/19    VS            Changed ProductRoot to WorkingRoot
# 2004/11/18    CS            Added Platform_Solaris Clauses
# 2008/07/07	SL	      Added Platform_AIX Clauses
# 2008/08/15    SL            Added Platform_HPUX Clauses
# 2010/04/25    JD            Fix incorrect invocation of chmod on
#                             Linux. Needs to be tested on Solaris.
# 2010/04/27    JD            Set StagingRoot files to writable.
# 
#####################################################################

#use current directory functions
use Cwd;
use Cwd 'abs_path';

# Fixup order of log output, for sub-calls
$| = 1;


# Sets all files in the $WorkingRoot tree to read-write
sub DoSetFilesWritable
{
  LogBeginScript("DoSetFilesWritable", @_);

	my $result = 1;

	# check if global WorkingRoot is set
	if (!defined($WorkingRoot) || ($WorkingRoot eq ""))
	{
		LogWriteError("Global variable \$WorkingRoot is not defined.");
		$result = -1;
	}

	# return if there is an error, any negative value
	if ($result < 0)
	{
		LogEndScript("DoSetFilesWritable", $result);
		return $result;
	}
	# set the files to read-write
	if ($Platform eq $Platform_Windows)
	{
		$result = 
			AuditExec("attrib -R $WorkingRoot /S /D");
		if ($result != 0)
		{
			LogWriteError("attrib command on folder itself failed.");
			LogEndScript("DoSetFilesWritable", -1);
			return -1; # we should return an error and not exit.
		}

		$result = 
			AuditExec("attrib -R  $WorkingRoot\\*.* /S /D");
		if ($result != 0)
		{
			LogWriteError("attrib command on folder contents failed.");
			LogEndScript("DoSetFilesWritable", -1);
			return -1; # we should return an error and not exit.
		}
	}

	elsif (($Platform eq $Platform_Linux) || ($Platform eq $Platform_Darwin) || ($Platform eq $Platform_AIX) || ($Platform eq $Platform_HPUX) || ($Platform eq $Platform_Solaris)) 
        {
		$result = 
			AuditExec("chmod", "-R", "uoga+rw", "$WorkingRoot");
		if ($result != 0)
		{
			LogWriteError("chmod command failed.");
			LogEndScript("DoSetFilesWritable", -1);
			return -1; # we should return an error and not exit.
		}
		$result = 
			AuditExec("chmod", "-R", "uoga+rw", "$StagingRoot");
		if ($result != 0)
		{
			LogWriteError("chmod command failed.");
			LogEndScript("DoSetFilesWritable", -1);
			return -1; # we should return an error and not exit.
		}
	}
# This was an older special case for Solaris... It may still be required for Solaris SPARC.
#	elsif ($Platform eq $Platform_Solaris)
#        {
#		$result = 
#			AuditExec("chmod", "-R", "+rw", "$WorkingRoot/*;");
#		if ($result != 0)
#		{
#			LogWriteError("chmod command failed.");
#			LogEndScript("DoSetFilesWritable", -1);
#			return -1; # we should return an error and not exit.
#		}

#		$result = 
#			AuditExec("chmod", "-R", "+rw", "$StagingRoot/*;");
#		if ($result != 0)
#		{
#			LogWriteError("chmod command failed.");
#			LogEndScript("DoSetFilesWritable", -1);
#			return -1; # we should return an error and not exit.
#		}
#	}

	LogEndScript("DoSetFilesWritable", $result);

	return $result;

} # DoSetFilesWritable

1;

