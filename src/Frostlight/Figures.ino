// Спільне для всіх сцен. Один виклик сцени - один крок.
// Фігурки намальовані буквами: рядок тексту - ряд діодів, буква - колір, крапка - прозоро.
// Arduino складає файли за абеткою, тому цей має бути між Effects і Scene...

// Матриця висить у двох секціях по три вікна, між секціями - стіна.
#define SECTION 21 // Стовпчиків у лівій секції, решта - у правій
#define WALL_W 4   // Скільки стовпчиків помістилося б за стіною
int wallW = 0;         // WALL_W - фігурки проходять за стіною, 0 - стіни для них нема
int wallAt = SECTION;  // Де починається стіна. Якщо картинку потім віддзеркалюють, то на стовпчик раніше
int worldShift = 0;    // Зсуває все, що малюють далі
int clipLeft = -99;    // Лівіше цього стовпчика не малює

// Стовпчик сцени -> стовпчик матриці. false - цього місця не видно
boolean onMatrix(int &px)
{
  px += worldShift;
  if (px >= wallAt)
  {
    if (px < wallAt + wallW)
    {
      return false;
    }
    px -= wallW;
  }
  return px >= 0 && px < WIDTH && px >= clipLeft;
}

void dot(int px, int py, CRGB color)
{
  if (onMatrix(px))
  {
    drawPixelXY(px, py, color);
  }
}

// Права секція дзеркально повторює ліву
void twinSection()
{
  for (int px = 0; px < SECTION; px++)
  {
    for (int py = 0; py < HEIGHT; py++)
    {
      leds[getPixelNumber(WIDTH - 2 - px, py)] = leds[getPixelNumber(px, py)]; // Права ширша, тому з краю лишається стовпчик
    }
  }
}

void resetWorld()
{
  wallW = worldShift = 0;
  wallAt = SECTION;
  clipLeft = -99;
}

CRGB figureColor(char letter)
{
  switch (letter)
  {
    case 'W': return CRGB(190, 200, 220); // Сніг, борода
    case 'w': return CRGB(45, 60, 100);   // Сніг у тіні
    case 'R': return CRGB(235, 0, 0);     // Червоний
    case 'r': return CRGB(75, 0, 4);      // Темно-червоний
    case 'S': return CRGB(230, 110, 50);  // Шкіра
    case 'B': return CRGB(125, 42, 5);    // Олень
    case 'L': return CRGB(185, 80, 18);   // Мордочка, оленя
    case 'p': return CRGB(235, 48, 28);   // Щоки
    case 'b': return CRGB(42, 12, 1);     // Темно-коричневий
    case 'T': return CRGB(200, 120, 40);  // Роги, мішок
    case 'O': return CRGB(255, 60, 0);    // Морква
    case 'Y': return CRGB(255, 150, 0);   // Золото
    case 'y': return CRGB(34, 15, 0);     // Темне золото
    case 'G': return CRGB(0, 80, 10);     // Ялинка
    case 'g': return CRGB(0, 30, 5);      // Ялинка у тіні
    case 'C': return CRGB(0, 90, 255);    // Блакитний
    case 'H': return CRGB(40, 22, 150);   // Капелюх
    case 'P': return CRGB(220, 0, 90);    // Рожевий
    case 'M': return CRGB(60, 66, 80);    // Метал
    default:  return CRGB(0, 0, 0);       // K - вимкнений діод
  }
}

#define SNOWMAN_W 11
const char SNOWMAN_REST[] PROGMEM =
  "....HHH...."
  "...HHHHH..."
  "...WWWWW..."
  "...WKWKW..."
  "...WWOOW..."
  "b..RRRRR..b"
  ".bWWWWWRWb."
  "..WWWKWWW.."
  "..WWWKWWW.."
  "...WWWWW...";
const char SNOWMAN_BLINK[] PROGMEM =
  "....HHH...."
  "...HHHHH..."
  "...WWWWW..."
  "...WwWwW..."
  "...WWOOW..."
  "b..RRRRR..b"
  ".bWWWWWRWb."
  "..WWWKWWW.."
  "..WWWKWWW.."
  "...WWWWW...";
const char SNOWMAN_WAVE1[] PROGMEM =
  "....HHH...."
  "...HHHHH..."
  "...WWWWW..b"
  "...WKWKW.b."
  "...WWOOW.b."
  "b..RRRRR.b."
  ".bWWWWWRW.."
  "..WWWKWWW.."
  "..WWWKWWW.."
  "...WWWWW...";
