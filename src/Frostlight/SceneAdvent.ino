// Адвент-календар

#define ADVENT_CELL 9 // Ширина дверцят
#define ADVENT_DOORS 4
const byte ADVENT_LEFT[] = {1, 11, 23, 34}; // По двоє дверцят у кожній секції
#define ADVENT_LIGHT 164 // Загальна яскравість: світиться все вікно, тому не на повну
#define ADVENT_CLOSE 298 // Дверцята по черзі зачиняються
const int ADVENT_OPENS[ADVENT_DOORS] = {26, 70, 114, 164};
// Цифри 0-4, 3 x 5
const char ADVENT_DIGITS[5][16] = {"WWWW.WW.WW.WWWW", ".W.WW..W..W.WWW", "WWW..WWWWW..WWW", "WWW..W.WW..WWWW", "W.WW.WWWW..W..W"};
const char ADVENT_BELL1[] PROGMEM =
  ".RR..RR."
  "..RRRR.."
  "...YY..."
  "..YYYY.."
  "..Y1YY.."
  "..Y1YY.."
  ".YYYYYY."
  "...00..."
  "........";
const char ADVENT_BELL2[] PROGMEM =
  ".RR..RR."
  "..RRRR.."
  "...YY..."
  "..YYYY.."
  ".Y1YY..."
  ".Y1YY..."
  "YYYYYY.."
  "....00.."
  "........";
const char ADVENT_CANDLE1[] PROGMEM =
  "...2...."
  "...22..."
  "..2332.."
  "..2332.."
  "...11..."
  "...RR..."
  ".0.RR.0."
  "0E0000E0"
  "00R0Y0R0";
const char ADVENT_CANDLE2[] PROGMEM =
  "........"
  "....2..."
  "..2332.."
  "..2332.."
  "...11..."
  "...RR..."
  ".0.RR.0."
  "0E0000E0"
  "00R0Y0R0";
const char ADVENT_GINGER1[] PROGMEM =
  "..NNN..1"
  ".NNNNN.N"
  ".NKNKN.N"
  ".NNRNNNN"
  "NNN1NNN."
  "1.N1N..."
  "..NNN..."
  ".NN.NN.."
  ".11.11..";
const char ADVENT_GINGER2[] PROGMEM =
  "..NNN..."
  ".NNNNN.."
  ".NKNKN.1"
  ".NNRNNNN"
  "NNN1NNN."
  "1.N1N..."
  "..NNN..."
  ".NN.NN.."
  ".11.11..";
const char ADVENT_HORSE[] PROGMEM =
  ".....1.."
  "....Y111"
  "...Y1K11"
  "Y..Y11.."
  "Y1RR111."
  ".111111."
  ".1....1."
  "C1....1C"
  ".CCCCCC.";
#define ADVENT_SANTA_W 9
const char ADVENT_SANTA1[] PROGMEM =
  "....RRR.."
  "0..RRRRRW"
  "0.WWWWWWW"
  "W..SKSKS."
  "R..SSRSS."
  "RR.11111."
  ".RR11K11."
  ".RRR111RR"
  "..RRR1RRR"
  "..RRRRRRR";
const char ADVENT_SANTA2[] PROGMEM =
  "....RRR.."
  "...RRRRRW"
  "00WWWWWWW"
  ".W.SKSKS."
  ".R.SSRSS."
  ".RR11111."
  "..R11K11."
  "..RR111RR"
  "..RRR1RRR"
  "..RRRRRRR";

// Наскільки відчинені: 0 - зачинені, 1 - навстіж
float adventOpen(byte door)
{
  const int shut = sceneTime - ADVENT_CLOSE - door * 4;
  if (shut < 0)
  {
    return eased(ADVENT_OPENS[door], ADVENT_OPENS[door] + 13);
  }
  const float bounce = (shut - 8) / 6.0f; // Грюкнули і трохи відскочили
  return shut < 8 ? 1 - shut * shut / 64.0f : bounce < 1 ? 0.9f * bounce * (1 - bounce) : 0;
}

