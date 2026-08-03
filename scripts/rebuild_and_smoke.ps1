Set-Location 'C:\Users\leoga\source\repos\exchange_parse'
$cmake = 'C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
& $cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=C:/vcpkg/scripts/buildsystems/vcpkg.cmake
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
& $cmake --build build --config Release --parallel
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
$exe = 'C:\Users\leoga\source\repos\exchange_parse\build\Release\exchange_parse.exe'
Write-Host "exe=$exe size=$((Get-Item $exe).Length)"

$psi = New-Object System.Diagnostics.ProcessStartInfo
$psi.FileName = $exe
$psi.UseShellExecute = $false
$psi.RedirectStandardInput = $true
$psi.RedirectStandardOutput = $true
$psi.RedirectStandardError = $true
$psi.CreateNoWindow = $true
$psi.EnvironmentVariables["EXCHANGE_PARSE_HEADLESS"] = "1"

$p = [Diagnostics.Process]::Start($psi)
$out = $p.StandardOutput.ReadToEnd()
$err = $p.StandardError.ReadToEnd()
$p.WaitForExit(10000) | Out-Null
Write-Host "exit=$($p.ExitCode)"
Write-Host "===OUT==="; Write-Host $out
Write-Host "===ERR==="; Write-Host $err
Write-Host "===LOG==="; Get-Content "$env:TEMP\exchange_parse.log" -ErrorAction SilentlyContinue
