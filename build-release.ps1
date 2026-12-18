#Requires -Version 5.1
[CmdletBinding()]
param(
    [string]$Dinput8Path,
    [string]$ActionableFramesPath,
    [string]$OutputDirectory,
    [string]$GameDirectory,
    [string]$ConfigPath
)

$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
if (!$ConfigPath) {
    # Your own build-release.psd1 is not part of the public source (.gitignore): when it is missing, the clean example next to it is used.
    $ConfigPath = Join-Path $PSScriptRoot 'build-release.psd1'
    if (!(Test-Path -LiteralPath $ConfigPath)) { $ConfigPath = Join-Path $PSScriptRoot 'build-release.example.psd1' }
}
$ConfigPath = (Resolve-Path -LiteralPath $ConfigPath).Path
$settings = Import-PowerShellDataFile -LiteralPath $ConfigPath
$configRoot = Split-Path -Parent $ConfigPath
$requiredKeys = @('OutputDirectory', 'MemoryAddressPath', 'ActionableFramesPath', 'ReadmePath', 'Dinput8Path', 'LoaderUrl', 'LoaderSha256')
foreach ($key in $requiredKeys) {
    if (!$settings.ContainsKey($key) -or $settings[$key] -isnot [string] -or
        ($key -ne 'Dinput8Path' -and [string]::IsNullOrWhiteSpace($settings[$key]))) {
        throw "Missing or invalid build setting: $key"
    }
}
foreach ($key in $settings.Keys) {
    if ($key -notin ($requiredKeys + 'GameDirectory' + 'BuildPrivate')) { throw "Unknown build setting: $key" }
}
if ($settings.ContainsKey('GameDirectory') -and $settings.GameDirectory -isnot [string]) {
    throw 'Invalid build setting: GameDirectory'
}
$buildPrivate = $false   # BuildPrivate = $true in your own build-release.psd1 also makes the private folder (with the full_unrestricted zip); the public source has it $false
if ($settings.ContainsKey('BuildPrivate')) {
    if ($settings.BuildPrivate -isnot [bool]) { throw 'Invalid build setting: BuildPrivate (use $true or $false)' }
    $buildPrivate = $settings.BuildPrivate
}
if ($settings.LoaderSha256 -notmatch '^[0-9a-fA-F]{64}$') {
    throw 'LoaderSha256 must contain 64 hexadecimal characters.'
}
function Resolve-ConfigPath([string]$Path) {
    if (!$Path) { return '' }
    if ([IO.Path]::IsPathRooted($Path)) { return $Path }
    return Join-Path $configRoot $Path
}
if (!$PSBoundParameters.ContainsKey('Dinput8Path')) { $Dinput8Path = Resolve-ConfigPath $settings.Dinput8Path }
if (!$PSBoundParameters.ContainsKey('ActionableFramesPath')) { $ActionableFramesPath = Resolve-ConfigPath $settings.ActionableFramesPath }
if (!$PSBoundParameters.ContainsKey('OutputDirectory')) { $OutputDirectory = Resolve-ConfigPath $settings.OutputDirectory }
$memoryAddressPath = Resolve-ConfigPath $settings.MemoryAddressPath
$installPath = Join-Path $PSScriptRoot 'packaging\HOW-TO-INSTALL.txt'   # the install text (credits underneath), in every zip
$updateLogPath = Join-Path $PSScriptRoot 'packaging\UPDATE-LOG.txt'     # what changed in each build, in every zip
$docsPrivDir = Join-Path $PSScriptRoot 'docs-private'                    # the manual of the private full_unrestricted package (never in git or in the public source zip)
$docsDir = Join-Path $PSScriptRoot 'docs'                                # the two manual PDFs (made by tools\make_manual.py)
if (!$PSBoundParameters.ContainsKey('GameDirectory') -and $settings.ContainsKey('GameDirectory')) {
    $GameDirectory = Resolve-ConfigPath $settings.GameDirectory
}
$installDirectory = $null
if (![string]::IsNullOrWhiteSpace($GameDirectory)) {
    $installDirectory = [IO.Path]::GetFullPath($GameDirectory)
    if (!(Test-Path -LiteralPath "$installDirectory\Polaris-Win64-Shipping.exe" -PathType Leaf)) {
        $installDirectory = Join-Path $installDirectory 'Polaris\Binaries\Win64'
    }
    if (!(Test-Path -LiteralPath "$installDirectory\Polaris-Win64-Shipping.exe" -PathType Leaf)) {
        throw "Game executable was not found in GameDirectory: $GameDirectory"
    }
}

