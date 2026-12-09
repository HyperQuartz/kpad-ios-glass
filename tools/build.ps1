# SPDX-License-Identifier: Apache-2.0
param(
    [string]$NdkPath = "",
    [switch]$Clean,
    [switch]$SkipVerify,
    [switch]$Install,
    [switch]$Reboot
)

$ErrorActionPreference = "Stop"

function Resolve-Tool([string]$venvPath, [string]$cmdName) {
    if (Test-Path $venvPath) { return $venvPath }
    $found = Get-Command $cmdName -ErrorAction SilentlyContinue
    if ($found) { return $found.Source }
    throw "Missing $cmdName (not found at $venvPath or in PATH). Install via: uv pip install --python .venv\Scripts\python.exe capstone cmake ninja"
}

function Resolve-Ndk([string]$explicit) {
    $candidates = @()
    if ($explicit) { $candidates += $explicit }
    if ($env:ANDROID_NDK_HOME) { $candidates += $env:ANDROID_NDK_HOME }
    if ($env:ANDROID_NDK_ROOT) { $candidates += $env:ANDROID_NDK_ROOT }
    foreach ($sdkRoot in @($env:ANDROID_HOME, $env:ANDROID_SDK_ROOT, "D:\Harness\Android\Sdk")) {
        if ($sdkRoot -and (Test-Path (Join-Path $sdkRoot "ndk"))) {
            $ndkDirs = Get-ChildItem (Join-Path $sdkRoot "ndk") -Directory | Sort-Object Name -Descending
            foreach ($dir in $ndkDirs) { $candidates += $dir.FullName }
        }
    }
    foreach ($candidate in $candidates) {
        if ($candidate -and (Test-Path (Join-Path $candidate "build\cmake\android.toolchain.cmake"))) {
            return $candidate
        }
    }
    throw "Android NDK not found. Pass -NdkPath or set ANDROID_NDK_HOME."
}

$root = Split-Path -Parent $PSScriptRoot
$ndk = Resolve-Ndk $NdkPath
$cmake = Resolve-Tool (Join-Path $root ".venv\Scripts\cmake.exe") "cmake"
$ninja = Resolve-Tool (Join-Path $root ".venv\Scripts\ninja.exe") "ninja"
$python = Resolve-Tool (Join-Path $root ".venv\Scripts\python.exe") "python"

$buildDir = Join-Path $root "build"
$cmakeDir = Join-Path $buildDir "cmake"
$stageDir = Join-Path $buildDir "stage"
$distDir = Join-Path $root "dist"

if ($Clean) {
    if (Test-Path $cmakeDir) { Remove-Item -Recurse -Force $cmakeDir }
    if (Test-Path $stageDir) { Remove-Item -Recurse -Force $stageDir }
}
if (Test-Path $stageDir) { Remove-Item -Recurse -Force $stageDir }
New-Item -ItemType Directory -Force $buildDir | Out-Null
New-Item -ItemType Directory -Force $distDir | Out-Null

Write-Host "Using NDK: $ndk"
& $cmake -S $root -B $cmakeDir -G Ninja `
    "-DCMAKE_MAKE_PROGRAM=$ninja" `
    "-DCMAKE_TOOLCHAIN_FILE=$ndk\build\cmake\android.toolchain.cmake" `
    "-DPython3_EXECUTABLE=$python" `
    -DCMAKE_BUILD_TYPE=Release `
    -DANDROID_ABI=arm64-v8a `
    -DANDROID_PLATFORM=android-35 `
    -DANDROID_STL=c++_static
if ($LASTEXITCODE -ne 0) { throw "CMake configure failed" }

& $cmake --build $cmakeDir --target hyperappleglass
if ($LASTEXITCODE -ne 0) { throw "CMake build failed" }

& $cmake --install $cmakeDir --strip --prefix $stageDir
if ($LASTEXITCODE -ne 0) { throw "CMake install failed" }

# Normalize LF line endings on staged shell scripts and module metadata
foreach ($item in (Get-ChildItem $stageDir -File | Where-Object { $_.Extension -eq ".sh" -or $_.Name -in @("module.prop", "zn_modules.txt") })) {
    $bytes = [System.IO.File]::ReadAllBytes($item.FullName)
    $text = [System.Text.Encoding]::UTF8.GetString($bytes) -replace "`r`n", "`n"
    [System.IO.File]::WriteAllBytes($item.FullName, [System.Text.Encoding]::UTF8.GetBytes($text))
}

