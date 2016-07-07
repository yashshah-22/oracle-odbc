#!/usr/bin/perl

#########################################################################
# Script: LogOutput.pl
# Description:
#    Standard template for files
#
# Written By: Siuwing Tam
#
# Copyright (C) 1996-2004 Simba Technologies Incorporated
#
# History:
# DATE          Author      Comment
# 
# 2004/02/13    ST          Initial checkin.
# 2004/02/13    ST          Improve indenting
# 2004/02/15    ST          Add variable LogOutputToScreen to
#                           dump output to screen.
# 2004/02/16    ST          Fixed indenting on LogEndScript
# 2004/03/22    VS          Linux fixes
# 2004/09/14    ST          Added warning to LogEndScript if the
#                           result is not 0(easier to find problem spot)
# 2006/07/21    BT          Changes for Radicle
# 
#########################################################################

#use current directory functions
use Cwd;
use Cwd 'abs_path';

# Fixup order of log output, for sub-calls
$| = 1;

$IndentString = ". ";

sub OpenLog 
{
  # Screen output only
  # We do not want to output to a log file, so do not open one
  if ($LogOutputToScreen eq "YES")
  {
    print ("**** LOG OUTPUT TO SCREEN ONLY ****\n\n");
    return 1;
  }

  $res = open(LOGFILE, ">$LogFile") || die "Cannot open Logfile: $LogFile";
  if ($res == 0)
  {
    close(LOGFILE);
    return 1;	
  } 
  else 
  {
    open(STDOUTBACKUP, ">&STDOUT");
    open(STDOUT, ">>$LogFile") || die "Cannot redirect STDOUT";
    open(STDERRBACKUP, ">&STDERR");
    open(STDERR, ">>&STDOUT") || die "Cannot redirect STDERR";

    print "=" x 79;
    $startTime = localtime($^T);
    print "\nStarting: $startTime\n"; 
    print "=" x 79;
    print "\n";
    $indent = "";

    # this will go into the closeLog() function
    return 0;
  }
} 

sub LogBeginScript
{
  ## arg 0: script name
  ## arg 1: script params

  my $time = localtime($^T);
  my $script = shift;
  my $args = join(' ', @_);

  print("\n$script ($args) at $time\n");

  $indent = $indent . $IndentString;
}

sub LogEndScript 
{
  ## arg 0: script name
  ## arg 1: result code

  $script = shift;
  $result = shift;

  $indent = substr($indent, 0, -2);

  print("$indent" . "Finished $script with result: $result\n");

}

sub LogWrite
{
  ## arg 0: message

  print $indent . $_[0] . "\n";
}

sub LogWriteWarning 
{
  ## arg 0: message

  print("*Warning: " . $_[0] . "\n");
}

sub LogWriteError 
{
  ## arg 0: message

  print("***ERROR***\n" . $_[0] . "\n***ERROR***\n");
}

sub LogBeginExec 
{
  ## arg 0: program name
  ## arg 1: arguments

  my $script = shift;
  my $args = join(' ', @_);

  print("Exec: $script ($args)\n");
  $indent = $indent . $IndentString;

}

sub LogEndExec
{
  ## arg 0: result code

  print(". Result: $_[0]\n");
  $indent = substr($indent, 0, -2);

}

sub LogWriteFinalResult 
{
  ## arg 0: result code

  $indent = "";
  print "=" x 79;

  if ($_[0] == 0)
  {
    print("\n*** SUCCESS ***\n");
  }
  else
  {
    print("\n*** ERROR ***\n");
  }
  print "=" x 79;
  print "\n";
}


# Log the arguments of a call
# Arguments: argument description, argument value

sub LogWriteArgument
{
  ## arg 0: argument name
  ## arg 1: argument value

  print($indent . "Arguments: \$$_[0] = \"$_[1]\"\n");

}


sub CloseLog
{
  # output is to screen only, no log file to close
  if ($LogOutputToScreen eq "YES")
  {
    return 1;
  }

  close(STDOUT);
  open(STDOUT, ">&STDOUTBACKUP");	
  close(STDERR);
  open(STDERR, ">&STDERRBACKUP");

  close(LOGFILE);
}

1;
