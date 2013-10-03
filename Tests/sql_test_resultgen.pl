#!/usr/bin/perl

use DBI;
use XML::Parser;

if (@ARGV < 2)
{
    print "Missing parameters: <InputFile> <ConnectionString> <TestSetName (optional)>\n";
	exit -1;
}

my $dbh = undef;

%typeName = (
	1 => "SQL_CHAR",                 
	12 => "SQL_VARCHAR",
	-1 => "SQL_LONGVARCHAR",
	-8 => "SQL_WCHAR",
	-9 => "SQL_WVARCHAR",
	-10 => "SQL_WLONGVARCHAR",
	3 => "SQL_DECIMAL",
	2 => "SQL_NUMERIC",
	5 => "SQL_SMALLINT",
	4 => "SQL_INTEGER",
	7 => "SQL_REAL",
	6 => "SQL_FLOAT",
	8 => "SQL_DOUBLE",
	-7 => "SQL_BIT",
	-6 => "SQL_TINYINT",
	-5 => "SQL_BIGINT",
	-2 => "SQL_BINARY",
	-3 => "SQL_VARBINARY",
	-4 => "SQL_LONGVARBINARY",
	91 => "SQL_TYPE_DATE",
	92 => "SQL_TYPE_TIME",
	93 => "SQL_TYPE_TIMESTAMP",
	9 => "SQL_DATE",
	10 => "SQL_TIME",
	11 => "SQL_TIMESTAMP",
	102 => "SQL_INTERVAL_MONTH",
	101 => "SQL_INTERVAL_YEAR",
	107 => "SQL_INTERVAL_YEAR_TO_MONTH",
	103 => "SQL_INTERVAL_DAY",
	104 => "SQL_INTERVAL_HOUR",
	105 => "SQL_INTERVAL_MINUTE",
	106 => "SQL_INTERVAL_SECOND",
	108 => "SQL_INTERVAL_DAY_TO_HOUR",
	109 => "SQL_INTERVAL_DAY_TO_MINUTE",
	110 => "SQL_INTERVAL_DAY_TO_SECOND",
	111 => "SQL_INTERVAL_HOUR_TO_MINUTE",
	112 => "SQL_INTERVAL_HOUR_TO_SECOND",
	113 => "SQL_INTERVAL_MINUTE_TO_SECOND"
);

if ( $ARGV[0] =~ /(.*\/)?(.*)\.(cpp)/i || $ARGV[0] =~ /(.*\/)?(.*)\.(xml)/i )
{
	$setName = $2;
	$fileType = $3;
}

if (@ARGV > 2)
{
	$setName = $ARGV[2];
	print "Overriding TestSet Name to " . $setName . "\n";
}

%attr = (
	PrintError => 1,
	RaiseError => 0
);

