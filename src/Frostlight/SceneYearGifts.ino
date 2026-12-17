// Чотири подарунки, один рік

#define YEARGIFTS_BOX_W 10
const char YEARGIFTS_LID[] PROGMEM =
  "..11..11.."
  "...1111..."
  "0000110000"
  "0000110000";
const char YEARGIFTS_BOX[] PROGMEM =
  ".00011000."
  ".00011000."
  ".11111111."
  ".00011000."
  ".00011000."
  ".00011000.";
#define YEARGIFTS_DIGIT_W 8
const char YEARGIFTS_TWO[] PROGMEM =
  ".222222."
  "22222222"
  "22...222"
  "....222."
  "..2222.."
  ".222...."
  "22222222"
  "22222222";
const char YEARGIFTS_ZERO[] PROGMEM =
  ".222222."
  "22222222"
  "22....22"
  "22....22"
  "22....22"
  "22....22"
  "22222222"
  ".222222.";
const char YEARGIFTS_SEVEN[] PROGMEM =
  "22222222"
  "22222222"
  ".....222"
  "....222."
  "...222.."
  "...222.."
  "..222..."
  "..222...";
#define YEARGIFTS_HAT_W 9
const char YEARGIFTS_HAT[] PROGMEM =
  "....RRR.."
  "..RRRRRWW"
  ".WWWWWWW.";

// Висота над підлогою: падає і двічі підстрибує. t - кроки від початку падіння
float yeargiftsBounce(int t, float from)
{
  if (t < 0)
  {
    return from;
  }
  if (t < 10)
  {
    return from * (1 - t * t / 100.0f);
  }
  const int s = t - 10;
  if (s < 10)
  {
    return 2.4f * (1 - (s - 5) * (s - 5) / 25.0f);
  }
  return s < 16 ? 0.9f * (1 - (s - 13) * (s - 13) / 9.0f) : 0;
}

void yeargiftsScene()
{
  const CRGB paper[] = {CRGB(150, 0, 3), CRGB(0, 72, 9), CRGB(0, 34, 150), CRGB(115, 0, 68)};
  const CRGB ribbon[] = {CRGB(215, 120, 0), CRGB(180, 0, 0), CRGB(125, 132, 150), CRGB(215, 120, 0)};
  const char *const digits[] = {YEARGIFTS_TWO, YEARGIFTS_ZERO, YEARGIFTS_TWO, YEARGIFTS_SEVEN};
  startScene();
  const int t = sceneTime;
  const int all = 196; // Усі цифри на місці, падають шапки
  drawStars();
  if (t > all && t % 2)
  {
    addSpark(random(WIDTH), random(4, HEIGHT), random(150, 255), random(1, 255));
  }
  for (byte i = 0; i < SPARKS && t % 4 == 0; i++) // Конфеті падає
  {
    sparkY[i]--;
  }
  drawSparks(7);
  for (byte n = 0; n < 4; n++)
  {
    const int left = n * 11 + n / 2; // По два у кожній секції
    const int open = 62 + n * 32; // Коли розкривається
    const int floorY = roundf(yeargiftsBounce(t - n * 8, 14));
    const boolean dance = t >= all + 62;
    const CRGB colors[] = {paper[n], ribbon[n], dance ? CRGB(CHSV((t - all) * 4 + n * 40, 235, 190)) : CRGB(195, 105, 0)};
    if (t < open)
    {
      const boolean shaking = t > open - 20;
      const int shake = shaking ? (t / 2 % 4 == 1) - (t / 2 % 4 == 3) : 0;
      drawArt(YEARGIFTS_BOX, YEARGIFTS_BOX_W, left + shake, floorY, false, colors);
      drawArt(YEARGIFTS_LID, YEARGIFTS_BOX_W, left + shake, floorY + 6 + (shaking && t / 3 % 2), false, colors);
      continue;
    }
    const int s = t - open;
    if (s < 22) // Коробка опускається, кришка летить угору
    {
      drawArt(YEARGIFTS_BOX, YEARGIFTS_BOX_W, left, -s / 2, false, colors);
    }
    int up = s < 8 ? s - 8 : s < 18 ? roundf(2.6f * (1 - (s - 13) * (s - 13) / 25.0f)) : 0;
    if (dance && (t + n * 5) % 20 < 8) // Танцюють хвилею
    {
      up = 1;
    }
    drawArt(digits[n], YEARGIFTS_DIGIT_W, left + 1, up, false, colors);
    if (s < 14)
    {
      drawArt(YEARGIFTS_LID, YEARGIFTS_BOX_W, left + s / 5, 6 + s, false, colors);
    }
    const int hat = t - all - n * 11; // Шапка падає, цифра трохи присідає
    if (hat >= 0)
    {
      const int high = hat < 9 ? roundf(12 - 12 * hat * hat / 81.0f) : hat < 13 ? 1 : 0;
      drawArt(YEARGIFTS_HAT, YEARGIFTS_HAT_W, left + 1, 7 + high + up, false, colors);
    }
    if (s == 2)
    {
      for (byte i = 0; i < 9; i++)
      {
        addSpark(left + random(9), random(4, HEIGHT), 255, random(1, 255));
      }
    }
  }
  endScene(330);
}
