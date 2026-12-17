// Пряникові чоловічки тікають

#define GINGERBREAD_W 13
const char GINGERBREAD_STAND[] PROGMEM = // Обличчя домальовує код
  "....00000...."
  "...0000000..."
  "...0000000..."
  "...0000000..."
  "....00000...."
  ".01000200010."
  ".01000000010."
  "....00300...."
  "...110.011..."
  "...00...00...";
const char GINGERBREAD_UP[] PROGMEM =
  "....00000...."
  "...0000000..."
  "00.0000000.00"
  "11.0000000.11"
  "000.00000.000"
  ".00000200000."
  "...0000000..."
  "....00300...."
  "...110.011..."
  "...00...00...";
const char GINGERBREAD_WAVE[] PROGMEM = // Ліва рука вгорі, права нога вбік
  "....00000...."
  "...0000000..."
  "00.0000000..."
  "11.0000000..."
  "000.00000...."
  ".0000020000.."
  "...000000010."
  "....00300.10."
  "...110.0011.."
  "...00.....00.";
const char GINGERBREAD_SQUASH[] PROGMEM =
  "............."
  "....00000...."
  "...0000000..."
  "...0000000..."
  "...0000000..."
  "....00000...."
  ".01000200010."
  "01.0000000.10"
  "...1100011..."
  "..000...000..";
const char GINGERBREAD_RUN1[] PROGMEM = // Біжить ліворуч, ноги домальовує код
  "....00000...."
  "...0000000..."
  "...0000000..."
  "10.0000000..."
  "100.00000...."
  ".000020000..."
  "...000000001."
  "....00300..1.";
const char GINGERBREAD_RUN2[] PROGMEM =
  "....00000...."
  "...0000000..."
  "...0000000..."
  "...0000000.01"
  "....00000.001"
  "...000020000."
  ".100000000..."
  ".1..00300....";
const char GINGERBREAD_LEGS1[] PROGMEM = // Широкий крок, ноги зійшлися, ноги під тулубом
  "..000...000.."
  ".11.......11.";
const char GINGERBREAD_LEGS2[] PROGMEM =
  "...000.000..."
  "...11...11...";
const char GINGERBREAD_LEGS3[] PROGMEM =
  "....00000...."
  ".....1.11....";
#define GINGERBREAD_TREE_W 7
const char GINGERBREAD_TREE[] PROGMEM =
  "...Y..."
  "...G..."
  "..G7G.."
  ".GGGGG."
  "..8GG.."
  ".GGG9G."
  "GG7GGGG"
  ".GGGG8."
  "GG9GGGG"
  "...n...";
const CRGB GINGERBREAD_COLORS[] = {
  CRGB(150, 55, 8),    // 0 - тісто
  CRGB(185, 190, 200), // 1 - глазур
  CRGB(235, 0, 0),     // 2, 3 - ґудзики
  CRGB(0, 160, 15),
  CRGB(205, 0, 85),    // 4, 5, 6 - мішечок: тканина, смужки, носик
  CRGB(185, 130, 155),
  CRGB(120, 135, 160)};
// Що і коли малює глазур: стовпчик, ряд, колір (4 - око), крок. Правий мішечок робить те саме дзеркально
const byte GINGERBREAD_ICING[][4] = {
  {2, 4, 1, 26}, {2, 3, 1, 31}, {3, 1, 1, 42}, {4, 1, 1, 47}, {6, 4, 2, 60}, {4, 7, 4, 74}, {4, 6, 1, 84}, {5, 5, 1, 90}, {6, 5, 1, 96}};
#define GINGERBREAD_DROPS 9

