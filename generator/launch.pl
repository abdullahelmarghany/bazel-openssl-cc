use strict;
use warnings;

# Arguments are supplied directly by the repository rule, never by a shell.
my @arguments;
for my $argument (@ARGV) {
    $argument =~ /\A([^\0]*)\z/s or die "Invalid launcher argument\n";
    push @arguments, $1;
}
my $temporary_directory = shift @arguments;
@arguments or die "Missing pinned executable\n";
%ENV = (PROOT_TMP_DIR => $temporary_directory, LC_ALL => 'C');
exec { $arguments[0] } @arguments;
die "Cannot execute pinned generator runtime: $!\n";
