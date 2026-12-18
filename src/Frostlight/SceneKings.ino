// Три царі йдуть за зіркою

// 0 - верблюд, 1 - він же в тіні, 2 - плащ, 3 - плащ у тіні, 4 - обличчя, 5 - борода, 6 - дар
#define KINGS_RIDER_W 11
const char KINGS_RIDER[] PROGMEM =
  "..Y.Y.Y...."
  "..YYYYY...."
  "...4K4....."
  "...555....."
  ".0.2222...."
  "0002222...."
  "00002200...";
#define KINGS_NECK_W 4
const char KINGS_NECK[] PROGMEM =
  ".00."
  ".000"
  ".0.."
  ".0.."
  "00..";
#define KINGS_WALK_W 8
const char KINGS_WALK1[] PROGMEM =
  ".Y.Y.Y.."
  ".YYYYY.."
  "..4K4..."
  "..555..."
  ".22222.."
  ".222244W"
  ".2222266"
  "3222222."
  "32222.2.";
const char KINGS_WALK2[] PROGMEM =
  ".Y.Y.Y.."
  ".YYYYY.."
  "..4K4..."
  "..555..."
  ".22222.."
  ".222244W"
  ".2222266"
  ".322222."
  ".32.222.";
const char KINGS_KNEEL[] PROGMEM =
  ".Y.Y.Y.."
  ".YYYYY.."
  "..4K4..."
  "..555..."
  ".22222.."
  "3222244W"
  "32222266";
const char KINGS_BOW[] PROGMEM =
  "..Y.Y.Y."
  "..YYYYY."
  "...4K4.."
  ".22555.."
  "3222244W"
  "32222266";
#define KINGS_PALM_W 9
const char KINGS_PALM[] PROGMEM =
  "..gg.gg.."
  ".gGGgGGg."
  "gG.GbG.Gg"
  "g..gbg..g"
  "....b...."
  "....b...."
  "...b....."
  "...b....."
  "..bbb....";
#define KINGS_MARY_W 5
const char KINGS_MARY[] PROGMEM =
  ".00.."
  "0S0.."
  "0000."
  "0000S"
  "00000";
#define KINGS_JOSEPH_W 4
const char KINGS_JOSEPH[] PROGMEM =
  ".33."
  ".S3."
  ".322"
  "S222"
  ".222";
#define KINGS_MANGER_W 5
const char KINGS_MANGER[] PROGMEM =
  ".YSY."
  "TYYYT"
  ".T.T.";
#define KINGS_TURN 134  // Камера лишає караван і біжить уперед
#define KINGS_STOP 212  // Камера біля стаєнки
#define KINGS_STABLE 26 // Лівий край стаєнки на екрані

// Камера у світі: 1 діод за 3 кроки - хода верблюдів, вони поволі наздоганяють зірку
float kingsCamera(int t)
{
  if (t <= KINGS_TURN)
  {
    return t / 3.0f - 1 - 23 * passed(0, 118);
  }
  const float from = KINGS_TURN / 3.0f - 24, to = from + 58;
  const float length = KINGS_STOP - KINGS_TURN, s = min(1.0f, (t - KINGS_TURN) / length);
  return from + s * (1 - s) * (1 - s) * length / 3 + s * s * (3 - 2 * s) * (to - from); // Розганяється і плавно стає
}

// Темний обідок, щоб фігурка не зливалася з хвостом зірки і пальмою
void kingsShadow(const char *pixels, byte width, int left, int bottom)
{
  const int height = strlen(pixels) / width;
  for (int i = 0; i < height * width; i++)
  {
    if (pixels[i] != '.')
    {
      fillBox(left + i % width - 1, bottom + height - 2 - i / width, 3, 3, CRGB(0, 0, 0));
    }
  }
}

