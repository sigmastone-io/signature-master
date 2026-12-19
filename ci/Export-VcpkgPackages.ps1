# SPDX-FileCopyrightText: 2026 Sigmastone OÜ
# SPDX-License-Identifier: Apache-2.0

<#
.SYNOPSIS
    Copies the binary packages a build used out of the vcpkg binary cache, for the Actions cache.

.DESCRIPTION
    The runner's files binary cache (-Cache) holds every package any build has made there,
    including those of older baselines and compilers. The Actions cache should carry only what
    this build needs, so this script picks those out: each installed port has a
    share\<port>\vcpkg_abi_info.txt, the package's ABI is the SHA-256 of that file, and the files
    binary cache keeps the package as <first two characters of the ABI>\<ABI>.zip. Every package is
    copied to the same place under -Destination. A package missing from the cache fails the
    script, because a seed with holes would make a cold runner build that port from source.

.PARAMETER Installed
    The vcpkg_installed directory of the build (build\release\vcpkg_installed).

.PARAMETER Cache
    The files binary cache the build wrote to.

.PARAMETER Destination
    Where to put the copies; created if it does not exist.
#>

[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)] [string] $Installed,
    [Parameter(Mandatory = $true)] [string] $Cache,
    [Parameter(Mandatory = $true)] [string] $Destination
)

$ErrorActionPreference = 'Stop'

$infos = @(Get-ChildItem $Installed -Recurse -File -Filter 'vcpkg_abi_info.txt')
if (-not $infos) { throw "No vcpkg_abi_info.txt under $Installed; is it a vcpkg_installed directory?" }

$missing = @()
$bytes = 0
foreach ($info in $infos) {
    $abi = (Get-FileHash $info.FullName -Algorithm SHA256).Hash.ToLowerInvariant()
    $relative = Join-Path $abi.Substring(0, 2) "$abi.zip"
    $source = Join-Path $Cache $relative
    if (-not (Test-Path $source)) {
        $missing += "$($info.Directory.Name) ($abi)"
        continue
    }
    $target = Join-Path $Destination $relative
    New-Item -ItemType Directory -Force (Split-Path $target) | Out-Null
    Copy-Item $source $target -Force
    $bytes += (Get-Item $source).Length
}

if ($missing) {
    throw "The binary cache has no package for: $($missing -join ', ')"
}
Write-Host ("Exported {0} packages, {1:N0} MiB, to {2}" -f $infos.Count, ($bytes / 1MB), $Destination)
