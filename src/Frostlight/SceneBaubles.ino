// Кульки стукаються

#define BAUBLES_COUNT 5
#define BAUBLES_RADIUS 3.05f
#define BAUBLES_THREAD 6.5f // Від гілки до середини кульки
#define BAUBLES_SWING 0.76f // Найбільший розмах, радіани
#define BAUBLES_HALF 16     // Кроків від удару до удару
#define BAUBLES_DROP 286    // Останній удар струшує сніг з гілки
// Удари: крок, звідки прилетіло (0 - зліва, 1 - справа, 2 - з обох боків), скільки кульок
const int BAUBLES_HITS[][3] = {
  {34, 0, 1}, {50, 1, 1}, {66, 0, 1}, {82, 1, 1}, {98, 0, 1}, {114, 1, 1},
  {150, 0, 2}, {166, 1, 2}, {182, 0, 2}, {198, 1, 2},
  {238, 2, 2}, {254, 2, 2}, {270, 2, 2}, {BAUBLES_DROP, 2, 2}};
// Гілка: верхній ряд (W - сніг, цифра - лампочка) і голки під ним
const char BAUBLES_BRANCH[] PROGMEM =
  "GWWg0GgGWWG1gGgWWG2GgGWWWg3GgGWWG4gGgWWG0gW1G"
  "g.gg.Gg.gG...gG.gg.Gg.gG...gG.gg.Gg.gG..Gg..g";

float baublesX(byte ball)
{
  return 7.5f + ball * 7;
}

// Піднята кулька падає: 1 - нагорі, 0 - внизу
float baublesFall(int step)
{
  return cosf(constrain(step / (BAUBLES_HALF / 2.0f), 0.0f, 1.0f) * TURN / 4);
}

// Кути всіх кульок: вліво - від'ємні
void baublesAngles(int t, float *angles)
{
  float left = 0, right = 0;       // Крайні кульки
  float left2 = 0, right2 = 0;     // Їхні сусіди
  const int half = BAUBLES_HALF;
  if (t < 34)
  {
    left = t < 26 ? eased(3, 22) : baublesFall(t - 26);
  }
  else if (t < 122)
  {
    const float out = sinf((t - 34) % half * TURN / 2 / half);
    ((t - 34) / half % 2 ? left : right) = out;
  }
  else if (t < 150)
  {
    left = baublesFall(t - 142);
    left2 = eased(122, 138) * left;
  }
  else if (t < 206)
  {
    const float out = sinf((t - 150) % half * TURN / 2 / half);
    ((t - 150) / half % 2 ? left : right) = out;
    ((t - 150) / half % 2 ? left2 : right2) = out;
  }
  else if (t < 238)
  {
    left = left2 = baublesFall(t - 230);
    right = right2 = eased(206, 224) * left;
  }
  else
  {
    const float high[] = {1, 0.92f, 0.84f, 0.2f, 0.07f, 0, 0};
    left = right = left2 = right2 = high[(t - 238) / half] * sinf((t - 238) % half * TURN / 2 / half);
  }
  angles[0] = -left * BAUBLES_SWING;
  angles[1] = -left2 * BAUBLES_SWING;
  angles[2] = 0;
  angles[3] = right2 * BAUBLES_SWING;
  angles[4] = right * BAUBLES_SWING;
}

// Скляна кулька: світло зліва згори, темний край, відблиск, золота шапочка, нитка.
// flash - спалах від удару, snow - сніг зверху, від 0 до 1
void baublesBall(byte ball, float angle, float flash, float snow)
{
  const CRGB deep[] = {CRGB(34, 0, 1), CRGB(40, 14, 0), CRGB(0, 26, 4), CRGB(0, 4, 40), CRGB(34, 0, 14)};
  const CRGB body[] = {CRGB(255, 6, 0), CRGB(255, 126, 0), CRGB(0, 205, 24), CRGB(0, 62, 255), CRGB(255, 0, 110)};
  const float outX = sinf(angle), outY = cosf(angle);
  const float cx = baublesX(ball) + outX * BAUBLES_THREAD;
  const float cy = HEIGHT - 1 - outY * BAUBLES_THREAD;

  for (int py = ceilf(cy + outY * (BAUBLES_RADIUS + 0.6f)); py < HEIGHT; py++) // Нитка
  {
    const float px = baublesX(ball) - 0.5f + outX / outY * (HEIGHT - 1 - py);
    const float part = px - floorf(px);
    mixPixel(floorf(px), py, CRGB(62, 60, 64), 1 - part);
    mixPixel(floorf(px) + 1, py, CRGB(62, 60, 64), part);
  }
  for (int px = floorf(cx - 4); px <= cx + 4; px++)
  {
    for (int py = floorf(cy - 4); py <= cy + 5; py++)
    {
      const float dx = px - cx, dy = py - cy;
      const float along = dy * outY - dx * outX, across = dx * outY + dy * outX; // Уздовж нитки і впоперек
      mixPixel(px, py, CRGB(255, 150, 10), constrain(1.5f - fabsf(across), 0.0f, 1.0f) * constrain(1 - fabsf(along - BAUBLES_RADIUS - 0.45f), 0.0f, 1.0f));
      const float away = sqrtf(dx * dx + dy * dy);
      const float part = constrain(BAUBLES_RADIUS + 0.5f - away, 0.0f, 1.0f);
      if (part <= 0)
      {
        continue;
      }
      const float u = dx / BAUBLES_RADIUS, v = dy / BAUBLES_RADIUS;
      const float depth = sqrtf(max(0.0f, 1 - u * u - v * v));
      const float light = max(0.0f, -0.52f * u + 0.56f * v + 0.64f * depth);
      CRGB color = mixColors(deep[ball], body[ball], light * light * 1.15f + flash);
      const float shine = 1.25f - sqrtf((dx + 1.35f) * (dx + 1.35f) + (dy - 1.35f) * (dy - 1.35f));
      color = mixColors(color, CRGB(255, 225, 190), max(shine * 0.9f, flash * depth * 0.3f));
      if (dy > (px % 3 ? 1 : 2) - 0.2f) // Шапка снігу з нерівним краєм
      {
        color = mixColors(color, mixColors(CRGB(64, 80, 125), CRGB(175, 188, 218), light * 1.2f), snow);
      }
      mixPixel(px, py, color, part);
    }
  }
}

