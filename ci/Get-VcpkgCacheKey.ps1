# SPDX-FileCopyrightText: 2026 Sigmastone OÜ
# SPDX-License-Identifier: Apache-2.0

<#
.SYNOPSIS
    Names the Actions cache entry that carries this build's vcpkg packages.

.DESCRIPTION
    A package's ABI covers the port and its features, the baseline, the triplet and the compiler,
    so the key names each of those that can change under the build: vcpkg.json (ports, features,
    baseline) by its hash, and the MSVC toolset that Visual Studio would load. An entry whose key
    matches holds packages vcpkg will accept; anything older would be restored and then rebuilt.

    Writes key=<key> to GITHUB_OUTPUT when it is set, and prints the key.
#>

[CmdletBinding()]
param([string] $Triplet = 'x64-windows')

$ErrorActionPreference = 'Stop'

$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vs) { throw 'No Visual Studio with the C++ tools was found' }
$msvc = (Get-Content (Join-Path $vs 'VC\Auxiliary\Build\Microsoft.VCToolsVersion.default.txt') -Raw).Trim()

$manifest = Join-Path $PSScriptRoot '..\vcpkg.json'
# Hashed with LF line ends, so a checkout with CRLF names the same entry.
$text = (Get-Content $manifest -Raw).Replace("`r`n", "`n")
$stream = [IO.MemoryStream]::new([Text.Encoding]::UTF8.GetBytes($text))
$hash = (Get-FileHash -InputStream $stream -Algorithm SHA256).Hash.Substring(0, 16).ToLowerInvariant()

$key = "vcpkg-$Triplet-msvc$msvc-$hash"
if ($env:GITHUB_OUTPUT) { Add-Content $env:GITHUB_OUTPUT "key=$key" }
$key
