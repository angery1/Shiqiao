# Windows PowerShell 5.1. Local publisher only. Never export the private key.
param([switch]$NewKey,[string]$Binary='Shiqiao.exe',[string]$Version='1.1.1',[string]$Output='Shiqiao.update')
$ErrorActionPreference='Stop'
$pub=Join-Path $PSScriptRoot 'release_key.h'
$cp=New-Object System.Security.Cryptography.CspParameters 24
$cp.KeyContainerName='Shiqiao.Windows.Release.v1'
$cp.KeyNumber=2
$cp.Flags=[Security.Cryptography.CspProviderFlags]::UseNonExportableKey
if(!$NewKey){
 $cp.Flags=[Security.Cryptography.CspProviderFlags]::UseExistingKey
}elseif(Test-Path -LiteralPath $pub){throw 'Public key already pinned. Refusing replacement.'}
$rsa=New-Object Security.Cryptography.RSACryptoServiceProvider(3072,$cp)
try{
 $rsa.PersistKeyInCsp=$true
 $m=$rsa.ExportParameters($false)
 if($rsa.KeySize -ne 3072 -or [Convert]::ToBase64String($m.Exponent) -ne 'AQAB'){throw 'Unexpected public key format.'}
 $modulus=[BitConverter]::ToString($m.Modulus).Replace('-','').ToLowerInvariant()
 $header='#pragma once' + [Environment]::NewLine + 'static constexpr char publicModulus[] = "' + $modulus + '";'
 if($NewKey){
  [IO.File]::WriteAllText($pub,$header+[Environment]::NewLine,[Text.Encoding]::ASCII)
  Write-Host 'Pinned public key. The non-exportable signing key remains in the Windows user keystore.'
  return
 }
 if(([IO.File]::ReadAllText($pub)).Trim().Replace([string][char]13,'') -ne $header.Replace([string][char]13,'')){throw 'Signing key does not match the pinned key.'}
 if($Version -notmatch '^\d{1,4}\.\d{1,4}\.\d{1,4}$'){throw 'Invalid version.'}
 $file=Get-Item -LiteralPath $Binary
 if($file.VersionInfo.ProductVersion -ne $Version){throw 'Executable version mismatch.'}
 $hash=(Get-FileHash -LiteralPath $file.FullName -Algorithm SHA256).Hash.ToLowerInvariant()
 $payload="SHIQIAO1" + [char]10 + $Version + [char]10 + $hash + [char]10 + $file.Length + [char]10
 $encoding=[Text.Encoding]::ASCII
 $sig=$rsa.SignData($encoding.GetBytes($payload),'SHA256')
 if(!$rsa.VerifyData($encoding.GetBytes($payload),'SHA256',$sig)){throw 'Verification failed'}
 $text=$payload+[BitConverter]::ToString($sig).Replace('-','').ToLowerInvariant()+[char]10
 [IO.File]::WriteAllText($ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Output),$text,$encoding)
 Write-Host "Signed $Version sha256 $hash"
}finally{$rsa.Dispose()}
