// Різдвяна вантажівка

// 0 - хром, 1 - фара, 2 - лампа на даху, 3 - скло, 4 - кабіна, 5 - темна лінія
#define TRUCK_CAB_W 12
const char TRUCK_CAB[] PROGMEM =
  "..2.2.2....."
  "0444444....."
  "0443RR34...."
  "0443SW334..."
  "044444444444"
  "044455554440"
  "044444444441"
  "000000000000";
// Малюнки на борту. 0-4 - лампочки ялинки, 5 - ніс оленя, 6 - зірка, 7 - зелень, 8 - очі
#define TRUCK_PICTURE_W 14
const char TRUCK_TREE[] PROGMEM =
  "......66......"
  ".....7077....."
  "....777727...."
  "...37777777..."
  "..7777177747.."
  ".774777777077.";
const char TRUCK_SANTA1[] PROGMEM =
  "...RRRRR......"
  "..RRRRRRWW..S."
  "..WWWWWWW..RR."
  "..SS8S8SS.RRR."
  "..WWWRWWWRRR.."
  ".RRWWWWWRRR...";
const char TRUCK_SANTA2[] PROGMEM =
  "...RRRRR......"
  "..RRRRRRWW...."
  "..WWWWWWW....S"
  "..SS8S8SS..RRR"
  "..WWWRWWWRRRR."
  ".RRWWWWWRRR...";
const char TRUCK_DEER[] PROGMEM =
  ".T.T......T.T."
  ".TTT......TTT."
  ".bbBBBBBBBBbb."
  "...B8BBBB8B..."
  "...BBB55BBB..."
  "....LL55LL....";
#define TRUCK_LENGTH 41
#define TRUCK_TRAILER 28
#define TRUCK_STOP 112  // Стала
#define TRUCK_GREET 238 // Вогники вітаються: двічі плавно спалахують усі разом
#define TRUCK_GO 258

// Колесо: темна шина, світлий ковпак і мітка, що обертається разом з дорогою
void truckWheel(int left, int way)
{
  const int8_t ring[][2] = {{1, 2}, {2, 1}, {1, 0}, {0, 1}};
  fillBox(left, 1, 3, 2, CRGB(0, 0, 0));
  for (byte i = 0; i < 4; i++)
  {
    dot(left + ring[i][0], ring[i][1], i == (way + 200) % 4 ? CRGB(62, 66, 82) : CRGB(5, 5, 9));
  }
  dot(left + 1, 1, CRGB(170, 178, 200));
}

// Наскільки точку освітлюють фари, від 0 до 1
float truckBeam(float px, float py, int front)
{
  const float away = px - front;
  if (away < 0 || away > 24)
  {
    return 0;
  }
  const float edge = 1.0f + away * 0.24f - fabsf(py - 3 + away * 0.03f);
  return constrain(edge, 0.0f, 1.0f) * (1 - away / 24);
}

// Стовпчики малюнка від from до to
void truckPicture(byte number, int left, byte from, byte to, float light)
{
  const int t = sceneTime;
  const boolean blink = t % 32 < 3;
  const CRGB extra[] = {
    bulbColor(t / 6), bulbColor(t / 6 + 1), bulbColor(t / 6 + 2), bulbColor(t / 6 + 3), bulbColor(t / 6 + 4),
    CRGB(130 + scale8(sin8(t * 12), 125), 0, 0), CRGB(255, 130 + scale8(sin8(t * 14), 70), 0), CRGB(0, 96, 12), blink ? CRGB(90, 34, 8) : CRGB(0, 0, 0)};
  const char *const pictures[] = {TRUCK_TREE, t / 5 % 2 ? TRUCK_SANTA1 : TRUCK_SANTA2, TRUCK_DEER};
  for (byte row = 0; row < 6; row++)
  {
    for (byte i = from; i < to; i++)
    {
      const char letter = pictures[number][row * TRUCK_PICTURE_W + i];
      dot(left + i, 8 - row, letter == '.' ? CRGB(1, 3, 16) : artColor(letter, extra) % byte(light * 255));
    }
  }
}

void truckTree(int left) // Ялинка край дороги
{
  drawFigure(TREE, TREE_W, left, 0, false);
  const byte bulbs[][2] = {{4, 7}, {3, 6}, {5, 5}, {3, 4}, {2, 3}, {6, 3}, {4, 2}, {2, 1}, {6, 1}};
  for (byte i = 0; i < 9; i++)
  {
    dot(left + bulbs[i][0], bulbs[i][1], bulbColor(i) % byte(60 + scale8(sin8(sceneTime * 7 + i * 70), 195)));
  }
  dot(left + 4, 9, CRGB(255, 150, 10));
  glow(left + 3, 9, CRGB(90, 50, 0), sin8(sceneTime * 8));
  glow(left + 5, 9, CRGB(90, 50, 0), sin8(sceneTime * 8));
}

