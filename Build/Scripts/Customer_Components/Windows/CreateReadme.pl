use File::Spec::Functions qw( catfile ); 
use Win32::OLE; 
use Win32::OLE::Const 'Microsoft Word'; 
use Cwd;
use Cwd 'abs_path';

# Fixup order of log output, for sub-calls
$| = 1;

sub DoCreateReadme
{

    my $res=0;

    LogBeginScript("DoCreateReadme");

    $Win32::OLE::Warn = 3; 

    my $word=get_word();

    $word->{Visible} = 1; 

    my $source_path = $DriverWorkingRoot.$_Slash."Docs".$_Slash."External".$_Slash."readme.docx";
    my $target_path = $DriverWorkingRoot.$_Slash."Docs".$_Slash."External".$_Slash."readme.PDF";

    my $doc = $word->{Documents}->Open("$source_path"); 

    $doc->SaveAs("$target_path",wdFormatPDF); 

    $doc->Close(0); 

    sub get_word { 
        my $word; 
        eval { 
            $word = Win32::OLE->GetActiveObject('Word.Application'); 
        }; 

        die "$@\n" if $@; 

        unless(defined $word) { 
            $word = Win32::OLE->new('Word.Application', sub { $_[0]->Quit }) 
                or die "Oops, cannot start Word: ", 
                   Win32::OLE->LastError, "\n"; 
        } 
        return $word; 
    } 

    LogEndScript("DoCreateReadme", $res);
    return $res;
}

1;