// Де носик мішечка: чекає на своїй точці, потім пливе до наступної
void gingerbreadBag(int left, boolean right)
{
  const int t = sceneTime;
  if (t < 16 || t > 114)
  {
    return;
  }
  float px = -5, py = 11; // Прилітає згори збоку
  for (byte i = 0; i < GINGERBREAD_DROPS; i++)
  {
    const byte *drop = GINGERBREAD_ICING[i];
    const int from = i ? GINGERBREAD_ICING[i - 1][3] + 4 : 16;
    const float part = eased(from, drop[3]);
    const float down = right && i == 4 ? 2 : drop[1]; // Правий ставить зелений ґудзик нижче
    px += (drop[0] - px) * part;
    py += (down - py) * part;
  }
  const float away = eased(101, 114);
  px += (-9 - px) * away;
  py += (12 - py) * away;
  const float tip = right ? left + GINGERBREAD_W - 1 - px : left + px;
  const float angle = constrain(1.0f - py * 0.12f, 0.12f, 0.9f), turnSin = sinf(angle), turnCos = cosf(angle); // Унизу тримають крутіше, біля обличчя майже рівно
  for (int lx = 0; lx < WIDTH; lx++)
  {
    for (int ly = 0; ly < HEIGHT; ly++)
    {
      const float back = right ? lx - tip : tip - lx, high = ly - py;
      const float along = back * turnCos + high * turnSin;
      const float off = fabsf(high * turnCos - back * turnSin);
      if (along >= 1 && along < 3.2f && off < 0.6f)
      {
        dot(lx, ly, GINGERBREAD_COLORS[6]);
      }
      else if (along >= 3.2f && along < 10.6f - off * off * 0.14f && off < (along - 2) * 0.46f)
      {
        dot(lx, ly, GINGERBREAD_COLORS[int(along + 0.3f) % 3 ? 4 : 5]);
      }
    }
  }
}

// Обличчя: look - куди дивиться, mood: 0 - усміхається, 1 - злякався, 2 - кліпає, 3 - очі вниз
void gingerbreadFace(int left, int bottom, int look, byte mood)
{
  const CRGB icing = GINGERBREAD_COLORS[1], dark = CRGB(0, 0, 0);
  if (mood == 1) // Очі на лоба, рот кружечком
  {
    fillBox(left + 4, bottom + 7, 2, 2, icing);
    fillBox(left + 7, bottom + 7, 2, 2, icing);
    dot(left + 4 + (look > 0), bottom + 7, dark);
    dot(left + 7 + (look > 0), bottom + 7, dark);
    fillBox(left + 6 + look, bottom + 5, 1, 1, dark);
    return;
  }
  if (mood != 2)
  {
    const int eyes = bottom + (mood == 3 ? 6 : 7);
    dot(left + 4 + look, eyes, dark);
    dot(left + 8 + look, eyes, dark);
  }
  if (mood != 3)
  {
    dot(left + 4 + look, bottom + 6, icing);
    dot(left + 8 + look, bottom + 6, icing);
  }
  fillBox(left + 5 + look, bottom + 5, 3, 1, icing);
}

// Склянка молока. hop - підскок, lean - нахил у радіанах (додатний - праворуч), slosh - наскільки хлюпає
void gingerbreadMilk(float cx, float hop, float lean, float slosh)
{
  const float turnSin = sinf(lean), turnCos = cosf(lean);
  for (int px = floorf(cx - 10); px <= cx + 10; px++)
  {
    for (int py = 0; py < HEIGHT; py++)
    {
      const float dx = px - cx, dy = py - hop;
      const float across = dx * turnCos - dy * turnSin, up = dx * turnSin + dy * turnCos;
      const float half = 2.9f + up * 0.24f, side = fabsf(across);
      if (up < -0.5f || up > 10)
      {
        continue;
      }
      const float hook = sqrtf((across - 2.9f) * (across - 2.9f) + (up - 7.7f) * (up - 7.7f)); // Тростинка висить на вінцях
      const boolean bend = up > 7.7f && fabsf(hook - 1.5f) < 0.8f;
      const boolean rod = up > 4.6f && up <= 7.7f && (fabsf(across - 1.4f) < 0.8f || (up > 6.4f && fabsf(across - 4.4f) < 0.7f));
      if (bend || rod)
      {
        const float length = rod ? (across < 3 ? up : 15.6f - up) : 7.7f + (TURN / 2 - atan2f(up - 7.7f, across - 2.9f)) * 1.5f;
        dot(px, py, int(length + 0.4f) / 2 % 2 ? CRGB(235, 0, 0) : CRGB(170, 175, 185));
        continue;
      }
      if (up > 8.2f || side > half + 1.5f)
      {
        continue;
      }
      CRGB color = CRGB(0, 0, 0); // Темний контур, щоб не зливалася з ялинкою
      if (up < 6.9f && side < half + 0.5f)
      {
        const float level = 5.2f + slosh * across;
        if (side > half - 0.5f || up < 0.5f)
        {
          color = CRGB(14, 62, 145); // Скло
        }
        else if (up < level)
        {
          color = up > level - 1 ? CRGB(175, 180, 192) : CRGB(104, 109, 120);
        }
      }
      dot(px, py, color);
    }
  }
}

