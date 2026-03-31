# Diagnostico de Portas COM
Write-Host "======================================" -ForegroundColor Cyan
Write-Host "   Diagnostico de Portas COM          " -ForegroundColor Cyan
Write-Host "======================================" -ForegroundColor Cyan
Write-Host ""

Write-Host "Metodo 1: WMI Serial Port" -ForegroundColor Yellow
Write-Host ""
Get-CimInstance -ClassName Win32_SerialPort | Select-Object Name, DeviceID, Description | Format-Table -AutoSize

Write-Host ""
Write-Host "Metodo 2: PnP Device (USB Serial)" -ForegroundColor Yellow
Write-Host ""
Get-PnpDevice -Class Ports | Where-Object {$_.Status -eq "OK"} | Select-Object FriendlyName, Status | Format-Table -AutoSize

Write-Host ""
Write-Host "Metodo 3: Registry - Todas as COMs" -ForegroundColor Yellow
Write-Host ""
$comPorts = Get-ItemProperty -Path "HKLM:\HARDWARE\DEVICEMAP\SERIALCOMM" -ErrorAction SilentlyContinue
if ($comPorts) {
    $comPorts.PSObject.Properties | ForEach-Object {
        Write-Host "OK $($_.Value) - $($_.Name)" -ForegroundColor Green
    }
} else {
    Write-Host "Nenhuma porta COM encontrada no registro" -ForegroundColor Red
}

Write-Host ""
Write-Host "Metodo 4: .NET SerialPort" -ForegroundColor Yellow
Write-Host ""
try {
    $ports = [System.IO.Ports.SerialPort]::GetPortNames()
    if ($ports.Count -gt 0) {
        foreach ($port in $ports) {
            Write-Host "OK $port disponivel" -ForegroundColor Green
        }
    } else {
        Write-Host "Nenhuma porta COM detectada" -ForegroundColor Red
    }
} catch {
    Write-Host "Erro ao listar portas: $($_.Exception.Message)" -ForegroundColor Red
}

Write-Host ""
Write-Host "Teste de conexao COM6" -ForegroundColor Yellow
Write-Host ""
try {
    $port = New-Object System.IO.Ports.SerialPort "COM6", 115200
    $port.Open()
    Write-Host "OK - COM6 esta ACESSIVEL e pode ser aberta!" -ForegroundColor Green
    $port.Close()
} catch {
    Write-Host "ERRO - COM6 NAO PODE SER ABERTA: $($_.Exception.Message)" -ForegroundColor Red
    Write-Host ""
    Write-Host "Possiveis causas:" -ForegroundColor Yellow
    Write-Host "  - Porta em uso por outro programa" -ForegroundColor Gray
    Write-Host "  - Driver CH340 nao instalado corretamente" -ForegroundColor Gray
    Write-Host "  - Permissoes insuficientes" -ForegroundColor Gray
    Write-Host "  - Cabo USB com problema" -ForegroundColor Gray
}

Write-Host ""
Write-Host "Para testar flash com a porta encontrada:" -ForegroundColor Cyan
Write-Host "   idf.py -p COM6 flash" -ForegroundColor White
Write-Host ""
Write-Host "Se COM6 nao aparecer, verifique:" -ForegroundColor Yellow
Write-Host "   1. Driver CH340 instalado" -ForegroundColor Gray
Write-Host "   2. Cabo USB conectado (cabo de DADOS, nao apenas carga)" -ForegroundColor Gray
Write-Host "   3. ESP32 conectado (LED de power deve acender)" -ForegroundColor Gray
Write-Host "   4. Dispositivo reconhecido no Gerenciador de Dispositivos" -ForegroundColor Gray
Write-Host ""