$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
if (!(Test-Path -LiteralPath $vswhere)) {
    throw 'Install Visual Studio / Build Tools with MSVC v143 and the Windows 10 SDK.'
}
$vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (!$vs) { throw 'Visual Studio C++ build tools were not found.' }
$devcmd = Join-Path $vs 'Common7\Tools\VsDevCmd.bat'
$msbuild = Join-Path $vs 'MSBuild\Current\Bin\MSBuild.exe'

$output = [IO.Path]::GetFullPath($OutputDirectory)
$build = Join-Path $output 'build'
$work = Join-Path $output ([Guid]::NewGuid().ToString('N'))
$stage = Join-Path $work 'package'
$config = Join-Path $stage 'plugins\T8FrameOfDestruction\config'
# The build tag (kBuildTag in dll\ExtrasState.h, for example v0.68_213) names every file and folder, so builds and source match and old ones are never overwritten.
$tagMatch = Select-String -LiteralPath (Join-Path $PSScriptRoot 'dll\ExtrasState.h') -Pattern 'kBuildTag = "([^"]+)"'
if (!$tagMatch) { throw 'kBuildTag was not found in dll\ExtrasState.h' }
$tag = $tagMatch.Matches[0].Groups[1].Value
$zipDir = Join-Path $work 'zips'   # the zips are made here first and then placed into the public and private folders
$archive = Join-Path $zipDir ("T8-FrameOfDestruction-{0}-full_unrestricted-build.zip" -f $tag)
New-Item -ItemType Directory -Path $build, $config, $zipDir -Force | Out-Null

