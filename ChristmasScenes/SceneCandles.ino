// Ангел запалює свічки

#define CANDLES_COUNT 4
#define CANDLES_TOP 5 // Верхній ряд свічки, над ним ґніт
const byte CANDLES_X[CANDLES_COUNT] = {4, 16, 28, 40};
const int CANDLES_TOUCH[CANDLES_COUNT] = {50, 94, 136, 166}; // Коли зірочка торкається ґнота
#define CANDLES_AROUND 184 // Пролітає над усіма свічками туди і назад
#define CANDLES_TURN 218
// 0 - віск, 1 - віск у тіні, 2 - золота стрічка, 3 - вона ж у тіні
const char CANDLES_TABLE[] PROGMEM =
  "..00001.......00001.......00001.......00001.."
  "..00001.......00001.......00001.......00001.."
  "..00001.......00001.......00001.......00001.."
  "g.22223.g...g.22223g..L..g22223.g...g.22223.g"
  "GGG001GGgRGRgGG001GgGBLBGgG001GGgRGRgGG001GGG"
  "gGGgGGgGGGRGGgGgGGGgGLBLGgGGgGgGGGRGGGgGGgGGg";
// Ангел: 0 - крила, 1 - сукня, 2 - сукня у тіні, 3 - німб, 4 - волосся, 5 - обличчя
#define CANDLES_ANGEL_W 9
const char CANDLES_UP[] PROGMEM =
  "..33333.."
  "0..444..0"
  "0.4K5K4.0"
  "004555400"
  ".0011100."
  "...111..."
  "..11112.."
  ".1111122.";
const char CANDLES_MIDDLE[] PROGMEM =
  "..33333.."
  "...444..."
  "..4K5K4.."
  "004555400"
  "000111000"
  ".0011100."
  "..11112.."
  ".1111122.";
const char CANDLES_DOWN[] PROGMEM =
  "..33333.."
  "...444..."
  "..4K5K4.."
  "..45554.."
  ".0011100."
  "000111000"
  "001111200"
  "011111220";

float candlesPart(int t, int from, int to)
{
  const float part = constrain((t - from) / (float)(to - from), 0.0f, 1.0f);
  return part * part * (3 - 2 * part);
}

// Де середина ангела на кроці t
float candlesAngelX(int t)
{
  const int way[][2] = {{0, -4}, {36, 10}, {66, 10}, {86, 22}, {107, 22}, {127, 34}, {CANDLES_AROUND, 34}, {CANDLES_TURN, 10}, {CANDLES_TURN + 4, 10}, {268, 52}};
  byte i = 0;
  while (i < 8 && t >= way[i + 1][0])
  {
    i++;
  }
  const float part = min(1.0f, (t - way[i][0]) / (float)(way[i + 1][0] - way[i][0]));
  const float soft = i == 0 ? part * (2 - part) : i == 8 ? part * (1 + part) / 2 : part * part * (3 - 2 * part); // Влітає з розгону, вилітає, розганяючись
  return way[i][1] + (way[i + 1][1] - way[i][1]) * soft;
}

// У якій руці паличка: -1 - зліва, 1 - справа
int candlesSide(int t)
{
  return (t > 37 && t < 65) || (t > 85 && t < 107) || (t > 126 && t < 152) || (t >= CANDLES_AROUND && t < CANDLES_TURN) ? -1 : 1;
}

// Наскільки паличка опущена до ґнота, від 0 до 1
float candlesDip(int t)
{
  float dip = 0;
  for (int touch : CANDLES_TOUCH)
  {
    dip = max(dip, candlesPart(t, touch - 10, touch) * (1 - candlesPart(t, touch + 7, touch + 14)));
  }
  return dip;
}

int candlesAngelY(int t)
{
  return candlesDip(t) > 0.4f ? 1 : 2;
}

// Зірочка на паличці
void candlesStar(int t, float &px, float &py)
{
  const float dip = candlesDip(t);
  px = roundf(candlesAngelX(t)) + candlesSide(t) * (5 + dip);
  py = 8.6f + (CANDLES_TOP + 1.4f - 8.6f) * dip;
}