void truckScene()
{
  startScene();
  const int t = sceneTime;
  const float rest = 1 - passed(0, TRUCK_STOP);
  const int gone = max(0, t - TRUCK_GO);
  const int left = roundf(2 - 60 * powf(rest, 1.6f) + 0.0095f * gone * gone);
  const int front = left + TRUCK_LENGTH;
  const float greet = t >= TRUCK_GREET && t < TRUCK_GREET + 32 ? 0.5f - 0.5f * cosf((t - TRUCK_GREET) * TURN / 16) : 0;

  for (int px = 0; px < WIDTH; px++) // Сніг на дорозі
  {
    dot(px, 0, px * 7 % 5 < 2 ? CRGB(18, 24, 42) : CRGB(28, 37, 60));
  }
  truckTree(1);
  for (int px = max(0, front); px < WIDTH; px++) // Світло фар
  {
    for (int py = 0; py < HEIGHT; py++)
    {
      glow(px, py, CRGB(110, 78, 26), 255 * truckBeam(px, py, front));
    }
  }
  for (byte i = 0; i < 26; i++) // Сніг, у світлі фар він спалахує
  {
    const float px = fmodf(i * 17.3f + 1.6f * sinf(t * 0.04f + i) + 90, 45);
    const float py = 10 - fmodf(t * (0.07f + i % 3 * 0.035f) + i * 3.7f, 11);
    const float light = truckBeam(px, py, front);
    addLight(px, py, mixColors(CRGB(40, 46, 70), CRGB(255, 225, 160), light * 1.6f));
  }

  for (byte i = 0; i < 4; i++) // Вихлоп і сніг з-під коліс
  {
    const int age = (t + i * 6) % 24;
    if (t < TRUCK_STOP - 10 || t > TRUCK_GO)
    {
      drawDisc(left - 1 - age * 0.3f, 1 + age * 0.08f, 0.6f + age * 0.06f, CRGB(90, 96, 115), 0.6f - age * 0.025f);
    }
  }

  // Причіп
  fillBox(left, 1, TRUCK_LENGTH, 1, CRGB(0, 0, 0)); // Тінь під машиною
  fillBox(left, 0, TRUCK_LENGTH, 1, CRGB(14, 18, 32));
  fillBox(left, 2, TRUCK_TRAILER, 8, CRGB(96, 0, 0));
  const int show = t - TRUCK_STOP;
  const byte number = show < 40 ? 0 : min(2, (show - 40) / 43 + 1);
  const int wipe = show < 40 ? 99 : (show - 40) % 43;
  const float light = t < TRUCK_STOP ? 0.45f : 0.45f + 0.55f * passed(TRUCK_STOP, TRUCK_STOP + 8);
  const int picture = left + 7;
  if (number > 0 && wipe < 7 && show < 126)
  {
    truckPicture(number - 1, picture, wipe * 2, TRUCK_PICTURE_W, light);
    truckPicture(number, picture, 0, wipe * 2, light);
  }
  else
  {
    truckPicture(number, picture, 0, TRUCK_PICTURE_W, light);
  }
  for (byte side = 0; side < 2; side++) // Золоті зірки обабіч малюнка
  {
    const int cx = left + (side ? 23 : 4);
    const CRGB gold = CRGB(255, 150, 0) % byte(120 + scale8(sin8(t * 9 + side * 128), 135));
    for (int8_t d = -1; d <= 1; d++)
    {
      dot(cx + d, 5, gold);
      dot(cx, 5 + d, gold);
    }
  }
  const int around = 2 * (TRUCK_TRAILER + 6);
  for (int i = 0; i < around; i++) // Лампочки біжать по краю
  {
    const int w = TRUCK_TRAILER;
    const int px = i < w ? i : i < w + 6 ? w - 1 : i < 2 * w + 6 ? 2 * w + 5 - i : 0;
    const int py = i < w ? 9 : i < w + 6 ? 8 - (i - w) : i < 2 * w + 6 ? 2 : 3 + i - 2 * w - 6;
    const boolean on = (i + 300 - t / 3) % 3 == 0;
    dot(left + px, py, on ? CRGB(255, 145, 0) : mixColors(CRGB(42, 17, 0), CRGB(255, 145, 0), greet));
  }

  // Кабіна
  const CRGB paint[] = {CRGB(78, 84, 98), CRGB(255, 220, 150), greet > 0.5f || t / 8 % 2 ? CRGB(255, 120, 0) : CRGB(120, 50, 0), CRGB(8, 46, 84), CRGB(172, 0, 0), CRGB(80, 0, 0)};
  drawArt(TRUCK_CAB, TRUCK_CAB_W, left + TRUCK_TRAILER + 1, 2, false, paint);
  dot(left + TRUCK_TRAILER, 2, paint[0]);
  const byte wheels[] = {2, 6, 25, 29, 36};
  for (byte wheel : wheels)
  {
    truckWheel(left + wheel, left);
  }
  endScene(332);
}