$stagedSo = Join-Path $stageDir "zygisk\arm64-v8a.so"
if (-not $SkipVerify) {
    $llvmBin = Join-Path $ndk "toolchains\llvm\prebuilt\windows-x86_64\bin"
    $readelf = Join-Path $llvmBin "llvm-readelf.exe"
    $nm = Join-Path $llvmBin "llvm-nm.exe"
    if ((Test-Path $readelf) -and (Test-Path $nm)) {
        $elfProgRel = & $readelf -l -r $stagedSo
        if ($elfProgRel | Select-String -Pattern "TLS|TLSDESC") {
            throw "ELF safety check failed: PT_TLS or TLSDESC relocation detected"
        }
        $loadLines = $elfProgRel | Select-String -Pattern "LOAD\s+0x"
        foreach ($line in $loadLines) {
            if ($line.Line -match "0x([0-9a-fA-F]+)\s*$") {
                $align = [Convert]::ToUInt64($Matches[1], 16)
                if ($align -lt 0x4000) {
                    throw "ELF safety check failed: PT_LOAD alignment 0x$($Matches[1]) < 0x4000"
                }
            }
        }
        $undef = & $nm -D -u $stagedSo
        if ($undef | Select-String -Pattern "cxa_thread_atexit") {
            throw "ELF safety check failed: __cxa_thread_atexit import detected"
        }
        $exports = (& $nm -D --defined-only $stagedSo | ForEach-Object { ($_ -split "\s+")[-1] } | Sort-Object) -join ","
        if ($exports -ne "zn_module,zygisk_module_entry") {
            throw "ELF safety check failed: unexpected dynamic exports '$exports'"
        }
        Write-Host "ELF safety check passed (0 PT_TLS, 0 TLSDESC, 0 __cxa_thread_atexit, 16KiB align, exports: $exports)"
    }
}

$soHash = (Get-FileHash -Algorithm SHA256 $stagedSo).Hash.ToLowerInvariant()
Write-Host "arm64-v8a.so SHA256: $soHash"

$prop = Get-Content (Join-Path $root "module\module.prop")
$version = ($prop | Where-Object { $_ -match "^version=" }) -replace "^version=", ""
$outZip = Join-Path $distDir "kpad-ios-glass-$version.zip"
if (Test-Path $outZip) { Remove-Item -Force $outZip }

& $python -c @"
import os, zipfile
stage = r'$stageDir'
out_zip = r'$outZip'
with zipfile.ZipFile(out_zip, 'w', compression=zipfile.ZIP_DEFLATED) as zf:
    for base, _, files in os.walk(stage):
        for fn in sorted(files):
            full = os.path.join(base, fn)
            rel = os.path.relpath(full, stage).replace(os.sep, '/')
            mode = 0o755 if rel.endswith('.sh') else 0o644
            zi = zipfile.ZipInfo(rel)
            zi.external_attr = (mode & 0xFFFF) << 16
            with open(full, 'rb') as fp:
                zf.writestr(zi, fp.read())
print(f'Packaged {out_zip} ({os.path.getsize(out_zip)} bytes)')
"@
if ($LASTEXITCODE -ne 0) { throw "Packaging failed" }

$zipHash = (Get-FileHash -Algorithm SHA256 $outZip).Hash.ToLowerInvariant()
Write-Host "Package SHA256: $zipHash"

if ($Install) {
    $installScript = Join-Path $PSScriptRoot "install.ps1"
    $installArgs = @{ ZipPath = $outZip }
    if ($Reboot) { $installArgs["Reboot"] = $true }
    & $installScript @installArgs
}
