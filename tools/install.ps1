# SPDX-License-Identifier: Apache-2.0
param(
    [string]$ZipPath = "",
    [switch]$Reboot,
    [switch]$Verify
)

$ErrorActionPreference = "Stop"

$root = Split-Path -Parent $PSScriptRoot
$distDir = Join-Path $root "dist"

if (-not $ZipPath) {
    $latest = Get-ChildItem $distDir -Filter "kpad-ios-glass-*.zip" -ErrorAction SilentlyContinue |
        Sort-Object LastWriteTime -Descending | Select-Object -First 1
    if (-not $latest) {
        throw "No kpad-ios-glass-*.zip found in $distDir. Run tools\build.ps1 first."
    }
    $ZipPath = $latest.FullName
}
if (-not (Test-Path $ZipPath)) {
    throw "Module ZIP not found: $ZipPath"
}

$devices = adb devices | Select-String -Pattern "\tdevice$"
if (-not $devices) {
    throw "No ADB device connected in 'device' state."
}

$remoteZip = "/data/local/tmp/kpad-ios-glass.zip"
Write-Host "Pushing $ZipPath -> $remoteZip"
adb push $ZipPath $remoteZip
if ($LASTEXITCODE -ne 0) { throw "adb push failed" }

Write-Host "Installing module via ksud..."
adb shell su -c "/data/adb/ksud module install $remoteZip"
$installCode = $LASTEXITCODE
adb shell rm -f $remoteZip 2>$null
if ($installCode -ne 0) { throw "ksud module install failed" }

if ($Reboot) {
    Write-Host "Rebooting device..."
    adb reboot
    if ($LASTEXITCODE -ne 0) { throw "adb reboot failed" }
}

if ($Verify) {
    if ($Reboot) {
        Write-Host "Waiting for device boot..."
        adb wait-for-device
        while ((adb shell getprop sys.boot_completed 2>$null).Trim() -ne "1") {
            Start-Sleep -Seconds 2
        }
        Start-Sleep -Seconds 8
    }

    $stagedSo = Join-Path $root "build\stage\zygisk\arm64-v8a.so"
    $remoteHashOut = adb shell su -c "sha256sum /data/adb/modules/kpad_ios_glass/zygisk/arm64-v8a.so"
    $remoteHash = ($remoteHashOut -split "\s+")[0].ToLowerInvariant()
    Write-Host "Device arm64-v8a.so SHA256: $remoteHash"
    if (Test-Path $stagedSo) {
        $localHash = (Get-FileHash -Algorithm SHA256 $stagedSo).Hash.ToLowerInvariant()
        if ($remoteHash -ne $localHash) {
            throw "SHA256 mismatch: local=$localHash device=$remoteHash"
        }
        Write-Host "SHA256 matches local build."
    }

    $pids1 = (adb shell "pidof com.android.systemui; pidof com.miui.home").Trim()
    Start-Sleep -Seconds 3
    $pids2 = (adb shell "pidof com.android.systemui; pidof com.miui.home").Trim()
    if (-not $pids1 -or $pids1 -ne $pids2) {
        throw "Process stability check failed: '$pids1' -> '$pids2'"
    }
    Write-Host "Target processes stable: $($pids1 -replace "`r?`n", ", ")"

    $crashHits = adb logcat -d -b crash | Select-String -Pattern "systemui|miui\.home|KPadIosGlass|HyperAppleGlass|SIGSEGV|SIGABRT" | Select-Object -Last 10
    $shaderHits = adb logcat -d | Select-String -Pattern "Material shader" | Select-Object -Last 10
    if ($crashHits -or $shaderHits) {
        Write-Warning "Detected log issues:"
        $crashHits | ForEach-Object { Write-Warning $_.Line }
        $shaderHits | ForEach-Object { Write-Warning $_.Line }
    } else {
        Write-Host "Log check clean (0 crashes, 0 shader errors)."
    }
}
