# espdoser firmware

Firmware ESP-IDF nativo para o Dosador Automático de Grãos de Café (single doser).
Ver a especificação completa em [specs/001-coffee-bean-doser/](../specs/001-coffee-bean-doser/spec.md).

## Hardware

- Waveshare ESP32-C6-Touch-LCD-1.47 (display IPS 1.47" 172×320, chip **JD9853**; touch capacitivo, chip **AXS5106L**)
- Servo contínuo digital 20kg (sinal PWM, 50Hz, GPIO10)
- Célula de carga + módulo HX711 (clock GPIO6, data GPIO7)

Pinos do display/touch confirmados a partir do demo oficial ESP-IDF da Waveshare
(`ESP32-C6-Touch-LCD-1.47-Demo.zip`, projeto `03_lvgl_example`): SPI (SCLK=1, MOSI=2,
MISO=3), LCD (CS=14, DC=15, RST=22, Backlight=23), I2C/touch (SDA=18, SCL=19,
TP_RST=20, TP_INT=21). Os componentes oficiais (`esp_bsp`, `esp_lcd_jd9853`,
`esp_lcd_touch_axs5106`) foram vendorizados em `components/`.

> **Atenção**: os pinos do HX711 (GPIO6/7) e do servo (GPIO10) foram escolhidos
> por não colidirem com os pinos confirmados do display/touch, mas **ainda
> não foram confirmados contra o esquemático oficial**
> (`ESP32-C6-Touch-LCD-1.47-Schematic.pdf`). Verifique antes de montar o hardware real.

## Pré-requisitos

- ESP-IDF v5.5.0 ou superior (via VS Code + extensão Espressif IDF, ou `export.ps1`/`install.ps1`)

## Compilar e gravar o firmware principal

```powershell
cd firmware
idf.py set-target esp32c6
idf.py build
idf.py -p COMx flash monitor
```

## Compilar e rodar os testes unitários (Unity)

Os testes cobrem a lógica pura (máquina de estados da dosagem, curva de rampa do
servo, estabilização de leitura, validação de limites de configuração, modo
balança e fluxo de configuração) sem exigir servo/célula de carga físicos
conectados:

```powershell
cd firmware/test
idf.py set-target esp32c6
idf.py build
idf.py -p COMx flash monitor
```

## Estrutura

Ver a seção *Project Structure* em [specs/001-coffee-bean-doser/plan.md](../specs/001-coffee-bean-doser/plan.md).

## Validação manual em hardware real

Ver [specs/001-coffee-bean-doser/quickstart.md](../specs/001-coffee-bean-doser/quickstart.md)
para o roteiro completo de validação dos 5 cenários de uso e dos critérios de
sucesso (SC-001 a SC-007). Essa validação depende de hardware físico e não é
automatizada.