// Верблюд з царем: left - лівий край, phase - фаза ходи в обертах
void kingsCamel(int left, float phase, const CRGB *colors)
{
  if (left < -KINGS_RIDER_W || left >= WIDTH)
  {
    return;
  }
  const int bob = cosf(phase * 2 * TURN) < 0;           // Ноги разом - спина вище
  const int nod = cosf(phase * 2 * TURN - 1.4f) < 0;    // Голова киває трохи пізніше
  kingsShadow(KINGS_RIDER, KINGS_RIDER_W, left, 2 + bob);
  kingsShadow(KINGS_NECK, KINGS_NECK_W, left + 7, 2 + nod);
  const int8_t hips[] = {3, 8, 1, 6};
  for (byte i = 0; i < 4; i++) // Спершу дальні ноги, потім ближні: верблюд ступає обома ногами одного боку
  {
    const float whole = phase + (i < 2 ? 0.5f : 0), step = whole - floorf(whole);
    const boolean lifted = step > 0.5f;
    const float foot = lifted ? step * 8 - 6 : 2 - step * 8;
    const int high = 2 + bob;
    for (int py = step > 0.6f && step < 0.9f ? 1 : 0; py < high; py++)
    {
      dot(left + hips[i] + roundf(foot * (high - py) / (high + 1)), py, colors[i < 2 ? 1 : 0]);
    }
  }
  drawArt(KINGS_NECK, KINGS_NECK_W, left + 7, 2 + nod, false, colors);
  drawArt(KINGS_RIDER, KINGS_RIDER_W, left, 2 + bob, false, colors);
}

// Зірка на цілих діодах. open - від 0 (мала) до 1 (велика, з довгими променями)
void kingsStar(int cx, int cy, float open, int t)
{
  for (byte i = 0; i < 8; i++)
  {
    const int8_t way[][2] = {{1, 0}, {0, 1}, {-1, 0}, {0, -1}, {1, 1}, {-1, 1}, {-1, -1}, {1, -1}};
    const float twinkle = sinf(t * 0.22f + i * 2.4f);
    const float length = i == 3 ? 2 : i < 4 ? 2 + (3.6f + 0.6f * twinkle) * open : 0.5f + (2.1f + 0.5f * twinkle) * open;
    for (int s = 1; s < length + 1; s++)
    {
      const float light = constrain(length + 1 - s, 0.0f, 1.0f) * (1 - (s - 1) / (length + 1.5f)) * (i < 4 ? 1 : 0.8f);
      mixPixel(cx + way[i][0] * s, cy + way[i][1] * s, s == 1 && i < 4 ? CRGB(255, 170, 50) : CRGB(255, 130, 10), light);
    }
  }
  dot(cx, cy, CRGB(255, 225, 150));
}

// Хвіст зірки: м'яка золота смуга від (cx, cy) під кутом angle
void kingsTail(float cx, float cy, float angle, float length, float light, int t)
{
  for (float s = 2; s < length; s += 0.5f)
  {
    const float part = 1 - s / length;
    const float wave = sinf(s * 0.5f - t * 0.2f) * 0.4f * (s / length);
    const CRGB color = mixColors(CRGB(130, 34, 0), CRGB(255, 140, 15), part) % byte(light * part * (100 + 30 * sinf(s * 1.7f + t * 0.5f)));
    for (int8_t side = -1; side <= 1; side++)
    {
      const float away = wave + side * 0.9f * part;
      addLight(cx + cosf(angle) * s - sinf(angle) * away, cy + sinf(angle) * s + cosf(angle) * away, side ? color % byte(110) : color);
    }
  }
}

void kingsStable(int left, float warm, int t)
{
  const CRGB colors[] = {CRGB(0, 60, 255), CRGB(0, 0, 0), CRGB(170, 105, 28), CRGB(85, 26, 2)};
  const float glowing = warm * (0.85f + 0.15f * sinf(t * 0.16f));
  for (int i = 0; i < 19; i++)
  {
    const int top = abs(i - 9) > 6 ? 4 : 5;
    for (int py = 0; py < top; py++)
    {
      const float away = sqrtf((i - 9) * (i - 9) * 0.55f + (py - 2) * (py - 2));
      const CRGB inside = mixColors(CRGB(4, 2, 1), CRGB(54, 20, 2), glowing * constrain(1 - away / 5, 0.0f, 1.0f)); // Тепле світло від ясел
      dot(left + i, py, i == 1 || i == 17 ? CRGB(40, 15, 2) : i == 0 || i == 18 ? CRGB(0, 0, 0) : inside);
    }
    dot(left + i, top, CRGB(88, 36, 5));
  }
  drawArt(KINGS_MARY, KINGS_MARY_W, left + 2, 0, false, colors);
  drawArt(KINGS_JOSEPH, KINGS_JOSEPH_W, left + 12, 0, false, colors);
  drawArt(KINGS_MANGER, KINGS_MANGER_W, left + 7, 0, false, colors);
  addLight(left + 9, 2, CRGB(60, 80, 70) % byte(255 * glowing)); // Дитя
  for (int8_t i = -1; i <= 1; i++)
  {
    glow(left + 9 + i, 3 - abs(i), CRGB(130, 64, 8), 255 * glowing);
  }
}

