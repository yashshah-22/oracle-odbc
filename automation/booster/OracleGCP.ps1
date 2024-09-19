$driver = $args[0]
$touchstone = $args[1]
$booster = $args[2]
$gcpinstance = $args[3]

gcloud compute instances list

gcloud compute firewall-rules update allow-simba-remote --allow tcp:22,tcp:3389,tcp:5986

gcloud compute instances start $gcpinstance --zone=us-west1-a

gcloud compute instances list

$user = "simba_bigquery_dev01"
$pass = ConvertTo-SecureString –String 'L|RTD=(v;idgUl+' –AsPlainText -Force
#natIP is the external IP we need to connect. 
$computer = (gcloud compute instances describe $gcpinstance --format=json | ConvertFrom-Json | select -expand networkInterfaces | select -expand accessConfigs | select natIP).natIP
$credentials = New-Object -TypeName System.Management.Automation.PSCredential -ArgumentList $user,$pass
$root = "C:\bamboo-agent-home\xml-data\build-dir"

$ps = New-PSSession -ComputerName $computer -Credential $credentials -SessionOption (New-PSSessionOption -SkipCACheck -SkipCNCheck) -UseSSL

Invoke-Command -Session $ps -ScriptBlock { 
    rm "C:\bamboo-agent-home\xml-data\build-dir\Booster\*" -r -Force
	rm "C:\bamboo-agent-home\xml-data\build-dir\Staging\*" -r -Force
	rm "C:\bamboo-agent-home\xml-data\build-dir\*.zip" -r -Force
} -Verbose

Copy-Item -ToSession $ps -Path $driver -Destination $root -Verbose -Recurse -Force
Copy-Item -ToSession $ps -Path $touchstone -Destination $root -Verbose -Recurse -Force
Copy-Item -ToSession $ps -Path $booster -Destination "$root/Booster" -Recurse -Force
Copy-Item -ToSession $ps -Path "//oak.simba.ad/builds/Drivers/DriverTest/DriverTest.zip" -Destination $root -Verbose -Recurse -Force

Invoke-Command -Session $ps -ScriptBlock { 
    cd C:\bamboo-agent-home\xml-data\build-dir\Booster;python manual-run-booster.py Config\Projects\CloudODBC\BigQueryRemote.test
} -Verbose

Copy-Item -FromSession $ps -Path C:\bamboo-agent-home\xml-data\build-dir\Staging\test_output -Destination $root\ATA\Booster\bootstrap -Recurse -Force

#gcloud compute instances stop $gcpinstance --zone=us-west1-a
#powershell.exe -ExecutionPolicy ByPass  -File ./gcp.ps1 //oak.simba.ad/builds/Drivers/BigQueryODBC/2.0/compile/head_SEN_SimbaEngineSDK_10.1.3.1012/BigQueryODBC_w2012r2_vs2013_64.zip //oak.simba.ad/builds/Touchstone/10.1/compile/SimbaEngineSDK_10.1.3.1012/Touchstone_w2012r2_vs2013_64.zip C://bamboo-agent-home/xml-data/build-dir/ATA/Booster/Trunk/* C://bamboo-agent-home/xml-data/build-dir