try {
    Copy-Item -LiteralPath $memoryAddressPath -Destination "$config\memory_address.ini"
    Copy-Item -LiteralPath $ActionableFramesPath -Destination "$config\actionable_frames.json"
    # The moveset engine (TKMovesets2 by Kiloutre) is bundled so the MOVESETS chapter works with no setup. Goes into every zip.
    $tkm = Join-Path $PSScriptRoot 'bundled\MovesetEngine'
    if (Test-Path -LiteralPath $tkm) { Copy-Item -LiteralPath $tkm -Destination (Join-Path $stage 'plugins\T8FrameOfDestruction\MovesetEngine') -Recurse }
    # Read explicitly as UTF-8 so Russian text also works in Windows PowerShell 5.1.
    # The documents in every zip: HOW-TO-INSTALL.txt, UPDATE-LOG.txt and the manual PDF of that product (the voice package gets the voice manual).
    $installText = Get-Content -LiteralPath $installPath -Raw -Encoding UTF8
    $updateText = Get-Content -LiteralPath $updateLogPath -Raw -Encoding UTF8
    function Set-Docs([string]$productName, [string]$manualFile, [string]$standardName = '') {   # $manualFile = the file in docs\ (one per package); $standardName = the name it gets in the zip (the mod looks for that name)
        Set-Content -LiteralPath "$stage\HOW-TO-INSTALL.txt" -Value $installText.Replace('{{ProductName}}', $productName) -Encoding UTF8
        Set-Content -LiteralPath "$stage\UPDATE-LOG.txt" -Value $updateText.Replace('{{ProductName}}', $productName) -Encoding UTF8
        Get-ChildItem -LiteralPath $stage -Filter '*-Manual.pdf' | Remove-Item -Force
        $manual = Join-Path $docsDir $manualFile
        if (!(Test-Path -LiteralPath $manual)) { $manual = Join-Path $docsPrivDir $manualFile }
        if (!(Test-Path -LiteralPath $manual) -and $manualFile -like '*full_unrestricted*') { $manual = Join-Path $docsDir 'T8-FrameOfDestruction-Manual-restricted_online_use.pdf' }   # a public build has no private manual: the plain DLL then gets the restricted manual
        if (!(Test-Path -LiteralPath $manual)) { throw "Manual not found: $manual. Run: python tools\make_manual.py" }
        if (!$standardName) { $standardName = $manualFile }
        Copy-Item -LiteralPath $manual -Destination "$stage\$standardName" -Force
    }
    Set-Docs 'T8-FrameOfDestruction' 'T8-FrameOfDestruction-Manual-full_unrestricted.pdf' 'T8-FrameOfDestruction-Manual.pdf'
    # The licences (MIT of the base mod, GPLv3 of the engine part) go into every zip.
    $licDir = Join-Path $PSScriptRoot 'LICENSES'
    if (Test-Path -LiteralPath $licDir) { Copy-Item -LiteralPath $licDir -Destination (Join-Path $stage 'LICENSES') -Recurse }

    if (!$Dinput8Path) {
        $loaderZip = Join-Path $work 'loader.zip'
        $url = $settings.LoaderUrl
        Write-Host "Downloading ASI loader: $url"
        [Net.ServicePointManager]::SecurityProtocol = [Net.ServicePointManager]::SecurityProtocol -bor [Net.SecurityProtocolType]::Tls12
        Invoke-WebRequest -Uri $url -OutFile $loaderZip -UseBasicParsing
        $expectedHash = $settings.LoaderSha256
        if ((Get-FileHash -LiteralPath $loaderZip -Algorithm SHA256).Hash -ne $expectedHash) {
            throw 'ASI loader archive SHA256 mismatch.'
        }
        Expand-Archive -LiteralPath $loaderZip -DestinationPath "$work\loader"
        $Dinput8Path = "$work\loader\dinput8.dll"
    }
    Copy-Item -LiteralPath $Dinput8Path -Destination "$stage\dinput8.dll"

    # Browser windows (WINDOWS section): fetch the Microsoft.Web.WebView2 package once so nobody has to install it by hand. If the download fails the mod still builds, just without browser windows.
    try {
        $wvDir = Join-Path $PSScriptRoot 'dll\packages'
        if (-not (Get-ChildItem -LiteralPath $wvDir -Directory -Filter 'Microsoft.Web.WebView2.*' -ErrorAction SilentlyContinue)) {
            $wvVersion = '1.0.2739.15'
            $wvZip = Join-Path $work 'webview2.zip'
            Write-Host "Downloading WebView2 package $wvVersion"
            [Net.ServicePointManager]::SecurityProtocol = [Net.ServicePointManager]::SecurityProtocol -bor [Net.SecurityProtocolType]::Tls12
            Invoke-WebRequest -Uri "https://www.nuget.org/api/v2/package/Microsoft.Web.WebView2/$wvVersion" -OutFile $wvZip -UseBasicParsing
            New-Item -ItemType Directory -Force -Path "$wvDir\Microsoft.Web.WebView2.$wvVersion" | Out-Null
            Expand-Archive -LiteralPath $wvZip -DestinationPath "$wvDir\Microsoft.Web.WebView2.$wvVersion" -Force
        }
    } catch { Write-Warning "WebView2 package download failed ($($_.Exception.Message)). Building without browser windows." }

    # Rebuild in an isolated output directory to avoid packaging stale DLL/PDB files.
    $project = "$PSScriptRoot\dll\dll.vcxproj"
    $command = "call `"$devcmd`" -arch=x64 -host_arch=x64 && `"$msbuild`" `"$project`" /t:Rebuild /m /p:Configuration=Release /p:Platform=x64 /p:TargetName=T8FrameOfDestruction /p:OutDir=`"$build/`" /p:IntDir=`"$build/obj/`""
    & $env:ComSpec /d /s /c $command
    if ($LASTEXITCODE -ne 0) { throw "DLL build failed (exit code $LASTEXITCODE)." }

    Copy-Item -LiteralPath "$build\T8FrameOfDestruction.dll" -Destination "$stage\plugins\T8FrameOfDestruction.asi"
    Copy-Item -LiteralPath "$build\T8FrameOfDestruction.pdb" -Destination "$stage\plugins\T8FrameOfDestruction.pdb"
    $launchOptions = Join-Path $config 'launch_options.ini'
    New-Item -ItemType File -Path $launchOptions | Out-Null
    Compress-Archive -Path "$stage\*" -DestinationPath "$work\release.zip" -CompressionLevel Optimal
    Move-Item -LiteralPath "$work\release.zip" -Destination $archive
    Write-Host "Created: $archive"
    # Third package, "offline_frames_only": frame data and the research lab only offline. Compiled in from its own build (/DT8_FD_OFFLINE through the CL variable),
    # so no setting, settings file, launch_options.ini line or console command can change it (the file is not even read by that build).
    $offlineBuild = Join-Path $output 'build-offline'
    New-Item -ItemType Directory -Path $offlineBuild -Force | Out-Null
    $restrictedArchive = $archive -replace '-full_unrestricted-build\.zip$', '-offline_frames_only-build.zip'
    $offlineCommand = "call `"$devcmd`" -arch=x64 -host_arch=x64 && set `"CL=/DT8_FD_OFFLINE`" && `"$msbuild`" `"$project`" /t:Rebuild /m /p:Configuration=Release /p:Platform=x64 /p:TargetName=T8FrameOfDestruction /p:OutDir=`"$offlineBuild/`" /p:IntDir=`"$offlineBuild/obj/`""
    & $env:ComSpec /d /s /c $offlineCommand
    if ($LASTEXITCODE -ne 0) { throw "Offline DLL build failed (exit code $LASTEXITCODE)." }
    Copy-Item -LiteralPath "$offlineBuild\T8FrameOfDestruction.dll" -Destination "$stage\plugins\T8FrameOfDestruction.asi" -Force
    Copy-Item -LiteralPath "$offlineBuild\T8FrameOfDestruction.pdb" -Destination "$stage\plugins\T8FrameOfDestruction.pdb" -Force
    Set-Content -LiteralPath $launchOptions -Value '[Launch]' -Encoding ASCII
    Set-Docs 'T8-FrameOfDestruction (offline_frames_only)' 'T8-FrameOfDestruction-Manual-offline_frames_only.pdf' 'T8-FrameOfDestruction-Manual.pdf'
    Compress-Archive -Path "$stage\*" -DestinationPath "$work\restricted.zip" -CompressionLevel Optimal
    Move-Item -LiteralPath "$work\restricted.zip" -Destination $restrictedArchive
    Write-Host "Created: $restrictedArchive"
    # Fourth package, "Mutual": online, frame data only works when the opponent uses it too (the original author's mod or a Pro build).
    # It is compiled in from its own build (/DT8_FD_MUTUAL through the CL variable), so no setting, settings file or console command can change it.
    $mutualBuild = Join-Path $output 'build-mutual'
    New-Item -ItemType Directory -Path $mutualBuild -Force | Out-Null
    $mutualArchive = $archive -replace '-full_unrestricted-build\.zip$', '-restricted_online_use-build.zip'
    $mutualCommand = "call `"$devcmd`" -arch=x64 -host_arch=x64 && set `"CL=/DT8_FD_MUTUAL`" && `"$msbuild`" `"$project`" /t:Rebuild /m /p:Configuration=Release /p:Platform=x64 /p:TargetName=T8FrameOfDestruction /p:OutDir=`"$mutualBuild/`" /p:IntDir=`"$mutualBuild/obj/`""
    & $env:ComSpec /d /s /c $mutualCommand
    if ($LASTEXITCODE -ne 0) { throw "Mutual DLL build failed (exit code $LASTEXITCODE)." }
    Copy-Item -LiteralPath "$mutualBuild\T8FrameOfDestruction.dll" -Destination "$stage\plugins\T8FrameOfDestruction.asi" -Force
    Copy-Item -LiteralPath "$mutualBuild\T8FrameOfDestruction.pdb" -Destination "$stage\plugins\T8FrameOfDestruction.pdb" -Force
    Set-Content -LiteralPath $launchOptions -Value '[Launch]' -Encoding ASCII
    Set-Docs 'T8-FrameOfDestruction (restricted_online_use)' 'T8-FrameOfDestruction-Manual-restricted_online_use.pdf' 'T8-FrameOfDestruction-Manual.pdf'
    Compress-Archive -Path "$stage\*" -DestinationPath "$work\mutual.zip" -CompressionLevel Optimal
    Move-Item -LiteralPath "$work\mutual.zip" -Destination $mutualArchive
    Write-Host "Created: $mutualArchive"
    # Voice package ("no_frames"): no frame data at all. Compiled in from its own build (/DT8_VOICE_ONLY through the CL variable),
    # so no setting, settings file, launch_options.ini line or console command can turn the full mod on (the file is not read for it).
    $voiceBuild = Join-Path $output 'build-voice'
    New-Item -ItemType Directory -Path $voiceBuild -Force | Out-Null
    $voiceArchive = Join-Path $zipDir ("T8-VoiceOfDestructionPro-{0}-no_frames-build.zip" -f $tag)
    $voiceCommand = "call `"$devcmd`" -arch=x64 -host_arch=x64 && set `"CL=/DT8_VOICE_ONLY`" && `"$msbuild`" `"$project`" /t:Rebuild /m /p:Configuration=Release /p:Platform=x64 /p:TargetName=T8FrameOfDestruction /p:OutDir=`"$voiceBuild/`" /p:IntDir=`"$voiceBuild/obj/`""
    & $env:ComSpec /d /s /c $voiceCommand
    if ($LASTEXITCODE -ne 0) { throw "Voice DLL build failed (exit code $LASTEXITCODE)." }
    Copy-Item -LiteralPath "$voiceBuild\T8FrameOfDestruction.dll" -Destination "$stage\plugins\T8FrameOfDestruction.asi" -Force
    Copy-Item -LiteralPath "$voiceBuild\T8FrameOfDestruction.pdb" -Destination "$stage\plugins\T8FrameOfDestruction.pdb" -Force
    Set-Content -LiteralPath $launchOptions -Value '[Launch]' -Encoding ASCII
    Set-Docs 'T8-VoiceOfDestruction Pro' 'T8-VoiceOfDestructionPro-Manual.pdf'
    Compress-Archive -Path "$stage\*" -DestinationPath "$work\voice.zip" -CompressionLevel Optimal
    Move-Item -LiteralPath "$work\voice.zip" -Destination $voiceArchive
    Write-Host "Created: $voiceArchive"
    # the normal DLL goes back in for the step that follows (installing into the game folder, full_unrestricted)
    Copy-Item -LiteralPath "$build\T8FrameOfDestruction.dll" -Destination "$stage\plugins\T8FrameOfDestruction.asi" -Force
    Copy-Item -LiteralPath "$build\T8FrameOfDestruction.pdb" -Destination "$stage\plugins\T8FrameOfDestruction.pdb" -Force

    # ---- The source zip: the whole source tree, with nothing private in it (no build log, no output folder, no local settings: build-release.psd1 is replaced by the clean example).
    $srcStage = Join-Path $work 'source'
    New-Item -ItemType Directory -Path $srcStage | Out-Null
    $excludeDirs = @($output, (Join-Path $PSScriptRoot 'artifacts'), (Join-Path $PSScriptRoot 'docs-private'), (Join-Path $PSScriptRoot '.vs'), (Join-Path $PSScriptRoot '.git'), (Join-Path $PSScriptRoot 'dll\packages'), (Join-Path $PSScriptRoot 'dll\x64'), (Join-Path $PSScriptRoot 'x64')) | Select-Object -Unique
    & robocopy $PSScriptRoot $srcStage /E /XD @excludeDirs /XF build-log.txt build-release.psd1 '*.obj' '*.ilk' '*.user' '*.suo' /NFL /NDL /NJH /NJS /NP | Out-Null
    if ($LASTEXITCODE -ge 8) { throw "Copying the source failed (robocopy exit code $LASTEXITCODE)." }
    $global:LASTEXITCODE = 0   # robocopy uses 1..7 for "files copied": that is not an error for Build.bat
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'build-release.example.psd1') -Destination (Join-Path $srcStage 'build-release.psd1') -Force
    $sourceZip = Join-Path $zipDir ("T8-Frame_and_VoiceOfDestructionPro-{0}-source.zip" -f $tag)
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    [IO.Compression.ZipFile]::CreateFromDirectory($srcStage, $sourceZip, [IO.Compression.CompressionLevel]::Optimal, $false)
    Write-Host "Created: $sourceZip"

    # ---- The two folders to upload / keep: artifacts\public\<name>\ and artifacts\private\<name>\ (the name carries the build tag).
    #      Each holds its zips, the source zip, loose copies of the documents and the licences, the text for the release page and SHA256SUMS.txt.
    $bundleName = "T8-VoiceOfDestructionPro-$tag"
    $entry = ''
    if ($updateText -match '(?ms)^(v\d[^\r\n]*.*?)(?=^v\d|\z)') { $entry = $Matches[1].Trim() }
    $short = if ($entry.Length -gt 250) { $entry.Substring(0, 250).TrimEnd() + '...' } else { $entry }
    function New-Bundle([string]$kind, [string[]]$zipNames, [string[]]$manualNames) {
        $dir = Join-Path (Join-Path $output $kind) $bundleName
        if (Test-Path -LiteralPath $dir) { Remove-Item -LiteralPath $dir -Recurse -Force }
        New-Item -ItemType Directory -Path $dir | Out-Null
        foreach ($z in $zipNames) { Copy-Item -LiteralPath (Join-Path $zipDir $z) -Destination $dir }
        Copy-Item -LiteralPath $sourceZip -Destination $dir
        Set-Content -LiteralPath (Join-Path $dir 'HOW-TO-INSTALL.txt') -Value $installText.Replace('{{ProductName}}', 'T8-VoiceOfDestruction Pro / T8-FrameOfDestruction') -Encoding UTF8   # also loose, next to the zips
        $docsOut = Join-Path $dir 'documents'
        New-Item -ItemType Directory -Path $docsOut | Out-Null
        Set-Content -LiteralPath (Join-Path $docsOut 'HOW-TO-INSTALL.txt') -Value $installText.Replace('{{ProductName}}', 'T8-VoiceOfDestruction Pro / T8-FrameOfDestruction') -Encoding UTF8
        Set-Content -LiteralPath (Join-Path $docsOut 'UPDATE-LOG.txt') -Value $updateText.Replace('{{ProductName}}', 'T8-VoiceOfDestruction Pro / T8-FrameOfDestruction') -Encoding UTF8
        foreach ($m in $manualNames) { $mp = Join-Path $docsDir $m; if (!(Test-Path -LiteralPath $mp)) { $mp = Join-Path $docsPrivDir $m }; if (!(Test-Path -LiteralPath $mp)) { throw "Manual not found: $m (the full_unrestricted manual lives in docs-private; run: python tools\make_manual.py)" }; Copy-Item -LiteralPath $mp -Destination $docsOut }
        if (Test-Path -LiteralPath $licDir) { Copy-Item -LiteralPath $licDir -Destination (Join-Path $dir 'LICENSES') -Recurse }
        Set-Content -LiteralPath (Join-Path $dir 'RELEASE-NOTES.txt') -Encoding UTF8 -Value @(
            "RELEASE NOTES for $tag  (paste this into the description of the release page; the mod shows the first 300 characters in its update window)",
            '----------------------------------------------------------------------', $short, '', 'FULL ENTRY:', $entry)
        $sums = foreach ($f in Get-ChildItem -LiteralPath $dir -Filter '*.zip') { '{0}  {1}' -f (Get-FileHash -LiteralPath $f.FullName -Algorithm SHA256).Hash, $f.Name }
        Set-Content -LiteralPath (Join-Path $dir 'SHA256SUMS.txt') -Value $sums -Encoding ASCII
        Write-Host "Folder ready: $dir"
    }
    $voiceZip = "T8-VoiceOfDestructionPro-$tag-no_frames-build.zip"; $offlineZip = "T8-FrameOfDestruction-$tag-offline_frames_only-build.zip"
    $restrictedZip = "T8-FrameOfDestruction-$tag-restricted_online_use-build.zip"; $fullZip = "T8-FrameOfDestruction-$tag-full_unrestricted-build.zip"
    $srcName = "T8-Frame_and_VoiceOfDestructionPro-$tag-source.zip"
    $pubManuals = @('T8-VoiceOfDestructionPro-Manual.pdf', 'T8-FrameOfDestruction-Manual-offline_frames_only.pdf', 'T8-FrameOfDestruction-Manual-restricted_online_use.pdf')
    New-Bundle 'public' @($voiceZip, $offlineZip, $restrictedZip) $pubManuals
    if ($buildPrivate) { New-Bundle 'private' @($voiceZip, $offlineZip, $restrictedZip, $fullZip) ($pubManuals + 'T8-FrameOfDestruction-Manual-full_unrestricted.pdf') }
    else { Write-Host 'BuildPrivate is off: only the public folder was made.' }
    if ($installDirectory) {
        Clear-Content -LiteralPath $launchOptions
        Set-Docs 'T8-FrameOfDestruction' 'T8-FrameOfDestruction-Manual-full_unrestricted.pdf' 'T8-FrameOfDestruction-Manual.pdf'
        Write-Host "Installing (overwriting packaged files): $installDirectory"
        Copy-Item -Path "$stage\*" -Destination $installDirectory -Recurse -Force
        Write-Host "Installed: $installDirectory"
    }
}
finally {
    Remove-Item -LiteralPath $work -Recurse -Force
}