void kingsScene()
{
  const CRGB skin = CRGB(230, 110, 50), camel = CRGB(172, 78, 18), shade = CRGB(62, 24, 4);
  const CRGB colors[][7] = {
    {camel, shade, CRGB(205, 0, 0), CRGB(78, 0, 2), skin, CRGB(150, 155, 165), CRGB(255, 150, 0)},
    {camel, shade, CRGB(98, 0, 180), CRGB(34, 0, 66), skin, CRGB(85, 32, 4), CRGB(0, 150, 255)},
    {camel, shade, CRGB(0, 125, 27), CRGB(0, 42, 8), CRGB(112, 42, 12), CRGB(52, 16, 3), CRGB(230, 0, 90)}};
  startScene();
  const int t = sceneTime;
  const float camera = kingsCamera(t);
  drawStars();
  for (int px = 0; px < WIDTH; px++) // Далекі і ближні дюни
  {
    const float far = 1.6f + 1.5f * sinf((px + camera * 0.4f) * 0.16f) + 0.5f * sinf((px + camera * 0.4f) * 0.37f);
    for (int py = 0; py < far; py++)
    {
      mixPixel(px, py, CRGB(20, 8, 6), far - py);
    }
    const int sand = floorf(px + camera + 1000);
    dot(px, 0, sand * 7 % 5 < 2 ? CRGB(36, 15, 3) : CRGB(52, 22, 4));
  }
  const int lead = floorf(t / 3.0f - camera);   // Перший верблюд
  const int palm = floorf(21 - camera);
  drawFigure(KINGS_PALM, KINGS_PALM_W, palm, 0, false);
  if (palm < lead + 8) // Караван минає пальму, вона губиться в темряві
  {
    for (int px = palm; px < palm + KINGS_PALM_W; px++)
    {
      for (int py = 1; py < HEIGHT; py++)
      {
        mixPixel(px, py, CRGB(0, 0, 0), (lead + 8 - palm) / 9.0f);
      }
    }
  }

  const float stop = eased(KINGS_STOP - 14, KINGS_STOP + 20);
  const float open = eased(KINGS_STOP - 4, KINGS_STOP + 26);
  const int starX = t < KINGS_TURN ? roundf(34 + 6 * eased(0, 118)) : roundf(40 - 5 * eased(KINGS_TURN, KINGS_STOP));
  const int starY = stop > 0.5f ? 8 : 7;
  const float tail = 1 - 0.93f * eased(KINGS_STOP + 16, KINGS_STOP + 44); // Хвіст опускається на стаєнку і стає променем
  kingsStable(floorf(KINGS_STABLE + kingsCamera(KINGS_STOP) - camera), 0.3f + 0.7f * open, t);
  kingsTail(starX, starY, (173 + 97 * stop) * TURN / 360, 21 - 13 * stop, tail, t);
  kingsStar(starX, starY, open, t);

  if (t < KINGS_STOP) // Караван
  {
    for (byte i = 0; i < 3; i++)
    {
      kingsCamel(lead - i * 12, t / 24.0f + i * 0.31f, colors[i]);
    }
  }
  for (byte i = 0; i < 3; i++) // Царі йдуть до стаєнки пішки і стають на коліна
  {
    const int s = t - KINGS_STOP + 14, home = 21 - i * 10; // Перший - біля стаєнки, двоє - у лівій секції
    const int arrive = 64;
    if (s < 0)
    {
      continue;
    }
    if (s < arrive)
    {
      drawArt(s / 5 % 2 ? KINGS_WALK1 : KINGS_WALK2, KINGS_WALK_W, home - 30 + s * 30 / arrive, s / 5 % 2, false, colors[i]);
      continue;
    }
    const int bend = s - arrive - 4 - i * 9;
    const char *pose = bend < 0 ? KINGS_WALK2 : bend < 12 || bend > 30 ? KINGS_KNEEL : KINGS_BOW;
    drawArt(pose, KINGS_WALK_W, home, 0, false, colors[i]);
  }
  endScene(340);
}
