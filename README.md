# Sistema de Contagem de Pessoas - ESP32-S3

Sistema inteligente de contagem de pessoas em ambientes fechados usando ESP32-S3 com câmera embarcada, detecção de pedestres via IA, e integração com servidor REST + AWS S3.

## 🎯 Funcionalidades

- ✅ **Detecção de Pedestres em Tempo Real** - Utiliza modelo de IA otimizado para ESP32-S3
- 📸 **Captura Automática de Fotos** - Registra imagens quando detecta pessoas
- ☁️ **Upload para AWS S3** - Armazena fotos na nuvem automaticamente
- 🌐 **Envio de Dados REST** - Transmite metadados (contagem, timestamp, MAC) para servidor
- 🔄 **Anti-Spam Inteligente** - Evita uploads excessivos com lógica de intervalo mínimo
- 📊 **Monitoramento Contínuo** - Logs detalhados do sistema via serial

## 📦 Componentes do Sistema

```
┌─────────────────────────────────────┐
│        ESP32-S3 com Câmera          │
├─────────────────────────────────────┤
│  • Frame Capture (DVP Camera)      │
│  • Pedestrian Detection (ESP-DL)   │
│  • People Counter                   │
│  • WiFi Manager                     │
│  • JPEG Encoder                     │
│  • REST API Client                  │
│  • S3 Uploader                      │
└─────────────────────────────────────┘
         ↓                    ↓
   [REST Server]        [AWS S3 Bucket]
```

## 🛠️ Hardware Suportado

| Placa | SoC | Status |
|-------|-----|--------|
| **ESP32-S3-EYE** | ESP32-S3 | ✅ Suportado |
| ESP32-S3-Korvo-2 | ESP32-S3 | ✅ Suportado |

## 📋 Pré-requisitos

### Software
- **ESP-IDF v5.4 ou v5.5** - [Guia de Instalação](https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/get-started/)
- **Git** - Para clonar repositório
- **Python 3.8+** - Incluído no ESP-IDF

### Hardware
- Placa ESP32-S3-EYE ou equivalente
- Cabo USB-C para programação
- Rede WiFi 2.4GHz

## 🚀 Início Rápido

### 1. Clonar o Repositório

```bash
git clone --recursive https://github.com/seu-usuario/ContagemPessoa.git
cd ContagemPessoa
```

> **Nota**: O flag `--recursive` é essencial para clonar o submódulo `esp-who`.

### 2. Configurar o Projeto

#### Opção A: Script Automatizado (Recomendado)

1. Abra o **ESP-IDF PowerShell** (do menu Iniciar)
2. Navegue até o diretório do projeto
3. Execute o script de setup:

```powershell
.\setup_and_build.ps1
```

O script irá:
- Verificar ESP-IDF
- Configurar variáveis de ambiente
- Configurar target ESP32-S3
- Configurar BSP e modelo de detecção
- Oferecer opção de compilar

#### Opção B: Manual

```powershell
# 1. Abrir ESP-IDF PowerShell

# 2. Configurar variável de ambiente
$Env:IDF_EXTRA_ACTIONS_PATH="D:/caminho/para/ContagemPessoa/esp-who/tools/"

# 3. Configurar target
idf.py -DSDKCONFIG_DEFAULTS="sdkconfig.contagem;esp-who/examples/object_detect/sdkconfig.bsp.esp32_s3_eye_noglib" -DDETECT_MODEL=pedestrian_detect set-target esp32s3
```

### 3. Configurar WiFi e Servidor

```bash
idf.py menuconfig
```

Navegue até **"Contagem de Pessoas Configuration"** e configure:

- **WiFi SSID** e **Password**
- **REST API URL** (ex: `http://192.168.1.100:8080/api/detections`)
- **AWS S3 Bucket Name** e **Region**
- **Intervalo de Upload** (segundos)
- **Threshold de Confiança** (%)

### 4. Compilar

```bash
idf.py build
```

### 5. Gravar no ESP32-S3

```bash
# Substitua COM3 pela porta correta
idf.py -p COM3 flash monitor
```

Para sair do monitor: `Ctrl+]`

## 📝 Formato de Dados

### Payload JSON Enviado ao REST API

```json
{
  "device_id": "AA:BB:CC:DD:EE:FF",
  "timestamp": 1703267200,
  "people_count": 3,
  "photo_url": "https://bucket.s3.amazonaws.com/AABBCCDDEEFF_1703267200.jpg"
}
```

### Estrutura de Nomenclatura de Fotos

```
<MAC_SEM_DOIS_PONTOS>_<TIMESTAMP>.jpg
Exemplo: AABBCCDDEEFF_1703267200.jpg
```

## 🔧 Configurações Avançadas

### Ajustar Sensibilidade de Detecção

