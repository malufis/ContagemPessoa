# Limpeza profunda e rebuild para ESP32
Write-Host "======================================" -ForegroundColor Cyan
Write-Host "  Limpeza profunda e rebuild          " -ForegroundColor Cyan
Write-Host "======================================" -ForegroundColor Cyan
Write-Host ""

$PROJECT_DIR = "D:\git\ESP32_CAM\classificacaoPessoasSala\ContagemPessoa"
Set-Location $PROJECT_DIR

Write-Host "1. Removendo diretorio build..." -ForegroundColor Yellow
if (Test-Path "build") {
    Remove-Item -Recurse -Force "build"
    Write-Host "   Build removido" -ForegroundColor Gray
}

Write-Host ""
Write-Host "2. Removendo sdkconfig..." -ForegroundColor Yellow
if (Test-Path "sdkconfig") {
    Remove-Item -Force "sdkconfig"
    Write-Host "   sdkconfig removido" -ForegroundColor Gray
}

Write-Host ""
Write-Host "3. Removendo sdkconfig.old..." -ForegroundColor Yellow
if (Test-Path "sdkconfig.old") {
    Remove-Item -Force "sdkconfig.old"
    Write-Host "   sdkconfig.old removido" -ForegroundColor Gray
}

Write-Host ""
Write-Host "4. Removendo managed_components..." -ForegroundColor Yellow
if (Test-Path "managed_components") {
    Remove-Item -Recurse -Force "managed_components"
    Write-Host "   Componentes gerenciados removidos" -ForegroundColor Gray
}

Write-Host ""
Write-Host "5. Removendo dependencies.lock..." -ForegroundColor Yellow
if (Test-Path "dependencies.lock") {
    Remove-Item -Force "dependencies.lock"
    Write-Host "   Lock file removido" -ForegroundColor Gray
}

Write-Host ""
Write-Host "6. Configurando target ESP32..." -ForegroundColor Yellow
idf.py set-target esp32

if ($LASTEXITCODE -ne 0) {
    Write-Host ""
    Write-Host "ERRO ao configurar target!" -ForegroundColor Red
    exit 1
}

Write-Host ""
Write-Host "7. Recriando build (vai baixar componentes novamente)..." -ForegroundColor Yellow
Write-Host "   Aguarde... isso pode demorar varios minutos" -ForegroundColor Gray
Write-Host ""

idf.py reconfigure

if ($LASTEXITCODE -ne 0) {
    Write-Host ""
    Write-Host "ERRO no reconfigure!" -ForegroundColor Red
    exit 1
}

Write-Host ""
Write-Host "8. Compilando..." -ForegroundColor Yellow
Write-Host ""

idf.py build

if ($LASTEXITCODE -ne 0) {
    Write-Host ""
    Write-Host "ERRO na compilacao!" -ForegroundColor Red
    exit 1
}

Write-Host ""
Write-Host "OK - Build completo!" -ForegroundColor Green
Write-Host ""
Write-Host "9. Gravando na COM7..." -ForegroundColor Yellow
Write-Host ""

idf.py -p COM7 -b 115200 flash monitor
