#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ===== Codigo original comentado durante o teste do OLED =====
// #include "network/wifi_manager.h"
// #include "utils/storage/nvs_storage.h"
//
// NVSStorage storage("wifi_credentials");
//
// void setup() {
//
// }
//
// void loop() {
// // write your code here
// }
// =============================================================

// Pinagem do OLED (I2C remapeado)
#define OLED_SDA 4
#define OLED_SCL 19

// OLED quadradinho de 0.96": 128x64. Se o seu for o 128x32, troque a altura.
#define OLED_WIDTH 128
#define OLED_HEIGHT 64
#define OLED_RESET -1  // sem pino de reset

Adafruit_SSD1306 display(OLED_WIDTH, OLED_HEIGHT, &Wire, OLED_RESET);

void setup() {
  Serial.begin(115200);
  delay(500);

  Wire.begin(OLED_SDA, OLED_SCL);

  // Endereco comum e 0x3C; alguns modulos usam 0x3D.
  uint8_t address = 0x3C;
  if (!display.begin(SSD1306_SWITCHCAPVCC, address)) {
    Serial.println("Falhou em 0x3C, tentando 0x3D...");
    address = 0x3D;
    if (!display.begin(SSD1306_SWITCHCAPVCC, address)) {
      Serial.println("OLED nao encontrado. Verifique fiacao e alimentacao.");
      while (true) {
        delay(1000);
      }
    }
  }
  Serial.printf("OLED OK no endereco 0x%02X\n", address);

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(2);
  display.setCursor(4, 4);
  display.println("OLED OK");

  display.setTextSize(1);
  display.setCursor(4, 26);
  display.println("SimpIoT SDK");
  display.setCursor(4, 36);
  display.printf("SDA %d  SCL %d\n", OLED_SDA, OLED_SCL);
  display.setCursor(4, 46);
  display.printf("Addr 0x%02X\n", address);

  // Moldura, ajuda a ver pixels mortos nas bordas
  display.drawRect(0, 0, OLED_WIDTH, OLED_HEIGHT, SSD1306_WHITE);
  display.display();
}

void loop() {
  // Contador so pra confirmar que a tela continua atualizando
  static uint32_t seconds = 0;

  display.fillRect(1, OLED_HEIGHT - 12, OLED_WIDTH - 2, 11, SSD1306_BLACK);
  display.setTextSize(1);
  display.setCursor(4, OLED_HEIGHT - 10);
  display.printf("uptime: %lus", seconds);
  display.display();

  seconds++;
  delay(1000);
}
