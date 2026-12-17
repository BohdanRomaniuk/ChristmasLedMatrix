// Різдвяний светр

const char DEER_WALK1[] PROGMEM =
  ".......T..T."
  ".......TT.T."
  "........TTT."
  ".......BBB.."
  ".......BKBBb"
  "wBBBBBBBB..."
  ".BBBBBBBB..."
  ".BBBBBBB...."
  ".B.b..b.B..."
  "B..b..b..B..";
const char DEER_WALK2[] PROGMEM =
  ".......T..T."
  ".......TT.T."
  "........TTT."
  ".......BBB.."
  ".......BKBBb"
  "wBBBBBBBB..."
  ".BBBBBBBB..."
  ".BBBBBBB...."
  ".b.B..B.b..."
  "b..B..B..b..";
#define SWEATER_DEER_W 11
const char SWEATER_STAND[] PROGMEM =
  "W.W..W....."
  ".WW.WW....."
  "..WWW......"
  "WWWWW.....W"
  ".W.WWWWWWWW"
  "....WWWWWW."
  "....W.W.W.W"
  "....W.W.W.W";
const char SWEATER_TROT1[] PROGMEM =
  "W.W..W....."
  ".WW.WW....."
  "..WWW.....W"
  "WWWWW.....W"
  ".W.WWWWWWWW"
  "....WWWWWW."
  "...WW...WW."
  "..W..W.W..W";
const char SWEATER_TROT2[] PROGMEM =
  "W.W..W....."
  ".WW.WW....."
  "..WWW......"
  "WWWWW.....W"
  ".W.WWWWWWWW"
  "....WWWWWW."
  "....WW..WW."
  "....W.W.W.W";
const char SWEATER_TROT3[] PROGMEM =
  "W.W..W....."
  ".WW.WW....."
  "..WWW......"
  "WWWWW....WW"
  ".W.WWWWWWW."
  "....WWWWWW."
  ".....WWWW.."
  "....WW..WW.";
#define SWEATER_TREE_W 7
const char SWEATER_TREE[] PROGMEM =
  "...W..."
  "..WWW.."
  "...W..."
  "..WWW.."
  ".WWWWW."
  "..WWW.."
  "WWWWWWW"
  "...W...";
#define SWEATER_STAR_W 7
const char SWEATER_STAR1[] PROGMEM =
  "...W..."
  ".W.W.W."
  "..WWW.."
  "WWWWWWW"
  "..WWW.."
  ".W.W.W."
  "...W..."
  ".......";
const char SWEATER_STAR2[] PROGMEM =
  "......."
  "...W..."
  "..WWW.."
  ".WWWWW."
  "..WWW.."
  "...W..."
  "......."
  ".......";
#define SWEATER_SANTA_W 9
const char SWEATER_SANTA1[] PROGMEM =
  "...RRR..."
  "...RRRRW."
  "..WWWWW.."
  "...SKSS.."
  "SRWSWWW.."
  ".RWWWWR.."
  "SRRRRRR.."
  "..KYKKK.."
  "..RRRRR.."
  "..bb.bb..";
const char SWEATER_SANTA2[] PROGMEM =
  "...RRR..."
  "...RRRR.."
  "..WWWWW.W"
  "...SKSS.."
  "SRWSWWW.."
  ".RWWWWR.."
  "SRRRRRR.."
  "..KYKKK.."
  "..RRRRR.."
  "...bbb...";
#define SWEATER_FIRST 17 // Скільки стовпчиків уже вив'язано на початку
#define SWEATER_EDGE 30  // Тут Санта в'яже, доки светр не дійде до лівого краю
#define SWEATER_DONE 84  // Светр готовий
#define SWEATER_RUN 100  // Вив'язані олені оживають
#define SWEATER_STOP 190 // Оббігли довкола і стали на місця
#define SWEATER_PULL 216 // Хтось тягне за нитку
#define SWEATER_GONE 272 // Светр розпущено
#define SWEATER_WALK 284 // Рудольф відходить, а Санта вертається
// Візерунок: 0 - червона нитка, 1 - біла, 2 - зелена, 3 - золота, 4 - бліда, 5 - сніг
byte sweaterPattern[WIDTH][HEIGHT];

