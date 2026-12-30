param([switch]$UpdateIcon,[switch]$Probe)
$ErrorActionPreference='Stop'
Push-Location -LiteralPath $PSScriptRoot
try {
 $flags=@('-std=c++17','-Os','-static','-s','-ffunction-sections','-fdata-sections','-finput-charset=UTF-8','-Wl,--gc-sections','-Wl,--no-insert-timestamp')
 if ($UpdateIcon -or !(Test-Path -LiteralPath .\Shiqiao.ico)) {
  & g++ @flags 'makeicon.cpp' '-o' 'makeicon.exe' '-lgdiplus' '-lgdi32' '-lole32'
  if($LASTEXITCODE){throw 'Icon build failed'}
  & .\makeicon.exe
  if($LASTEXITCODE){throw 'Icon generation failed'}
 }
 & windres 'app.rc' '-O' 'coff' '-o' 'app.o'
 if($LASTEXITCODE){throw 'Resource compilation failed'}
 & g++ @flags '-municode' '-mwindows' 'main.cpp' 'app.o' '-o' 'Shiqiao.exe' '-lgdiplus' '-lgdi32' '-lole32' '-lshell32' '-luuid' '-lcomctl32' '-ldwmapi' '-lwinhttp' '-lbcrypt' '-lwintrust' '-lcrypt32' '-liphlpapi' '-lws2_32'
 if($LASTEXITCODE){throw 'Compilation failed'}
 if($Probe){
  & g++ @flags '-municode' 'probe.cpp' '-o' 'probe.exe' '-lbcrypt' '-lwinhttp'
  if($LASTEXITCODE){throw 'Probe compilation failed'}
 }
 Get-Item -LiteralPath '.\Shiqiao.exe' | Select-Object Name,Length
}finally{Pop-Location}
