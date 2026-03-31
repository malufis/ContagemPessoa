# 🚀 Guia Rápido - Contagem de Pessoas

## ⚡ Setup Rápido (5 minutos)

### 1. Abrir ESP-IDF PowerShell
```powershell
# Menu Iniciar → ESP-IDF → ESP-IDF PowerShell
```

### 2. Navegar e Setup
```powershell
cd D:\git\ESP32_CAM\classificacaoPessoasSala\ContagemPessoa
.\setup_and_build.ps1
```

### 3. Configurar WiFi
```bash
idf.py menuconfig
# → Contagem de Pessoas Configuration → WiFi Configuration
# Definir SSID e Password
# Salvar e sair (S, Enter)
```

### 4. Compilar e Gravar
```bash
idf.py -p COM6 flash monitor
```

---

## 📋 Comandos Essenciais

```bash
# Configurar (primeira vez)
.\setup_and_build.ps1

# Reconfigurar
idf.py menuconfig

# Compilar
idf.py build

# Limpar build
idf.py fullclean

# Gravar
idf.py -p COM6 flash

# Monitor serial
idf.py -p COM6 monitor
# Gravar + Monitor
idf.py -p COM6 flash monitor

# Sair do monitor
Ctrl + ]
```

---

## 🔧 Configurações Importantes

### WiFi (Obrigatório para Fase 2+)
```
menuconfig → Contagem de Pessoas Configuration → WiFi Configuration
  → WiFi SSID: "SuaRede"
  → WiFi Password: "SuaSenha"
```

### REST API (Fase 2+)
```
menuconfig → REST API Configuration
  → REST API Endpoint: "http://192.168.1.100:8080/api/detections"
```

### AWS S3 (Fase 4+)
```
menuconfig → AWS S3 Configuration
  → S3 Bucket Name: "people-counter-photos"
  → S3 Region: "us-east-1"
```

### Detecção
```
menuconfig → Detection Configuration
  → Upload interval: 300 segundos (5 min)
  → Confidence threshold: 70%
  → Min frames to trigger: 3
```

---

## 📊 Logs do Sistema

### Tags de Logging
```
[MAIN]     - Sistema principal
[WIFI]     - WiFi manager
[REST]     - REST API client
[S3]       - S3 uploader
[JPEG]     - JPEG encoder
[COUNTER]  - People counter
```

### Ver Logs Específicos
```c
// Aumentar verbosidade no menuconfig:
Component config → Log output → Default log verbosity → Debug
```

---

## 🔍 Verificação de Status

### Hardware
```
✓ LED verde apagado = Sistema iniciado
✓ Câmera detectada nos logs
✓ Detecções aparecendo no serial
```

### Software
```bash
# Ver status a cada 10 segundos:
Status: Total detections=X, Current count=Y
```

---

## 🐛 Troubleshooting Rápido

### Erro: "idf.py not found"
```
❌ Usando PowerShell comum
✅ Use ESP-IDF PowerShell do menu Iniciar
```

### Erro: "BSP not found"
```bash
# Executar antes de qualquer comando:
$Env:IDF_EXTRA_ACTIONS_PATH="D:/git/ESP32_CAM/classificacaoPessoasSala/ContagemPessoa/esp-who/tools/"
```

### Câmera não detectada
```
1. Verificar placa é ESP32-S3-EYE
2. Verificar conexão USB
3. Tentar outro cabo USB
4. Verificar porta COM no Device Manager
```

### Erro de compilação C++
```bash
# Verificar em menuconfig:
Component config → Compiler options → Enable C++ exceptions
```

---

## 📱 Formato de Dados

### JSON Enviado (Fase 2+)
```json
{
  "device_id": "AA:BB:CC:DD:EE:FF",
  "timestamp": 1703267200,
  "people_count": 3,
  "photo_url": "https://bucket.s3.amazonaws.com/AABBCCDDEEFF_1703267200.jpg"
}
```

### Nome da Foto (Fase 3+)
```
Formato: <MAC_SEM_:>_<TIMESTAMP>.jpg
Exemplo: AABBCCDDEEFF_1703267200.jpg
```

---

## 🎯 Status das Fases

| Fase | Status | Funcionalidade |
|------|--------|----------------|
| 1 | ✅ | Setup, estrutura, detecção básica |
| 2 | 🚧 | WiFi + REST API |
| 3 | 🚧 | JPEG encoding |
| 4 | 🚧 | S3 upload |
| 5 | 🚧 | Integração completa |

---

## 📞 Ajuda Adicional

- **README.md** - Documentação completa
- **FASE1_COMPLETA.md** - Detalhes técnicos Fase 1
- **.github/copilot-instructions.md** - Guia para desenvolvedores

---

## 🎉 Testando Fase 1

### O que funciona AGORA:
```
✅ Captura de frames da câmera
✅ Detecção de pedestres
✅ Contagem de pessoas
✅ Logs detalhados
✅ Sistema anti-spam
```

### O que NÃO funciona ainda:
```
🚧 WiFi (Fase 2)
🚧 Upload REST/S3 (Fases 2-4)
🚧 Encoding JPEG (Fase 3)
```

### Como testar:
```bash
# 1. Compilar e gravar
idf.py -p COM3 flash monitor

# 2. Observar logs:
#    - Sistema iniciando
#    - Câmera inicializando
#    - Detecções acontecendo
#    - Contagem de pessoas
#    - Status a cada 10s

# 3. Movimentar na frente da câmera
#    - Logs devem mostrar pessoas detectadas
#    - Counter aumenta
```

---

**Pronto para começar!** 🚀
