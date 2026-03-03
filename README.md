# ulp-riscv-bme280

Projeto para ESP32-S3 que realiza leitura de temperatura, pressão e umidade com sensor BME280 usando a ULP RISC-V.
A CPU principal entra em Deep Sleep e é acordada pela ULP apenas quando algum limite configurado é excedido.

## Descrição
1. A CPU principal inicializa o sistema e configura I2C/ULP na primeira execução.
2. Os dados de calibração do BME280 são lidos e compartilhados com a ULP RISC-V.
3. A ULP é configurada com período de wakeup por timer e passa a executar de forma autônoma.
4. A CPU principal entra em Deep Sleep para reduzir consumo de energia.
5. A cada ciclo, a ULP configura o BME280, aguarda o tempo de conversão e lê pressão, temperatura e umidade.
6. A ULP aplica compensação dos dados brutos e compara os resultados com os thresholds definidos.
7. Se algum limite for excedido, a ULP acorda a CPU principal.
8. A CPU principal registra os dados no log e retorna ao Deep Sleep, mantendo o ciclo de monitoramento.

## Hardware
- **MCU**: ESP32-S3
- **Sensor**: BME280

## I2C
- Endereço do BME280: `0x76`
- SDA: GPIO `1`
- SCL: GPIO `2`

## Pré-requisitos
- **ESP-IDF** : v5.5.1
- Python: 3.8 ou superior (incluído na instalação do ESP-IDF)

## Estrutura do projeto
- `main/main.c`: fluxo principal, inicialização ULP, deep sleep e logs
- `main/shared.h`: definições compartilhadas (registradores, structs, limites)
- `main/ulp/read_bme280.c`: lógica de leitura do BME280 na ULP RISC-V
- `main/ulp/bme280_comp.c`: compensação de temperatura/pressão/umidade

## Troubleshooting
- CPU acorda imediatamente após voltar ao Deep Sleep:
  - Evite usar `ulp_riscv_timer_stop()` e `ulp_riscv_halt()` no fluxo normal da CPU principal.
  - Deixe a ULP controlar o ciclo de wakeup por timer.

- CPU acorda sempre a cada ciclo:
  - Verifique os thresholds em `setup_thresholds()`.
  - Se os limites estiverem baixos, qualquer leitura acima deles disparará wakeup sempre.

- BME280 não responde no I2C:
  - Confirme alimentação e GND do sensor.
  - Verifique endereço (`0x76` ou `0x77`, dependendo do módulo).
  - Revise pinos SDA/SCL e pull-ups.

- Falha ao gravar firmware:
  - Confirme porta serial correta (`COMx`).
  - Feche outros programas que possam estar usando a porta.