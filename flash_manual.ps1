# Flash Manual com Boot Mode para ESP32-S3
# Execute este script no ESP-IDF PowerShell

Write-Host "======================================" -ForegroundColor Cyan
Write-Host "  Flash Manual ESP32-S3-CAM (COM6)   " -ForegroundColor Cyan
Write-Host "======================================" -ForegroundColor Cyan
Write-Host ""

Write-Host "🔧 INSTRUÇÕES DE BOOT MANUAL:" -ForegroundColor Yellow
Write-Host ""
Write-Host "1. 📍 Localize os botões BOOT e RESET no ESP32-S3-CAM" -ForegroundColor White
Write-Host "2. 🔘 SEGURE o botão BOOT pressionado" -ForegroundColor White
Write-Host "3. 🔄 APERTE e SOLTE o botão RESET (mantendo BOOT pressionado)" -ForegroundColor White
Write-Host "4. ⏱️  Aguarde 1 segundo" -ForegroundColor White
Write-Host "5. ✋ SOLTE o botão BOOT" -ForegroundColor White
Write-Host "6. ✅ O ESP32 entrará em modo de download" -ForegroundColor Green
Write-Host ""
Write-Host "Pressione ENTER quando estiver pronto (após seguir os passos acima)..." -ForegroundColor Cyan
$null = Read-Host

Write-Host ""
Write-Host "📤 Tentativa 1: Flash com velocidade reduzida (115200 bps)..." -ForegroundColor Yellow
idf.py -p COM6 -b 115200 flash

if ($LASTEXITCODE -eq 0) {
    Write-Host ""
    Write-Host "✅ Flash concluído com sucesso!" -ForegroundColor Green
    Write-Host ""
    Write-Host "🖥️  Iniciando monitor serial..." -ForegroundColor Cyan
    Write-Host '💡 Para sair do monitor, pressione Ctrl+]' -ForegroundColor Gray
    Write-Host ""
    idf.py -p COM6 monitor
    exit 0
}

Write-Host ""
Write-Host "⚠️  Falhou. Tentando com velocidade ainda menor (57600 bps)..." -ForegroundColor Yellow
Write-Host "Por favor, repita o processo de boot manual:" -ForegroundColor Cyan
Write-Host "1. SEGURE BOOT → 2. APERTE/SOLTE RESET → 3. SOLTE BOOT" -ForegroundColor White
Write-Host ""
Write-Host "Pressione ENTER quando estiver pronto..." -ForegroundColor Cyan
$null = Read-Host

idf.py -p COM6 -b 57600 flash

if ($LASTEXITCODE -eq 0) {
    Write-Host ""
    Write-Host "✅ Flash concluído com sucesso!" -ForegroundColor Green
    Write-Host ""
    Write-Host "🖥️  Iniciando monitor serial..." -ForegroundColor Cyan
    idf.py -p COM6 monitor
    exit 0
}

Write-Host ""
Write-Host "❌ Flash falhou novamente. Possíveis causas:" -ForegroundColor Red
Write-Host ""
Write-Host "🔍 DIAGNÓSTICO:" -ForegroundColor Yellow
Write-Host ""
Write-Host "1. ❌ Cabo USB:" -ForegroundColor White
Write-Host "   - Use um cabo USB de DADOS (não apenas carga)" -ForegroundColor Gray
Write-Host "   - Teste com outro cabo USB se possível" -ForegroundColor Gray
Write-Host ""
Write-Host "2. 🔌 Driver CH340:" -ForegroundColor White
Write-Host "   - Baixe e instale o driver mais recente:" -ForegroundColor Gray
Write-Host "   - https://www.wch.cn/downloads/CH341SER_ZIP.html" -ForegroundColor Cyan
Write-Host ""
Write-Host "3. 🔒 Porta COM ocupada:" -ForegroundColor White
Write-Host "   - Feche Arduino IDE, PlatformIO ou outros programas" -ForegroundColor Gray
Write-Host "   - Execute: Get-CimInstance -ClassName Win32_SerialPort" -ForegroundColor Gray
Write-Host ""
Write-Host "4. 🔧 Sequência de boot:" -ForegroundColor White
Write-Host "   - Certifique-se de que está pressionando os botões na ordem correta" -ForegroundColor Gray
Write-Host "   - Alguns módulos têm botões pequenos que requerem pressão firme" -ForegroundColor Gray
Write-Host ""
Write-Host "5. 🔋 Alimentação:" -ForegroundColor White
Write-Host "   - Tente conectar em outra porta USB (preferencialmente USB 2.0)" -ForegroundColor Gray
Write-Host "   - Evite hubs USB não alimentados" -ForegroundColor Gray
Write-Host ""