const char SNOWMAN_WAVE2[] PROGMEM =
  "....HHH...."
  "...HHHHH..."
  "...WWWWWb.."
  "...WKWKW.b."
  "...WWOOW.b."
  "b..RRRRR.b."
  ".bWWWWWRW.."
  "..WWWKWWW.."
  "..WWWKWWW.."
  "...WWWWW...";
#define SANTA_W 11
const char SANTA_FRONT[] PROGMEM =
  ".....RRR..."
  "....RRRRRW."
  "...WWWWW..."
  "...SKSKS..."
  "...WWSWW..."
  "..RWWWWWR.."
  ".RRRWWWRRR."
  ".S.KKYKK.S."
  "...RRRRR..."
  "...bb.bb...";
const char SANTA_CHEER[] PROGMEM =
  ".....RRR..."
  "S...RRRRRWS"
  "R..WWWWW..R"
  "RR.SKSKS.RR"
  ".R.WWSWW.R."
  ".RRWWWWWRR."
  "...RWWWR..."
  "...KKYKK..."
  "...RRRRR..."
  "...bb.bb...";
#define DEER_W 12
const char DEER_STAND[] PROGMEM =
  ".......T..T."
  ".......TT.T."
  "........TTT."
  ".......BBB.."
  ".......BKBBb"
  "wBBBBBBBB..."
  ".BBBBBBBB..."
  ".BBBBBBB...."
  ".B.b..b.B..."
  ".B.b..b.B...";
const char DEER_BACK[] PROGMEM =
  "..T..T......"
  "..T.TT......"
  "..TTT......."
  "...BBB......"
  ".bBBKB......"
  "wBB.BBBBB..."
  ".BBBBBBBB..."
  ".BBBBBBB...."
  ".B.b..b.B..."
  ".B.b..b.B...";
#define TREE_W 9
const char TREE[] PROGMEM =
  "........."
  "....G...."
  "...GGG..."
  "..gGGGg.."
  "...GGG..."
  "..GGGGG.."
  ".gGGGGGg."
  "..GGGGG.."
  ".GGGGGGG."
  "....b....";
#define SMALL_TREE_W 5
const char SMALL_TREE[] PROGMEM =
  "..w.."
  ".wgw."
  "..g.."
  ".wgw."
  "ggggg"
  "..b..";
#define GIFT_W 3
const char GIFT_BLUE[] PROGMEM = "CWC" "WWW" "CWC";

// ---------- спільне для всіх сцен ----------

uint16_t sceneTime = 0; // Крок сцени

// left, bottom - лівий нижній кут фігурки, mirror - повернути в інший бік
void drawFigure(const char *pixels, byte width, int left, int bottom, boolean mirror)
{
  const int height = strlen(pixels) / width;
  for (int row = 0; row < height; row++)
  {
    for (int i = 0; i < width; i++)
    {
      const char letter = pixels[row * width + i];
      if (letter != '.')
      {
        dot(left + (mirror ? width - 1 - i : i), bottom + height - 1 - row, figureColor(letter));
      }
    }
  }
}

// Додає світло до того, що вже намальовано. level - від 0 до 255
void glow(int px, int py, CRGB color, byte level)
{
  if (py < 0 || py >= HEIGHT || !onMatrix(px))
  {
    return;
  }
  color.nscale8_video(level);
  leds[getPixelNumber(px, py)] += color;
}

void drawStars()
{
  for (byte i = 0; i < 12; i++)
  {
    const byte light = sin8(sceneTime * (2 + i % 3) + i * 83);
    glow((i * 29 + 5) % WIDTH, HEIGHT - 1 - (i * 7 + i / 3) % 6, CRGB(120, 140, 200), light > 70 ? light / 3 : 20);
  }
}

#define FLAKES 16

void drawSnowfall()
{
  static byte flakeX[FLAKES];
  static int flakeY[FLAKES];
  for (byte i = 0; i < FLAKES; i++)
  {
    const byte layer = i % 3; // Далекі сніжинки темніші і повільніші
    flakeY[i] -= 5 + layer * 4;
    if (flakeY[i] < -32 || sceneTime == 0)
    {
      flakeX[i] = random(WIDTH);
      flakeY[i] = sceneTime == 0 ? random(HEIGHT * 32) : HEIGHT * 32;
    }
    // Сніжинка між двома рядами світить в обох, тому падає плавно
    const int row = (flakeY[i] + 32) / 32 - 1;
    const byte part = (flakeY[i] + 32) % 32 * 8;
    const CRGB color = CRGB(30 + layer * 35, 36 + layer * 38, 60 + layer * 45);
    glow(flakeX[i], row, color, 255 - part);
    glow(flakeX[i], row + 1, color, part);
  }
}

