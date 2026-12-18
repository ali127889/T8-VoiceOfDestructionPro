# Used by Build.bat. Runs build-release.ps1 in this console, shows every error, and keeps a copy in build-log.txt.
$ErrorActionPreference = 'Continue'
Set-Location -LiteralPath $PSScriptRoot
$log = Join-Path $PSScriptRoot 'build-log.txt'
$ok = $true
try { Start-Transcript -Path $log -Force | Out-Null } catch { }
Write-Host "=== T8-VoiceOfDestruction Pro build  $(Get-Date -Format 'yyyy-MM-dd HH:mm:ss') ===" -ForegroundColor Cyan
try {
    & (Join-Path $PSScriptRoot 'build-release.ps1')
    if ($LASTEXITCODE -ne 0 -and $null -ne $LASTEXITCODE) { $ok = $false }
}
catch {
    $ok = $false
    Write-Host ''
    Write-Host 'BUILD ERROR:' -ForegroundColor Red
    Write-Host ($_ | Out-String) -ForegroundColor Red
}
Write-Host ''
if ($ok) {
    Write-Host '=== BUILD FINISHED OK ===  (your files are in artifacts\public\<name> and artifacts\private\<name>: the zips, the source zip, the documents and the licences)' -ForegroundColor Green
} else {
    Write-Host '=== BUILD FAILED ===  Scroll up to the first red error. The whole output is also saved in build-log.txt' -ForegroundColor Red
}
try { Stop-Transcript | Out-Null } catch { }
if ($ok -and (Test-Path -LiteralPath (Join-Path $PSScriptRoot 'artifacts'))) { Start-Process explorer.exe -ArgumentList ('"' + (Join-Path $PSScriptRoot 'artifacts') + '"') }
exit $(if ($ok) { 0 } else { 1 })
