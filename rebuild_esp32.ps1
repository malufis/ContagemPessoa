# Recompilacao completa para ESP32 padrao
Write-Host "======================================" -ForegroundColor Cyan
Write-Host "  Recompilacao completa ESP32        " -ForegroundColor Cyan
Write-Host "======================================" -ForegroundColor Cyan
Write-Host ""

$PROJECT_DIR = "D:\git\ESP32_CAM\classificacaoPessoasSala\ContagemPessoa"
Set-Location $PROJECT_DIR

Write-Host "1. Limpeza completa..." -ForegroundColor Yellow
idf.py fullclean

Write-Host ""
Write-Host "2. Removendo componentes gerenciados..." -ForegroundColor Yellow
if (Test-Path "managed_components") {
    Remove-Item -Recurse -Force "managed_components"
    Write-Host "   Componentes removidos" -ForegroundColor Gray
}
else {
    Write-Host "   Nenhum componente para remover" -ForegroundColor Gray
}

Write-Host ""
Write-Host "3. Configurando target ESP32..." -ForegroundColor Yellow
idf.py set-target esp32

if ($LASTEXITCODE -ne 0) {
    Write-Host ""
    Write-Host "ERRO ao configurar target!" -ForegroundColor Red
    exit 1
}

Write-Host ""
Write-Host "4. Compilando (pode demorar - baixando modelos)..." -ForegroundColor Yellow
Write-Host "   Isso pode levar varios minutos na primeira vez..." -ForegroundColor Gray
Write-Host ""

idf.py build

if ($LASTEXITCODE -ne 0) {
    Write-Host ""
    Write-Host "ERRO na compilacao!" -ForegroundColor Red
    Write-Host ""
    Write-Host "Verifique os logs acima para detalhes do erro." -ForegroundColor Yellow
    exit 1
}

Write-Host ""
Write-Host "OK - Compilacao concluida com sucesso!" -ForegroundColor Green
Write-Host ""
Write-Host "5. Gravando na COM7..." -ForegroundColor Yellow
Write-Host ""

idf.py -p COM7 -b 115200 flash monitor

if ($LASTEXITCODE -ne 0) {
    Write-Host ""
    Write-Host "ERRO ao gravar firmware!" -ForegroundColor Red
    Write-Host ""
    Write-Host "Tente entrar no modo boot manual:" -ForegroundColor Yellow
    Write-Host "  1. SEGURE botao BOOT" -ForegroundColor Gray
    Write-Host "  2. APERTE/SOLTE botao RESET" -ForegroundColor Gray
    Write-Host "  3. SOLTE botao BOOT" -ForegroundColor Gray
    Write-Host "  4. Execute: idf.py -p COM7 -b 115200 flash monitor" -ForegroundColor Gray
    exit 1
}

Write-Host ""
Write-Host "Firmware gravado com sucesso!" -ForegroundColor Green
Write-Host "Para sair do monitor: Ctrl+]" -ForegroundColor Cyan
