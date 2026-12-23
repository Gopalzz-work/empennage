# Starts an app, waits for its window and closes the window. Usage: run-example.ps1 <program>
param([Parameter(Mandatory)][string]$Program)
$ErrorActionPreference = 'Stop'

$app = Start-Process -FilePath $Program -PassThru -NoNewWindow
$null = $app.Handle # Without this line, ExitCode is empty.
for ($i = 0; $i -lt 300 -and -not $app.HasExited -and $app.MainWindowHandle -eq 0; $i++) {
    Start-Sleep -Milliseconds 100
    $app.Refresh()
}
if ($app.HasExited -or $app.MainWindowHandle -eq 0) { throw 'The app shows no window.' }
$title = $app.MainWindowTitle
Start-Sleep -Seconds 2
if (-not $app.CloseMainWindow()) { throw 'The window does not accept the close message.' }
if (-not $app.WaitForExit(30000)) { $app.Kill(); throw 'The app did not end.' }
if ($app.ExitCode -ne 0) { throw "The exit code is $($app.ExitCode)." }
"The window '$title' opened and closed without an error."
