<#
  .SYNOPSIS
  Setups the muffin environment with Scoop and Muffin.

  .DESCRIPTION
  The Setup.ps1 script will first install Scoop if it is missing, otherwise
  updates it. Then the packages MSYS2 and QtIFW will be installed. They are
  both required to build the project under Windows.

  .EXAMPLE
  PS> .\scripts\pwsh\Setup.ps1

  .EXAMPLE
  PS> .\scripts\pwsh\Setup.ps1 -Verbose
#>

param (
    [switch]$Verbose = $false
)

if ($Verbose) {
    $VerbosePreference = "Continue"
}

Write-Verbose -Message "Setup scoop."
$scoop_dir = if ($env:SCOOP) {
    $env:SCOOP
} else {
    Join-Path $env:USERPROFILE "scoop"
}
$scoop_script = Join-Path $scoop_dir "apps\scoop\current\bin\scoop.ps1"
if (Test-Path $scoop_script) {
    Write-Verbose -Message "Scoop installation found, initializing."

    $env:SCOOP = $scoop_dir
    $env:PATH = "$(Join-Path $scoop_dir 'shims');$env:PATH"

    . $scoop_script

    Write-Verbose -Message "Updating Scoop."
    scoop update
} else { 
    Write-Verbose -Message "Scoop not found, installing."

    if (Test-Path $scoop_dir) {
        Remove-Item $scoop_dir -Recurse -Force
    }

    Set-ExecutionPolicy -ExecutionPolicy RemoteSigned -Scope CurrentUser
    Invoke-RestMethod -Uri https://get.scoop.sh | Invoke-Expression
}

function Requires {
    param([string]$Package)
    Write-Verbose -Message "Setup $Package."
    if (scoop prefix $Package 2>$null) {
        scoop update $Package
    } else {
        scoop install $Package
    }
}

Requires -Package qtifw
Requires -Package msys2

# Remove the old build directory
Remove-Item ".\build" -Recurse -Force -ErrorAction SilentlyContinue

Write-Verbose -Message "Setup UCRT64."
$env:CHERE_INVOKING = 'yes'
$msys_bash = (Join-Path (scoop prefix msys2) "usr\bin\bash.exe")
$env:MSYSTEM = 'UCRT64' # https://www.msys2.org/docs/environments/
& $msys_bash -lc 'pacman-key --init'
& $msys_bash -lc 'pacman-key --populate msys2'
& $msys_bash -lc 'pacman --noconfirm -Syuu'
& $msys_bash -lc './scripts/msys2/setup-ucrt.sh'
if ($LASTEXITCODE -ne 0) {
    throw 'UCRT64 setup failed.'
}
