param([switch]$Diagnose, [switch]$NoLaunch, [Parameter(ValueFromRemainingArguments = $true)][string[]]$GameArgs)

$ErrorActionPreference = 'Stop'
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
$ProgressPreference = 'SilentlyContinue'

$release = 'https://api.github.com/repos/bobtista/GeneralsGameCode/releases/tags/latest-go-bgfx'
$assetName = 'GeneralsOnline-bgfx-win32.zip'
$folderName = 'GeneralsOnline-bgfx'

$here = Split-Path -Parent $MyInvocation.MyCommand.Path
if ((Split-Path -Leaf $here) -eq $folderName) {
	$installDir = $here
} else {
	$installDir = Join-Path $here $folderName
}
$gameDir = Split-Path -Parent $installDir
if (-not (Test-Path (Join-Path $gameDir 'INIZH.big'))) {
	Write-Host "This script must sit in your Zero Hour game folder or in its $folderName folder."
	Write-Host "No INIZH.big found in $gameDir."
	Read-Host 'Press Enter to close'
	exit 1
}

function Test-Writable([string]$dir) {
	try {
		New-Item -ItemType Directory -Force -Path $dir | Out-Null
		$probe = Join-Path $dir ".write-test-$PID"
		[IO.File]::WriteAllText($probe, '')
		Remove-Item $probe -Force
		return $true
	} catch {
		return $false
	}
}

if (-not (Test-Writable $installDir)) {
	Write-Host "$installDir needs administrator rights to update. Asking for them..."
	$argList = @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', "`"$($MyInvocation.MyCommand.Path)`"")
	if ($Diagnose) { $argList += '-Diagnose' }
	if ($NoLaunch) { $argList += '-NoLaunch' }
	if ($GameArgs) { $argList += $GameArgs }
	try {
		Start-Process powershell -Verb RunAs -ArgumentList $argList
	} catch {
		Write-Host "Could not get administrator rights: $($_.Exception.Message)"
		Read-Host 'Press Enter to close'
	}
	exit
}

Start-Transcript -Path (Join-Path $installDir 'update.log') -Force | Out-Null
trap {
	Write-Host "Error: $($_.Exception.Message)"
	Write-Host "The log is in $(Join-Path $installDir 'update.log')"
	Stop-Transcript | Out-Null
	Read-Host 'Press Enter to close'
	exit 1
}

$marker = Join-Path $installDir '.installed-sha256'
$installed = if (Test-Path $marker) { (Get-Content $marker -Raw).Trim() } else { '' }

try {
	Write-Host 'Checking for a new GeneralsOnline bgfx build...'
	$info = Invoke-RestMethod -Uri $release -Headers @{ 'User-Agent' = 'go-bgfx-updater' } -TimeoutSec 30
	$asset = $info.assets | Where-Object { $_.name -eq $assetName }
	$sums = $info.assets | Where-Object { $_.name -eq 'SHA256SUMS.txt' }
	if (-not $asset -or -not $sums) { throw "The release has no $assetName or SHA256SUMS.txt" }
	$sumText = (Invoke-WebRequest -Uri $sums.browser_download_url -UseBasicParsing -TimeoutSec 30).Content
	if ($sumText -is [byte[]]) { $sumText = [Text.Encoding]::ASCII.GetString($sumText) }
	$line = ($sumText -split "`n") | Where-Object { $_ -match [regex]::Escape($assetName) } | Select-Object -First 1
	if (-not $line) { throw "SHA256SUMS.txt has no entry for $assetName" }
	$latest = ($line -split '\s+')[0].ToLower()

	if ($latest -eq $installed -and (Test-Path (Join-Path $installDir 'GeneralsOnlineZH.exe'))) {
		Write-Host 'Already up to date.'
	} else {
		$installedExe = Join-Path $installDir 'GeneralsOnlineZH.exe'
		$running = @(Get-Process GeneralsOnlineZH -ErrorAction SilentlyContinue | Where-Object { $_.Path -and [string]::Equals($_.Path, $installedExe, [StringComparison]::OrdinalIgnoreCase) })
		if ($running.Count -gt 0) {
			Write-Host 'Waiting for the game from this folder to exit...'
			$running | Wait-Process -Timeout 15 -ErrorAction SilentlyContinue
			$running = @($running | Where-Object { -not $_.HasExited })
		}
		if ($running.Count -gt 0) {
			foreach ($p in $running) { Write-Host "The game is still running from this folder (process $($p.Id), started $($p.StartTime)). It may have no window." }
			$answer = Read-Host 'Type Y and press Enter to end it and update, or just press Enter to skip the update'
			if ($answer -notmatch '^\s*[yY]') { throw 'The game is running from this folder.' }
			$running | Stop-Process -Force
			$running | Wait-Process -Timeout 15 -ErrorAction SilentlyContinue
		}

		$tmp = Join-Path $env:TEMP "go-bgfx-update-$PID"
		New-Item -ItemType Directory -Force -Path $tmp | Out-Null
		try {
			$zip = Join-Path $tmp $assetName
			Write-Host "Downloading $assetName ($([math]::Round($asset.size / 1MB, 1)) MB)..."
			Invoke-WebRequest -Uri $asset.browser_download_url -OutFile $zip -UseBasicParsing -TimeoutSec 600
			$got = (Get-FileHash $zip -Algorithm SHA256).Hash.ToLower()
			if ($got -ne $latest) { throw "Download checksum mismatch: expected $latest, got $got" }
			Unblock-File $zip
			Expand-Archive -Path $zip -DestinationPath (Join-Path $tmp 'x') -Force
			$src = Join-Path $tmp "x\$folderName"
			if (-not (Test-Path (Join-Path $src 'GeneralsOnlineZH.exe'))) { throw 'The zip does not contain the expected folder' }
			New-Item -ItemType Directory -Force -Path $installDir | Out-Null
			Get-ChildItem $src | Copy-Item -Destination $installDir -Recurse -Force
			Set-Content -Path $marker -Value $latest
			Write-Host 'Updated:'
			Get-Content (Join-Path $installDir 'BUILD_INFO.txt') -ErrorAction SilentlyContinue | ForEach-Object { Write-Host "  $_" }
		} finally {
			Remove-Item -Recurse -Force $tmp -ErrorAction SilentlyContinue
		}
	}
} catch {
	Write-Host "Update failed: $($_.Exception.Message)"
	if (-not (Test-Path (Join-Path $installDir 'GeneralsOnlineZH.exe'))) {
		Read-Host 'No build is installed yet. Press Enter to close'
		exit 1
	}
	Read-Host 'Press Enter to start the build that is already installed'
}

Stop-Transcript | Out-Null
if ($NoLaunch) { exit 0 }
if ($Diagnose) {
	& (Join-Path $installDir 'diagnose.ps1') @GameArgs
} else {
	$exe = Join-Path $installDir 'GeneralsOnlineZH.exe'
	if ($GameArgs) {
		Start-Process -FilePath $exe -WorkingDirectory $gameDir -ArgumentList $GameArgs
	} else {
		Start-Process -FilePath $exe -WorkingDirectory $gameDir
	}
}
