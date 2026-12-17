// Дві снігові кулі

#define SNOWGLOBES_FLAKES 21
#define SNOWGLOBES_ALL 140 // Трусять усі три разом
const int SNOWGLOBES_SHAKE[] = {0, 12, 76}; // Коли трусять кожну
const byte SNOWGLOBES_ROOM[] = {0, 3, 4, 5, 5, 5, 5, 4, 2, 0}; // Скільки діодів від середини до скла у кожному ряду
// 0 - скло, 1 - відблиск, 2 і 3 - підставка
#define SNOWGLOBES_GLASS_W 13
const char SNOWGLOBES_GLASS[] PROGMEM =
  "....00000...."
  "..10.....00.."
  ".1.........0."
  "1...........0"
  "0...........0"
  "0...........0"
  "0...........0"
  ".0.........0."
  "..0.......0.."
  "..322222223..";
// Усередині: 0 - сніг, 1 - сніг у тіні, 2 - вікно, 3 - стіна, 4 - двері, 5 - зірка, 6-9 - лампочки, e - очі
#define SNOWGLOBES_INSIDE_W 11
const char SNOWGLOBES_HOUSE[] PROGMEM =
  "...000.n..."
  "..00R00n..."
  ".00RRRRR00."
  ".0RRRRRRR0."
  "..3223443.."
  "..3223443.."
  "...........";
const char SNOWGLOBES_SNOWMAN[] PROGMEM =
  "...05051..."
  "...00O01..."
  "B..RRRRR..B"
  ".B000K001B."
  "..000K001.."
  "..0000001..";
const char SNOWGLOBES_WAVE1[] PROGMEM =
  "...05051..B"
  "...00O01.B."
  "B..RRRRR.B."
  ".B000K001.."
  "..000K001.."
  "..0000001..";
const char SNOWGLOBES_WAVE2[] PROGMEM =
  "...05051B.."
  "...00O01.B."
  "B..RRRRR.B."
  ".B000K001.."
  "..000K001.."
  "..0000001..";
#define SNOWGLOBES_HAT_W 5
const char SNOWGLOBES_HAT[] PROGMEM =
  ".HHH."
  "HHHHH";
const char SNOWGLOBES_TREE[] PROGMEM =
  ".....G....."
  "....G6G...."
  "...GGGGG..."
  "...7GG8G..."
  "..GGG9GGG.."
  ".G6GGGG7GG."
  ".....b.....";
float snowglobesX[3][SNOWGLOBES_FLAKES], snowglobesY[3][SNOWGLOBES_FLAKES];
float snowglobesGoX[3][SNOWGLOBES_FLAKES], snowglobesGoY[3][SNOWGLOBES_FLAKES];

boolean snowglobesInside(int dx, int row)
{
  return row >= 1 && row < HEIGHT - 1 && abs(dx) <= SNOWGLOBES_ROOM[row];
}

// Сніжинка або дим у кулі: за скло не виходить, між двома рядами світить в обох. px - від середини кулі
void snowglobesDot(int middle, float px, float py, CRGB color)
{
  const int dx = roundf(px), row = floorf(py);
  for (byte i = 0; i < 2; i++)
  {
    if (snowglobesInside(dx, row + i))
    {
      mixPixel(middle + dx, row + i, color, i ? py - row : 1 - py + row);
    }
  }
}