// Колір петлі. Сусідні петлі трохи світліші й темніші, як у справжньої в'язки
CRGB sweaterStitch(int px, int py)
{
  const CRGB wool[] = {CRGB(67, 0, 6), CRGB(116, 111, 107), CRGB(0, 96, 12), CRGB(200, 98, 0), CRGB(56, 38, 40), CRGB(92, 86, 88)};
  const byte light = ((px + py) % 2 ? 255 : 185) - (px * 31 + py * 17) % 4 * 10;
  return wool[sweaterPattern[px][py]] % light;
}

// Вплітає фігурку у візерунок. Що зайшло за край, виходить з другого боку, як на справжньому светрі
// lift - на скільки рядів вона піднята або опущена
void sweaterKnit(const char *pixels, byte width, int left, int lift, byte wool)
{
  for (byte i = 0; i < width * 8; i++)
  {
    const int py = 8 - i / width + lift;
    if (pixels[i] != '.' && py > 0 && py < HEIGHT - 1)
    {
      sweaterPattern[(left + i % width + WIDTH * 2) % WIDTH][py] = wool;
    }
  }
}

// Складає візерунок цього кроку: ялинки, зірка, два олені, сніг
void sweaterDesign()
{
  const char *const trot[] = {SWEATER_TROT1, SWEATER_TROT2, SWEATER_TROT3, SWEATER_TROT2};
  const int t = sceneTime;
  const boolean alive = t >= SWEATER_RUN && t < SWEATER_STOP;
  memset(sweaterPattern, 0, sizeof(sweaterPattern));
  for (int px = 0; px < WIDTH; px++)
  {
    sweaterPattern[px][0] = sweaterPattern[px][HEIGHT - 1] = px % 2 * 4;
  }
  for (byte i = 0; alive && i < 18; i++) // Вив'язаний сніг падає по рядах, між ним мерехтять золоті петлі
  {
    if (i < 13)
    {
      sweaterPattern[(i * 17 + 5) % WIDTH][8 - (t / 4 + i * 3) % 8] = 5;
    }
    else if ((t / 5 + i * 2) % 5 < 3)
    {
      sweaterPattern[(i * 9 + 22) % WIDTH][i % 3 * 2 + 4] = 3;
    }
  }
  // Поки олені бігають, ялинки ховаються вниз, а зірка - вгору
  const int away = 9 * (passed(SWEATER_RUN - 10, SWEATER_RUN + 3) - passed(SWEATER_STOP - 1, SWEATER_STOP + 11));
  sweaterKnit(SWEATER_TREE, SWEATER_TREE_W, 1, -away, 2);
  sweaterKnit(t >= SWEATER_DONE && t / 6 % 3 == 0 ? SWEATER_STAR2 : SWEATER_STAR1, SWEATER_STAR_W, 24, away, 3);
  const int way = alive ? (t - SWEATER_RUN) / 2 : 0;
  const boolean scared = t > SWEATER_PULL + 8;
  for (byte i = 0; i < 2; i++)
  {
    sweaterKnit(alive || scared ? trot[(t / 3 + i) % 4] : SWEATER_STAND, SWEATER_DEER_W, (i ? 33 : 9) - way, 0, 1);
  }
}

// Світлова хвиля пробігає готовим светром
byte sweaterShine(int px, int py)
{
  const int wave = (sceneTime - SWEATER_DONE) * 5 - px - py * 2;
  return wave >= 0 && wave < 6 ? 110 : 0;
}

// Показує перші columns стовпчиків від shift. В останньому з них є лише stitches нижніх петель
void sweaterPaint(int columns, int shift, int stitches)
{
  for (int px = 0; px < columns; px++)
  {
    for (int py = 0; py < (px == columns - 1 ? stitches : HEIGHT); py++)
    {
      dot(shift + px, py, sweaterStitch(px, py));
      glow(shift + px, py, CRGB(160, 120, 90), sweaterShine(px, py));
    }
  }
}

void sweaterNeedle(int fromX, int fromY, int toX, int toY)
{
  for (int px = toX; px <= fromX; px++)
  {
    dot(px, roundf(toY + (fromY - toY) * (px - toX) / (float)(fromX - toX)), CRGB(110, 160, 220));
  }
}

