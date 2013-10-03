2009-03-16:

Things need to be done in the future:
	- Test for SQLBindParameter
	- Test for SQLParamData
	- Test for SQLPutData
	- Performance orptimization for catalog functions (SQLTables and pass the search keyword to dsi)
	- Driver installation
	- Bug fixing
	- Test setup dialog.

Changes made to SimbaLib:
	- SqlCTypeMetadataFactory, SqlTypeMetadataFactory Moving new to try{} blocks to prevent memory leak.
	- DSIResult.cpp Fixes uninitialized pointer.
	- ImplDescriptor.cpp Fixes uninitialized pointer.

You need to define the following environment variables:

SIMBALIB_DIR 
	- Path to the install of SimbaLib that is being used to compile this project.  
			For example: C:\Projects\SimbaLib\Development\SQLEngineDev\Product\