void drawGround()
{
  for (int i = 0; i < WIDTH; i++)
  {
    dot(i, 0, (i * 7 % 5 < 2) ? CRGB(34, 46, 78) : CRGB(52, 68, 108));
  }
}

#define SPARKS 36
int sparkX[SPARKS];
int sparkY[SPARKS];
byte sparkLife[SPARKS];
byte sparkHue[SPARKS];
byte nextSpark = 0;

void addSpark(int px, int py, byte life, byte sparkColor)
{
  nextSpark = (nextSpark + 1) % SPARKS;
  sparkX[nextSpark] = px;
  sparkY[nextSpark] = py;
  sparkLife[nextSpark] = life;
  sparkHue[nextSpark] = sparkColor;
}

// Колір іскри: 0 - біла, інакше - відтінок
void drawSparks(byte fade)
{
  for (byte i = 0; i < SPARKS; i++)
  {
    if (sceneTime == 0)
    {
      sparkLife[i] = 0;
    }
    if (sparkLife[i] == 0)
    {
      continue;
    }
    const CRGB color = sparkHue[i] ? CRGB(CHSV(sparkHue[i], 230, 255)) : CRGB(200, 210, 255);
    glow(sparkX[i], sparkY[i], color, scale8(sparkLife[i], random(120, 255)));
    sparkLife[i] = qsub8(sparkLife[i], fade);
  }
}

void startScene()
{
  if (loadingFlag)
  {
    loadingFlag = false;
    sceneTime = 0;
  }
  FastLED.clear();
}

void endScene(uint16_t length)
{
  resetWorld();
  sceneTime++;
  if (sceneTime >= length)
  {
    sceneTime = 0;
    fullTextFlag = true;
  }
}

// ---------- Великі обличчя ----------

#define FACE_W 13
const char FACE_SANTA[] PROGMEM =
  ".....RRRRR..."
  "...RRRRRRRR.."
  "..RRRRRRRRRWW"
  ".RRRRRRRRR.WW"
  ".WWWWWWWWWWW."
  "..SSSSSSSSS.."
  "..SSKSSSKSS.."
  "..ppSSRSSpp.."
  ".WWWWWWWWWWW."
  ".WWWWKKKWWWW.";
const char FACE_DEER[] PROGMEM =
  "T..T.....T..T"
  "TT.T.....T.TT"
  ".TTT.....TTT."
  "...TT...TT..."
  "bBB.BBBBB.BBb"
  "..BBBBBBBBB.."
  "...BKBBBKB..."
  "...BBBBBBB..."
  "....LLRLL...."
  "....LRRRL....";
const char FACE_SNOWMAN[] PROGMEM =
  "....HHHHH...."
  "....HHHHH...."
  "....RRRRR...."
  "..HHHHHHHHH.."
  "...WWWWWWW..."
  "..WWKWWWKWW.."
  "..WWWWOOOOO.."
  "..WKWWWWWKW.."
  "...WWKKKWW..."
  "....RRRRR....";

// who: 0 - Санта, 1 - олень, 2 - сніговик. look: куди дивиться, від -1 до 1
void drawFace(byte who, int left, int bottom, int look, boolean blink)
{
  const char *const faces[] = {FACE_SANTA, FACE_DEER, FACE_SNOWMAN};
  const char skin[] = {'S', 'B', 'W'};
  const byte eyes = who == 2 ? 4 : 3; // Висота очей
  drawFigure(faces[who], FACE_W, left, bottom, false);
  dot(left + 4, bottom + eyes, figureColor(skin[who]));
  dot(left + 8, bottom + eyes, figureColor(skin[who]));
  const CRGB eye = blink ? figureColor(who == 2 ? 'w' : 'b') : CRGB(0, 0, 0);
  dot(left + 4 + look, bottom + eyes, eye);
  dot(left + 8 + look, bottom + eyes, eye);
}

// Темний контур, щоб фігурка не зливалася з ефектом
void drawOutline(const char *pixels, byte width, int left, int bottom, boolean mirror)
{
  const int height = strlen(pixels) / width;
  for (int row = 0; row < height; row++)
  {
    for (int i = 0; i < width; i++)
    {
      if (pixels[row * width + i] != '.')
      {
        const int px = left + (mirror ? width - 1 - i : i);
        const int py = bottom + height - 1 - row;
        for (int8_t dx = -1; dx <= 1; dx++)
          for (int8_t dy = -1; dy <= 1; dy++)
            dot(px + dx, py + dy, CRGB(0, 0, 0));
      }
    }
  }
}

