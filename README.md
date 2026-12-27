<div align="center">
  <img src="assets/logo.png" alt="AirControl Logo" width="180" />
  <h1>AirControl</h1>
  <p><strong>Transforme seu ar-condicionado comum em inteligente usando um ESP32-C3 SuperMini.</strong></p>
  <p>Controle pela <strong>Alexa</strong>, pelo <strong>celular</strong> (mesmo fora de casa) ou pelo <strong>navegador no Wi-Fi</strong> — sem abrir o aparelho e sem deixar nenhum computador ligado.</p>

  <p>
    <img src="https://img.shields.io/badge/Placa-ESP32--C3%20SuperMini-38BDF8?style=flat-square" alt="ESP32-C3 SuperMini" />
    <img src="https://img.shields.io/badge/Ar--Condicionado-Vix%20AS--09UW2RLDDK00%20(Hisense)-06B6D4?style=flat-square" alt="Vix AS-09UW2RLDDK00" />
    <img src="https://img.shields.io/badge/Alexa-SinricPro-22C55E?style=flat-square" alt="Alexa SinricPro" />
    <img src="https://img.shields.io/badge/Framework-PlatformIO-FB923C?style=flat-square" alt="PlatformIO" />
  </p>
</div>

---

## O que é este projeto?

O **AirControl** faz um **ESP32-C3 SuperMini** funcionar como um controle remoto inteligente conectado ao Wi-Fi. Ele envia sinais infravermelhos (iguais aos do controle remoto original) para o ar-condicionado **Vix Inverter 9.000 BTUs Quente/Frio (`AS-09UW2RLDDK00`)**, baseado na plataforma **Hisense**.

### Por que fazer assim?
* **Não precisa abrir o ar-condicionado** — sua garantia continua intacta.
* **Funciona 100% sozinho** — o computador só é usado uma vez para gravar o código. Depois basta ligar o ESP32 em um carregador de celular comum na tomada.
* **Controle por voz na Alexa** — *"Alexa, ligar o ar condicionado"*, *"Alexa, colocar o ar condicionado em 22 graus"*, *"Alexa, mudar para modo quente"*.
* **Controle pelo celular** — tanto fora de casa (via app **Alexa** ou **SinricPro**) quanto dentro de casa pelo **Painel Web local** (`http://aircontrol.local`).
* **Fácil de calibrar** — dá para testar outros protocolos (`KELON168`, `KELON`, `COOLIX`, `MIDEA`, `GREE`, `TCL112AC`) direto pela tela do celular, sem precisar mexer no código.

---

## O que você vai precisar

### Lista de peças (tudo baratinho, menos de R$ 15 além do ESP32)

| Peça | Qtd. | Para que serve |
| :--- | :---: | :--- |
| **ESP32-C3 SuperMini** | 1 | Cérebro do projeto (conecta no Wi-Fi e dispara os comandos) |
| **LED Emissor IR 940 nm (5 mm)** | 1 | "Lâmpada" invisível que manda o sinal pro ar (ex: `TSAL6400`) |
| **Transistor NPN (`2N2222`, `BC337` ou `BC547`)** | 1 | Amplifica a força do LED IR para alcançar vários metros |
| **Resistor `1 kΩ` (1/4 W)** | 1 | Protege o pino do ESP32 ligado no transistor |
| **Resistor `33 Ω` ou `47 Ω` (1/4 W)** | 1 | Protege o LED IR contra excesso de corrente |
| **Carregador USB-C 5V** | 1 | Qualquer carregador antigo de celular para manter ligado na tomada |

> **Prefere algo ainda mais simples de montar?**
> Você pode comprar um **Módulo Emissor IR 940 nm de 3 pinos com transistor já soldado na placa** (evite os módulos sem transistor, pois têm alcance muito curto).
>
> **Opcional:** Se quiser descobrir o código exato de qualquer controle remoto, pode usar um **Receptor IR 38 kHz (`VS1838B` ou `TSOP1838`)** ligado no `GPIO5`.

---

## Como ligar os fios

### Montagem com LED + Transistor (recomendada — melhor alcance)

```text
  ESP32-C3 SuperMini                    Circuito Emissor IR
  ==================                    ===================

     5V  o-------------------------------+
                                         |
                                    [ R2: 33Ω a 47Ω ]
                                         |
                                    ( + Perna maior )
                                     LED IR 940 nm
                                    ( - Perna menor / lado reto )
                                         |
                                         +--- Coletor (C)
                                         |
   GPIO4 o----[ R1: 1kΩ ]---- Base (B) [ Transistor NPN ]
                                         |
                                         +--- Emissor (E)
                                         |
    GND  o-------------------------------+
```

**Dica rápida para não errar os lados:**
* **LED IR:** a perna **mais comprida** é o positivo (`+`) e a **mais curta** (lado achatado) é o negativo (`-`).
* **Transistor (olhando de frente para o lado achatado):**
  * `2N2222A`: Esquerda = `E` | Meio = `B` | Direita = `C`
  * `BC337` / `BC547`: Esquerda = `C` | Meio = `B` | Direita = `E`

### Se estiver usando Módulo Emissor IR pronto (3 pinos)

| Pino do Módulo | Onde ligar no ESP32-C3 |
| :--- | :--- |
| `VCC` | `5V` |
| `GND` | `GND` |
| `DAT` / `SIG` / `S` | `GPIO4` |

