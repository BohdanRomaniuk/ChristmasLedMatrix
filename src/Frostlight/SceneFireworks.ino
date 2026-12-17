// Різдвяний феєрверк

// Попередня картинка не зникає одразу, а гасне: за вогниками лишаються сліди
void startTrails(byte fade)
{
  if (loadingFlag || sceneTime == 0)
  {
    startScene();
    return;
  }
  fadeToBlackBy(leds, NUM_LEDS, fade);
}

#define BURST_W 9
const char BURST_STAR[] PROGMEM =
  "....Y...."
  "....Y...."
  "...YYY..."
  "YYYYYYYYY"
  ".YYYYYYY."
  "..YYYYY.."
  "..YYYYY.."
  ".YYY.YYY."
  ".Y.....Y.";
const char BURST_TREE[] PROGMEM =
  "....Y...."
  "....E...."
  "...EEE..."
  "..EERE..."
  "...EEE..."
  "..EEEYE.."
  ".EECEEEE."
  "EEEEERECE"
  "....b....";
const char BURST_FLAKE[] PROGMEM =
  "....I...."
  ".I..I..I."
  "..I.I.I.."
  "...III..."
  "IIIIWIIII"
  "...III..."
  "..I.I.I.."
  ".I..I..I."
  "....I....";
const char BURST_BELL[] PROGMEM =
  "....R...."
  "...YYY..."
  "..YYYYY.."
  "..YYYYY.."
  "..YYYYY.."
  ".YYYYYYY."
  ".YYYYYYY."
  "YYYYYYYYY"
  "....O....";
const char BURST_GIFT[] PROGMEM =
  ".YY...YY."
  "..YY.YY.."
  "RRRYYYRRR"
  "RRRYYYRRR"
  "YYYYYYYYY"
  "RRRYYYRRR"
  "RRRYYYRRR"
  "RRRYYYRRR"
  "RRRYYYRRR";
const char BURST_HEART[] PROGMEM =
  "........."
  ".RR...RR."
  "RRRR.RRRR"
  "RRRRRRRRR"
  "RRRRRRRRR"
  ".RRRRRRR."
  "..RRRRR.."
  "...RRR..."
  "....R....";
// Залп: крок пуску / 2, середина, фігура: 0 - зірка, 1 - ялинка, 2 - сніжинка, 3 - дзвін, 4 - подарунок, 5 - серце, 9 - золота верба
#define BURSTS 14
const byte BURST[BURSTS][3] = {
  {0, 8, 0}, {17, 33, 2}, {36, 14, 1}, {57, 6, 3}, {63, 34, 4}, {82, 10, 9},
  {85, 33, 9}, {89, 10, 0}, {91, 33, 0},
  {112, 4, 1}, {114, 15, 0}, {118, 27, 4}, {120, 38, 1}, {144, 33, 9}};
#define BURST_RISE 16 // Кроків від пуску до вибуху

void drawBurst(const byte *burst, int t)
{
  const char *const shapes[] = {BURST_STAR, BURST_TREE, BURST_FLAKE, BURST_BELL, BURST_GIFT, BURST_HEART};
  const float cx = burst[1], cy = 5;
  if (t < 0)
  {
    return;
  }
  if (t < BURST_RISE) // Ракета
  {
    const float left = 1 - t / (float)BURST_RISE;
    addLight(cx + sinf(t * 0.9f) * 0.3f, cy - (cy + 1) * left * left, CRGB(255, 140, 50));
    return;
  }
  t -= BURST_RISE;
  if (t < 3)
  {
    drawDisc(cx, cy, 1 + t * 0.8f, CRGB(255, 235, 200), 1 - t * 0.3f);
  }
  if (burst[2] == 9)
  {
    const int life = 46;
    const float spread = 1 - expf(-0.2f * (t + 1)), light = 1 - t / (float)life;
    for (byte i = 0; i < 27 && t < life; i++)
    {
      const byte ring = i < 15 ? 0 : i < 23 ? 1 : 2;
      const float angle = i * TURN / (ring == 0 ? 15 : ring == 1 ? 8 : 4) + ring * 0.4f + cx * 0.37f;
      const float radius = 7.5f * (ring == 0 ? 1 : ring == 1 ? 0.6f : 0.25f);
      const CRGB color = CRGB(255, 120, 14) % scale8(light * 255, light < 0.5f ? random8(60, 255) : 255);
      addLight(cx + cosf(angle) * radius * spread, cy + 1 + sinf(angle) * radius * 0.7f * spread - 0.004f * t * t, color);
    }
    return;
  }
  const int hold = 34, life = hold + 18; // Фігурка тримається, а тоді осипається
  if (t >= life)
  {
    return;
  }
  const char *pixels = shapes[burst[2]];
  const float spread = 1 - expf(-0.42f * (t + 1));
  for (int i = 0; i < BURST_W * 9; i++)
  {
    if (pixels[i] == '.')
    {
      continue;
    }
    const int8_t dx = i % BURST_W - 4, dy = 4 - i / BURST_W;
    CRGB color = spriteColor(pixels[i]);
    if (t < 10) // Спершу все сліпуче біле
    {
      color = mixColors(CRGB(255, 220, 170), color, t / 10.0f);
    }
    else if (random8() < 14) // Мерехтить
    {
      color = CRGB(255, 225, 180);
    }
    if (t < 10)
    {
      addLight(cx + dx * spread, cy + dy * spread, color);
      continue;
    }
    if (t < hold)
    {
      dot(cx + dx, cy + dy, color);
      continue;
    }
    const float fall = t - hold, own = (i * 37 % 10) / 10.0f;
    const float light = 1 - fall / (life - hold);
    addLight(cx + dx * (1 + fall * 0.012f), cy + dy - (0.02f + own * 0.02f) * fall * fall * 0.6f, color % scale8(light * 255, random8(40, 255)));
  }
}

void fireworksScene()
{
  startTrails(150);
  for (byte i = 0; i < BURSTS; i++)
  {
    drawBurst(BURST[i], sceneTime - BURST[i][0] * 2);
  }
  endScene(336);
}
