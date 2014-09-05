# Fixup order of log output, for sub-calls
$| = 1;

use Cwd;
use Cwd 'abs_path';

sub DoCompileSimbaDotNet
{
    LogBeginScript("DoCompileSimbaDotNet");
    print "DoCompileSimbaDotNet...\n";
		
    my $res = 0;
    my $path = abs_path("$SimbaEngineWorkingRoot\\$SolutionsRelative");
    $path =~ s/\//\\/g;
	
    if($Compiler eq "Net2005")
    {
	      $devenv = $ENV{'DEVENV2005'};
		  $path=$path.$_Slash."Dot$Compiler".$_Slash."Simba.Net.sln";
    }
    elsif($Compiler eq "Net2008")
    {
	      $devenv = $ENV{'DEVENV2008'};
		   $path=$path.$_Slash."Dot$Compiler".$_Slash."Simba.Net.sln";
    }
    elsif($Compiler eq "VS2010")
    {
	      $devenv = $ENV{'DEVENV2010'};
		  $path=$path.$_Slash."$Compiler".$_Slash."Simba.Net.sln";
    }

    LogWrite("Compiler: $Compiler\n");
	LogWrite("sln_path: $path\n");

      
    $targetDLL = "Release";
      
    if ($BuildSimbaDotNet)
    {
        $res = AuditExec($devenv, $path, "/clean", "$targetDLL|Any CPU", "2>>&1");
        $res += AuditExec($devenv, $path, "/build", "$targetDLL|Any CPU", "2>>&1");

        if ($res != 0)
        {
            LogWriteError("Failed to compile SimbaDotNet Release Any CPU.");
        }
    }

    #if ($Build64BitOdbc)
    #{
    #    $res = AuditExec($devenv, $path, "/clean", "$targetDLL|x64", "2>>&1");
    #    $res += AuditExec($devenv, $path, "/build", "$targetDLL|x64", "2>>&1");
    #
    #    if ($res != 0)
    #    {
    #        LogWriteError("Failed to compile SimbaDotNet Release 64-bit.");
    #    }
    #}
	print "done\n";        
    LogEndScript("DoCompileSimbaDotNet",$res);
    return $res;
}