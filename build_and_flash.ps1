# Build and Flash ESP32-S3 Firmware
# Execute este script no ESP-IDF PowerShell

Write-Host "======================================" -ForegroundColor Cyan
Write-Host "  Build and Flash ESP32-S3 Firmware  " -ForegroundColor Cyan
Write-Host "======================================" -ForegroundColor Cyan
Write-Host ""

# Configuração
$PROJECT_DIR = "D:\git\ESP32_CAM\classificacaoPessoasSala\ContagemPessoa"
$COM_PORT = "COM6"

# Navegar para o diretório do projeto
Set-Location $PROJECT_DIR
Write-Host "📂 Diretório: $PROJECT_DIR" -ForegroundColor Green
Write-Host ""

# Compilar
Write-Host "🔨 Compilando firmware..." -ForegroundColor Yellow
idf.py build

if ($LASTEXITCODE -ne 0) {
    Write-Host "❌ Erro na compilação!" -ForegroundColor Red
    exit 1
}

Write-Host ""
Write-Host "✅ Compilação concluída com sucesso!" -ForegroundColor Green
Write-Host ""

# Gravar e monitorar
Write-Host "📤 Gravando firmware na porta $COM_PORT e iniciando monitor..." -ForegroundColor Yellow
Write-Host ""
Write-Host '💡 Para sair do monitor, pressione Ctrl+]' -ForegroundColor Cyan
Write-Host ""

idf.py -p $COM_PORT flash monitor
