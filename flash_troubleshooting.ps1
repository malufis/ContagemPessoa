# ESP32-S3 Flash Troubleshooting Script
# Tenta diferentes métodos para gravar o firmware

Write-Host "======================================" -ForegroundColor Cyan
Write-Host "  ESP32-S3 Flash Troubleshooting     " -ForegroundColor Cyan
Write-Host "======================================" -ForegroundColor Cyan
Write-Host ""

$PROJECT_DIR = "D:\git\ESP32_CAM\classificacaoPessoasSala\ContagemPessoa"
$COM_PORT = "COM6"

Set-Location $PROJECT_DIR

Write-Host "🔍 Verificando portas COM disponíveis..." -ForegroundColor Yellow
Get-CimInstance -ClassName Win32_SerialPort | Select-Object Name, DeviceID, Description | Format-Table -AutoSize

Write-Host ""
Write-Host "📋 Tentativas de gravação:" -ForegroundColor Cyan
Write-Host ""

# Método 1: Velocidade reduzida (115200 bps)
Write-Host "1️⃣  Tentando com velocidade reduzida (115200 bps)..." -ForegroundColor Yellow
Write-Host "   Comando: idf.py -p $COM_PORT -b 115200 flash" -ForegroundColor Gray
Write-Host ""
Write-Host "   💡 Pressione Ctrl+C se não funcionar após 30 segundos" -ForegroundColor Cyan
Write-Host ""

idf.py -p $COM_PORT -b 115200 flash

if ($LASTEXITCODE -eq 0) {
    Write-Host ""
    Write-Host "✅ Gravação bem-sucedida!" -ForegroundColor Green
    Write-Host ""
    Write-Host "📺 Iniciando monitor serial..." -ForegroundColor Yellow
    idf.py -p $COM_PORT monitor
    exit 0
}

Write-Host ""
Write-Host "❌ Falhou com 115200 bps" -ForegroundColor Red
Write-Host ""

# Método 2: Velocidade muito baixa (57600 bps)
Write-Host "2️⃣  Tentando com velocidade muito baixa (57600 bps)..." -ForegroundColor Yellow
Write-Host "   Comando: idf.py -p $COM_PORT -b 57600 flash" -ForegroundColor Gray
Write-Host ""

idf.py -p $COM_PORT -b 57600 flash

if ($LASTEXITCODE -eq 0) {
    Write-Host ""
    Write-Host "✅ Gravação bem-sucedida!" -ForegroundColor Green
    Write-Host ""
    Write-Host "📺 Iniciando monitor serial..." -ForegroundColor Yellow
    idf.py -p $COM_PORT monitor
    exit 0
}

Write-Host ""
Write-Host "❌ Falhou com 57600 bps" -ForegroundColor Red
Write-Host ""

# Método 3: Sem reset automático
Write-Host "3️⃣  Tentando sem reset automático..." -ForegroundColor Yellow
Write-Host "   Comando: idf.py -p $COM_PORT --no-stub flash" -ForegroundColor Gray
Write-Host ""
Write-Host "   ⚠️  MANTENHA O BOTÃO BOOT PRESSIONADO até começar a gravar!" -ForegroundColor Red
Write-Host ""
Start-Sleep -Seconds 3

idf.py -p $COM_PORT --no-stub flash

if ($LASTEXITCODE -eq 0) {
    Write-Host ""
    Write-Host "✅ Gravação bem-sucedida!" -ForegroundColor Green
    Write-Host ""
    Write-Host "📺 Iniciando monitor serial..." -ForegroundColor Yellow
    idf.py -p $COM_PORT monitor
    exit 0
}

Write-Host ""
Write-Host ""
Write-Host "===============================================" -ForegroundColor Red
Write-Host "  ❌ Todas as tentativas falharam!" -ForegroundColor Red
Write-Host "===============================================" -ForegroundColor Red
Write-Host ""
Write-Host "🔧 Soluções possíveis:" -ForegroundColor Yellow
Write-Host ""
Write-Host "1. 🔌 Verifique o cabo USB:" -ForegroundColor White
Write-Host "   - Use um cabo USB com dados (não apenas carregamento)" -ForegroundColor Gray
Write-Host "   - Teste outro cabo USB se possível" -ForegroundColor Gray
Write-Host ""
Write-Host "2. 🔍 Verifique a porta COM:" -ForegroundColor White
Write-Host "   - Abra o Gerenciador de Dispositivos" -ForegroundColor Gray
Write-Host "   - Procure por 'Portas (COM & LPT)'" -ForegroundColor Gray
Write-Host "   - Confirme que o ESP32 está em COM6" -ForegroundColor Gray
Write-Host ""
Write-Host "3. 💿 Instale/atualize drivers USB-Serial:" -ForegroundColor White
Write-Host "   - CP210x: https://www.silabs.com/developers/usb-to-uart-bridge-vcp-drivers" -ForegroundColor Gray
Write-Host "   - CH340: http://www.wch-ic.com/downloads/CH341SER_ZIP.html" -ForegroundColor Gray
Write-Host ""
Write-Host "4. 🔄 Tente o modo boot manual:" -ForegroundColor White
Write-Host "   - Desconecte o ESP32" -ForegroundColor Gray
Write-Host "   - Mantenha BOOT pressionado" -ForegroundColor Gray
Write-Host "   - Conecte o USB (ainda com BOOT pressionado)" -ForegroundColor Gray
Write-Host "   - Pressione e solte RESET (mantendo BOOT)" -ForegroundColor Gray
Write-Host "   - Solte BOOT" -ForegroundColor Gray
Write-Host "   - Execute: idf.py -p COM6 flash" -ForegroundColor Gray
Write-Host ""
Write-Host "5. ❌ Feche programas que possam estar usando a porta:" -ForegroundColor White
Write-Host "   - Arduino IDE, PuTTY, Tera Term, etc" -ForegroundColor Gray
Write-Host ""
