# Setup script for DFRobot DFR1154 ESP32-S3 AI Camera
# This script configures the target and applies the correct sdkconfig

$ProjectDir = Get-Location
$EspWhoDir = Join-Path $ProjectDir "esp-who"
$ExtraActionsPath = Join-Path $EspWhoDir "tools"

Write-Host "--- Configurando Ambiente para DFRobot DFR1154 ---" -ForegroundColor Cyan

# 1. Configurar variável de ambiente necessária para o BSP do esp-who
$Env:IDF_EXTRA_ACTIONS_PATH = $ExtraActionsPath.Replace('\', '/')
Write-Host "[1/3] IDF_EXTRA_ACTIONS_PATH configurada: $Env:IDF_EXTRA_ACTIONS_PATH"

# 2. Configurar o Target como ESP32-S3
Write-Host "[2/3] Configurando target esp32s3..."
idf.py set-target esp32s3

# 3. Forçar atualização do sdkconfig
Write-Host "[3/3] Forçando atualização do sdkconfig..."
if (Test-Path "sdkconfig") {
    Remove-Item "sdkconfig" -Force
    Write-Host "-> 'sdkconfig' antigo removido para garantir novas configurações."
}
Copy-Item sdkconfig.contagem sdkconfig.defaults
idf.py reconfigure

Write-Host "`n--- Setup Concluído! ---" -ForegroundColor Green
Write-Host "Comandos sugeridos:"
Write-Host "1. idf.py menuconfig      (Ajuste WiFi/API se necessário)"
Write-Host "2. idf.py build           (Compilar)"
Write-Host "3. idf.py -p COMx flash monitor"
