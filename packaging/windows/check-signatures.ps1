# SPDX-FileCopyrightText: 2026 Sigmastone OÜ
# SPDX-License-Identifier: Apache-2.0

<#
.SYNOPSIS
    Checks that a finished MSI, and every program of ours inside it, carries the expected signature.

.DESCRIPTION
    The last signing step of a release run. The steps before it check each file as it comes back
    from the signing desk; this one opens the package that will be published and looks at what is
    in it, so a file rebuilt or replaced between its signature and the packaging fails the run here
    and not on a user's machine.

    The MSI is unpacked with an administrative install (`msiexec /a`, which copies the files out
    and installs nothing) into a temporary directory with a short path, because the QML paths in
    the package overflow 260 characters under a long one. Then every .exe and .dll in it is one of
    three things:

      ours         named in -Ours: it must be signed with -Thumbprint
      third party  named in -ThirdParty: it is not ours to sign and is left as it is
      neither      the run fails, so a new file is classified by a person before it ships

    The MSI itself must be signed with -Thumbprint too. Names are compared without regard to case,
    and * and ? match as in a file name pattern.

        .\packaging\windows\check-signatures.ps1 -Package build\msi\signature-master-0.2.1-x64.msi `
            -Thumbprint <sha1> -Ours signature-master.exe -ThirdParty 'Qt6*.dll'

.PARAMETER Package
    The .msi to check.

.PARAMETER Thumbprint
    The SHA-1 thumbprint of the certificate our files must be signed with.

.PARAMETER Ours
    The names of the files in the package that we build.

.PARAMETER ThirdParty
    The names of the files in the package that others build.

.PARAMETER List
    Print what the package holds and how each file is signed, and check nothing. For finding out
    what -Ours and -ThirdParty should name.
#>

[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)] [string] $Package,
    [string] $Thumbprint,
    [string[]] $Ours = @(),
    [string[]] $ThirdParty = @(),
    [switch] $List
)

$ErrorActionPreference = 'Stop'

if (-not $List -and -not $Thumbprint) { throw 'Give -Thumbprint, or -List to look without checking' }

$packagePath = (Resolve-Path $Package).Path
$packageName = [System.IO.Path]::GetFileName($packagePath)
$thumbprint = "$Thumbprint".Replace(' ', '').ToUpperInvariant()

function Test-Named([string] $Name, [string[]] $Patterns) {
    foreach ($pattern in $Patterns) {
        if ($Name -like $pattern) { return $true }
    }
    return $false
}

function Get-Signer([string] $Path) {
    $signature = Get-AuthenticodeSignature -LiteralPath $Path
    if ($signature.SignerCertificate) { return $signature.SignerCertificate.Thumbprint.ToUpperInvariant() }
    return $null
}

$work = Join-Path ([System.IO.Path]::GetTempPath()) ("cs" + [guid]::NewGuid().ToString('N').Substring(0, 8))
New-Item -ItemType Directory -Path $work | Out-Null
try {
    $arguments = @('/a', "`"$packagePath`"", '/qn', "TARGETDIR=`"$work`"")
    $unpack = Start-Process msiexec.exe -ArgumentList $arguments -Wait -PassThru
    if ($unpack.ExitCode -ne 0) { throw "msiexec /a failed for $packageName with exit code $($unpack.ExitCode)" }

    # The administrative install leaves a copy of the MSI beside the files; it is not content.
    $files = @(Get-ChildItem $work -Recurse -File |
        Where-Object { '.exe', '.dll' -contains $_.Extension.ToLowerInvariant() })
    if (-not $files) { throw "$packageName holds no .exe or .dll; the unpacking went wrong" }
    $problems = @()

    $signer = Get-Signer $packagePath
    if ($List) {
        Write-Host ("{0,-12} {1}  {2}" -f 'package', $packageName, $signer)
    } elseif ($signer -ne $thumbprint) {
        $problems += "$packageName is not signed with $thumbprint (signer: $signer)"
    } else {
        Write-Host "signed       $packageName"
    }

    $seen = @{}
    foreach ($file in $files) {
        $relative = $file.FullName.Substring($work.Length + 1)
        $signer = Get-Signer $file.FullName
        $seen[$file.Name.ToLowerInvariant()] = $true
        if ($List) {
            Write-Host ("{0,-12} {1}  {2}" -f 'holds', $relative, $signer)
        } elseif (Test-Named $file.Name $Ours) {
            if ($signer -eq $thumbprint) {
                Write-Host "signed       $relative"
            } else {
                $problems += "$relative is ours and is not signed with $thumbprint (signer: $signer)"
            }
        } elseif (Test-Named $file.Name $ThirdParty) {
            Write-Host "third party  $relative"
        } else {
            $problems += "$relative is named in neither -Ours nor -ThirdParty"
        }
    }

    # A name of ours that matches nothing means the package lost a file, or the list is stale.
    if (-not $List) {
        foreach ($pattern in $Ours) {
            if (-not ($seen.Keys | Where-Object { $_ -like $pattern })) {
                $problems += "$pattern is named in -Ours and is not in $packageName"
            }
        }
    }

    if ($problems) {
        foreach ($problem in $problems) { Write-Host "::error::$problem" }
        throw "$packageName failed the signature check: $($problems.Count) problem(s)"
    }
    if (-not $List) { Write-Host "Every file of ours in $packageName is signed with $thumbprint" }
}
finally {
    Remove-Item $work -Recurse -Force -ErrorAction SilentlyContinue
}
