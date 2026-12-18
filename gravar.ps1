# Grava o firmware no ESP32-C3 achando a porta pelo ID USB da Espressif (VID 303A)
$ErrorActionPreference = 'Stop'
trap { Write-Host "`nErro: $($_.Exception.Message)" -ForegroundColor Red; Read-Host 'Enter para fechar'; exit 1 }
Set-Location $PSScriptRoot

function Porta-ESP {
  $devs = Get-CimInstance Win32_PnPEntity | Where-Object { $_.DeviceID -match 'VID_303A' -and $_.Name -match '\((COM\d+)\)' }
  foreach ($d in $devs) { if ($d.Name -match '\((COM\d+)\)') { return $Matches[1] } }
  return $null
}

Write-Host 'ANTES: feche qualquer programa que use a porta do ESP e coloque a placa em modo BOOT' -ForegroundColor Yellow
Write-Host '       (segure BOOT, aperte e solte RST, solte BOOT).'
Read-Host 'Enter quando estiver em modo BOOT'
Write-Host 'Portas seriais encontradas:' -ForegroundColor Cyan
Get-CimInstance Win32_PnPEntity | Where-Object { $_.Name -match '\(COM\d+\)' } | ForEach-Object { Write-Host "  $($_.Name)   [$($_.DeviceID)]" }

$porta = Porta-ESP
if (-not $porta) {
  Write-Host "`nESP32-C3 não encontrado. Coloque em modo de gravação:" -ForegroundColor Yellow
  Write-Host '  segure BOOT, aperte e solte RST, solte BOOT  (ou: segure BOOT e conecte o cabo)'
  Write-Host 'Esperando até 30 s...'
  for ($i = 0; $i -lt 30 -and -not $porta; $i++) { Start-Sleep 1; $porta = Porta-ESP }
}
if (-not $porta) {
  Write-Host "`nNão apareceu nenhuma porta da Espressif. Confira o cabo (precisa ser de dados) e tente outra porta USB." -ForegroundColor Red
  Read-Host 'Enter para fechar'; exit 1
}

# Testa se a porta abre (outro programa segurando = acesso negado)
try {
  $sp = New-Object System.IO.Ports.SerialPort $porta, 115200
  $sp.Open(); $sp.Close(); $sp.Dispose()
  Write-Host "$porta abriu normalmente." -ForegroundColor Green
} catch {
  Write-Host "`nNão consegui abrir $porta : $($_.Exception.Message)" -ForegroundColor Red
  Write-Host 'Se for "acesso negado", algum programa está usando a porta (monitor serial, Arduino IDE, app do PC...). Feche e tente de novo.'
  Read-Host 'Enter para fechar'; exit 1
}
Start-Sleep -Milliseconds 500

Write-Host "`nESP32-C3 em $porta — gravando (sem reset automático)..." -ForegroundColor Green
& py -3 -m platformio run -e c3_boot -t upload --upload-port $porta
if ($LASTEXITCODE -eq 0) {
  Write-Host "`nGravado! Aperte RST (ou desconecte e reconecte) para o painel iniciar." -ForegroundColor Green
} else {
  Write-Host "`nFalhou. Coloque em modo BOOT e rode o gravar.bat de novo." -ForegroundColor Red
}
Read-Host 'Enter para fechar'