void candlesAngel(int t)
{
  const CRGB colors[] = {CRGB(140, 162, 205), CRGB(210, 148, 64), CRGB(130, 72, 18), CRGB(255, 205, 70), CRGB(178, 74, 4), CRGB(240, 124, 62)};
  const boolean still = candlesAngelX(t) == candlesAngelX(t + 1);
  const char *const flap[] = {CANDLES_UP, CANDLES_MIDDLE, CANDLES_DOWN, CANDLES_DOWN, CANDLES_MIDDLE, CANDLES_UP};
  const char *pixels = flap[t / (still ? 3 : 2) % 6];
  const int side = candlesSide(t), middle = roundf(candlesAngelX(t)), bottom = candlesAngelY(t);
  const int lean = candlesDip(t) > 0.4f || (!still && t > 8) ? side : 0; // Нахиляється до свічки і в польоті
  for (byte i = 0; i < CANDLES_ANGEL_W * 8; i++)
  {
    const byte row = i / CANDLES_ANGEL_W;
    if (pixels[i] != '.')
    {
      const boolean eye = pixels[i] == 'K';
      dot(middle - 4 + i % CANDLES_ANGEL_W + (row < 5 ? lean : 0), bottom + 7 - row, eye ? (t % 50 < 3 ? colors[4] : CRGB(46, 14, 10)) : artColor(pixels[i], colors));
    }
  }
  float px, py;
  candlesStar(t, px, py);
  const int hand = middle + lean + side * 4, handY = bottom + 4; // Рука з паличкою
  dot(hand - side * 2, handY - 1, colors[1]);
  dot(hand - side, handY, colors[1]);
  dot(hand, handY, colors[5]);
  for (float way = 0.3f; way < 0.9f; way += 0.2f)
  {
    mixPixel(roundf(hand + (px - hand) * way), roundf(handY + (py - handY) * way), CRGB(120, 66, 14), 0.7f);
  }
  const byte shine = 150 + scale8(sin8(t * 22), 105);
  drawDisc(px, py, 0.6f, CRGB(255, 225, 150), 1);
  for (int8_t i = -1; i <= 1; i += 2)
  {
    addLight(px + i, py, CRGB(170, 100, 16) % shine);
    addLight(px, py + i, CRGB(170, 100, 16) % shine);
  }
}

// Полум'я-крапля: світла середина, жовтогарячий край, червонуватий кінчик
void candlesFlame(byte number, float size, float wind)
{
  if (size <= 0)
  {
    return;
  }
  const float high = size * (3.0f + flicker(number) * 0.9f), bottom = CANDLES_TOP + 0.6f;
  const float lean = (flicker(number + 20) - 0.5f) * 0.8f + wind;
  for (int py = CANDLES_TOP + 1; py < HEIGHT; py++)
  {
    const float up = (py - bottom) / high;
    if (up > 1.15f)
    {
      break;
    }
    const float narrow = max(0.0f, 1 - up);
    const float half = (0.8f + size * 0.8f) * sqrtf(narrow) * (0.6f + 0.8f * min(up, 0.5f));
    for (int8_t dx = -3; dx <= 3; dx++)
    {
      const float away = fabsf(dx - lean * up * up);
      const float part = constrain(half + 0.5f - away, 0.0f, 1.0f) * constrain((1.15f - up) * 5, 0.0f, 1.0f);
      const CRGB edge = mixColors(CRGB(255, 92, 4), CRGB(220, 44, 0), up);
      mixPixel(CANDLES_X[number] + dx, py, mixColors(edge, CRGB(255, 190, 84), (half - away) * 1.3f + 0.15f - up * 0.35f), part);
    }
  }
}

