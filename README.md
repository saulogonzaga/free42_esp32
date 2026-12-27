# 42S para ESP32-S e TFT NV3007 de 2,79″

Versão para o módulo SPI de oito pinos, 142 × 428 pixels, descrito no anúncio GoldenMorning. O projeto usa o núcleo decimal [Free42 3.5.7](https://thomasokken.com/free42/), com pilha RPN de quatro níveis, menus, registradores, matrizes, números complexos e programação. Funciona sem rede e sem ROM da HP. Este projeto é independente.

**Comece pelo [guia de montagem e testes](docs/Guia-NV3007.pdf)**. Esta versão tem fiação própria. Retire o LCD I²C e mude as colunas C2 a C5 se montou a versão anterior.

**Versão portátil** · [Lista de peças e ligações da LiPo e do carregador](docs/Alimentacao.md). A LiPo protegida de 3,7 V e 2500 mAh e o PowerBoost 1000C permitem usar a calculadora durante a carga. O LED vermelho indica tensão baixa. Para mostrar BAT no visor, instale o circuito opcional de adaptação de nível. Nunca ligue LBO diretamente ao GPIO 5. A alimentação portátil ainda precisa de validação física.

| Pilha RPN | SHIFT e 4 • BASE |
|---|---|
| ![Pilha](docs/pilha.png) | ![Menu BASE](docs/base.png) |

Prévias obtidas do fluxo SPI simulado. O firmware foi compilado para ESP32 e testado em computador. A sequência de inicialização corresponde ao painel NV3007 de 2,79″, mas a revisão do módulo do vendedor, o circuito BL, o consumo, o despertar e a imagem real ainda precisam de validação em bancada.

## 1. Antes de ligar

Use uma placa de desenvolvimento **ESP32 clássica com 4 MB de flash**, sem PSRAM nos pinos 16 e 17. Confira se os GPIOs abaixo estão acessíveis, incluindo VP e VN. O binário não atende ESP32-S2, S3 ou C3. Para um módulo ESP32-S avulso, use uma placa de suporte com regulador de 3,3 V, circuito de boot e USB–serial de 3,3 V. Desligue a alimentação antes de alterar fios.

Use fios curtos e terra comum. A ficha do anúncio permite alimentação entre 3 e 5 V. Use 3,3 V regulados e confirme com o vendedor que os sinais são de 3,3 V. Verifique a capacidade do regulador para alimentar a tela e a iluminação junto com o ESP32. Não aplique 5 V nos GPIOs.

| Pino TFT | Conexão | Uso |
|---|---|---|
| 1 GND | GND | Referência comum |
| 2 VDD | 3V3 | Alimentação do módulo |
| 3 SCL | GPIO 22 | SCK, clock SPI |
| 4 SDA | GPIO 21 | MOSI, dados SPI |
| 5 RES | GPIO 26 | Reset |
| 6 DC | GPIO 27 | Comando ou dados |
| 7 CS | GPIO 32 | Seleção |
| 8 BL | Ver abaixo | Luz de fundo |

**Antes de ligar BL**, confirme com o vendedor se o pino é uma entrada de controle lógica de 3,3 V, ativa em nível alto, ou se alimenta diretamente os LEDs. Se for uma entrada lógica compatível, conecte o GPIO 33 por um resistor em série de 1 kΩ. Se conduzir a corrente dos LEDs, use um driver de iluminação dimensionado para o módulo, com entrada de controle ativa em nível alto comandada pelo GPIO 33. Não alimente os LEDs por um GPIO. Não ligue BL ao ESP32 enquanto a função elétrica estiver incerta.

## 2. Teclado com 37 switches

**Instale quatro resistores de 10 kΩ**. Ligue cada um dos GPIOs 34, 35, 36 (VP) e 39 (VN) separadamente a 3V3 por um resistor. Esses pinos de entrada não têm pull-ups internos. Mesmo para o teste serial sem switches, instale os quatro para evitar entradas flutuantes.

| Linha / GPIO | C1 · 25 | C2 · 34 | C3 · 35 | C4 · 36 | C5 · 39 | C6 · 4 |
|---|---|---|---|---|---|---|
| L1 · 13 | Σ+ | 1/x | √x | LOG | LN | XEQ |
| L2 · 14 | STO | RCL | R↓ | SIN | COS | TAN |
| L3 · 16 | ENTER | x↔y | +/− | E | ← | livre |
| L4 · 17 | ↑ | 7 | 8 | 9 | ÷ | livre |
| L5 · 18 | ↓ | 4 | 5 | 6 | × | livre |
| L6 · 19 | SHIFT | 1 | 2 | 3 | − | livre |
| L7 · 23 | EXIT | 0 | , | R/S | + | livre |

Cada switch momentâneo normalmente aberto fecha um contato entre linha e coluna. ENTER fica entre GPIO 16 e 25. EXIT, usado também para acordar a placa, fica entre 23 e 25. Para instalar o primeiro protótipo, monte EXIT antes de contar com a suspensão. Use uma tecla por vez e solte SHIFT antes da próxima. A filtragem de contato é de 18 ms.

A área visível anunciada é de 64,14 × 21,28 mm. Cada legenda ocupa 63 pixels com 3 pixels de separação. O passo entre centros é de aproximadamente 9,9 mm. Para alinhar as seis teclas, centralize essa fileira sob a área ativa e confira o tamanho dos switches antes de furar o gabinete. O PDF representa a fiação e não é um molde em escala.

## 3. Instalação

Desconecte o cabo de saída do PowerBoost e o circuito opcional de alerta antes de ligar o USB do computador. Faça backup do conteúdo da placa antes de gravar. Use apenas um dos métodos abaixo.

### PlatformIO

Extraia o ZIP. No VS Code com PlatformIO IDE, abra a pasta com `platformio.ini`. Conecte a placa com cabo USB de dados e use **Upload**. Se a conexão travar em “Connecting…”, segure BOOT até começar a gravação. O terminal do PlatformIO aceita os comandos abaixo.

```sh
pio run
pio run -t upload
pio device monitor -b 115200
```

### Imagem combinada

O arquivo [42S-NV3007-4MB.bin](firmware/42S-NV3007-4MB.bin) inclui bootloader, tabela de partições, boot_app0 e aplicativo. **Grave a partir do endereço 0x0** apenas em uma placa dedicada. A imagem combinada substitui também a área NVS. Não use em placa com secure boot ou criptografia de flash ativos. Feche o monitor serial durante a gravação.

Exemplo com esptool 4 na pasta do projeto. Substitua COM5 pela porta da placa. Confira o chip e a capacidade no resultado de `flash_id` antes de prosseguir para o último comando.

```sh
python -m pip install "esptool>=4.7,<5"
python -m esptool --chip esp32 --port COM5 flash_id
python -m esptool --chip esp32 --port COM5 write_flash 0x0 firmware/42S-NV3007-4MB.bin
```

O arquivo `firmware/SHA256SUMS` contém o resumo da imagem. A partição de dados é a mesma da versão anterior com LCD 20×4, com o mesmo formato de estado. Não execute Erase Flash ou Upload Filesystem Image ao atualizar se quiser preservar os dados.

## 4. Teste de bancada a 115200 baud

No primeiro uso em flash vazia, um aviso inicial de montagem do LittleFS e “Memory Clear” são esperados. O SPI é de escrita, sem MISO. O programa não detecta se o painel está conectado. No monitor serial, envie os comandos em minúsculas e finalize com LF.

| Comando | Efeito |
|---|---|
| `t` | Alterna teste de tela e calculadora. Espere moldura branca, quadrado branco superior esquerdo e faixas vermelha, verde e azul, nessa ordem. |
| `r` | Gira 180° dentro do modo paisagem. |
| `o` | Alterna a margem nativa entre 12 e 14 se a borda estiver deslocada. |
| `b` | Troca vermelho e azul pelo bit BGR. |
| `i` | Alterna a inversão de cores do controlador. |
| `g` | Imprime o mapa original de pixels em caracteres. |
| `?` | Mostra o resumo textual 20×4 legado, heap e margem de pilha. |
| `p` | Consulta o aviso BAT. Sem o circuito opcional, informa ausência de alerta ou de sensor. |
| `s` | Salva quando a calculadora está em repouso. |
| `30 13 31 37` | 2 ENTER 3 +, resultado 5,0000. |
| `19 29 35 31 20 29 34 13 34 37 28 24` | A partir do estado inicial, calcula 71,3810 + 0 e abre BASE. |
| `2` e depois `3` | No menu BASE, seleciona hexadecimal e volta ao decimal pelas teclas 1/x e √x. |
| `33` | EXIT, sai do menu. |

Os ajustes de imagem são temporários. Para mantê-los, copie os parâmetros indicados na serial para [src/config.h](src/config.h), recompile e grave por PlatformIO. Para instabilidade de comunicação, reduza `spiHz` de 20000000 para 10000000 e use fios mais curtos. Se a serial responder mas o painel continuar apagado, revise BL, RES, DC, CS, alimentação e o modelo do controlador com o módulo desligado. A inicialização é específica da versão de 2,79″.

## 5. Uso diário

- As seis teclas superiores selecionam diretamente as legendas da esquerda para a direita. SHIFT e + abrem CATALOG. SHIFT e 4 abrem BASE. SHIFT e R/S alternam PRGM.
- Para testar a memória, digite `5 STO 0 1`, aguarde a gravação, reinicie e use `RCL 0 1`.
- O asterisco no canto superior direito indica alterações pendentes. Após 30 segundos em repouso, o firmware grava a pilha, os registradores, os programas e os menus no LittleFS. A partição começa em 0x310000 e tem tamanho 0xE0000. A montagem só formata automaticamente uma partição totalmente apagada.
- SHIFT e EXIT salvam e suspendem. Espere o visor apagar antes de cortar a alimentação. EXIT acorda a placa. Há suspensão automática após dez minutos de inatividade, exceto com ON ativo. ERR FS indica erro de armazenamento. Nesse caso, mantenha a placa alimentada e anote os dados importantes. O firmware cancela a suspensão se falhar ao salvar as mudanças pendentes.
- O aviso sonoro é visual. A impressão textual sai pela serial. O alerta BAT ativa a flag 49 e antecipa o salvamento se houver alterações pendentes. O firmware não mede porcentagem de carga nem sincroniza data e hora. O núcleo usa decNumber, pilha clássica de quatro níveis e a opção NO_BASE_FLOAT. Existem diferenças de precisão e comandos em relação à HP original.

## 6. Implementação, testes e licenças

O [renderizador](src/landscape.cpp) desenha o bitmap de 131 × 16 do Free42 em 393 × 96 pixels com fator 3 na horizontal e 6 na vertical. A faixa superior é reservada para indicadores. O [driver](src/nv3007.cpp) usa SPI modo 0 do ESP-IDF com RGB565 e blocos de até quatro linhas. O buffer de transferência ocupa 3.424 bytes. Somente as linhas alteradas seguem para a tela em uso normal.

Em Linux com GNU Make e GCC/G++, rode `make -j3 test`. O teste [panel.cpp](test/panel.cpp) captura comandos e dados SPI no computador, reconstrói a imagem e confere os pixels, janelas, legendas, cor, rotação e suspensão. Gera `build/pilha.ppm`, `build/base.ppm` e [a prévia do aviso BAT](docs/bateria.png) em `build/bateria.ppm`. O teste nativo também cobre os tempos do alerta, a flag 49 e o salvamento antecipado. Não simula o comportamento elétrico ou analógico do módulo.

A tabela de registradores foi adaptada do [exemplo NV3007 de 2,79″ de Jamaskii](https://github.com/jamaskii/nv3007-2.79tft/tree/594a6adc5142bcd8106f2c2744481fbde712e0f6), sob licença MIT. A margem da memória do controlador tem ajuste porque o painel de 142 colunas ocupa uma região de 168. Consulte também a [referência de orientação](https://github.com/Aleblazer/zmk-nv3007-display/tree/c39d28ec946a8644d4c57f2cf32860c7da3abcbb).

Distribuição sob GPLv3. Veja [LICENSE](LICENSE), [créditos](src/free42/CREDITS) e [avisos de terceiros](THIRD_PARTY.txt).
