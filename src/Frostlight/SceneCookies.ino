// Печиво для Санти

// Цифри у малюнках: 0, 1 - печиво і його тінь, 2 - скло, 3 - молоко, 4 - подарунок, 5, 6 - рукавиця і її тінь, 7, 8 - хутро і його тінь, 9 - зірка
#define COOKIES_ONE_W 6
const char COOKIES_ONE[] PROGMEM =
  ".0000."
  "0b0001"
  "000b01"
  "0b0001"
  ".1b11.";
#define COOKIES_TREE_W 7
const char COOKIES_TREE[] PROGMEM =
  "...9..."
  "...G..."
  "..GGG.."
  ".GGGGG."
  "..GGG.."
  ".GGGGG."
  "GGGGGGG"
  "...b...";
#define COOKIES_BOX_W 9
const char COOKIES_BOX[] PROGMEM =
  ".YYY.YYY."
  ".Y.YYY.Y."
  "4444Y4444"
  "4444Y4444"
  "4444Y4444"
  "4444Y4444"
  "4444Y4444";
// Рукавиця з хутром. Хутро - останні 3 стовпчики, далі код домальовує рукав
#define COOKIES_REACH_W 11
const char COOKIES_REACH[] PROGMEM = // Тягнеться, великий палець угорі
  ".........77"
  "..555...777"
  "...5555.777"
  "....5555777"
  "55555555777"
  "55555555777"
  ".5555556888"
  ".........88";
const char COOKIES_OPEN[] PROGMEM = // Розкрилася ширше
  "..555....77"
  "...555..777"
  "....5555777"
  ".....555777"
  "55555555777"
  "55555555777"
  ".5555556888"
  ".........88";
#define COOKIES_HOLD_W 14
const char COOKIES_HOLD[] PROGMEM = // Тримає щось, що стоїть у стовпчиках 0-5
  "............77"
  ".......555.777"
  "......K5555777"
  "...55555555777"
  "...K5555555777"
  "....KK55555777"
  "......K5555888"
  "............88";
#define COOKIES_THUMB_W 11
const char COOKIES_THUMB[] PROGMEM = // Великий палець угору
  "....55....."
  "....55....."
  "....55...77"
  "...555..777"
  "5555555.777"
  "66655555777"
  "55555555777"
  "66655555777"
  "5555555.888"
  ".........88";
// Крихти і краплі: летять по дузі і зникають на столі
#define COOKIES_BITS 18
float cookiesBitX[COOKIES_BITS], cookiesBitY[COOKIES_BITS], cookiesBitVx[COOKIES_BITS], cookiesBitVy[COOKIES_BITS];
byte cookiesBitKind[COOKIES_BITS]; // 0 - немає, 1 - крихта, 2 - молоко
byte cookiesBitNext = 0;

void cookiesThrow(byte kind, float px, float py, float vx, float vy)
{
  cookiesBitNext = (cookiesBitNext + 1) % COOKIES_BITS;
  cookiesBitKind[cookiesBitNext] = kind;
  cookiesBitX[cookiesBitNext] = px;
  cookiesBitY[cookiesBitNext] = py;
  cookiesBitVx[cookiesBitNext] = vx;
  cookiesBitVy[cookiesBitNext] = vy;
}

void cookiesDrawBits()
{
  for (byte i = 0; i < COOKIES_BITS; i++)
  {
    if (sceneTime == 0)
    {
      cookiesBitKind[i] = 0;
    }
    if (cookiesBitKind[i] == 0)
    {
      continue;
    }
    dot(roundf(cookiesBitX[i]), roundf(cookiesBitY[i]), cookiesBitKind[i] == 1 ? CRGB(205, 112, 30) : CRGB(150, 158, 180));
    cookiesBitX[i] += cookiesBitVx[i];
    cookiesBitY[i] += cookiesBitVy[i];
    cookiesBitVy[i] -= 0.07f;
    if (cookiesBitY[i] < 2.5f)
    {
      cookiesBitKind[i] = 0;
    }
  }
}