```bash
idf.py menuconfig
→ Contagem de Pessoas Configuration
  → Detection Configuration
    → Detection confidence threshold (%)  # Aumente para menos falsos positivos
    → Minimum consecutive frames to trigger  # Aumente para mais estabilidade
```

### Ajustar Qualidade JPEG

```bash
idf.py menuconfig
→ Contagem de Pessoas Configuration
  → JPEG Configuration
    → JPEG Quality (1-100)  # 80 é recomendado (balanço qualidade/tamanho)
```

### Alterar Intervalo de Upload

```bash
idf.py menuconfig
→ Contagem de Pessoas Configuration
  → Detection Configuration
    → Minimum upload interval (seconds)  # Padrão: 300 (5 minutos)
```

## 📊 Status do Desenvolvimento

| Fase | Descrição | Status | Duração Estimada |
|------|-----------|--------|------------------|
| **Fase 1** | Setup e Preparação | ✅ **Concluída** | 1-2 dias |
| **Fase 2** | WiFi e REST API | 🚧 Pendente | 2-3 dias |
| **Fase 3** | JPEG Encoder | 🚧 Pendente | 2 dias |
| **Fase 4** | Upload S3 | 🚧 Pendente | 3-4 dias |
| **Fase 5** | Lógica de Detecção | 🚧 Pendente | 2 dias |
| **Fase 6** | Configuração | 🚧 Pendente | 1 dia |
| **Fase 7** | Testes | 🚧 Pendente | 2-3 dias |

### ✅ Fase 1 Completada - O que foi feito:

- ✅ Estrutura base do projeto criada
- ✅ Pipeline de captura de câmera configurado
- ✅ Modelo de detecção de pedestres integrado
- ✅ Stubs de todos os módulos criados
- ✅ Sistema de configuração via menuconfig
- ✅ Script de setup automatizado
- ✅ Arquitetura modular implementada

### 🔜 Próxima Fase: WiFi e REST API

A Fase 2 implementará:
- Conexão WiFi automática
- Cliente HTTP para REST API
- Envio de JSON com metadados
- Retry logic para falhas de rede

## 📁 Estrutura do Projeto

```
ContagemPessoa/
├── main/
│   ├── app_main.cpp              # Entry point principal
│   ├── frame_cap_pipeline.cpp    # Pipeline de captura de câmera
│   ├── people_counter.cpp        # Lógica de contagem e coordenação
│   ├── wifi_manager.cpp          # Gerenciamento WiFi (Fase 2)
│   ├── rest_client.cpp           # Cliente REST API (Fase 2)
│   ├── s3_uploader.cpp           # Upload AWS S3 (Fase 4)
│   ├── jpeg_encoder.cpp          # Encoder JPEG (Fase 3)
│   ├── config.h                  # Configurações do sistema
│   ├── Kconfig.projbuild         # Menu de configuração
│   └── CMakeLists.txt
├── esp-who/                      # Submódulo com componentes de visão
├── .github/
│   └── copilot-instructions.md   # Instruções para IA
├── setup_and_build.ps1           # Script de setup automatizado
├── sdkconfig.contagem            # Configurações padrão
└── README.md
```

## 🐛 Solução de Problemas

### Erro: "BSP not found"

```bash
# Certifique-se de configurar a variável de ambiente:
$Env:IDF_EXTRA_ACTIONS_PATH="caminho/completo/para/esp-who/tools/"
```

### Erro: "idf.py not found"

Abra o **ESP-IDF PowerShell** ao invés do PowerShell comum.

### Erro de compilação com C++

Verifique se `CONFIG_COMPILER_CXX_EXCEPTIONS=y` está habilitado em `sdkconfig`.

### Câmera não inicializa

1. Verifique se está usando placa ESP32-S3-EYE
2. Confirme que o BSP correto está configurado
3. Verifique conexões físicas da câmera

## 📚 Documentação Adicional

- **ESP-WHO**: [esp-who/README.md](esp-who/README.md)
- **ESP-IDF**: [Documentação Oficial](https://docs.espressif.com/projects/esp-idf/)
- **ESP-DL**: [Repositório GitHub](https://github.com/espressif/esp-dl)
- **Pedestrian Detection**: [Componente](https://components.espressif.com/components/espressif/pedestrian_detect)

## 🤝 Contribuindo

Contribuições são bem-vindas! Por favor:

1. Fork o projeto
2. Crie uma branch para sua feature (`git checkout -b feature/NovaFuncionalidade`)
3. Commit suas mudanças (`git commit -m 'Adiciona nova funcionalidade'`)
4. Push para a branch (`git push origin feature/NovaFuncionalidade`)
5. Abra um Pull Request

## 📄 Licença

Este projeto está sob a licença especificada em [LICENSE](LICENSE).

## 👥 Autores

- **Equipe ContagemPessoa** - Desenvolvimento inicial

## 🙏 Agradecimentos

- Espressif Systems - Por ESP-IDF e esp-who
- Comunidade ESP32 - Por suporte e documentação