// Санта в'яже: edge - стовпчик, де росте светр
void sweaterSanta(int edge)
{
  const int click = sceneTime / 3 % 2;
  const int left = edge + 5;
  for (int8_t dx = -2; dx <= 2; dx++) // Клубок крутиться
  {
    for (int8_t dy = -1; dy <= 2; dy++)
    {
      if (abs(dx) < 2 || dy == 0 || dy == 1)
      {
        const boolean light = (dx + dy * 2 + sceneTime / 2 + 100) % 4 == 0;
        dot(edge + 3 + dx, 1 + dy, light ? CRGB(255, 90, 70) : CRGB(200, 0, 18));
      }
    }
  }
    drawFigure(click ? SWEATER_SANTA1 : SWEATER_SANTA2, SWEATER_SANTA_W, left, 0, false);
  sweaterNeedle(left, 3, edge - 2, click ? 8 : 7);
  sweaterNeedle(left, 5, edge - 2, click ? 4 : 5);
}

// Рудольф дивиться ліворуч. worn - скільки стовпчиків светра вже на ньому, від хвоста
void sweaterRudolph(const char *pose, int left, int worn)
{
  drawFigure(pose, DEER_W, left, 0, true);
  for (byte i = 1; i <= worn && i < 10; i++)
  {
    for (byte py = 2; py < 5; py++)
    {
      if (pose[(9 - py) * DEER_W + i] == 'B')
      {
        const boolean white = py == 3 && i % 2;
        dot(left + DEER_W - 1 - i, py, white ? CRGB(170, 165, 155) : CRGB(215, 0, 8));
      }
    }
  }
  const int nose = left + (pose == DEER_BACK ? 10 : 0);
  dot(nose, 5, CRGB(150 + scale8(sin8(sceneTime * 12), 105), 0, 0));
  glow(nose + (pose == DEER_BACK ? 1 : -1), 5, CRGB(70, 0, 0), sin8(sceneTime * 12));
}

void sweaterScene()
{
  startScene();
  const int t = sceneTime;
  const int home = 31; // Тут Рудольф стояв за светром
  if (t >= SWEATER_PULL)
  {
    drawSnowfall();
  }
  sweaterDesign();
  if (t < SWEATER_DONE)
  {
    const int columns = SWEATER_FIRST + t / 3;
    const int edge = max(SWEATER_EDGE, columns);
    sweaterPaint(columns, edge - columns, 4 + t % 3 * 3);
    sweaterSanta(edge);
  }
  else if (t < SWEATER_PULL)
  {
    const int s = t - SWEATER_PULL + 14;
    const boolean tug = s >= 0 && s % 7 < 3; // Хтось смикає
    sweaterPaint(WIDTH, tug, HEIGHT);
  }
  else if (t < SWEATER_GONE)
  {
    const float part = passed(SWEATER_PULL, SWEATER_GONE);
    const int columns = WIDTH * (1 - part * (0.55f + 0.45f * part));
    const int end = abs(t * 3 % 18 - 9); // Петля, що саме розпускається
    sweaterRudolph(DEER_STAND, home, (home - 1 - columns) / 3);
    fillBox(0, 0, columns + 1, HEIGHT, CRGB(0, 0, 0));
    sweaterPaint(columns, 0, end);
    for (int px = columns; px < home + 3; px++) // Нитка тягнеться до Рудольфа
    {
      const float way = (px - columns) / (float)(home + 3 - columns);
      const float wave = sinf(px * 0.75f + t * 0.7f) * 1.6f * sinf(way * TURN / 2);
      dot(px, roundf(end + (3 - end) * way + wave), CRGB(230, 0, 18));
    }
  }
  else
  {
    const int step = constrain((t - SWEATER_WALK) * 2 / 3, 0, 21);
    const boolean walks = step > 0 && step < 21;
    const char *pose = walks ? (t / 4 % 2 ? DEER_WALK1 : DEER_WALK2) : t / 5 % 6 ? DEER_BACK : DEER_STAND; // Милується светром
    sweaterRudolph(pose, home - step, 9);
    if (t < SWEATER_WALK + 30)
    {
      drawFigure(t / 3 % 2 ? SWEATER_SANTA1 : SWEATER_SANTA2, SWEATER_SANTA_W, 49 - (t - SWEATER_WALK) / 2, 0, false);
    }
    else
    {
      drawFigure(t / 6 % 2 ? SANTA_CHEER : SANTA_FRONT, SANTA_W, 33, 0, false); // А йому личить!
    }
  }
  endScene(340);
}