// Склянка 5 x 6, соломинка нахилена праворуч. milk - скільки рядів молока, від 0 до 4
void cookiesGlass(int left, int bottom, int milk, const CRGB *colors)
{
  for (int py = 0; py < 6; py++)
  {
    for (int px = 0; px < 5; px++)
    {
      const boolean wall = px == 0 || px == 4;
      if (py == 0 ? !wall : true)
      {
        dot(left + px, bottom + py, py == 0 || wall ? colors[2] : py <= milk ? colors[3] : CRGB(0, 0, 0));
      }
    }
  }
  for (int up = milk + 1; up < 8; up++) // Соломинка
  {
    dot(left + (up < 6 ? 3 : up - 2), bottom + up, up % 2 ? CRGB(210, 0, 0) : CRGB(150, 158, 175));
  }
}

// Рука Санти. wrist - стовпчик, де починається хутро. Рукав тягнеться до правого краю
void cookiesArm(const char *pose, byte width, int wrist, int bottom, const CRGB *colors)
{
  const int left = wrist + 3 - width;
  if (pose != COOKIES_HOLD) // Там контур уже намальовано
  {
    drawOutline(pose, width, left, bottom, false);
  }
  for (int px = wrist + 3; px < WIDTH; px++)
  {
    for (int row = 0; row < 8; row++)
    {
      const boolean fold = (px - wrist + row) % 9 == 7 && row > 2; // Складки видно, коли рука рухається
      dot(px, bottom + row, row == 0 || row == 7 ? CRGB(0, 0, 0) : row == 1 || fold ? CRGB(80, 0, 3) : CRGB(185, 0, 0));
    }
  }
  drawArt(pose, width, left, bottom, false, colors);
}