if ( $fileType =~ /cpp/i )
{
	open( INPUT, $ARGV[0] );
	$testID = 0;
	
	while ( $line = <INPUT> )
	{	
		if ($line =~ m/SBT_ADD_SQL_TEST_(NO)?VALIDATE\( *(.*) *, *(.*) *, *\"(.*)\" *, *\"(.*)\" *, *\"(.*)\" *, *([0-9]*) *\);/)
		{	
			$testName = "SQL_QUERY";
			$query = $5;
			++$testID;
			generateResultSet($setName,$query,$testName,$testID);
		}
		elsif ($line =~ m/SBT_ADD_SQL_TEST_FAILURE\( *(.*) *, *(.*) *, *\"(.*)\" *, *\"(.*)\" *, *\"(.*)\" *\);/)
		{
			$testID = $testID + 1;
		}
	}
}

if ( $fileType =~ /xml/i )
{	
	my $parser = new XML::Parser(ErrorContext => 2);

	$parser->setHandlers(Start => \&start_handler,
						 End   => \&end_handler,
						 Char  => \&char_handler);

	$flagSQL = 0;
	$flagSkip = 0;
	$Failure = 0;
	$currentData = "";

	$parser->parsefile($ARGV[0]);
}

sub start_handler
{
	my $expat = shift;
	my $element = shift;

	if ($element eq "TestSet")
	{
		while (@_)
		{
			my $att = shift;
			my $val = shift;
			if ($att eq "Name")
			{
				$setName = $val;
			}
		}
	 }

	if ($element eq "Test")
	{
		$flagSQL = 0;
		$Failure = 0;
		$currentData = "";
		while (@_)
		{
			my $att = shift;
			my $val = shift;
			if ($att eq "Name")
			{
				$testName = $val;
			}
			if ($att eq "ID")
			{
				$testID = $val;
			}
		}
	 }
}

sub char_handler
{
	my ($p, $data) = @_;
	$currentData = $currentData . $data;
}

sub end_handler
{
	my $expat = shift;
	my $element = shift;

	if ( ($element eq "SQLRETURN") && ($currentData eq "SQL_ERROR") )
	{
		$Failure = 1;
	}

	if ($element eq "SQL")
	{
		$query = $currentData;
		$flagSQL = 1;
 	}
	
	if ($element eq "ResultFile")
	{
		$flagSkip = 1;
 	}

	if ( $element eq "Test" )
	{
		if ( ($flagSQL) && (!$Failure) )
		{
			if ( $flagSkip )
			{
				# References another result set, skip result set generation for this test case
				$flagSkip = 0;
			}
			else
			{
				generateResultSet($setName,$query,$testName,$testID);
			}
		}
		else
		{
			
		}
	}
}

sub generateResultSet
{
	my $mySetName = shift;
	my $myQuery = shift;
	my $myTestName = shift;
	my $myTestID = shift;

	$outputFileName = "ResultSets/" . uc($mySetName) . "-" . uc($myTestName) . "-" . $myTestID . ".xml";

	print "Generating results for query: " . $myQuery . " in " . $outputFileName . "\n";

	if (!defined($dbh))
    {
        $dbh = DBI->connect("dbi:ODBC:" . $ARGV[1]);
        $dbh->{LongReadLen} = 5000;
    }

	# try the next statement.
	my $sth = $dbh->prepare($myQuery) or return;
	$sth->execute() or return;

	# create the result set file after verifying the query works.
	open( OUTPUT, ">$outputFileName") ;
	binmode( OUTPUT, ":utf8" );
	print OUTPUT '<?xml version="1.0" encoding="utf-8"?>' . "\n";
	print OUTPUT '<ResultSet>' . "\n";
	print OUTPUT '  <ColumnDescriptions>' . "\n";

	for ($i = 0; $i < $sth->{NUM_OF_FIELDS}; ++$i)
	{
		print OUTPUT '    <Column>' . "\n";
		print OUTPUT '      <Name><![CDATA[' . $sth->{NAME}[$i] . ']]></Name>' . "\n";
		print OUTPUT '      <SQLType Type="' . $typeName{$sth->{TYPE}[$i]} . '" Precision="' . $sth->{PRECISION}[$i] . '" Scale="' . $sth->{SCALE}[$i] . '" />' . "\n";
		print OUTPUT '      <CType Type="SQL_C_WCHAR" BufferSize="1000" />' . "\n";
		print OUTPUT '    </Column>' , "\n";
	}

	print OUTPUT '  </ColumnDescriptions>' . "\n";

	# write cell data to a temp file
	$rowCount = 0;
	open( CELL_DATA_TEMP_FILE, ">cell_data_temp.xml" );
	binmode( CELL_DATA_TEMP_FILE, ":utf8" );
	
	while ( @fields = $sth->fetchrow_array() )
	{
		my $i = 0;
		++$rowCount;
		print CELL_DATA_TEMP_FILE '    <Row RowNumber="' . $rowCount . '">' . "\n";
		print CELL_DATA_TEMP_FILE '      ';
		foreach $field ( @fields )
		{
			if (defined($field))
			{
				$value = $field;
				# The sequence ]]> is the CDATA closing sequence. The way to work around this
				# is to use multiple CDATAs. The first will represent the ]] sequence. The next CDATA will add the > character.
				# This makes result sets harder to read though. In a result set, the string ]]]]><!CDATA[> actually means ]]>
				$value =~ s/\]\]>/]]]]><![CDATA[>/g;
                
                # Replace carriage returns with the string "\r\n" and put it in its own CDATA section. Newline characters do not get preserved when read from CDATA blocks.
                # Touchstone looks for distinct CDATA blocks with the string "\r\n" to handle newline characters.
                $value =~ s/\r\n/]]><![CDATA[\\r\\n]]><![CDATA[/g;

                # Replace carriage returns with the string "\r\n" and put it in its own CDATA section. Newline characters do not get preserved when read from CDATA blocks.
                # Touchstone looks for distinct CDATA blocks with the string "\r\n" to handle newline characters.
                $value =~ s/\r\n/]]><![CDATA[\\n]]><![CDATA[/g;
				if ($typeName{$sth->{TYPE}[$i]} =~ /BINARY/)
				{
					# Convert the raw binary buffer to a hexadecimal string.
					# Note: This may not be transferrable across different DSNs if they do not return uppercase chars for the hex string.
					$value = uc(unpack("H*", $field));
				}
				print CELL_DATA_TEMP_FILE '<Cell><![CDATA[' . $value . ']]></Cell>';
			}
			else
			{
				print CELL_DATA_TEMP_FILE '<Cell IsNull="true" />';
			}
			++$i;
		}
			print CELL_DATA_TEMP_FILE "\n";
			print CELL_DATA_TEMP_FILE '    </Row>' . "\n";
	}
	print CELL_DATA_TEMP_FILE '  </RowDescriptions>' . "\n";
	print CELL_DATA_TEMP_FILE '</ResultSet>' . "\n";

	# Now write the RowCount / RowDescriptions tag.
	print OUTPUT '  <RowDescriptions RowCount="' . $rowCount . '">' . "\n";
	# Now copy the cell data to the XML
	close( CELL_DATA_TEMP_FILE );
	open( CELL_DATA_TEMP_FILE, "cell_data_temp.xml" );
	binmode( CELL_DATA_TEMP_FILE, ":utf8" );
	while ($line = <CELL_DATA_TEMP_FILE>)
	{
		print OUTPUT $line;
	}
	close( CELL_DATA_TEMP_FILE );
	unlink( "cell_data_temp.xml" );
}

