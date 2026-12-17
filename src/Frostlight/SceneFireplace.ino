// Чоботи в каміні, праворуч дзвони

#define FIREPLACE_LEFT 15 // Отвір каміна: 15 x 8, низ - ряд 0
#define FIREPLACE_WIDE 15
#define FIREPLACE_HIGH 8
#define FIREPLACE_BELLS 3
const float FIREPLACE_BELL_X[FIREPLACE_BELLS] = {24.5f, 32.5f, 40.5f};
const uint16_t FIREPLACE_RING[][2] = { // Коли і який дзвін б'є: спершу всі від вибуху диму, тоді передзвін
  {172, 0}, {174, 1}, {176, 2}, {206, 0}, {216, 1}, {226, 2}, {236, 0}, {242, 1}, {248, 2}, {254, 1}, {260, 0}, {270, 2}, {276, 1},
  {286, 0}, {286, 1}, {286, 2}};
#define FIREPLACE_LEG_W 6
const char FIREPLACE_LEG[] PROGMEM = // Штанина, хутро, чобіт носком ліворуч
  "..RRR."
  "..RRR."
  "..RRR."
  "..RRR."
  "..RRR."
  "..RRR."
  "..RRR."
  "..RRR."
  ".WWWWW"
  "..KKK."
  "KKKKK."
  "KKKKK.";

// Нога в отворі каміна. kick - на скільки чобіт відлетів убік
void fireplaceLeg(int left, int bottom, float kick, boolean mirror)
{
  const int height = strlen(FIREPLACE_LEG) / FIREPLACE_LEG_W;
  for (int row = 0; row < height; row++)
  {
    const int py = bottom + height - 1 - row;
    const int shift = roundf(kick * constrain((8 - py) / 5.0f, 0.0f, 1.0f));
    for (int i = 0; i < FIREPLACE_LEG_W; i++)
    {
      const int px = left + shift + (mirror ? FIREPLACE_LEG_W - 1 - i : i);
      const char letter = FIREPLACE_LEG[row * FIREPLACE_LEG_W + i];
      if (letter != '.' && px >= FIREPLACE_LEFT && px < FIREPLACE_LEFT + FIREPLACE_WIDE && py >= 0 && py < FIREPLACE_HIGH)
      {
        dot(px, py, spriteColor(letter));
      }
    }
  }
}

// Вогонь в отворі. level: 0.4 - принишк, 1 - горить рівно. back - наскільки світиться задня стінка
void fireplaceFire(float level, float back)
{
  const int t = sceneTime;
  for (int i = 0; i < FIREPLACE_WIDE; i++)
  {
    const float side = (i - 7) / 7.5f;
    for (int py = 0; py < FIREPLACE_HIGH; py++)
    {
      const float across = i + py * 0.32f * sinf(t * 0.17f + py * 0.5f); // Язики вигинаються
      const float wide = (inoise8(across * 66 + 900, t * 22) - 50) / 155.0f;
      const float thin = (inoise8(across * 150 + 5000, t * 46, 700) - 50) / 155.0f;
      const float high = level * (0.5f + 6.4f * wide + 3.0f * thin) * (1 - 0.6f * side * side);
      const float part = (py - 0.6f) / max(high, 0.1f);
      CRGB color = mixColors(CRGB(215, 56, 0), CRGB(64, 10, 0), py / 7.0f) % byte(back * 255);
      if (part < 1.15f)
      {
        const CRGB fire = part < 0.35f ? mixColors(CRGB(245, 118, 8), CRGB(230, 72, 0), part / 0.35f)
                        : part < 0.7f ? mixColors(CRGB(230, 72, 0), CRGB(170, 22, 0), (part - 0.35f) / 0.35f)
                        : mixColors(CRGB(170, 22, 0), CRGB(60, 5, 0), (part - 0.7f) / 0.45f);
        color = mixColors(color, fire, (1.15f - part) / 0.2f);
      }
      if (py == 0) // Поліна жевріють
      {
        color = mixColors(CRGB(30, 6, 1), CRGB(200, 40, 0), flicker(i) * 0.9f);
      }
      dot(FIREPLACE_LEFT + i, py, color);
    }
  }
}

