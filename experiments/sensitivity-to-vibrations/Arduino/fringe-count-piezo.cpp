// Contador de franjas - Interferometro de Michelson com modulo LDR
// Ligacao: VCC -> 5V | GND -> GND | AO -> A0
// Saida serial (CSV, 115200 baud): t_us,leitura,franjas

#include <Arduino.h>

const uint8_t  PIN_LDR      = A0;
const uint32_t PERIODO_US   = 5000;   // 200 Hz de amostragem
const uint8_t  N_OVERSAMPLE = 4;      // media de leituras
const int      SPAN_MIN     = 40;     // amplitude minima (max-min) para contar
const float    HIST         = 0.25;   // histerese (25% da amplitude)
const float    DECAIMENTO   = 0.002;  // adaptacao de max/min

float vmax, vmin;
bool estadoAlto = false;
unsigned long franjas = 0;
uint32_t proximo;

// ---------------------------------------------------------------
// PIEZO (acrescentado): perturbacao controlada
// Ligacao: pino PIEZO_PIN -> resistor 100 a 220 ohm -> piezo -> GND
// O acionamento comeca em PIEZO_INICIO_MS (contado desde que o Arduino
// liga) e dura PIEZO_DURACAO_MS. A coluna t_us do CSV usa o mesmo
// relogio (micros), entao o inicio aparece em t_us = PIEZO_INICIO_MS * 1000.
// ---------------------------------------------------------------
const uint8_t  PIEZO_PIN        = 8;      // pino do piezo
const uint16_t PIEZO_FREQ_HZ    = 100;    // frequencia do sinal (minimo 31 Hz no Uno/Nano)
const uint32_t PIEZO_INICIO_MS  = 20000;  // instante em que comeca (ms)
const uint32_t PIEZO_DURACAO_MS = 2000;   // duracao do acionamento (ms)

bool piezoAcionado = false;

void controlePiezo() {
  if (!piezoAcionado && millis() >= PIEZO_INICIO_MS) {
    tone(PIEZO_PIN, PIEZO_FREQ_HZ, PIEZO_DURACAO_MS);  // nao bloqueia o programa
    piezoAcionado = true;
  }
}
// ---------------------------------------------------------------

float lerLDR() {
  long soma = 0;
  for (uint8_t i = 0; i < N_OVERSAMPLE; i++) soma += analogRead(PIN_LDR);
  return soma / (float)N_OVERSAMPLE;
}

void setup() {
  Serial.begin(115200);
  Serial.println(F("t_us,leitura,franjas"));
  float v = lerLDR();
  vmax = v + 1;
  vmin = v - 1;
  proximo = micros();
}

void loop() {
  if ((int32_t)(micros() - proximo) < 0) return;
  proximo += PERIODO_US;

  float v = lerLDR();

  if (v > vmax) vmax = v; else vmax -= (vmax - v) * DECAIMENTO;
  if (v < vmin) vmin = v; else vmin += (v - vmin) * DECAIMENTO;

  float span = vmax - vmin;
  float meio = 0.5 * (vmax + vmin);

  if (span > SPAN_MIN) {
    float h = HIST * 0.5 * span;
    if (!estadoAlto && v > meio + h) {
      estadoAlto = true;
      franjas++;
    } else if (estadoAlto && v < meio - h) {
      estadoAlto = false;
    }
  }

  Serial.print(micros()); Serial.print(',');
  Serial.print(v, 1);     Serial.print(',');
  Serial.println(franjas);

  controlePiezo();  // acrescentado: aciona o piezo no instante programado
}