// Золота зірочка там, де стукнулося: спалахує і розлітається
void baublesSpark(int px, int since)
{
  const CRGB gold = CRGB(255, 150, 14);
  for (int py = 0; py < 5; py++) // Світло у щілині між кульками
  {
    glow(px, py, gold, max(0, 200 - since * 60));
  }
  const int reach = since / 2;
  const byte light = 255 - since * 26;
  if (since < 5)
  {
    glow(px, 6, CRGB(255, 220, 120), 255 - since * 40);
  }
  for (int8_t i = -1; i <= 1; i += 2)
  {
    if (since < 6)
    {
      glow(px + i * reach, 6, gold, light);
      glow(px, 6 + i * reach, gold, light);
    }
    if (since > 2)
    {
      glow(px + i * (reach - 1), 7, gold, light);
      glow(px + i * (reach - 1), 5, gold, light);
    }
  }
}

void baublesScene()
{
  startScene();
  const int t = sceneTime;
  const boolean shaken = t >= BAUBLES_DROP;
  for (byte i = 0; i < WIDTH * 2; i++) // Засніжена гілка з лампочками
  {
    const char letter = BAUBLES_BRANCH[i];
    const int px = i % WIDTH, py = HEIGHT - 1 - i / WIDTH;
    if (letter == '.')
    {
      continue;
    }
    CRGB color = letter == 'G' ? CRGB(0, 66, 10) : CRGB(0, 28, 4);
    if (letter == 'W' && t <= BAUBLES_DROP + px * 5 % 7) // Сніг лежить, поки не струсять
    {
      color = CRGB(88, 98, 132);
    }
    if (letter <= '9')
    {
      color = bulbColor(letter - '0') % byte(90 + scale8(sin8(t * 6 + px * 50), 165));
      glow(px, py - 1, color, 60);
    }
    dot(px, py, color);
  }

  worldShift = 2; // Дві кульки у лівій секції, три у правій: удар проходить крізь стіну
  float angles[BAUBLES_COUNT], flash[BAUBLES_COUNT] = {0, 0, 0, 0, 0};
  baublesAngles(t, angles);
  for (const int *hit : BAUBLES_HITS)
  {
    const int since = t - hit[0];
    if (since < 0 || since > 13)
    {
      continue;
    }
    for (byte ball = 0; ball < BAUBLES_COUNT; ball++) // Удар пробігає кульками
    {
      const int from = hit[1] == 0 ? hit[2] - 1 : hit[1] == 1 ? BAUBLES_COUNT - hit[2] : 2;
      const int way = hit[1] == 2 ? abs(ball - 2) : hit[1] == 0 ? ball - from : from - ball; // 0 і 1 - ті, що стукнулися
      const float late = since - max(0.0f, fabsf(way - 0.5f) - 0.5f) * 0.7f;
      flash[ball] = late < 0 ? 0 : max(flash[ball], (way == 0 || way == 1 ? 0.9f : 0.3f) * expf(-0.3f * late));
    }
  }
  for (byte ball = 0; ball < BAUBLES_COUNT; ball++)
  {
    baublesBall(ball, angles[ball], flash[ball], eased(BAUBLES_DROP + 7, BAUBLES_DROP + 14));
  }
  for (const int *hit : BAUBLES_HITS)
  {
    const int since = t - hit[0];
    if (since >= 0 && since < 9)
    {
      if (hit[1] != 1)
      {
        baublesSpark(hit[2] * 7 + 4, since);
      }
      if (hit[1] != 0)
      {
        baublesSpark((BAUBLES_COUNT - hit[2]) * 7 + 4, since);
      }
    }
  }
  worldShift = 0;
  if (shaken) // Сніг зсунувся з гілки
  {
    for (int px = 0; px < WIDTH; px++)
    {
      const int since = t - BAUBLES_DROP - px * 5 % 7;
      const boolean above = px > 4 && px < 39 && px % 7 != 4; // Унизу кулька
      const float py = HEIGHT - 1 - (0.03f + px % 3 * 0.006f) * since * since;
      if (since > 0 && py > (above ? 5 : 0))
      {
        addLight(px, py, CRGB(140, 152, 188));
      }
    }
    worldShift = 2;
    for (byte ball = 0; ball < BAUBLES_COUNT; ball++) // Шапочки по черзі зблискують, туди і назад
    {
      const int first = t - BAUBLES_DROP - 20 - ball * 3, second = t - BAUBLES_DROP - 36 - (BAUBLES_COUNT - 1 - ball) * 2;
      const int step = first >= 0 && first < 8 ? first : second;
      if (step >= 0 && step < 8)
      {
        const byte light = 64 * (4 - abs(step - 4));
        const int px = ball * 7 + 7;
        glow(px, 6, CRGB(120, 130, 150), light);
        glow(px + 1, 6, CRGB(120, 130, 150), light);
        glow(px - 1, 6, CRGB(200, 120, 30), light);
        glow(px + 2, 6, CRGB(200, 120, 30), light);
        glow(px - 2, 6, CRGB(120, 60, 8), light / 2);
        glow(px + 3, 6, CRGB(120, 60, 8), light / 2);
      }
    }
  }
  endScene(336);
}
