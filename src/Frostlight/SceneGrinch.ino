// Ґрінч

// Цифри у малюнках: 0, 1 - хутро і його тінь, 2 - очі, 3 - зіниці, 4 - шапка, 5 - її хутро, 6 - зуби, 7 - серце
#define GRINCH_W 17
const char GRINCH_HEAD[] PROGMEM = // У шапці Санти, щоб його не впізнали
  "....4444444455..."
  "..5555555555555.."
  "...10000000001..."
  "..1000000000001.."
  ".100000000000001."
  ".100000000000001."
  "10000000000000001"
  "10000000000000001"
  ".100000000000001."
  "...10000000001...";
#define GRINCH_HAND_W 5
const char GRINCH_REACH[] PROGMEM = // Тягнеться, пальці розчепірені
  "..000"
  ".000."
  "0.0.0";
const char GRINCH_GRIP[] PROGMEM = // Вчепився в бант
  "..000"
  "0000."
  "0.00.";
#define GRINCH_TREE_W 9
const char GRINCH_TREE[] PROGMEM =
  "....G...."
  "...GGG..."
  "..GGgGG.."
  "...GGG..."
  "..GGGGG.."
  ".GGgGGgG."
  "GGGGGGGGG"
  "....b....";
const char GRINCH_GIFT1[] PROGMEM = "Y.Y" "RYR" "YYY" "RYR";
const char GRINCH_GIFT2[] PROGMEM = ".W.W." "CCWCC" "WWWWW" "CCWCC";
const char GRINCH_GIFT3[] PROGMEM = ".Y." "PYP" "YYY" "PYP";
#define GRINCH_NOTE_W 3
const char GRINCH_NOTE[] PROGMEM = ".YY" ".Y." "YY.";
#define GRINCH_HEART_W 7
const char GRINCH_HEART1[] PROGMEM = "..7.7.." "..777.." "...7...";
const char GRINCH_HEART2[] PROGMEM = ".77.77." ".77777." "..777.." "...7...";
const char GRINCH_HEART3[] PROGMEM = ".77.77." "7777777" "7777777" ".77777." "..777.." "...7...";

// Обличчя. mood: 0 - хитрий, 1 - здивований, 2 - добрий. look - куди дивиться, від -1 до 1.
// grin - усмішка, від 0 до 1: розповзається, а з 0,6 показує зуби. narrow - примружився
void grinchFace(int left, int bottom, byte mood, int look, float grin, boolean narrow, const CRGB *colors)
{
  const CRGB dark = CRGB(0, 0, 0);
  drawArt(GRINCH_HEAD, GRINCH_W, left, bottom, false, colors);
  for (byte side = 0; side < 2; side++) // Очі 3 x 2, зіниці червоні
  {
    const int eye = left + (side ? 11 : 3);
    for (byte i = 0; i < 3; i++)
    {
      dot(eye + i, bottom + 4, colors[2]);
      dot(eye + i, bottom + 5, narrow ? colors[1] : colors[2]);
    }
    dot(eye + 1 + look, bottom + 4, colors[3]);
    if (!narrow)
    {
      dot(eye + 1 + look, bottom + 5, colors[3]);
    }
  }
  const int8_t brows[][5] = {{7, 7, 6, 6, 6}, {9, 7, 7, 7, 9}, {6, 7, 7, 7, 9}}; // Ряд кожної точки брови від краю, 9 - немає
  for (byte i = 0; i < 5; i++)
  {
    if (brows[mood][i] < 9)
    {
      dot(left + 2 + i, bottom + brows[mood][i], dark);
      dot(left + 14 - i, bottom + brows[mood][i], dark);
    }
  }
  dot(left + 7, bottom + 3, colors[1]); // Ніс
  dot(left + 8, bottom + 3, dark);
  dot(left + 9, bottom + 3, colors[1]);
  if (mood == 1) // Рот округлився
  {
    fillBox(left + 7, bottom + 1, 3, 2, dark);
  }
  else if (mood == 2) // Добра усмішка і рум'янець
  {
    fillBox(left + 6, bottom + 1, 5, 1, dark);
    dot(left + 5, bottom + 2, dark);
    dot(left + 11, bottom + 2, dark);
    fillBox(left + 2, bottom + 2, 2, 1, spriteColor('F'));
    fillBox(left + 13, bottom + 2, 2, 1, spriteColor('F'));
  }
  else if (grin < 0.6f) // Губи розтягуються і загинаються вгору
  {
    const int half = 2 + roundf(grin / 0.6f * 4);
    fillBox(left + 8 - half + 1, bottom + 1, half * 2 - 1, 1, dark);
    if (grin > 0.2f)
    {
      dot(left + 8 - half, bottom + 2, dark);
      dot(left + 8 + half, bottom + 2, dark);
    }
  }
  else // На все обличчя, із зубами, кутики аж до очей
  {
    fillBox(left + 3, bottom + 2, 11, 1, dark);
    fillBox(left + 4, bottom + 1, 9, 1, dark);
    fillBox(left + 5, bottom + 1, 7, 1, colors[6]);
    fillBox(left + 5, bottom, 7, 1, dark);
    dot(left + 3, bottom + 3, dark);
    dot(left + 13, bottom + 3, dark);
    if (grin > 0.8f)
    {
      dot(left + 2, bottom + 4, dark);
      dot(left + 14, bottom + 4, dark);
    }
  }
}

