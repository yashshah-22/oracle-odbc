#use current directory functions
use Cwd;
use Cwd 'abs_path';

# Fixup order of log output, for sub-calls
$| = 1;

sub DoWriteVersionFile
{
    my $res=0;
    LogBeginScript("DoWriteVersionFile");
    if($WriteVersionFile)
    {
        $res=AuditExec("ATTRIB -R $version_file_path");
        my @temp=split(/\./,$VersionNumber);
        $temp[3]=$temp[3]+1;
        my $newVersionNumber=$temp[0].".".$temp[1].".".$temp[2].".000".$temp[3];
        open( VERSION_FILE,">$version_file_path");
        print VERSION_FILE "DotNetHardy Version: $newVersionNumber\n";
        print VERSION_FILE "SEN SDK Version: 9.0.3.1061";
        $res=AuditExec("ATTRIB +R $version_file_path");
    }
    LogEndScript("DoWriteVersionFile", $res);
    return $res;

}