void candlesScene()
{
  startScene();
  const int t = sceneTime;
  const float angelX = candlesAngelX(t);

  float size[CANDLES_COUNT], light[CANDLES_COUNT], all = 0;
  for (byte i = 0; i < CANDLES_COUNT; i++) // Вогник зачепився, виріс, трохи присів
  {
    const int touch = CANDLES_TOUCH[i];
    size[i] = 0.32f * passed(touch, touch + 3) + 0.86f * eased(touch + 9, touch + 24) - 0.18f * eased(touch + 24, touch + 38);
    light[i] = size[i] * (0.82f + flicker(i) * 0.18f);
    all += light[i] / CANDLES_COUNT;
  }
  const float gold = eased(CANDLES_TOUCH[3] + 10, CANDLES_TOUCH[3] + 50);

  for (byte i = 0; i < 9; i++) // Зорі тьмяніють, коли світлішає
  {
    glow((i * 29 + 5) % WIDTH, 9 - i * 7 % 4, CRGB(90, 105, 160), (20 + scale8(sin8(t * (2 + i % 3) + i * 83), 70)) * max(0.0f, 1 - all * 1.4f));
  }
  const CRGB colors[] = {CRGB(235, 4, 0), CRGB(120, 0, 3), CRGB(255, 140, 0), CRGB(130, 60, 4)};
  for (int px = 0; px < WIDTH; px++)
  {
    for (int py = 0; py < HEIGHT; py++)
    {
      float warm = 0; // Скільки світла доходить сюди від усіх свічок
      for (byte i = 0; i < CANDLES_COUNT; i++)
      {
        const float dx = px - CANDLES_X[i], dy = py - 7;
        warm += light[i] / (1 + (dx * dx + dy * dy * 1.3f) * 0.11f);
      }
      const float dx = px - angelX, dy = py - 5;
      const float near = 0.5f / (1 + (dx * dx + dy * dy) * 0.05f);
      const char letter = py <= CANDLES_TOP ? CANDLES_TABLE[(CANDLES_TOP - py) * WIDTH + px] : '.';
      if (letter != '.')
      {
        const float bright = min(1.0f, 0.16f + near + warm * 1.2f + gold * 0.1f);
        dot(px, py, artColor(letter, colors) % byte(255 * bright));
      }
      if (letter != '0' && letter != '1') // Віск лишається червоним
      {
        glow(px, py, CRGB(35, 16, 1), 255 * min(1.0f, warm * warm * 0.8f + gold * (0.2f + flicker(9) * 0.1f)));
      }
    }
  }
  for (byte i = 0; i < CANDLES_COUNT; i++)
  {
    dot(CANDLES_X[i], CANDLES_TOP + 1, CRGB(60, 34, 14)); // Ґніт
    const float away = CANDLES_X[i] - angelX;
    const float wind = (t > CANDLES_AROUND ? candlesSide(t) : 0) * max(0.0f, 1 - fabsf(away) / 8) * 1.1f; // Ангел пролітає - полум'я хилиться
    candlesFlame(i, size[i], wind);
  }
  candlesAngel(t);
  for (byte i = 0; i < CANDLES_COUNT; i++) // Спалах, коли зірочка торкнулася
  {
    const int since = t - CANDLES_TOUCH[i];
    if (since >= 0 && since < 9)
    {
      for (byte ray = 0; ray < 8; ray++)
      {
        const float reach = 0.6f + since * 0.36f;
        addLight(CANDLES_X[i] + cosf(ray * TURN / 8) * reach, CANDLES_TOP + 1.8f + sinf(ray * TURN / 8) * reach, CRGB(255, 170, 50) % byte(220 - since * 24));
      }
    }
  }
  for (byte i = 0; i < 76; i++) // Зоряний пил: у дорозі трохи, над свічками багато
  {
    const boolean many = i >= 30;
    const int born = many ? CANDLES_AROUND + (i - 30) * 9 / 5 : i * 6, age = t - born, life = many ? 70 : 20;
    if (age <= 0 || age >= life)
    {
      continue;
    }
    float px, py;
    candlesStar(born, px, py);
    py -= age * (0.06f + i % 4 * 0.025f);
    const int column = roundf(px + (many ? i * 5 % 7 - 3 : i % 3 - 1) * min(1.0f, age / 12.0f) + sinf(age * 0.1f + i) * 0.8f), row = floorf(py);
    const CRGB color = (i % 3 ? CRGB(255, 176, 44) : CRGB(255, 225, 190)) % byte((1 - age / (float)life) * (70 + scale8(sin8(age * 24 + i * 60), 185)));
    glow(column, row + 1, color, 255 * (py - row));
    glow(column, row, color, 255 * (1 - py + row));
  }
  endScene(320);
}
