// Frostlight: анімовані різдвяні сцени для матриці 45 x 10 у шести вікнах (дві секції по три)

// Альтернативний драйвер для ESP32 (I2S замість RMT). Розкоментувати, якщо стрічка зависає
//#define FASTLED_ESP32_I2S true
#include "FastLED.h"


#define BRIGHTNESS 255         // Яскравість (0-255)
#define CURRENT_LIMIT 20000   // Сила струму (20 Ампер)

#define WIDTH 45              // Ширина
#define HEIGHT 10             // Висота
#define SEGMENTS 1            // Діодів у одному пікселі
#define NUM_LEDS WIDTH * HEIGHT * SEGMENTS

#if (WIDTH != 45 || HEIGHT != 10 || SEGMENTS != 1)
#error "The scenes are drawn for 45 x 10 LEDs: 7 + 7 + 7 columns, the wall, 8 + 8 + 8 columns"
#endif

#define COLOR_ORDER GRB       // Кольорова схема
#define MATRIX_TYPE 0         // Тип матриці: 0 - змійка, 1 - паралельна
#define CONNECTION_ANGLE 0    // Кут підключення: 0 - лівий нижній, 1 - лівий верхній, 2 - правий верхній, 3 - правий нижній
#define STRIP_DIRECTION 1     // Напрямок діодів: 0 - вправо, 1 - вверх, 2 - вліво, 3 - вниз

boolean AUTOPLAY = 1;         // Включити виключити автоматичну зміну режимів
int AUTOPLAY_PERIOD = 10;     // Скільки щонайменше показувати сцену (секунди). Вона завжди дограє до кінця, а коротша - повторюється

#define LED_PIN 16             // Інформаційний вихід на діоди 6 - Arduino, 23 - ESP32, 16 - ESP8266
CRGB leds[NUM_LEDS];

#define STATUS_PERIOD 10000    // Період виводу діагностики в Serial на ESP32 (мс)
extern int8_t thisMode;

void setup() {
#if defined(ESP32)
  Serial.begin(115200);
  Serial.printf("reset reason: %d\n", (int)esp_reset_reason()); // 6 - спрацював watchdog
  enableLoopWDT(); // Перезавантажити плату, якщо loop() завис (наприклад, у FastLED.show())
#endif
  FastLED.addLeds<WS2812, LED_PIN, COLOR_ORDER>(leds, NUM_LEDS).setCorrection(TypicalLEDStrip);
  FastLED.setBrightness(BRIGHTNESS);
  if (CURRENT_LIMIT > 0) 
  {
    FastLED.setMaxPowerInVoltsAndMilliamps(5, CURRENT_LIMIT);
  }
  FastLED.clear();
  FastLED.show();
  randomSeed(analogRead(0) + analogRead(1));
}

void loop() 
{
  runEffects();
#if defined(ESP32)
  logStatus();
#endif
}

#if defined(ESP32)
void logStatus()
{
  static uint32_t lastLog = 0;
  if (millis() - lastLog >= STATUS_PERIOD)
  {
    lastLog = millis();
    Serial.printf("up=%lus mode=%d heap=%lu min=%lu\n", (unsigned long)(millis() / 1000), thisMode,
                  (unsigned long)ESP.getFreeHeap(), (unsigned long)ESP.getMinFreeHeap());
  }
}
#endif
