#include "Timer.h"

#define SMOOTH_CHANGE 1     // Плавний перехід між сценами
#define EFFECT_SPEED 50     // Час одного кроку сцени (мс)

boolean loadingFlag = true;
int8_t thisMode = 0;
boolean fullTextFlag = false; // Сцена дограла до кінця. Ця назва і modeCode потрібні симулятору
byte modeCode;

uint32_t autoplayTime = ((long)AUTOPLAY_PERIOD * 1000);
uint32_t autoplayTimer;

Timer effectTimer(EFFECT_SPEED);
Timer changeTimer(70);

#define MODES_AMOUNT 24     // Кількість сцен

void customModes()
{
  switch (thisMode) {
    case 0:  // Дракон везе сани
      dragonsleighScene();
      break;
    case 1:  // Забагато подарунків
      giftpileScene();
      break;
    case 2:  // Різдвяна вантажівка
      truckScene();
      break;
    case 3:  // Перегоріла лампочка
      deadbulbScene();
      break;
    case 4:  // Кіт і ялинка
      cattreeScene();
      break;
    case 5:  // Чоботи в каміні, праворуч дзвони
      fireplaceScene();
      break;
    case 6:  // Печиво для Санти
      cookiesScene();
      break;
    case 7:  // Ялинка їде додому
      cartreeScene();
      break;
    case 8:  // Пряникові чоловічки тікають
      gingerbreadScene();
      break;
    case 9:  // Адвент-календар
      adventScene();
      break;
    case 10:  // Різдвяний светр
      sweaterScene();
      break;
    case 11:  // Три царі йдуть за зіркою
      kingsScene();
      break;
    case 12:  // Ангел запалює свічки
      candlesScene();
      break;
    case 13:  // Кульки стукаються
      baublesScene();
      break;
    case 14:  // Дві снігові кулі
      snowglobesScene();
      break;
    case 15:  // Різдвяний феєрверк
      fireworksScene();
      break;
    case 16:  // Чотири подарунки, один рік
      yeargiftsScene();
      break;
    case 17:  // Святвечір у селі
      villageScene();
      break;
    case 18:  // Дзвони грають «Щедрика»
      bellsScene();
      break;
    case 19:  // Сніговики ліплять себе
      snowmanScene();
      break;
    case 20:  // Санта і ялинка
      santaScene();
      break;
    case 21:  // Хто там у вікні?
      peekScene();
      break;
    case 22:  // Бій сніжками
      snowballScene();
      break;
    case 23:  // Ґрінч
      grinchScene();
      break;
  }
}

#if (SMOOTH_CHANGE == 1)
byte fadeMode = 4;
boolean modeDir;
#endif

static void nextMode()
{
#if (SMOOTH_CHANGE == 1)
  fadeMode = 0;
  modeDir = true;
#else
  nextModeHandler();
#endif
}

static void prevMode()
{
#if (SMOOTH_CHANGE == 1)
  fadeMode = 0;
  modeDir = false;
#else
  prevModeHandler();
#endif
}

void nextModeHandler()
{
  thisMode++;
  if (thisMode >= MODES_AMOUNT)
  {
    thisMode = 0;
  }
  loadingFlag = true;
  fullTextFlag = false;
  autoplayTimer = millis();
  FastLED.clear();
  FastLED.show();
}

void prevModeHandler()
{
  thisMode--;
  if (thisMode < 0)
  {
    thisMode = MODES_AMOUNT - 1;
  }
  loadingFlag = true;
  fullTextFlag = false;
  autoplayTimer = millis();
  FastLED.clear();
  FastLED.show();
}

int fadeBrightness = BRIGHTNESS;
#if (SMOOTH_CHANGE == 1)
void modeFader()
{
  if (fadeMode == 0)
  {
    fadeMode = 1;
  }
  else if (fadeMode == 1)
  {
    if (changeTimer.isReady())
    {
      fadeBrightness -= 40;
      if (fadeBrightness < 0)
      {
        fadeBrightness = 0;
        fadeMode = 2;
      }
      FastLED.setBrightness(fadeBrightness);
    }
  }
  else if (fadeMode == 2)
  {
    fadeMode = 3;
    if (modeDir)
    {
      nextModeHandler();
    }
    else
    {
      prevModeHandler();
    }
  }
  else if (fadeMode == 3)
  {
    if (changeTimer.isReady())
    {
      fadeBrightness += 40;
      if (fadeBrightness > BRIGHTNESS)
      {
        fadeBrightness = BRIGHTNESS;
        fadeMode = 4;
      }
      FastLED.setBrightness(fadeBrightness);
    }
  }
}
#endif

void runEffects()
{
  if (effectTimer.isReady())
  {
#if (SMOOTH_CHANGE == 1)
    if (fadeMode == 0 || fadeMode > 2) // Поки картинка гасне, вона стоїть на місці
#endif
    {
      customModes();
    }
    FastLED.show();
  }

#if (SMOOTH_CHANGE == 1)
  modeFader();
#endif

  if (fullTextFlag)
  {
    fullTextFlag = false;
    if (AUTOPLAY && millis() - autoplayTimer >= autoplayTime)
    {
      nextMode();
    }
  }
}
