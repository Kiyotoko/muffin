<#
  .SYNOPSIS
  Runs jobs that may be needed to create a new release.

  .DESCRIPTION
  The Release.ps1 script can:
  
    - Build the project with MSYS2 and Ninja.
    - Copy DLLs and Qt Resources to the package data.
    - Create a new installer from the packages folder.
    - Create new files for the repository for each package.

  .EXAMPLE
  PS> .\scripts\pwsh\Release.ps1 -Build

  .EXAMPLE
  PS> .\scripts\pwsh\Release.ps1 -Build -Deploy -Installer -Verbose
#>

param (
    [switch]$Build = $false,
    [switch]$Deploy = $false,
    [switch]$Installer = $false,
    [switch]$Repository = $false,
    [switch]$Verbose = $false
)

if ($Verbose) {
    $VerbosePreference = "Continue"
}

function Find-Executable {
    param (
        [Parameter(Mandatory)]
        [string]$Name,

        [Parameter(Mandatory)]
        [string]$ScoopApp,

        [Parameter(Mandatory)]
        [string]$RelativePath
    )

    # Prefer executables available on PATH.
    $command = Get-Command $Name -CommandType Application -ErrorAction SilentlyContinue |
    Select-Object -First 1

    if ($command) {
        Write-Verbose "Using $Name from PATH: $($command.Source)"
        return $command.Source
    }

    # Fall back to Scoop.
    $scoopPath = Join-Path (scoop prefix $ScoopApp) $RelativePath

    if (Test-Path $scoopPath) {
        Write-Verbose "Using $Name from Scoop: $scoopPath"
        return $scoopPath
    }

    throw "Unable to find '$Name' on PATH or in Scoop package '$ScoopApp'."
}

function Build() {
    Write-Verbose -Message "Build application."
    $env:CHERE_INVOKING = 'yes'
    
    $msys_bash = Find-Executable `
        -Name "bash.exe" `
        -ScoopApp "msys2" `
        -RelativePath "usr\bin\bash.exe"

    $env:MSYSTEM = 'UCRT64' # https://www.msys2.org/docs/environments/
    & $msys_bash -lc 'ninja -C build'
}

function Deploy() {
    Write-Verbose -Message "Deploy DLLs."
    # Path to the Win Deploy
    $wdp = Split-Path (Find-Executable `
            -Name "windeployqt.exe" `
            -ScoopApp "msys2" `
            -RelativePath "ucrt64\bin\windeployqt.exe")
    # Path to the binary package
    $package_bin = ".\packages\io.github.kiyotoko.muffin\data\"

    If (-not(test-path -Path $package_bin)) {
        New-Item $package_bin -Type Directory
    }
    Copy-Item -Path .\build\Muffin.exe -Destination $package_bin

    & (Join-Path $wdp "windeployqt.exe") (Join-Path $package_bin "Muffin.exe")

    $dlls = (
        "libb2-1.dll",
        "libbrotlicommon.dll",
        "libbrotlidec.dll",
        "libbz2-1.dll",
        "libdouble-conversion.dll",
        "libfreetype-6.dll",
        "libgcc_s_seh-1.dll",
        "libglib-2.0-0.dll",
        "libgraphite2.dll",
        "libharfbuzz-0.dll",
        "libiconv-2.dll",
        "libicu*.dll",
        "libintl-8.dll",
        "libmd4c.dll",
        "libpcre2-8-0.dll",
        "libpcre2-16-0.dll",
        "libpng16-16.dll",
        "libstdc++-6.dll",
        "libwinpthread-1.dll",
        "libz-1.dll",
        "libzstd.dll",
        "zlib1.dll"
    )
    foreach ($dll in $dlls) {
        Copy-Item -Path (Join-Path $wdp $dll) -Destination $package_bin
    }
}

function Installer() {
    $binarycreator = Find-Executable `
        -Name "binarycreator.exe" `
        -ScoopApp "qtifw" `
        -RelativePath "bin\binarycreator.exe"

    $installerbase = Find-Executable `
        -Name "installerbase.exe" `
        -ScoopApp "qtifw" `
        -RelativePath "bin\installerbase.exe"

    Write-Verbose -Message "Assemble packages to installer."

    & $binarycreator `
        -c ".\config\config.xml" `
        -p .\packages\ `
        -t $installerbase `
        MuffinInstaller.exe
}

function Repository() { 
    # Path to the Qt Binary Creator
    $repogen = Find-Executable `
        -Name "repogen.exe" `
        -ScoopApp "qtifw" `
        -RelativePath "bin\repogen.exe"

    $repo = ".\repository"
    Remove-Item $repo -Recurse -Force -ErrorAction SilentlyContinue

    Write-Verbose -Message "Generate package repository."
    & $repogen -p ".\packages\" $repo
}

if ($Build) {
    Build
}
if ($Deploy) {
    Deploy
}
if ($Installer) {
    Installer
}
if ($Repository) {
    Repository
}