// Стулка з номером, петлі зліва. Що більше відчинена, то вужча
void adventDoor(byte door, float open)
{
  const CRGB colors[] = {CRGB(0, 18, 105), CRGB(110, 0, 5), CRGB(0, 60, 9), CRGB(120, 0, 4)};
  const int t = sceneTime, left = ADVENT_LEFT[door];
  const int width = max(1, int(roundf(ADVENT_CELL * cosf(open * TURN / 4))));
  const boolean next = t > ADVENT_OPENS[door] - 14 && t < ADVENT_OPENS[door]; // Зараз відчиниться
  for (int i = 0; i < width; i++)
  {
    const int column = i * ADVENT_CELL / width;
    for (int py = 0; py < HEIGHT - 1; py++)
    {
      const boolean edge = column == 0 || column == ADVENT_CELL - 1 || py == 0 || py == HEIGHT - 2;
      CRGB color = colors[door] % byte((edge ? 80 : 255) * (1 - 0.5f * open));
      if (!edge && column != 4 && py > 1 && py < 7)
      {
        const byte digit = column < 4 ? 2 : door + 1;
        if (ADVENT_DIGITS[digit][(6 - py) * 3 + (column - 1) % 4] == 'W')
        {
          const int shine = (left + column + py + 1200 - t * 2) % 90; // Відблиск пробігає по цифрах
          color = shine < 5 || (next && t / 3 % 2) ? CRGB(255, 190, 80) : CRGB(210, 108, 0) % byte(255 * (1 - 0.6f * open));
        }
      }
      if (i == width - 1 && width < ADVENT_CELL && width > 1)
      {
        color = CRGB(255, 150, 45); // Край стулки у світлі зсередини
      }
      dot(left + i, py, color);
    }
  }
}

void adventPicture(byte door, int left)
{
  const CRGB colors[] = {door == 0 ? CRGB(255, 70, 0) : CRGB(0, 84, 12), CRGB(150, 145, 135), CRGB(255, 70, 0), CRGB(255, 180, 60)};
  const int t = sceneTime;
  if (door == 0) // Дзвоник
  {
    const byte swing = t / 4 % 4;
    drawArt(swing % 2 ? ADVENT_BELL2 : ADVENT_BELL1, 8, left, 0, swing == 3, colors);
    if (swing % 2)
    {
      glow(left + (swing == 3 ? 1 : 6), 1, CRGB(160, 80, 10), 255 - t % 4 * 60);
    }
  }
  else if (door == 1) // Свічка з ялиновою гілкою
  {
    for (byte i = 0; i < 8; i++) // Світло довкола вогника
    {
      for (byte py = 3; py < 9; py++)
      {
        const float away = sqrtf((i - 3.5f) * (i - 3.5f) + (py - 5.5f) * (py - 5.5f));
        glow(left + i, py, CRGB(80, 26, 2), max(0.0f, 200 - away * 45) * (0.6f + 0.4f * flicker(1)));
      }
    }
    drawArt(flicker(2) > 0.5f ? ADVENT_CANDLE1 : ADVENT_CANDLE2, 8, left, 0, t / 9 % 2, colors);
  }
  else if (door == 2) // Пряничок махає рукою
  {
    drawArt(t / 5 % 2 ? ADVENT_GINGER1 : ADVENT_GINGER2, 8, left, 0, false, colors);
  }
  else // Коник-гойдалка
  {
    drawTilted(ADVENT_HORSE, 8, left, 0, false, left + 3.5f, 1, 0.24f * sinf(t * 0.26f), colors);
  }
}

// Санта виглядає з останніх дверцят і махає. out - наскільки висунувся
void adventSanta(int out)
{
  const CRGB colors[] = {CRGB(0, 150, 20), CRGB(150, 150, 160)};
  const char *const pose = sceneTime / 5 % 2 ? ADVENT_SANTA1 : ADVENT_SANTA2;
  const int left = WIDTH - ADVENT_SANTA_W - out, bottom = out ? 0 : -1;
  for (byte i = 0; out && i < ADVENT_SANTA_W * HEIGHT; i++) // Темний обрис, щоб не злився із сусіднім малюнком
  {
    if (pose[i] != '.')
    {
      fillBox(left + i % ADVENT_SANTA_W - 1, 8 - i / ADVENT_SANTA_W, 3, 3, CRGB(0, 0, 0));
    }
  }
  drawArt(pose, ADVENT_SANTA_W, left, bottom, false, colors);
}

