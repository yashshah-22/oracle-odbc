#!/usr/bin/perl -w

# Loop every second analyzing the CPU utilization per core
# Useful when needing an automated system to wait until services
# have finished starting.
 
#use v5.26; # includes use strict;
use strict;
use warnings;
use List::Util qw(sum);
use Fcntl;

# usage block, when 'help' is passed in
if ($ARGV[0] && $ARGV[0] eq 'help')
{
    print ("No Params: Loop every second printing the per core CPU utilization\n");
    print ("ARGV[0] = Will exit when below this CPU utilization %\n");
    print ("ARGV[1] = Maximum time in seconds to wait for threshold to be reached\n");
    print ("ARGV[2] = Number of seconds which threshold must be under prior to exit\n");
    print ("ARGV[3] = '-q', Quiet Mode\n");
    exit;
}

my $average_threshold = 0;
if ($ARGV[0])
{
  $average_threshold = $ARGV[0];
}

my $timeout_seconds = 0;
if ($ARGV[1])
{
  $timeout_seconds = $ARGV[1];
}

my $threshold_count_min = 0;
if ($ARGV[2])
{
  $threshold_count_min = $ARGV[2];
}

my $quiet_mode = 0;
if ($ARGV[3] && $ARGV[3] eq '-q')
{
  $quiet_mode = 1;
}

if(!$quiet_mode)
{
  print ("Average Threshold: ", $average_threshold);
  print (", Timeout Seconds: ", $timeout_seconds);
  print (", Threshold Count Min: ", $threshold_count_min);
}

# Open /proc/cpuinfo and count the number of cpus in the system
# For each cpu this file will have a section of description of that cpu
# And each such file will contain a field "processor" which lists the
# processor number of that processor.
 
my $cpu_count;
my $file = "/proc/cpuinfo";
open my $fh, '<', $file or die "Could not open '$file' $!";
while (my $line = <$fh>) 
{
  chomp $line;
  if ($line =~ /processor/) 
  {
    $cpu_count++;
  }
}

if (!$quiet_mode)
{
  print(", CPU Count: ", $cpu_count, "\n");
}

# Initialize old states for each cpu.
my @idle_old = split ('', 0 x $cpu_count);
my @total_old = split ('', 0 x $cpu_count);
my $update_cycle = 0;
my $total_usage = 100 * $cpu_count;
my $timeout_reached = 0;
my $threshold_count = 0;
my $continue_looping = 1;

# Update cpu usage, drop out if usage is less than threshold
while ($continue_looping)
{
  # Open /proc/stat file
  open (my $STAT, "/proc/stat") or die "Cannot open /proc/stat\n";
 
  my $count = 0;
  $total_usage = 0;

  if (!$quiet_mode)
  {
    print "[Update cycle: $update_cycle]\n";
  }

  while (<$STAT>)
  {
    # Find the lines starting with cpu followed by a number and whitespace and parse it
    # Formula is to find the delta of total time and idle time of the cpu from the last update
    # and calcute the ratio of time in processing (not idle) to the total time this cycle.
    # check manual for /proc/status field description (man 5 proc). Also average the n number of cpus and
    # show the overall cpu usage.
     
    next unless ("$_" =~ m/^cpu[0-9]+\s+/);
 
    my @cpu_time_info = split (/\s+/, "$_");
    shift @cpu_time_info;
    my $total = sum(@cpu_time_info);
    my $idle = $cpu_time_info[3];
 
    my $del_idle = $idle - $idle_old[$count];
    my $del_total = $total - $total_old[$count];
 
	# if $del_total equals to zero we set the cpu usage to zero as the total time
	# did not change
	my $this_cpu_usage = 0; 

	# otherwise calculate as normal
	if ($del_total != 0)
	{
		$this_cpu_usage = 100 * (($del_total - $del_idle)/$del_total);
	}
	
	
    $total_usage = $total_usage + $this_cpu_usage;

    if (!$quiet_mode)
    { 
      printf ("CPU %d Usage: %0.2f%%\n", $count, $this_cpu_usage);
    }

    $idle_old[$count] = $idle;
    $total_old[$count] = $total;
 
    $count++;
  }
  $update_cycle++;

  # determine if loop should continue

  # if a timeout was specified, has it been reached?
  if ($timeout_seconds > 0 && $update_cycle == $timeout_seconds)
  {
    $timeout_reached = 1;
  }

  # inc counter if total usage is less than current usage (cpu * average)
  if ($total_usage < $cpu_count * $average_threshold)
  {
    $threshold_count++;
  }
  else
  {
    $threshold_count = 0;
  }

  if (!$quiet_mode)
  {
    print ("Update cycle: ", $update_cycle);
    printf (", Total CPU Usage: %0.2f%%", $total_usage/$cpu_count);
    print (", Threshold count: ", $threshold_count, "\n\n");
  }

  if (($threshold_count > $threshold_count_min && $update_cycle > 2) || $timeout_reached)
  {
    $continue_looping = 0;
  }

  close ($STAT);
  sleep 1;
}