void grinchScene()
{
  startScene();
  const int t = sceneTime;
  const int left = 28, gap = 24; // Обличчя і серце в правій секції
  const byte grown = t < 260 ? 0 : t < 276 ? 1 : 2; // Скільки разів серце вже виросло
  const int since = t - 244 - grown * 16;
  const CRGB heart = mixColors(CRGB(235, 0, 20) % byte(190 + scale8(sin8(t * 10), 65)), CRGB(255, 190, 200), since < 8 ? (8 - since) / 8.0f : 0);
  const CRGB colors[] = {CRGB(24, 100, 0), CRGB(5, 28, 0), CRGB(255, 215, 20), CRGB(255, 0, 0), CRGB(220, 0, 0), CRGB(170, 180, 200), CRGB(150, 140, 70), heart};
  drawStars();
  drawSnowfall();
  drawGround();

  // Ялинка: вогники мерехтять, а коли вона співає - біжать і світять щосили
  drawArt(GRINCH_TREE, GRINCH_TREE_W, 0, 1, false, colors);
  const byte bulbs[][2] = {{4, 7}, {3, 5}, {5, 5}, {2, 4}, {6, 4}, {1, 3}, {4, 3}, {7, 3}, {3, 2}, {6, 2}};
  const float joy = passed(214, 224);
  for (byte i = 0; i < 10; i++)
  {
    const byte twinkle = 60 + scale8(sin8(t * 7 + i * 85), 195), chase = (t / 2 + 10 - i) % 10 < 4 ? 255 : 110;
    dot(bulbs[i][0], bulbs[i][1], bulbColor(i) % byte(twinkle + (chase - twinkle) * joy));
  }
  dot(4, 9, CRGB(255, 150, 0) % byte(170 + scale8(sin8(t * 9), 85))); // Зірка

  // Подарунки і рука: що за лівою секцією - не видно
  wallW = WIDTH;
  const char *const gifts[] = {GRINCH_GIFT1, GRINCH_GIFT2, GRINCH_GIFT3};
  const byte widths[] = {3, 5, 3};
  const int homes[] = {18, 13, 10}, grips[] = {18, 14, 10}, taken[] = {120, 150, 180}, gone[] = {134, 164, 198};
  const int out = 22; // Рука за стіною
  const int16_t way[][2] = {{110, out}, {120, 18}, {123, 18}, {134, out}, {138, out}, {150, 14}, {153, 14}, {164, out}, {167, out}, {180, 10}, {183, 10}, {198, out}, {999, out}};
  int tip = out;
  for (byte i = 0; i + 1 < sizeof(way) / sizeof(way[0]); i++)
  {
    if (t >= way[i][0] && t < way[i + 1][0])
    {
      tip = roundf(way[i][1] + (way[i + 1][1] - way[i][1]) * eased(way[i][0], way[i + 1][0]));
    }
  }
  for (byte i = 0; i < 3; i++)
  {
    int at = homes[i];
    if (t >= 300) // Виїжджають з-за стіни назад
    {
      at += roundf(12 * (1 - eased(300, 324)));
    }
    else if (t >= gone[i])
    {
      continue;
    }
    else if (t >= taken[i])
    {
      at += tip - grips[i];
    }
    drawArt(gifts[i], widths[i], at, 1, false, colors);
  }
  if (tip < out)
  {
    const boolean holds = (t >= taken[0] && t < gone[0]) || (t >= taken[1] && t < gone[1]) || (t >= taken[2] && t < gone[2]);
    for (int px = tip + 5; px < SECTION; px++) // Довга рука з-за стіни
    {
      dot(px, 6, px % 3 ? colors[0] : colors[1]);
    }
    drawArt(holds ? GRINCH_GRIP : GRINCH_REACH, GRINCH_HAND_W, tip, 4, false, colors);
  }

  // Ялинка співає: нотки летять до Ґрінча
  wallW = WALL_W;
  for (byte i = 0; i < 3; i++)
  {
    const int s = t - 216 - i * 9;
    if (s >= 0 && s < 27)
    {
      drawArt(GRINCH_NOTE, GRINCH_NOTE_W, 5 + s, 6 + roundf(sinf(s * 0.45f + i * 2) * 1.4f), false, colors);
    }
  }
  wallW = 0;

  // Ґрінч визирає, хитро всміхається, а потім добрішає
  if (t >= 16)
  {
    int bottom = t < 58 ? roundf(-10 + 6 * eased(16, 34)) : roundf(-4 + 4 * eased(58, 66));
    if (t >= 200 && t < 214 && (t - 200) / 3 % 2) // Хихоче
    {
      bottom++;
    }
    const int8_t looks[] = {0, 1, 1, 0, -1, -1};
    const int look = t < 58 ? looks[constrain((t - 30) / 5, 0, 5)] : t < 296 ? -1 : 0;
    const byte mood = t >= 296 ? 2 : t >= 232 ? 1 : 0;
    const float grin = t < 214 ? eased(70, 100) : 1 - eased(218, 232);
    grinchFace(left, bottom, mood, look, grin, t >= 80 && t < 226, colors);
  }

  // Серце росте втричі
  if (t >= 244)
  {
    const char *const hearts[] = {GRINCH_HEART1, GRINCH_HEART2, GRINCH_HEART3};
    drawArt(hearts[grown], GRINCH_HEART_W, gap - 3, 4 - grown, false, colors);
    if (since == 0)
    {
      for (byte i = 0; i < 5 + grown * 3; i++)
      {
        addSpark(gap + random(-4, 5), random(1, 9), 220, 0);
      }
    }
  }
  drawSparks(16);
  endScene(370);
}