// Сніжинки у кулі: злітають, кружляють і осідають. Повертає, яка частина вже лежить
float snowglobesWhirl(byte globe, int since)
{
  const float force = since < 0 ? 0 : since < 18 ? 1 : expf((18 - since) * 0.075f);
  byte lying = 0;
  for (byte i = 0; i < SNOWGLOBES_FLAKES; i++)
  {
    float &px = snowglobesX[globe][i], &py = snowglobesY[globe][i], &goX = snowglobesGoX[globe][i], &goY = snowglobesGoY[globe][i];
    if (sceneTime == 0)
    {
      px = i % 7 - 3;
      py = 1;
      goX = goY = 0;
    }
    if (since >= 0 && since < 18) // Струс розкидає їх по всій кулі
    {
      goX += random(-55, 56) / 100.0f;
      goY += random(-40, 56) / 100.0f;
    }
    if (force < 0.2f && py <= 1.2f)
    {
      py = 1;
      lying++;
      continue;
    }
    const float turn = (0.08f + i * 7 % 10 * 0.016f) * force * (i % 5 ? 1 : -0.6f); // У кожної своя швидкість
    const float wantX = -turn * (py - 5) * 1.4f + (1 - force) * (0.06f * sinf(sceneTime * 0.12f + i * 2) + (i * 7 % SNOWGLOBES_FLAKES * 0.36f - 4.5f - px) * 0.05f);
    const float wantY = turn * px * 0.75f - (0.075f + i % 4 * 0.025f) * (1.1f - force);
    goX += (wantX - goX) * 0.2f;
    goY += (wantY - goY) * 0.2f;
    px += goX;
    py += goY;
    const float room = sqrtf(px * px / 27 + (py - 5) * (py - 5) / 14.5f); // Скло не пускає
    if (room > 1 && py > 2)
    {
      px /= room;
      py = 5 + (py - 5) / room;
    }
    px = constrain(px, -4.6f, 4.6f);
    py = max(py, 1.0f);
  }
  return lying / (float)SNOWGLOBES_FLAKES;
}

void snowglobesFlakes(byte globe, int middle, boolean front)
{
  for (byte i = 0; i < SNOWGLOBES_FLAKES; i++)
  {
    if ((i % 4 == 0) == front && snowglobesY[globe][i] > 1.3f)
    {
      snowglobesDot(middle, snowglobesX[globe][i], snowglobesY[globe][i], front ? CRGB(130, 142, 176) : CRGB(88, 102, 146));
    }
  }
}

// Хуртовина: біла каламуть крутиться і ховає все, що всередині. part - від 0 до 1
void snowglobesStorm(byte globe, int middle, float part)
{
  const float turnSin = sinf(sceneTime * 0.3f), turnCos = cosf(sceneTime * 0.3f);
  for (int row = 1; row < HEIGHT - 1 && part > 0; row++)
  {
    for (int dx = -SNOWGLOBES_ROOM[row]; dx <= SNOWGLOBES_ROOM[row]; dx++)
    {
      const float u = dx * turnCos - (row - 5) * turnSin, v = dx * turnSin + (row - 5) * turnCos;
      const float cloud = constrain((inoise8(2000 + globe * 1500 + u * 105, 2000 + v * 105, sceneTime * 22) - 100) / 60.0f, 0.0f, 1.0f);
      mixPixel(middle + dx, row, mixColors(CRGB(3, 5, 16), CRGB(112, 124, 158), cloud * cloud), part);
    }
  }
}

