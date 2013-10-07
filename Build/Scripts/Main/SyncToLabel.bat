@REM Temporary Script to sync myltiple Development branches to a given label

set P4PORT=birch.orbital.ad:1666
set P4USER=odbcproduct
set P4CLIENT=SEN-Build-2
set force=-f
set label=OracleODBC_1.0.1.1001


p4 sync  %force% //SimbaEngine/Maintenance/9.1/...@%label%
p4 sync  %force% //Drivers/OracleODBC/Maintenance/1.0/...@%label%