#define TURN 6.2831853f // Повний оберт у радіанах

CRGB spriteColor(char letter)
{
  switch (letter)
  {
    case 'N': return CRGB(205, 72, 6);    // Рудий
    case 'n': return CRGB(95, 24, 1);     // Темно-рудий
    case 'c': return CRGB(225, 150, 85);  // Кремовий
    case 'E': return CRGB(70, 230, 30);   // Зелене око
    case 'F': return CRGB(240, 60, 70);   // Рожевий ніс
    case 'I': return CRGB(90, 180, 255);  // Лід
    case 'i': return CRGB(14, 40, 80);    // Лід у тіні
    case 'Q': return CRGB(95, 102, 122);  // Сірий
    case 'q': return CRGB(26, 27, 40);    // Темно-сірий
    case 'A': return CRGB(235, 100, 8);   // Тепле світло
    case 'V': return CRGB(110, 0, 210);   // Фіолетовий
    case 'v': return CRGB(20, 8, 38);     // Темно-фіолетовий
    case 'u': return CRGB(80, 62, 66);    // Морда і ноги вівці
    case 'x': return CRGB(38, 16, 9);     // Стіна хати
    default:  return figureColor(letter);
  }
}

void drawSprite(const char *pixels, byte width, int left, int bottom, boolean mirror)
{
  const int height = strlen(pixels) / width;
  for (int row = 0; row < height; row++)
  {
    for (int i = 0; i < width; i++)
    {
      const char letter = pixels[row * width + i];
      if (letter != '.')
      {
        dot(left + (mirror ? width - 1 - i : i), bottom + height - 1 - row, spriteColor(letter));
      }
    }
  }
}

CRGB mixColors(CRGB from, CRGB to, float part)
{
  return blend(from, to, byte(constrain(part, 0.0f, 1.0f) * 255));
}

// Змішує колір з тим, що вже намальовано. part - від 0 (не видно) до 1
void mixPixel(int px, int py, CRGB color, float part)
{
  if (py < 0 || py >= HEIGHT || part <= 0 || !onMatrix(px))
  {
    return;
  }
  const int number = getPixelNumber(px, py);
  leds[number] = mixColors(leds[number], color, part);
}

// Круг з м'яким краєм. Центр і радіус можуть бути дробовими, тому рухається плавно
void drawDisc(float cx, float cy, float radius, CRGB color, float part)
{
  for (int px = floorf(cx - radius); px <= cx + radius + 1; px++)
  {
    for (int py = floorf(cy - radius); py <= cy + radius + 1; py++)
    {
      const float away = sqrtf((px - cx) * (px - cx) + (py - cy) * (py - cy));
      mixPixel(px, py, color, part * constrain(radius + 0.5f - away, 0.0f, 1.0f));
    }
  }
}

// Вогник між діодами: світло ділиться між сусідніми
void addLight(float cx, float cy, CRGB color)
{
  const int px = floorf(cx), py = floorf(cy);
  const float right = cx - px, up = cy - py;
  glow(px, py, color, 255 * (1 - right) * (1 - up));
  glow(px + 1, py, color, 255 * right * (1 - up));
  glow(px, py + 1, color, 255 * (1 - right) * up);
  glow(px + 1, py + 1, color, 255 * right * up);
}

// Яка частина відрізка часу минула: 0 до початку, 1 після кінця
float passed(int from, int to)
{
  return constrain((sceneTime - from) / (float)(to - from), 0.0f, 1.0f);
}

// Те саме, але з розгоном і гальмуванням
float eased(int from, int to)
{
  const float part = passed(from, to);
  return part * part * (3 - 2 * part);
}

// ---------- Дзвін ----------

