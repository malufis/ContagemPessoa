# ============================================================================
# Contagem de Pessoas - Setup e Build Script
# ============================================================================
# Este script configura o ambiente e compila o projeto
#
# Uso:
#   1. Abra o terminal ESP-IDF PowerShell
#   2. Navegue ate este diretorio
#   3. Execute: .\setup_and_build.ps1
# ============================================================================

Write-Host "========================================" -ForegroundColor Cyan
Write-Host "   Contagem de Pessoas - Setup        " -ForegroundColor Cyan
Write-Host "   ESP32-S3 + Pedestrian Detection    " -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""

# Verificar se idf.py esta disponivel
if (-not (Get-Command idf.py -ErrorAction SilentlyContinue)) {
    Write-Host "[ERRO] idf.py nao encontrado!" -ForegroundColor Red
    Write-Host ""
    Write-Host "Por favor:" -ForegroundColor Yellow
    Write-Host "1. Abra o 'ESP-IDF PowerShell' do menu Iniciar" -ForegroundColor Yellow
    Write-Host "2. Navegue ate este diretorio" -ForegroundColor Yellow
    Write-Host "3. Execute este script novamente" -ForegroundColor Yellow
    Write-Host ""
    exit 1
}

Write-Host "[OK] ESP-IDF encontrado" -ForegroundColor Green

# Instalar ruamel.yaml se necessario
Write-Host ""
Write-Host "Verificando dependencias Python..." -ForegroundColor Cyan
$pythonCheck = & python -c "import ruamel.yaml" 2>&1
if ($LASTEXITCODE -ne 0) {
    Write-Host "Instalando ruamel.yaml..." -ForegroundColor Yellow
    & python -m pip install ruamel.yaml
    if ($LASTEXITCODE -ne 0) {
        Write-Host "[ERRO] Falha ao instalar ruamel.yaml" -ForegroundColor Red
        exit 1
    }
    Write-Host "[OK] ruamel.yaml instalado" -ForegroundColor Green
} else {
    Write-Host "[OK] ruamel.yaml ja instalado" -ForegroundColor Green
}

# Configurar variavel de ambiente para BSP
Write-Host ""
Write-Host "Configurando IDF_EXTRA_ACTIONS_PATH..." -ForegroundColor Cyan
$Env:IDF_EXTRA_ACTIONS_PATH = "$PSScriptRoot/esp-who/tools/"
Write-Host "[OK] IDF_EXTRA_ACTIONS_PATH = $Env:IDF_EXTRA_ACTIONS_PATH" -ForegroundColor Green

# Configurar target e BSP
Write-Host ""
Write-Host "Configurando target ESP32-S3 com BSP..." -ForegroundColor Cyan
Write-Host "BSP: esp32_s3_eye_noglib" -ForegroundColor Yellow
Write-Host "Modelo: pedestrian_detect" -ForegroundColor Yellow
Write-Host ""

# Limpar build anterior se existir
if (Test-Path "build") {
    Write-Host "Limpando build anterior..." -ForegroundColor Yellow
    Remove-Item -Path "build" -Recurse -Force
    Write-Host "[OK] Build anterior removido" -ForegroundColor Green
}

$sdkconfigDefaults = "esp-who/examples/object_detect/sdkconfig.bsp.esp32_s3_eye_noglib"

# Check if local secrets file exists and include it if present
$defaultsFiles = "$sdkconfigDefaults;sdkconfig.defaults"
if (Test-Path "sdkconfig.secrets") {
    Write-Host "[OK] Detectado sdkconfig.secrets - incluindo credenciais locais" -ForegroundColor Cyan
    $defaultsFiles = "$defaultsFiles;sdkconfig.secrets"
}

& idf.py -DSDKCONFIG_DEFAULTS="$defaultsFiles" -DDETECT_MODEL=pedestrian_detect set-target esp32s3

if ($LASTEXITCODE -ne 0) {
    Write-Host ""
    Write-Host "[ERRO] Erro ao configurar target!" -ForegroundColor Red
    exit 1
}

Write-Host ""
Write-Host "[OK] Target configurado com sucesso!" -ForegroundColor Green

# Perguntar se deseja compilar
Write-Host ""
$compile = Read-Host "Deseja compilar o projeto agora? (s/n)"

if ($compile -eq "s" -or $compile -eq "S") {
    Write-Host ""
    Write-Host "Compilando projeto..." -ForegroundColor Cyan
    & idf.py build
    
    if ($LASTEXITCODE -eq 0) {
        Write-Host ""
        Write-Host "========================================" -ForegroundColor Green
        Write-Host "   [OK] Compilacao bem-sucedida!      " -ForegroundColor Green
        Write-Host "========================================" -ForegroundColor Green
        Write-Host ""
        Write-Host "Para gravar no dispositivo:" -ForegroundColor Yellow
        Write-Host "  idf.py -p COM6 flash monitor" -ForegroundColor Cyan
        Write-Host ""
    } else {
        Write-Host ""
        Write-Host "[ERRO] Erro na compilacao!" -ForegroundColor Red
        exit 1
    }
} else {
    Write-Host ""
    Write-Host "Setup concluido!" -ForegroundColor Green
    Write-Host "Para compilar manualmente:" -ForegroundColor Yellow
    Write-Host "  idf.py build" -ForegroundColor Cyan
    Write-Host ""
}

Write-Host "Comandos uteis:" -ForegroundColor Yellow
Write-Host "  idf.py menuconfig" -ForegroundColor Cyan
Write-Host "  idf.py build" -ForegroundColor Cyan
Write-Host "  idf.py -p COM6 flash" -ForegroundColor Cyan
Write-Host "  idf.py -p COM6 monitor" -ForegroundColor Cyan
Write-Host "  idf.py -p COM6 flash monitor" -ForegroundColor Cyan
Write-Host ""
