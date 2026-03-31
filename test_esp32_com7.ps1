# Teste ESP32 comum (nao S3) na COM7
Write-Host "======================================" -ForegroundColor Cyan
Write-Host "  Build and Flash ESP32 (COM7)       " -ForegroundColor Cyan
Write-Host "======================================" -ForegroundColor Cyan
Write-Host ""

$PROJECT_DIR = "D:\git\ESP32_CAM\classificacaoPessoasSala\ContagemPessoa"
$COM_PORT = "COM6"

Set-Location $PROJECT_DIR

Write-Host "1. Limpando build anterior..." -ForegroundColor Yellow
idf.py fullclean

Write-Host ""
Write-Host "2. Configurando target para ESP32 (nao S3)..." -ForegroundColor Yellow
idf.py set-target esp32

if ($LASTEXITCODE -ne 0) {
    Write-Host "ERRO ao configurar target!" -ForegroundColor Red
    exit 1
}

Write-Host ""
Write-Host "3. Compilando firmware para ESP32..." -ForegroundColor Yellow
idf.py build

if ($LASTEXITCODE -ne 0) {
    Write-Host "ERRO na compilacao!" -ForegroundColor Red
    exit 1
}

Write-Host ""
Write-Host "OK - Compilacao concluida!" -ForegroundColor Green
Write-Host ""
Write-Host "4. Gravando na COM7..." -ForegroundColor Yellow
Write-Host ""

idf.py -p $COM_PORT -b 115200 flash monitor

Write-Host ""
Write-Host "Para sair do monitor: Ctrl+]" -ForegroundColor Cyan
