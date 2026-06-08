#!/usr/bin/perl

use strict;
use warnings;

my $version_file = "VERSION";

open(my $in, "<", $version_file) or die "Cannot open $version_file: $!\n";
my @lines = <$in>;
close($in);

my $updated = 0;
for my $line (@lines) {
  if ($line =~ /^BUILD_COUNT\s*=\s*(\d+)\s*$/) {
    my $count = $1 + 1;
    $line = "BUILD_COUNT = $count\n";
    $updated = 1;
    last;
  }
}

die "BUILD_COUNT not found in $version_file\n" unless $updated;

open(my $out, ">", $version_file) or die "Cannot write $version_file: $!\n";
print {$out} @lines;
close($out);
