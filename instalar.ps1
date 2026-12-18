# Instalador do ambiente de gravação — Painel Kadett (ESP32-C3)
# Instala Python (se faltar) + PlatformIO Core, compila o projeto e grava no ESP.
$ErrorActionPreference = 'Stop'
trap { Write-Host "`nErro: $($_.Exception.Message)" -ForegroundColor Red; Read-Host 'Enter para fechar'; exit 1 }
$proj = $PSScriptRoot
Set-Location $proj

function Sair($msg) { if ($msg) { Write-Host $msg -ForegroundColor Red }; Read-Host 'Enter para fechar'; exit 1 }
function Titulo($t) { Write-Host "`n=== $t ===" -ForegroundColor Cyan }
function Recarregar-Path {
  $env:Path = [Environment]::GetEnvironmentVariable('Path','Machine') + ';' + [Environment]::GetEnvironmentVariable('Path','User')
}
function Tem-Python {
  try { $v = & py -3 --version 2>$null; if ($LASTEXITCODE -eq 0) { return $v } } catch {}
  return $null
}

# 1) Python -------------------------------------------------------------
Titulo 'Python'
$py = Tem-Python
if ($py) { Write-Host "Já instalado: $py" -ForegroundColor Green }
else {
  if (-not (Get-Command winget -ErrorAction SilentlyContinue)) {
    Sair 'winget não encontrado. Instale o Python 3.12 em https://www.python.org/downloads/ (marque "Add to PATH") e rode este instalador de novo.'
  }
  Write-Host 'Instalando Python 3.12 (winget, só para o seu usuário)...'
  winget install -e --id Python.Python.3.12 --scope user --accept-package-agreements --accept-source-agreements
  Recarregar-Path
  $py = Tem-Python
  if (-not $py) { Sair 'Python instalado, mas o terminal ainda não enxerga. Feche esta janela e rode o instalar.bat de novo.' }
  Write-Host "OK: $py" -ForegroundColor Green
}

# 2) PlatformIO Core ---------------------------------------------------
Titulo 'PlatformIO'
& py -3 -m pip install --user --upgrade pip platformio
if ($LASTEXITCODE -ne 0) { Sair 'Falha ao instalar o PlatformIO pelo pip.' }
& py -3 -m platformio --version

# atalho pio.cmd na pasta do projeto (não precisa mexer no PATH)
"@py -3 -m platformio %*" | Set-Content -Encoding ASCII (Join-Path $proj 'pio.cmd')

# 3) VS Code + extensão (opcional) -------------------------------------
Titulo 'VS Code (opcional)'
$code = Get-Command code -ErrorAction SilentlyContinue
if ($code) {
  Write-Host 'VS Code encontrado; instalando a extensão PlatformIO IDE...'
  & code --install-extension platformio.platformio-ide --force | Out-Host
} else {
  $r = Read-Host 'VS Code não encontrado. Instalar VS Code + extensão PlatformIO? (s/N)'
  if ($r -match '^[sS]') {
    winget install -e --id Microsoft.VisualStudioCode --scope user --accept-package-agreements --accept-source-agreements
    Recarregar-Path
    if (Get-Command code -ErrorAction SilentlyContinue) { & code --install-extension platformio.platformio-ide --force | Out-Host }
  }
}

# 4) Compilar (baixa toolchain ESP32-C3, LovyanGFX e LVGL na 1ª vez) -----
Titulo 'Compilando o firmware (a 1ª vez demora alguns minutos)'
& py -3 -m platformio run -e c3
if ($LASTEXITCODE -ne 0) { Sair 'A compilação falhou. Copie as mensagens acima e mande no chat.' }
Write-Host 'Compilou!' -ForegroundColor Green

# 5) Gravar ------------------------------------------------------------
Titulo 'Gravar no ESP32-C3'
Write-Host 'Ligue o ESP32-C3 SuperMini no USB (cabo de dados, não só de carga).'
Write-Host 'Se não for reconhecido: segure BOOT, aperte e solte RST, solte BOOT.'
$r = Read-Host 'Gravar agora? (S/n)'
if ($r -notmatch '^[nN]') {
  & py -3 -m platformio run -e c3 -t upload
  if ($LASTEXITCODE -eq 0) {
    Write-Host 'Gravado! Se entrou em modo BOOT, aperte RST para rodar.' -ForegroundColor Green
    $m = Read-Host 'Abrir o monitor serial? (s/N)  [Ctrl+C para sair]'
    if ($m -match '^[sS]') { & py -3 -m platformio device monitor }
  } else {
    Write-Host 'A gravação falhou. Coloque em modo BOOT e use o gravar.bat.' -ForegroundColor Red
  }
}
Write-Host "`nDepois, para gravar: gravar.bat   |   serial: pio device monitor"
Read-Host 'Enter para fechar'
