# Alimentação portátil da 42S

O projeto usa uma LiPo protegida e um módulo que reúne carregador, gerenciamento da alimentação durante a carga e conversor para a entrada USB da placa ESP32. O teclado e o TFT mantêm a [pinagem original](../README.md). Para ver o desenho das ligações, consulte as páginas 4 e 5 do [guia de bancada](Guia-NV3007.pdf).

## Lista de materiais

| Qtd. | Componente | Especificação |
|---|---|---|
| 1 | [Adafruit 328](https://www.adafruit.com/product/328) | LiPo protegida LP785060, 1S, 3,7 V nominais, 2500 mAh, 4,2 V ao final da carga, JST-PH de 2 vias |
| 1 | [Adafruit PowerBoost 1000C, ref. 2465](https://www.adafruit.com/product/2465) | MCP73871 com compartilhamento de carga e TPS61090. Carga de até 1 A e saída USB de 5 a 5,2 V |
| 1 | Chave liga/desliga SPST de retenção | Fecha EN do PowerBoost com GND para desligar o conversor |
| 1 | Fonte USB regulada de 5 V e 2 A | Com cabo micro-USB para a entrada do carregador |
| 1 | Cabo curto USB-A para a porta da placa | Alimenta a placa de desenvolvimento pela saída do conversor |
| Opcional | [SN74LVC1G17DBVR](https://www.ti.com/lit/ds/symlink/sn74lvc1g17.pdf) e capacitor cerâmico de 100 nF | Para mostrar BAT no visor. Use uma placa adaptadora SOT-23-5 com os cinco terminais acessíveis |

A carga máxima de 1 A equivale a 0,4 C para a célula escolhida. Fica dentro do limite de 1,2 A indicado na página do produto. A [ficha da LP785060](https://cdn-shop.adafruit.com/product-files/328/LP785060+2500mAh+3.7V+20190510.pdf) especifica descarga contínua máxima de 1,5 A. Se trocar a bateria, confira a ficha da unidade recebida, a proteção contra sobrecarga, descarga excessiva e curto, a polaridade e os limites de corrente. Use somente uma célula LiPo de 4,2 V em carga plena. Não use LiFePO₄, conjuntos 2S ou células pequenas que não suportem a carga de 1 A.

## Ligações de potência

```text
Fonte USB 5 V / 2 A ─── micro-USB IN ─┐
                                      │ PowerBoost 1000C
LiPo protegida 1S ───── JST-PH BAT ───┤
                                      ├─ USB-A OUT ── cabo ── USB do ESP32
Chave SPST ──────────── EN e GND ─────┘                         │
                                                        regulador 3V3
                                                                │
                                                          ESP32 e TFT
```

1. Desconecte as fontes e a bateria. Se necessário, solde o conector USB-A fêmea fornecido na saída do PowerBoost. Confira a montagem e verifique se há curtos.
2. Ligue a chave entre **EN do PowerBoost** e GND do próprio módulo. Deixe a chave fechada durante a montagem. O EN da placa ESP32 fica livre. Não leve EN ao GPIO.
3. Confirme a polaridade do JST com um multímetro, tomando cuidado para não fechar curto entre os contatos. O positivo deve coincidir com BAT e o negativo com GND. Conectores de outras marcas podem vir invertidos. Conecte a bateria apenas depois de conferir.
4. Abra a chave e confira a saída USB de 5 a 5,2 V antes de conectar a placa. Feche a chave e ligue a saída USB-A à porta USB de uma **placa de desenvolvimento** que aceite essa tensão. Abra a chave para ligar. Use o regulador de 3,3 V da placa para o TFT, respeitando a corrente disponível e as instruções sobre BL no README.
5. Para carregar, mantenha a bateria conectada e ligue a fonte à entrada micro-USB do PowerBoost. A calculadora pode funcionar durante a carga. O módulo divide a corrente disponível entre a carga e o circuito. A carga também funciona com EN aterrado.

**Nunca aplique BAT, VS ou a saída de 5 V em 3V3 ou nos GPIOs.** O ESP32-S avulso precisa de uma placa de suporte com regulador apropriado. Não faça alimentação paralela pelo pino VIN ou 5V.

**Para programar pelo computador**, salve com SHIFT e EXIT, espere a tela apagar e feche a chave. Desconecte o cabo de saída do PowerBoost da placa e o chicote opcional de sinalização completo. Só então ligue o USB de dados do computador ao ESP32. A entrada micro-USB do PowerBoost serve para alimentação e carga. Retire o cabo do computador antes de voltar ao modo portátil.

## Operação e segurança

- **Azul** indica saída ativa. **Amarelo** indica carga em curso. **Verde** indica carga concluída. **Vermelho** indica tensão baixa, em torno de 3,2 V. Deixe os LEDs visíveis pelo gabinete.
- Ao ver o vermelho ou BAT, salve e recarregue. SHIFT e EXIT salvam e suspendem o ESP32. Aguarde a tela apagar antes de fechar a chave. Em caso de ERR FS, mantenha a alimentação e anote os dados. A suspensão mantém o conversor ligado. A chave desliga a saída, mas a bateria continua conectada ao carregador.
- Prenda o conjunto sem comprimir, dobrar ou perfurar a bolsa da célula. Isole soldas, proteja os cabos contra tração e mantenha a bateria longe de arestas e do calor dos reguladores. Reserve espaço para ventilação. Para guardar por períodos longos, desligue tudo e desconecte a bateria pelo corpo do conector.
- A célula de dois fios não informa sua temperatura ao carregador. Carregue entre **0 e 45 °C**, sob supervisão e sobre superfície não inflamável. Interrompa o uso em caso de aquecimento anormal, dano, odor ou inchaço. Não provoque descarga profunda para testar o alarme.

## Aviso opcional no visor

![Simulação de BAT com o menu BASE](bateria.png)

O LED vermelho funciona sem fiação adicional. Para usar apenas os LEDs, deixe GPIO 5 livre. A entrada tem pull-up interno. Para ativar o aviso no visor, **nunca ligue LBO diretamente ao ESP32**. O nível alto de LBO pode ultrapassar 3,3 V. Use o buffer não inversor SN74LVC1G17 alimentado pela placa em 3,3 V, com entrada tolerante a 5,5 V e recurso Ioff. Confira a marca de pino 1 e o encapsulamento DBV na ficha da TI.

| Pino do SN74LVC1G17DBVR | Ligação |
|---|---|
| 1 · NC | Deixe livre |
| 2 · A | LBO do PowerBoost |
| 3 · GND | GND comum do PowerBoost e da placa ESP32 |
| 4 · Y | GPIO 5 da placa ESP32 |
| 5 · VCC | 3V3 da placa ESP32 |

Instale o capacitor de 100 nF entre 5 e 3, junto ao componente. Monte sem alimentação. GPIO 5 é um pino de configuração de partida do ESP32 clássico. Confira o esquema da sua placa e valide o boot com o circuito instalado. Se houver conflito, remova o circuito opcional e use o LED vermelho.

O sinal LBO indica queda da tensão que alimenta o conversor. A conexão da fonte pode retirar o alerta mesmo com a bateria descarregada. O firmware mostra **BAT** e ativa a **flag 49** do Free42 após 0,5 s em nível baixo. Após 3 s em nível alto, limpa o aviso. Ao detectar a queda com alterações pendentes, tenta salvar uma vez assim que a calculadora estiver ociosa. O salvamento normal após 30 s continua ativo. Um corte brusco pode ocorrer antes da gravação. A proteção elétrica depende do circuito da bateria.

### Teste sem descarregar a célula

1. Desconecte a alimentação portátil e todo o circuito opcional, inclusive a saída Y. Alimente apenas pelo USB do computador. Inicie com GPIO 5 livre e confira que a placa não usa esse pino para outra função.
2. Após o boot, faça um cálculo e ligue GPIO 5 a GND por **1 kΩ** durante um segundo. Confira BAT no visor e envie `p` na serial a 115200 baud. O asterisco deve sumir após a gravação bem-sucedida em repouso.
3. Remova o resistor e aguarde 3 s. BAT deve desaparecer. O comando `p` não distingue nível normal de sensor ausente. Nunca force a saída do buffer a GND.

## Validação elétrica pendente

A bateria armazena nominalmente 9,25 Wh. Meça o consumo com brilho máximo, durante a partida, em cálculo e em suspensão. Por exemplo, 0,5 A na saída de 5,2 V representa 2,6 W. Com 3,2 V na célula e eficiência hipotética de 85%, a corrente estimada na bateria seria 0,96 A. Essa conta exemplifica o dimensionamento. Confirme a corrente real e os picos, a temperatura, a estabilidade ao conectar e retirar o carregador e a duração por carga antes de fechar o gabinete.

Consulte o [guia do PowerBoost 1000C](https://learn.adafruit.com/adafruit-powerboost-1000c-load-share-usb-charge-boost/overview), a [pinagem e os alertas elétricos](https://learn.adafruit.com/adafruit-powerboost-1000c-load-share-usb-charge-boost/pinouts) e o [esquema do fabricante](https://github.com/adafruit/Adafruit-PowerBoost-1000C).
