#!/usr/bin/perl


#####################################################################
# Script: MD5Sum.pl
# Description:
#   Functions related to calculating the MD5Sum.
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

use Digest::MD5;

# Fixup order of log output, for sub-calls
$| = 1;


# Calculate the MD5Sum of a single file and return it.
# Arg 0 - The name of the file.
# Return - The MD5Sum as a string.
sub MD5SumFile
{
  LogBeginScript("MD5SumFile", @_);

    my $file = $_[0];
    
    open(FILE, "<".$file) or die "Can't open '$file': $!";
    binmode(FILE);

    $md5 = Digest::MD5->new;
    $md5->addfile(FILE);
    close(FILE);
	LogEndScript("MD5SumFile", 0);
    return $md5->hexdigest;
}

# Calculate all MD5Sums in a directory
# Arg 1 - The name of the output file.
# Arg 2 - The name of the directory.
sub WriteMD5SumsToFile
{
  LogBeginScript("WriteMD5SumsToFile", @_);
  
    opendir(DIR, $_[1]) or die "Can't open directory $_[1]";
    
    my %table = ();
    while (my $currentFile = readdir(DIR))
    {

        next if ($currentFile =~ m/^\./);        
        next unless (-d "$_[1]/$file");
        next if ($currentFile =~ m/\.log$/);
        next if ($currentFile =~ m/\.md5sum.txt$/);
        
        $table{$currentFile} = MD5SumFile($_[1].$_Slash.$currentFile);
    }
    closedir(DIR);
    
    open(OUTPUT_FILE, ">".$_[0]) or die "Can't open output file $_[0]";
    print OUTPUT_FILE "FileName, MD5SUM\n";
    while ( my ($key, $value) = each(%table) )
    {
        print OUTPUT_FILE "$key, $value\n";
    }    
    close(OUTPUT_FILE);
}

1;