// Санта махає рукою, і зірка з хвостом летить через усе вікно
void adventStar(int s, byte number)
{
  const float top = number % 2 ? 5 : 8;
  for (int8_t tail = 5; tail >= 0; tail--)
  {
    const float cx = 32 - s * 0.95f + tail, way = (32 - cx) / 35;
    const float cy = 6 + (top - 5) * 4 * way * (1 - way) - 4 * way;
    if (cx > 32)
    {
      continue;
    }
    if (tail)
    {
      addLight(cx, cy, CRGB(255, 110, 5) % byte(240 - tail * 42));
      continue;
    }
    const int px = roundf(cx), py = roundf(cy);
    const CRGB ray = CRGB(255, 130, 5) % byte(s / 2 % 2 ? 255 : 150);
    for (int8_t side = -2; side <= 2; side += 4) // Довгі промені
    {
      glow(px + side, py, CRGB(150, 60, 0), 200);
      glow(px, py + side, CRGB(150, 60, 0), 200);
    }
    dot(px - 1, py, ray);
    dot(px + 1, py, ray);
    dot(px, py - 1, ray);
    dot(px, py + 1, ray);
    dot(px, py, CRGB(255, 225, 150));
  }
}

void adventScene()
{
  startScene();
  const int t = sceneTime;
  const int last = ADVENT_OPENS[ADVENT_DOORS - 1];
  const int out = roundf(3 * (eased(last + 14, last + 22) - eased(248, 256)));
  drawFirRow(HEIGHT - 1);
  for (byte door = 0; door < ADVENT_DOORS; door++)
  {
    const float open = adventOpen(door);
    const int left = ADVENT_LEFT[door];
    if (open > 0)
    {
      const float light = t < ADVENT_CLOSE ? 1 - passed(ADVENT_OPENS[door] + 5, ADVENT_OPENS[door] + 17) : 0;
      fillBox(left, 0, ADVENT_CELL, HEIGHT - 1, mixColors(CRGB(6, 2, 0), CRGB(130, 52, 5), light));
      if (door == ADVENT_DOORS - 1 && !out)
      {
        adventSanta(0);
      }
      else if (door < ADVENT_DOORS - 1)
      {
        adventPicture(door, left + 1);
      }
    }
    adventDoor(door, open);
  }
  const float dusk = eased(last + 14, last + 24) - eased(236, 248); // Поки летять зірки, решта пригасає
  const float bright = eased(last, last + 13) - eased(ADVENT_CLOSE, ADVENT_CLOSE + 24); // А Санта у повному світлі
  for (int px = 0; px < WIDTH; px++)
  {
    const boolean his = px >= WIDTH - ADVENT_CELL;
    const byte light = his ? ADVENT_LIGHT + (255 - ADVENT_LIGHT) * bright : ADVENT_LIGHT * (1 - 0.6f * dusk);
    for (int py = 0; py < HEIGHT; py++)
    {
      leds[getPixelNumber(px, py)].nscale8(light);
    }
  }
  for (byte door = 0; door < ADVENT_DOORS; door++) // Тепле світло падає на сусідні дверцята
  {
    const float light = t < ADVENT_CLOSE && t > ADVENT_OPENS[door] ? 1 - passed(ADVENT_OPENS[door] + 10, ADVENT_OPENS[door] + 26) : 0;
    for (byte away = 1; light > 0 && away <= 4; away++)
    {
      for (int py = 0; py < HEIGHT; py++)
      {
        glow(ADVENT_LEFT[door] - away, py, CRGB(120, 48, 4), light * (250 - away * 50));
        glow(ADVENT_LEFT[door] + ADVENT_CELL - 1 + away, py, CRGB(120, 48, 4), light * (250 - away * 50));
      }
    }
  }
  if (out)
  {
    adventSanta(out);
  }
  for (byte n = 0; n < 4; n++)
  {
    const int s = t - last - 16 - n * 11;
    if (s >= 0 && s < 42)
    {
      adventStar(s, n);
    }
  }
  endScene(334);
}