// Скільки діодів уже пробіг: розгін, потім рівно
float gingerbreadWay(float s, float start, float speed)
{
  const float push = speed / (2 * start);
  return s < 0 ? 0 : s < start ? push * s * s : push * start * start + speed * (s - start);
}

void gingerbreadScene()
{
  startScene();
  const int t = sceneTime;
  const int home = 8;
  const int done = 102, dance = 138, milk = 188, scared = 204, panic = 226, escape = 240, chase = 246;
  const CRGB lights[] = {
    GINGERBREAD_COLORS[0], GINGERBREAD_COLORS[1], GINGERBREAD_COLORS[2], GINGERBREAD_COLORS[3], GINGERBREAD_COLORS[4],
    GINGERBREAD_COLORS[5], GINGERBREAD_COLORS[6], bulbColor(t / 12), bulbColor(t / 12 + 1), bulbColor(t / 12 + 3)};
  drawArt(GINGERBREAD_TREE, GINGERBREAD_TREE_W, 0, 0, false, lights);
  drawArt(GINGERBREAD_TREE, GINGERBREAD_TREE_W, 37, 0, true, lights);

  const boolean mirrored = t < 114; // Спершу права секція дзеркально повторює ліву, потім там свій чоловічок
  for (byte twin = 0; twin < (mirrored ? 1 : 2); twin++)
  {
  worldShift = twin * 15;
  wallW = mirrored ? WIDTH : 0; // Що виходить за ліву секцію - не видно
  clipLeft = twin && t < 226 ? SECTION : -99;
  int left = home + (t < 16 ? roundf(-26 * (1 - passed(0, 16)) * (1 - passed(0, 16))) : 0);
  const char *pose = GINGERBREAD_STAND;
  boolean mirror = false;
  int look = 0;
  byte mood = t % 46 < 3 ? 2 : 0;
  if (t < done)
  {
    const CRGB dough = GINGERBREAD_COLORS[0];
    const CRGB bare[] = {dough, dough, dough, dough};
    drawOutline(pose, GINGERBREAD_W, left, 0, false);
    drawArt(pose, GINGERBREAD_W, left, 0, false, bare);
    for (const byte *drop : GINGERBREAD_ICING)
    {
      if (t < drop[3] + 2)
      {
        break;
      }
      const CRGB color = drop[2] == 4 ? CRGB(0, 0, 0) : GINGERBREAD_COLORS[drop[2]];
      dot(left + drop[0], drop[1], color);
      const boolean button = drop[2] == 2;
      dot(left + 12 - drop[0], button ? 2 : drop[1], button ? GINGERBREAD_COLORS[3] : color);
    }
  }
  else if (t < escape)
  {
    if (t >= 114 && t < 132) // Роздивляється себе
    {
      pose = GINGERBREAD_WAVE;
      mirror = t >= 123;
      look = mirror ? 1 : -1;
      mood = 0;
    }
    else if (t >= dance && t < scared)
    {
      const int beat = (t - dance) / 5 % 6;
      pose = beat % 2 ? GINGERBREAD_SQUASH : beat == 4 ? GINGERBREAD_UP : GINGERBREAD_WAVE;
      mirror = beat == 2;
      left += beat == 0 ? -2 : beat == 2 ? 2 : 0;
      mood = 0;
    }
    else if (t >= scared)
    {
      pose = t < panic ? GINGERBREAD_UP : GINGERBREAD_SQUASH;
      look = 1;
      mood = 1;
      left += t >= scared + 8 && t < panic ? t / 2 % 2 : 0; // Тремтить
    }
    drawArt(pose, GINGERBREAD_W, left, 0, mirror, GINGERBREAD_COLORS);
    gingerbreadFace(left, pose == GINGERBREAD_SQUASH ? -1 : 0, look, mood);
  }

  if (t >= milk && twin == 1)
  {
    const float slide = eased(milk, milk + 16);
    const float settle = t >= milk + 16 && t < chase ? expf(-0.12f * (t - milk - 16)) * sinf((t - milk - 16) * 0.6f) : 0;
    const float way = gingerbreadWay(t - chase, 9, 1.35f);
    const boolean hopping = way > 2;
    const float hop = hopping ? 1.3f * fabsf(sinf((t - chase) * 0.42f)) : 0;
    const float lean = t < chase ? -0.16f * settle - 0.14f * slide * (1 - slide) * 4 : hopping ? -0.2f : 0.16f;
    worldShift = 0;
    clipLeft = -99;
    gingerbreadMilk(39.6f + 14 * (1 - slide) - way, hop, lean, t < chase ? 0.4f * settle - 0.5f * slide * (1 - slide) : 0.3f * sinf(t * 0.6f));
    worldShift = 15;
    clipLeft = t < 226 ? SECTION : -99;
  }

  if (t >= panic + 4) // Спершу біжить на місці, потім зривається
  {
    const float way = gingerbreadWay(t - escape, 7, 1.45f);
    left = home - roundf(way);
    const byte stride = (t - panic) / 2 % 4;
    const int bob = stride == 0;
    const char *const legs[] = {GINGERBREAD_LEGS1, GINGERBREAD_LEGS2, GINGERBREAD_LEGS3, GINGERBREAD_LEGS2};
    const char *run = t / 4 % 2 ? GINGERBREAD_RUN1 : GINGERBREAD_RUN2;
    drawOutline(run, GINGERBREAD_W, left, 2 - bob, false);
    fillBox(left, 0, GINGERBREAD_W, 2, CRGB(0, 0, 0));
    for (int8_t dx = -5; dx <= 5; dx++) // Розмитий слід від ніг
    {
      fillBox(left + 6 + dx, 0, 1, abs(dx) < 4 ? 2 : 1, CRGB(34, 11, 1));
    }
    drawArt(legs[stride], GINGERBREAD_W, left, 0, stride == 3, GINGERBREAD_COLORS);
    drawArt(run, GINGERBREAD_W, left, 2 - bob, false, GINGERBREAD_COLORS);
    gingerbreadFace(left, -bob, -1, 1);
  }
  for (byte i = 0; i < 12; i++) // Крихти
  {
    const int born = panic + 6 + i * 3, s = t - born;
    if (s < 0)
    {
      continue;
    }
    const float px = home + 8 - gingerbreadWay(born - escape, 7, 1.45f) + min(s, 14) * (0.2f + i % 3 * 0.12f);
    const float py = s < 7 ? 2.5f + s * 0.5f - s * s * 0.12f : s < 12 ? (s - 7) * (12 - s) * 0.15f : 0;
    dot(roundf(px), max(0, int(roundf(py))), i % 2 ? CRGB(190, 75, 12) : CRGB(110, 38, 4));
  }
  gingerbreadBag(left, false);
  gingerbreadBag(left, true);
  }
  resetWorld();
  if (mirrored)
  {
    twinSection();
  }
  endScene(292);
}