void fireplaceScene()
{
  startScene();
  const int t = sceneTime;
  const int legs = 66, kick = 130, jump = 166; // Чоботи спускаються, печуть п'яти, тікають

  for (int px = 0; px < WIDTH; px++) // Темна стіна
  {
    for (int py = 0; py < 8; py++)
    {
      const boolean joint = (px + (py % 4 < 2 ? 0 : 3)) % 6 == 0;
      dot(px, py, py % 2 || joint ? CRGB(8, 2, 1) : CRGB(2, 0, 0));
    }
  }
  const float level = 1 - 0.62f * eased(46, 58) + 0.35f * eased(kick - 6, kick + 2) - 0.5f * eased(jump, jump + 8)
    + 0.4f * eased(190, 220) + 0.5f * eased(276, 290);
  const float back = 0.06f + 0.75f * eased(legs - 6, legs + 14) - 0.75f * eased(jump + 6, jump + 24);
  worldShift = -12; // Камін - у лівій секції, дзвони - у правій
  fireplaceFire(level, back);

  const byte soot[][3] = {{44, 4, 1}, {47, 9, 0}, {50, 6, 1}, {53, 2, 0}, {55, 8, 1}, {60, 5, 0}, {62, 10, 0}, {64, 7, 1}}; // Сажа: крок, стовпчик, чи велика
  for (const byte *lump : soot)
  {
    const int fall = t - lump[0];
    if (fall >= 0 && fall < 14)
    {
      const int py = 6 - fall * fall / 26;
      for (int8_t i = 0; i <= lump[2]; i++)
      {
        for (int8_t j = 0; j <= lump[2]; j++)
        {
          if (py + j >= 0 && py + j < FIREPLACE_HIGH)
          {
            dot(FIREPLACE_LEFT + lump[1] + i, py + j, i == j ? CRGB(20, 20, 26) : CRGB(5, 5, 7));
          }
        }
      }
    }
  }

  if (t >= legs && t < jump + 10)
  {
    const boolean kicking = t >= kick && t < jump;
    const int8_t kicks[][4] = {{3, -1, 0, -1}, {1, 0, 1, 0}, {0, 1, 3, 1}, {2, -1, 2, 1}}; // Ліва нога вгору і вбік, права вгору і вбік
    const int8_t *pose = kicks[(t - kick) / 3 & 3];
    const int8_t up[] = {-1, -1, -1, 1, 3, 6, 8, 8, 8, 8};
    const boolean tap = (t >= 108 && t < 113) || (t >= 120 && t < 126);
    for (byte i = 0; i < 2; i++)
    {
      int lift = 1 + max(0, 8 - (t - legs - i * 3) / 4);
      lift += t >= jump ? up[t - jump] : kicking ? pose[i * 2] : i == 0 && tap ? -1 : 0;
      fireplaceLeg(i ? 23 : 16, lift, kicking ? pose[i * 2 + 1] : 0, i);
    }
  }

  const byte shine = 140 + flicker(40) * 115 * min(level, 1.0f);
  for (int py = 0; py < 8; py++) // Цегла навколо отвору
  {
    for (byte i = 0; i < 2; i++)
    {
      dot(i ? 30 : 14, py, (py % 3 == 1 ? CRGB(24, 5, 2) : CRGB(120, 24, 7)) % shine);
    }
  }
  dot(15, 7, CRGB(120, 24, 7) % shine);
  dot(29, 7, CRGB(120, 24, 7) % shine);
  worldShift = 0;
  for (int px = 0; px < WIDTH; px++) // Полиця, гірлянда звисає хвилями
  {
    dot(px, 8, (px + 4) % 9 < 5 ? CRGB(0, 38, 6) : CRGB(46, 16, 1));
  }
  drawFirRow(9);
  worldShift = -12;

  const int8_t puffs[][3] = {{-7, 10, 22}, {7, 10, 22}, {-4, 35, 24}, {5, 36, 23}, {0, 45, 26}, {-2, 16, 20}, {3, 14, 20}}; // Клубки диму: куди летять (висота і розмір - у десятих)
  const int puff = t - jump - 5;
  for (byte i = 0; i < 7 && puff >= 0 && puff < 34; i++)
  {
    const float out = 1 - expf(-0.16f * puff);
    const float cx = 22 + puffs[i][0] * out, cy = 3.5f + puffs[i][1] * 0.1f * out + puff * 0.09f;
    const float size = puffs[i][2] * 0.1f * (0.5f + 0.5f * out), part = min(1.0f, 2 - puff / 17.0f);
    drawDisc(cx, cy, size + 0.5f, CRGB(16, 16, 22), part);
    drawDisc(cx - 0.3f, cy + 0.4f, size - 0.4f, i % 2 ? CRGB(78, 80, 94) : CRGB(58, 60, 72), part);
  }

  worldShift = 0;
  drawSparks(14);
  for (byte i = 0; i < FIREPLACE_BELLS; i++)
  {
    int since = 999;
    for (const uint16_t *ring : FIREPLACE_RING)
    {
      if (ring[1] == i && t >= ring[0])
      {
        since = t - ring[0];
      }
    }
    const float cx = FIREPLACE_BELL_X[i];
    drawBell(cx, 3.2f, 0.07f * sinf(t * 0.11f + i * 1.3f), since);
    for (int8_t dx = -2; dx <= 2; dx++) // Червоний бант
    {
      dot(roundf(cx - 0.5f) + dx, 8, dx ? CRGB(190, 0, 0) : CRGB(230, 110, 0));
    }
    dot(roundf(cx - 0.5f) - 2, 9, CRGB(190, 0, 0));
    dot(roundf(cx - 0.5f) + 2, 9, CRGB(190, 0, 0));
    if (since < 3)
    {
      addSpark(roundf(cx) + random(-4, 5), random(1, 7), 255, random(24, 42));
    }
  }
  nscale8(leds, NUM_LEDS, 228);
  endScene(322);
}