### Se quiser ligar o Receptor IR opcional (`VS1838B` / `TSOP1838`)

| Pino do Receptor | Onde ligar no ESP32-C3 |
| :--- | :--- |
| `OUT` | `GPIO5` |
| `GND` | `GND` |
| `VCC` | `3V3` |

---

## Passo a passo para colocar para funcionar

### 1. Criar o dispositivo no SinricPro (grátis) e ligar na Alexa
1. Crie uma conta gratuita em [portal.sinric.pro](https://portal.sinric.pro).
2. Vá em **Devices → Add Device**:
   * **Nome:** `Ar Condicionado` *(é o nome que você vai falar para a Alexa)*
   * **Tipo:** **AC Unit** (ou **Window AC**)
   * Salve e anote o **Device ID**.
3. Vá em **Credentials** e anote a **App Key** e o **App Secret**.
4. No app da **Alexa** no celular: vá em **Mais → Skills e Jogos**, procure por **Sinric Pro**, ative e entre com a sua conta. O dispositivo vai aparecer automaticamente.

### 2. Configurar seu Wi-Fi e suas chaves
Na pasta do projeto, crie seu arquivo de credenciais copiando o modelo:

```bash
cp include/secrets.example.h include/secrets.h
```

Abra o arquivo `include/secrets.h` e preencha:
* Nome e senha do seu **Wi-Fi 2.4 GHz** *(o ESP32-C3 não conecta em redes 5 GHz)*
* `SINRIC_APP_KEY`, `SINRIC_APP_SECRET` e `SINRIC_AC_ID`

*(Quer testar primeiro só pelo navegador no Wi-Fi, sem Alexa? Basta preencher o Wi-Fi e deixar as linhas do SinricPro como estão!)*

### 3. Gravar o código no ESP32-C3 SuperMini
Conecte a plaquinha no PC via cabo USB-C e rode com o [PlatformIO](https://platformio.org/):

```bash
pio run -t upload
pio device monitor
```

> **Não conectou na primeira gravação?** Segure o botão **BOOT** da placa, aperte e solte o botão **RST**, depois solte o **BOOT** e rode `pio run -t upload` novamente.

### 4. Testar no ar-condicionado
1. **Teste da câmera:** Aponte a câmera do celular para o LED IR e clique em **Ligar** no painel. Você verá uma luz lilás/branca piscando na tela do celular — sinal de que a ligação elétrica está certa!
2. **Abra o painel no celular ou PC:** acesse `http://aircontrol.local` (ou o IP mostrado no monitor serial).
3. Aponte o LED IR para a evaporadora do **Vix AS-09UW2RLDDK00** e clique em **Ligar**.
4. O padrão já vem em **`KELON168`** (protocolo mais comum dos modelos Hisense/Vix com gás R-32). Se o ar não apitar de primeira:
   * Abra **"Calibrar Protocolo IR"** na parte de baixo da tela.
   * Escolha o próximo protocolo da lista e clique em **Testar**.
   * Quando o ar apitar, pronto — o protocolo já fica salvo na memória do ESP32!

---

## Modo extra: Ler o controle remoto original (opcional)

Se você conectou um receptor IR (`VS1838B` ou `TSOP1838`) no `GPIO5` e quer descobrir exatamente qual protocolo o seu controle usa, basta gravar o modo *sniffer*:

```bash
pio run -e ir_sniffer -t upload
pio device monitor
```

Aponte o controle remoto original para o receptor e aperte qualquer botão — o nome do protocolo vai aparecer na tela.

---

## Comandos que você pode falar para a Alexa

* *"Alexa, ligar o ar condicionado"*
* *"Alexa, desligar o ar condicionado"*
* *"Alexa, deixe o ar condicionado em 18 graus"*
* *"Alexa, aumente o ar condicionado em 2 graus"*
* *"Alexa, mude o ar condicionado para modo frio / quente / automático"*

---

## Estrutura do projeto

```text
AirControl/
├── assets/logo.png            # Logo do projeto
├── include/
│   ├── config.h               # Pinos, limites de temperatura e ajustes do ESP32-C3
│   ├── secrets.example.h      # Modelo para Wi-Fi e chaves do SinricPro
│   └── web_ui.h               # Painel Web local embutido no ESP32
├── src/
│   ├── main.cpp               # Wi-Fi, Alexa (SinricPro), servidor Web e modo IR Sniffer
│   ├── ac_controller.h/.cpp   # Controle IR + memória persistente (NVS)
└── platformio.ini             # Configuração do PlatformIO
```

---

## Dicas rápidas se algo não funcionar

* **Não conecta no Wi-Fi:** confira se a rede é **2.4 GHz**. Algumas placas ESP32-C3 SuperMini têm antena cerâmica sensível à potência alta — o projeto já vem com `ESP32C3_SUPERMINI_LOW_TX_POWER = true` em `include/config.h` para estabilizar o sinal. Se ficar fraco longe do roteador, teste mudar para `false`.
* **Só funciona muito de perto:** verifique se você usou o **transistor NPN** alimentado em `5V` (ligar o LED direto no pino do ESP32 deixa o sinal fraco).
* **Controle físico vs. Alexa:** o infravermelho é de mão única. Se alguém mudar a temperatura pelo controle remoto de mão, a Alexa não vê na hora — mas no próximo comando de voz o ESP32 envia tudo atualizado e sincroniza de novo.
