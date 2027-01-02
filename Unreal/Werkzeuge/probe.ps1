# Baut das Spiel, bereitet auf Wunsch die Inhalte auf und macht Testbilder im eigenen Testordner Saved\Probe.
# Aufruf: & '...\probe.ps1' -Engine <Ordner der Engine> -Stoffe bau -Bilder 'Optionen 1','Optionen 2'
param([string]$Engine, [string]$Stoffe = '', [string[]]$Bilder = @())
$g = Join-Path (Split-Path $PSScriptRoot) 'Goetterhand'; $p = "$g\Goetterhand.uproject"; $d = "$g\Saved\Probe"; $u = "$Engine\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
$b = & "$Engine\Engine\Build\BatchFiles\Build.bat" Goetterhand Win64 Development "-Project=$p" -WaitMutex | Select-String -Pattern 'error|warning C|Result'; $b | Select-Object -First 30
if ("$b" -notmatch 'Succeeded') { exit 1 }
if ($Stoffe) {
	$env:STOFFE = $Stoffe; & $u $p -run=pythonscript "-script=$PSScriptRoot\stoffe.py" -AllowCommandletRendering -unattended -nosplash -nopause | Select-String -Pattern 'Error:|Fatal' | Select-Object -First 12; Get-Content "$g\Saved\stoffe.txt"
	& $u $p -run=cook -targetplatform=Windows -unversioned -iterate -unattended -nosplash -nopause | Select-String -Pattern 'Error:|Fatal|Success -|Failure' | Select-Object -First 12
	Copy-Item -Recurse -Force "$g\Saved\Cooked\Windows\*" $d
}
Copy-Item -Force "$g\Binaries\Win64\Goetterhand.exe" "$d\Goetterhand\Binaries\Win64"
foreach ($a in $Bilder) { $q = Start-Process -PassThru -FilePath "$d\Goetterhand\Binaries\Win64\Goetterhand.exe" -ArgumentList "Goetterhand -RenderOffscreen -windowed -ResX=1920 -ResY=1080 -unattended -nosplash -nosound $a"; $null = $q.WaitForExit(90000); "$($q.HasExited) $($q.ExitCode) $a" }
Select-String -Path "$d\Goetterhand\Saved\Logs\*.log" -Pattern 'Assertion|Fatal error|Ensure condition' | Select-Object -First 5 -ExpandProperty Line