void cookiesScene()
{
  startScene();
  const int t = sceneTime;
  const CRGB colors[] = {CRGB(205, 112, 30), CRGB(135, 56, 9), CRGB(30, 54, 80), CRGB(150, 158, 180), CRGB(0, 50, 205),
    CRGB(215, 0, 6), CRGB(70, 0, 2), CRGB(150, 158, 175), CRGB(45, 52, 80), CRGB(255, 150, 10) % byte(170 + scale8(sin8(t * 7), 85))};

  for (int px = 0; px < WIDTH; px++) // Скатертина і тарілка
  {
    dot(px, 1, CRGB(92, 0, 3));
    dot(px, 0, px % 4 == 2 ? CRGB(66, 70, 82) : CRGB(46, 0, 2));
  }
  drawArt(COOKIES_TREE, COOKIES_TREE_W, 0, 2, false, colors); // Ялинка
  const byte spots[][2] = {{3, 7}, {2, 6}, {5, 6}, {3, 5}, {1, 4}, {4, 4}, {0, 3}, {3, 3}, {6, 3}};
  for (byte i = 0; i < 9; i++)
  {
    dot(spots[i][0], spots[i][1], bulbColor(i * 3) % byte(50 + scale8(sin8(t * 7 + i * 85), 205)));
  }

  // Шлях руки: крок, де зап'ясток. Між ними рух плавний
  const int out = 57;
  const int16_t way[][2] = {{22, out}, {34, 48}, {46, 48}, {50, 51}, {58, 51}, {66, 47}, {73, 47}, {86, out}, // Вагається, бере третє печиво
    {98, out}, {109, 40}, {113, 40}, {125, out}, {134, out}, {143, 33}, {146, 33}, {157, out}, // Друге і перше
    {166, out}, {181, 22}, {187, 22}, {204, out}, {218, out}, {233, 22}, {238, 22}, {252, out}, // Молоко
    {258, out}, {273, 38}, {279, 38}, {285, 45}, {288, 41}, {291, 45}, {294, 41}, {299, 45}, {305, 45}, {311, 43}, {400, 43}}; // Подарунок
  int wrist = out;
  for (byte i = 0; i + 1 < int(sizeof(way) / sizeof(way[0])); i++)
  {
    if (t >= way[i][0] && t < way[i + 1][0])
    {
      wrist = roundf(way[i][1] + (way[i + 1][1] - way[i][1]) * eased(way[i][0], way[i + 1][0]));
    }
  }

  // Печиво: де лежить, коли рука його схопила
  const int places[] = {22, 29, 36}, taken[] = {143, 109, 67}, gone[] = {157, 125, 86};
  for (byte i = 0; i < 3; i++)
  {
    if (t < gone[i])
    {
      const boolean carried = t >= taken[i];
      const int left = carried ? wrist - 11 : places[i], bottom = t >= taken[i] + 4 ? 4 : 3;
      fillBox(left - 1, 3, 1, 5, CRGB(0, 0, 0));
      drawArt(COOKIES_ONE, COOKIES_ONE_W, left, bottom, i == 1, colors);
      if (t >= taken[i] + 3 && t % 3 == 0)
      {
        cookiesThrow(1, left + random(1, 5), bottom + 1, random(-10, 11) * 0.02f, 0);
      }
    }
    if (t >= gone[i] && t < gone[i] + 14 && (t - gone[i]) % 5 < 2) // Хрум-хрум за краєм вікна
    {
      cookiesThrow(1, 44, random(4, 8), random(-90, -30) * 0.01f, random(10, 50) * 0.01f);
      cookiesThrow(1, 44, random(4, 8), random(-60, -20) * 0.01f, random(10, 50) * 0.01f);
    }
    if (t >= taken[i] + 6) // Крихти на тарілці
    {
      dot(places[i] + 1 + i, 3, CRGB(95, 44, 8));
      dot(places[i] + 4, 3, CRGB(60, 26, 4));
    }
  }

  for (int px = 21; px <= 42; px++)
  {
    dot(px, 2, px == 21 || px == 42 ? CRGB(26, 30, 42) : CRGB(64, 75, 98));
  }

  const boolean glassTaken = t >= 181 && t < 238;
  if (t >= 206 && t < 218 && t % 4 < 2) // Останні краплі
  {
    cookiesThrow(2, 44, random(5, 8), random(-70, -30) * 0.01f, random(10, 40) * 0.01f);
  }
  cookiesGlass(glassTaken ? wrist - 11 : 11, glassTaken && t >= 186 && t < 234 ? 3 : 2, t < 206 ? 4 : 1, colors);

  if (t >= 258)
  {
    const boolean carried = t < 276;
    const int push = (t >= 288 && t < 291) || (t >= 294 && t < 297) ? -1 : 0; // Поправляє подарунок
    drawArt(COOKIES_BOX, COOKIES_BOX_W, carried ? wrist - 14 : 24 + push, t < 274 ? 4 : 3, false, colors);
  }

  cookiesDrawBits();
  if (wrist < out)
  {
    const boolean holds = (t >= 67 && t < 86) || (t >= 109 && t < 125) || (t >= 143 && t < 157) || (t >= 181 && t < 236) || (t >= 258 && t < 276);
    const boolean lifted = holds && !(t < 71 || (t >= 109 && t < 113) || (t >= 143 && t < 146) || (t >= 181 && t < 186) || t >= 274 || (t >= 234 && t < 258));
    if (t >= 305)
    {
      const int8_t hop[] = {-1, 0, 1, 1, 0, 0, 0}; // Рука підстрибує
      cookiesArm(COOKIES_THUMB, COOKIES_THUMB_W, wrist, t < 312 ? hop[t - 305] : 0, colors);
    }
    else if (holds)
    {
      cookiesArm(COOKIES_HOLD, COOKIES_HOLD_W, wrist, lifted ? 3 : 2, colors);
    }
    else
    {
      const boolean nervous = t >= 34 && t < 62 && t / 4 % 2;
      cookiesArm(nervous ? COOKIES_OPEN : COOKIES_REACH, COOKIES_REACH_W, wrist, 2, colors);
    }
  }
  endScene(340);
}
