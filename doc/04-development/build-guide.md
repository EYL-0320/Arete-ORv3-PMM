# Firmware Build

Ubuntu（不燒錄）：
```bash
cd "$HOME/Arete-ORv3-PMM/Arete-ORv3-PowerX"
cmake --list-presets
B="$HOME/Arete-ORv3-PMM-Workspace/manual-build/$(date +%Y%m%d-%H%M%S-%N)"
for cfg in Debug Release; do
  cmake --preset "$cfg" -B "$B/$cfg" -DCMAKE_EXPORT_COMPILE_COMMANDS=ON &&
  cmake --build "$B/$cfg" --parallel 8 || break
done
```
Windows（CubeCLT 已在 PATH）：
```powershell
Set-Location "$env:USERPROFILE\Desktop\Arete-ORv3-PMM\Arete-ORv3-PowerX"
cmake --list-presets
$b = Join-Path $env:USERPROFILE ('Desktop\Arete-ORv3-PMM-Workspace\manual-build\' + (Get-Date -Format yyyyMMdd-HHmmss-fff))
foreach ($cfg in @('Debug','Release')) {
  cmake --preset $cfg -B "$b/$cfg" -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
  if ($LASTEXITCODE -ne 0) { throw 'Configure failed' }
  cmake --build "$b/$cfg" --parallel 8
  if ($LASTEXITCODE -ne 0) { throw 'Build failed' }
}
```
產物 ELF/BIN/HEX/MAP；用 arm-none-eabi-size、nm、objcopy 驗證 size、symbols、BIN/HEX equivalence。Phase04 Ubuntu Debug Flash 75724/RAM11832；Release 39780/11824 bytes；Windows 75360/40244 Flash，RAM 同。這是歷史值，不是硬性門檻。
