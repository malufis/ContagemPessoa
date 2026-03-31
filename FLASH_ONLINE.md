# Flash ESP32-S3 usando ESPTool Online (Web Flasher)

## Link do Web Flasher
https://espressif.github.io/esptool-js/

## Arquivos necessarios para flash

Voce precisa fazer upload de 3 arquivos .bin nos enderecos corretos:

| Endereco | Arquivo | Caminho Completo |
|----------|---------|------------------|
| **0x0** | bootloader.bin | `build\bootloader\bootloader.bin` |
| **0x8000** | partition-table.bin | `build\partition_table\partition-table.bin` |
| **0x10000** | ContagemPessoa.bin | `build\ContagemPessoa.bin` |

## Passo a passo no Web Flasher

### 1. Acesse o site
Abra no Chrome ou Edge: https://espressif.github.io/esptool-js/

### 2. Configure a conexao
- **Baud Rate**: 115200
- Clique em **"Connect"**
- Selecione **COM6** (USB-SERIAL CH340)

### 3. Adicione os arquivos
Clique em **"Add file"** para cada arquivo:

**Arquivo 1:**
- Offset: `0x0`
- File: Selecione `build\bootloader\bootloader.bin`

**Arquivo 2:**
- Offset: `0x8000`
- File: Selecione `build\partition_table\partition-table.bin`

**Arquivo 3:**
- Offset: `0x10000`
- File: Selecione `build\ContagemPessoa.bin`

### 4. Flash
- Clique em **"Program"**
- Aguarde o processo concluir
- Mensagem de sucesso: "Firmware flashed successfully!"

### 5. Monitorar saida serial
Apos o flash, use o monitor do ESP-IDF:
```
idf.py -p COM6 monitor
```

Ou qualquer terminal serial (PuTTY, Arduino IDE Serial Monitor):
- Porta: COM6
- Baud Rate: 115200

## Se der erro de conexao no Web Flasher

### Metodo Manual (Boot Mode):
1. **SEGURE** o botao **BOOT**
2. **APERTE e SOLTE** o botao **RESET** (mantendo BOOT)
3. **SOLTE** o botao **BOOT**
4. Clique em **"Connect"** no Web Flasher
5. Continue o processo normalmente

## Alternativa: ESP Flash Download Tool

Se o web flasher nao funcionar, use a ferramenta oficial da Espressif:

**Download:**
https://www.espressif.com/en/support/download/other-tools

**Configuracao:**
- ChipType: ESP32-S3
- COM Port: COM6
- Baud: 115200

**Adicione os 3 arquivos com os enderecos:**
- `bootloader.bin` @ 0x0
- `partition-table.bin` @ 0x8000
- `ContagemPessoa.bin` @ 0x10000

Clique em **START** para gravar.

## Verificacao pos-flash

Apos gravar com sucesso, execute:
```
idf.py -p COM6 monitor
```

Voce deve ver:
- Camera inicializando
- WiFi conectando (se configurado)
- Modelo de deteccao carregando
- Logs de deteccao de pessoas

Para sair do monitor: `Ctrl+]`
