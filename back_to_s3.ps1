# Reconfigurar para ESP32-S3 (COM6)
Write-Host "======================================" -ForegroundColor Cyan
Write-Host "  Voltar para ESP32-S3 (COM6)        " -ForegroundColor Cyan
Write-Host "======================================" -ForegroundColor Cyan
Write-Host ""

$PROJECT_DIR = "D:\git\ESP32_CAM\classificacaoPessoasSala\ContagemPessoa"
Set-Location $PROJECT_DIR

Write-Host "1. Limpeza completa..." -ForegroundColor Yellow
if (Test-Path "build") {
    Remove-Item -Recurse -Force "build"
}
if (Test-Path "sdkconfig") {
    Remove-Item -Force "sdkconfig"
}
if (Test-Path "sdkconfig.old") {
    Remove-Item -Force "sdkconfig.old"
}
if (Test-Path "managed_components") {
    Remove-Item -Recurse -Force "managed_components"
}
if (Test-Path "dependencies.lock") {
    Remove-Item -Force "dependencies.lock"
}
Write-Host "   Limpeza concluida" -ForegroundColor Gray

Write-Host ""
Write-Host "2. Configurando target ESP32-S3..." -ForegroundColor Yellow
idf.py set-target esp32s3

if ($LASTEXITCODE -ne 0) {
    Write-Host ""
    Write-Host "ERRO ao configurar target!" -ForegroundColor Red
    exit 1
}

Write-Host ""
Write-Host "3. Configurando flash para QIO 80MHz 4MB..." -ForegroundColor Yellow
# Adicionar configuracoes de flash ao sdkconfig
@"
CONFIG_ESPTOOLPY_FLASHMODE_QIO=y
CONFIG_ESPTOOLPY_FLASHFREQ_80M=y
CONFIG_ESPTOOLPY_FLASHSIZE_4MB=y
CONFIG_PARTITION_TABLE_SINGLE_APP=y
"@ | Out-File -Append -Encoding ASCII "sdkconfig.defaults"

Write-Host "   Configuracoes de flash adicionadas" -ForegroundColor Gray

Write-Host ""
Write-Host "4. Compilando (pode demorar - baixando modelos)..." -ForegroundColor Yellow
Write-Host "   Aguarde... isso pode levar varios minutos" -ForegroundColor Gray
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
Write-Host "5. Tentando gravar na COM6 com configuracoes corretas..." -ForegroundColor Yellow
Write-Host ""
Write-Host "IMPORTANTE: Se falhar, siga estes passos:" -ForegroundColor Cyan
Write-Host "  1. SEGURE o botao BOOT" -ForegroundColor White
Write-Host "  2. APERTE e SOLTE o botao RESET (mantendo BOOT)" -ForegroundColor White
Write-Host "  3. SOLTE o botao BOOT" -ForegroundColor White
Write-Host "  4. Pressione ENTER aqui" -ForegroundColor White
Write-Host ""
Write-Host "Pressione ENTER para continuar com o flash..." -ForegroundColor Yellow
$null = Read-Host

Write-Host ""
Write-Host "Gravando..." -ForegroundColor Yellow
idf.py -p COM6 -b 115200 flash monitor

if ($LASTEXITCODE -ne 0) {
    Write-Host ""
    Write-Host "Falhou. Tentando com velocidade reduzida..." -ForegroundColor Yellow
    Write-Host ""
    Write-Host "Repita o processo de boot manual e pressione ENTER..." -ForegroundColor Cyan
    $null = Read-Host
    
    idf.py -p COM6 -b 57600 flash monitor
}