void snowglobesScene()
{
  const CRGB snow = CRGB(90, 98, 120), shade = CRGB(34, 42, 78);
  startScene();
  const int t = sceneTime;
  const boolean swapped = t >= SNOWGLOBES_ALL + 18; // Капелюх і зірка помінялися місцями
  for (byte globe = 1; globe < 3; globe++)
  {
    const int first = t - SNOWGLOBES_SHAKE[globe], last = t - SNOWGLOBES_ALL;
    const int since = last < 0 ? first : last; // Кроків від останнього струсу
    const int8_t jiggle[] = {1, 1, 0, -1, -1, 0};
    const int left = (globe == 1 ? 8 : 24) + (since >= 0 && since < 18 ? jiggle[since % 6] : 0);
    const int middle = left + 6;
    const float lying = snowglobesWhirl(globe, since);
    const float awake = constrain((first - 26) / 8.0f, 0.0f, 1.0f);
    const float burst = awake * max(0.0f, 1 - abs(first - 38) / 14.0f); // Спалахує яскравіше, ніж потім горить
    const float light = awake * (0.8f + flicker(globe) * 0.2f);

    for (int dx = -3; dx <= 3; dx++) // Сніг на дні
    {
      dot(middle + dx, 1, mixColors(CRGB(12, 16, 34), CRGB(42, 50, 84), lying));
    }
    snowglobesFlakes(globe, middle, false);
    CRGB colors[10] = {snow, shade, mixColors(CRGB(4, 8, 30), CRGB(255, 150, 16), light), CRGB(104, 50, 14), CRGB(95, 0, 4)};
    if (globe == 0)
    {
      drawArt(SNOWGLOBES_HOUSE, SNOWGLOBES_INSIDE_W, left + 1, 1, false, colors);
      for (byte i = 0; i < 3 && awake > 0; i++) // Дим тягнеться під склом
      {
        const float way = fmodf(t * 0.022f + i / 3.0f, 1);
        snowglobesDot(middle, 2 - way * 6, 8 - max(0.0f, way - 0.6f) * 3, CRGB(105, 106, 120) % byte(255 * (1 - way * way) * awake));
      }
      for (int8_t dx = -3; dx <= 0; dx++)
      {
        glow(middle + dx, 1, colors[2], (dx == -1 || dx == -2 ? 110 : 45) * awake);
        glow(middle + dx, 4, CRGB(255, 120, 10), 130 * burst);
        glow(dx == -1 ? middle - 4 : middle, 2 + (dx & 1), CRGB(255, 120, 10), 90 * burst);
      }
    }
    if (globe == 1)
    {
      const boolean blink = t % 46 < 3;
      colors[5] = blink ? shade : CRGB(0, 0, 0);
      const boolean wave = (first > 20 && first < 76) || last > 34;
      drawArt(wave ? t / 5 % 2 ? SNOWGLOBES_WAVE1 : SNOWGLOBES_WAVE2 : SNOWGLOBES_SNOWMAN, SNOWGLOBES_INSIDE_W, left + 1, 1, false, colors);
    }
    if (globe == 2)
    {
      for (byte i = 6; i < 10; i++)
      {
        colors[i] = bulbColor(i - 6 + (i > 7)) % byte(50 + scale8(sin8(t * 7 + i * 70), 205));
      }
      drawArt(SNOWGLOBES_TREE, SNOWGLOBES_INSIDE_W, left + 1, 1, false, colors);
    }
    if (globe == (swapped ? 2 : 1))
    {
      drawArt(SNOWGLOBES_HAT, SNOWGLOBES_HAT_W, middle - 2 + (last > 50 ? (last / 9 % 2) * 2 - 1 : 0), 7, false, colors);
    }
    if (globe == (swapped ? 1 : 2)) // Зірка
    {
      const float shine = globe == 2 ? light : 0.8f + flicker(globe) * 0.2f;
      if (swapped)
      {
        fillBox(middle - 1, 7, 3, 1, snow);
      }
      dot(middle, 8, mixColors(CRGB(46, 22, 0), CRGB(255, 200, 60), shine));
      for (int8_t i = -2; i <= 2; i++)
      {
        glow(middle + i, 8, CRGB(255, 140, 10), i ? shine * (abs(i) == 1 ? 120 : 40) : 0);
        glow(middle + i, abs(i) == 1 ? 7 : 6, CRGB(255, 140, 10), globe == 2 && i ? burst * 170 : 0);
      }
    }
    const float storm = last < 0 ? 0.5f : 1.0f;
    snowglobesStorm(globe, middle, storm * min(since / 12.0f, (last < 0 ? 28 : 33) / 10.0f - since / 10.0f));
    snowglobesFlakes(globe, middle, true);
    const CRGB glass[] = {CRGB(5, 27, 58), CRGB(68, 98, 128), CRGB(132, 62, 0), CRGB(62, 26, 0)};
    drawArt(SNOWGLOBES_GLASS, SNOWGLOBES_GLASS_W, left, 0, false, glass);
  }
  drawFigure(SMALL_TREE, SMALL_TREE_W, 1, 0, false);
  drawFigure(SMALL_TREE, SMALL_TREE_W, 39, 0, false);
  endScene(248);
}
