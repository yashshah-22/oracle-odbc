#!/bin/bash

export P4PORT=perforce.orbital.ad:1666
export P4USER=odbcproduct
export P4CLIENT=SEN-Build-2

# p4 revert //Drivers/OracleODBC/Maintenance/1.0/...
p4 sync @"$1",@"$1"
# p4 sync -f //SimbaEngine/Maintenance/9.1/...  @"$1"
# p4 sync -f //Drivers/OracleODBC/Maintenance/1.0/Product/...  @"$1"
