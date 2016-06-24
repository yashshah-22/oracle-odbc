#!/usr/bin/perl
use File::Path;
use File::Glob;

# modifies the cmake file to include files required by Hive 
# assumes the caller already included the required files for ReadEntireFile and WriteEntireFile
sub addCpackLinux {		
    # find the directory the script is run in, NOT where the script is.
    my $basedir = Cwd::getcwd();
    
    my $driver_dir = "./_driver";

    print "Enter script addCpackLinux, current directory $basedir\n";
    
    #remove unused libraries 
    unlink(glob("$driver_dir/lib/*.a"));
    unlink(glob("$driver_dir/lib/*.la"));

    unlink(glob("$driver_dir/lib_ssl/*.a"));
    unlink(glob("$driver_dir/lib_ssl/*.la"));
    #unlink(glob("$driver_dir/lib_ssl/libcrypto*"));
    
    #remove copied symlink
    unlink("$driver_dir/lib/libclntsh.so");
    unlink("$driver_dir/lib/libocci.so");
    
    unlink("$driver_dir/lib_ssl/libssl.so");
    
    #change dir to avoid including the relative path in the symlinks 
    chdir("$driver_dir/lib/");
    #recreate symlinks for the libraries
    symlink("libclntsh.so.11.1","libclntsh.so");
    symlink("libocci.so.11.1","libocci.so");

    chdir("$driver_dir/lib_ssl/");
    symlink("libssl.so.1.0.0","libssl.so");
	symlink("libcrypto.so.1.0.0","libcrypto.so");
		
    chdir($basedir);
	
    return 0;
}
# This 1 allows require to think it succeeded.
1;