// Дзвін висить на гілці: cx - середина, size - половина ширини, sway - нахил без удару, since - кроків після удару
void drawBell(float cx, float size, float sway, int since)
{
  const float high = size * 1.62f;
  const float angle = sway + (since < 200 ? 0.5f * expf(-0.045f * since) * sinf(since * 0.4f) : 0);
  const float flash = since < 200 ? expf(-0.14f * since) : 0;
  const float turnSin = sinf(angle), turnCos = cosf(angle);
  for (int px = cx - size - 3; px <= cx + size + 3; px++)
  {
    for (int py = 0; py < 9; py++)
    {
      const float dx = px - cx, dy = 8.6f - py;
      const float u = dx * turnCos - dy * turnSin, v = dx * turnSin + dy * turnCos;
      const float down = v / high;
      if (down < -0.1f || down > 1.3f)
      {
        continue;
      }
      const float half = size * (down < 0.3f ? 0.3f + down * 1.1f : 0.63f + 0.37f * (down - 0.3f) * (down - 0.3f) / 0.49f);
      const float part = constrain(half + 0.4f - fabsf(u), 0.0f, 1.0f) * constrain(high + 0.5f - v, 0.0f, 1.0f);
      if (part > 0)
      {
        const float shade = constrain(0.75f - u / half * 0.5f, 0.15f, 1.0f) * (down > 0.82f ? 1.15f : 0.85f);
        const CRGB gold = mixColors(CRGB(12, 3, 0), CRGB(112, 46, 1), shade);
        mixPixel(px, py, mixColors(gold, CRGB(255, 180, 50), flash), part);
      }
    }
  }
  const float clapper = angle * 2.4f;
  drawDisc(cx + sinf(clapper) * high * 0.9f, 8.6f - high - 0.4f, 0.6f, CRGB(150, 60, 0), 1);
}

// Як drawSprite(), але цифри 0-9 у малюнку - кольори самої сцени з масиву extra
CRGB artColor(char letter, const CRGB *extra)
{
  return letter >= '0' && letter <= '9' ? extra[letter - '0'] : spriteColor(letter);
}

void drawArt(const char *pixels, byte width, int left, int bottom, boolean mirror, const CRGB *extra)
{
  const int height = strlen(pixels) / width;
  for (int row = 0; row < height; row++)
  {
    for (int i = 0; i < width; i++)
    {
      const char letter = pixels[row * width + i];
      if (letter != '.')
      {
        dot(left + (mirror ? width - 1 - i : i), bottom + height - 1 - row, artColor(letter, extra));
      }
    }
  }
}

// Те саме, але фігурка повернута навколо точки (pivotX, pivotY) на матриці.
// left, bottom - де вона стояла б без повороту; angle у радіанах, додатний нахиляє верх праворуч
void drawTilted(const char *pixels, byte width, int left, int bottom, boolean mirror, float pivotX, float pivotY, float angle, const CRGB *extra)
{
  const int height = strlen(pixels) / width;
  const float turnSin = sinf(angle), turnCos = cosf(angle);
  for (int px = 0; px < WIDTH; px++)
  {
    for (int py = 0; py < HEIGHT; py++)
    {
      const float dx = px - pivotX, dy = py - pivotY;
      int i = roundf(pivotX + dx * turnCos - dy * turnSin - left);
      const int row = height - 1 - int(roundf(pivotY + dx * turnSin + dy * turnCos - bottom));
      if (i < 0 || i >= width || row < 0 || row >= height)
      {
        continue;
      }
      i = mirror ? width - 1 - i : i;
      const char letter = pixels[row * width + i];
      if (letter != '.')
      {
        dot(px, py, artColor(letter, extra));
      }
    }
  }
}

void fillBox(int left, int bottom, int width, int height, CRGB color)
{
  for (int px = left; px < left + width; px++)
  {
    for (int py = bottom; py < bottom + height; py++)
    {
      dot(px, py, color);
    }
  }
}

// Лампочки гірлянди по черзі: червона, золота, зелена, синя, рожева
CRGB bulbColor(int number)
{
  const CRGB colors[] = {CRGB(255, 0, 0), CRGB(255, 130, 0), CRGB(0, 200, 10), CRGB(0, 50, 255), CRGB(230, 0, 90)};
  return colors[number % 5];
}

// Ялинова гілка на весь ряд, лампочки по черзі розгораються і гаснуть
void drawFirRow(int py)
{
  for (int px = 0; px < WIDTH; px++)
  {
    dot(px, py, px * 3 % 5 < 3 ? CRGB(0, 62, 10) : CRGB(0, 26, 4));
    if (px % 5 == 2)
    {
      dot(px, py, bulbColor(px / 5) % byte(60 + scale8(sin8(sceneTime * 6 + px * 50), 195)));
    }
  }
}

// Плавне тремтіння, як у живого вогню: від 0 до 1. number - своє для кожного вогника
float flicker(int number)
{
  return constrain((inoise8(sceneTime * 55, number * 3000) - 50) / 155.0f, 0.0f, 1.0f);
}
