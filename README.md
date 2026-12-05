# Lavander

Protótipo acadêmico de um dispositivo semiautomático para produção de detergente líquido, desenvolvido na disciplina de Programação Procedimental da Faculdade de Engenharia Elétrica da Universidade Federal de Uberlândia (UFU), em 2026.

![Vista tridimensional do Lavander, com o visor ao lado da tampa do reservatório](modelo-3d/vista-do-modelo.jpg)

O Arduino Uno R3 apresenta as etapas no LCD e aguarda a confirmação do operador. O programa organiza 43 telas, conta 15 segundos na etapa de mistura e permite pausar a contagem para confirmar ou desistir do cancelamento. A mistura e a avaliação da textura são manuais.

## Código do Arduino

Abra [Lavander.ino](firmware/Lavander/Lavander.ino) na Arduino IDE e selecione a placa **Arduino Uno**. A versão deste repositório usa a biblioteca **LiquidCrystal I2C**, de Frank de Brabander, e um LCD 16 × 2 com adaptador PCF8574T no endereço `0x27`.

| Componente | Ligação no Uno R3 |
| --- | --- |
| LCD I²C | SDA em A4 e SCL em A5, alimentação em 5 V e GND |
| Botão OK | D9 e GND, com `INPUT_PULLUP` |
| Botão de cancelamento | D11 e GND, com `INPUT_PULLUP` |
| LED indicador | D10, com resistor em série |

O botão OK avança para a próxima instrução. O botão de cancelamento abre uma pergunta no visor. Nessa tela, OK confirma o reinício e o botão de cancelamento retoma a operação anterior. Durante o cronômetro, a retomada conserva o tempo restante.

## Material tridimensional

O vídeo mostra a geometria do gabinete, a posição do visor e a abertura do reservatório. As fotos registram as peças físicas e a montagem em bancada.

- [Ver a rotação do modelo 3D em vídeo](modelo-3d/rotacao-do-modelo.mp4)
- [Peças em vista superior](modelo-3d/pecas-vista-superior.jpg)
- [Peças em vista lateral](modelo-3d/pecas-vista-lateral.jpg)
- [Montagem em bancada](modelo-3d/montagem-em-bancada.jpg)

## Equipe

Alida Teixeira Souza Silva, Ana Caroline Pereira da Silva, Ana Júlia Sousa Braga, Estéfane Vitória Dias Ferreira e Ivanete dos Santos Dantas. Orientação do Professor Augusto Fleury.
