// Ялинка їде додому

#define CARTREE_CAR_W 18
// 0 - кузов, 1 - кузов у тіні, 2 - скло, 3 - шина, 4 - фара
const char CARTREE_CAR[] PROGMEM =
  "....0000000......."
  "...02202RR20......"
  "..022202WW220....."
  ".0000000000000000."
  "000000000000000004"
  "113333111113333111"
  "..3333.....3333...";
#define CARTREE_TIED_W 17
const char CARTREE_TIED[] PROGMEM =
  ".....G.GGgGGGG..."
  "gGGGGGgGGgGGGGbbb"
  ".....G.GGgGGGG...";
#define CARTREE_THIN_W 3
const char CARTREE_THIN[] PROGMEM =
  ".G."
  ".G."
  ".G."
  "GGG"
  ".G."
  "GGG"
  "GGG"
  "ggg"
  "GGG"
  ".b.";
#define CARTREE_FULL_W 9
const char CARTREE_FULL[] PROGMEM =
  "....5...."
  "....G...."
  "...GGG..."
  "..GG6GG.."
  "...GGG..."
  "..7GGG8.."
  ".GGG6GGG."
  "..GGGGG.."
  "G8GGG7GG6"
  "....b....";
#define CARTREE_HOME_W 13
const char CARTREE_HOME[] PROGMEM =
  "..........xx."
  "....WWW...xx."
  "...WWWWW..xx."
  "..wwwwwwwwwx."
  ".wwwwwwwwwww."
  "wwwwwwwwwwwww"
  ".xxxxxxxxxxx."
  ".x99xxxx99xx."
  ".x99xbbx99xx."
  ".xxxxbbxxxxx.";
// Узбіччя: місце вздовж дороги, що стоїть: 0 - ялинка, 1 - сніговик махає, 2 - олень
const int CARTREE_ROAD[][2] = {{3, 0}, {15, 0}, {20, 0}, {30, 1}, {46, 0}, {57, 2}, {74, 0}, {79, 0}};
#define CARTREE_HOUSE 121 // Де стоїть хата
#define CARTREE_STOP 194  // Крок, на якому машина зупинилася

void cartreeScene()
{
  startScene();
  const int t = sceneTime;
  // Дорога біжить по діоду за два кроки, перед хатою гальмує
  const float brake = passed(CARTREE_STOP - 24, CARTREE_STOP);
  const int road = min(t, CARTREE_STOP - 24) / 2 + roundf(12 * brake * (1 - 0.5f * brake));
  const boolean moving = t < CARTREE_STOP;
  const int car = 1;
  const CRGB window = CRGB(230, 105, 10);
  CRGB colors[] = {CRGB(215, 0, 4), CRGB(90, 0, 2), CRGB(14, 46, 84), CRGB(44, 46, 58), CRGB(255, 190, 80), CRGB(0, 60, 8), CRGB(0, 60, 8), CRGB(0, 60, 8), CRGB(0, 60, 8), window};

  drawStars();
  for (int px = 0; px < WIDTH; px++) // Далекі пагорби
  {
    const int top = 3.2f + 1.5f * sinf((px + road * 0.3f) * 0.17f) + sinf((px + road * 0.3f) * 0.41f);
    for (int py = 1; py <= top; py++)
    {
      dot(px, py, CRGB(3, 5, 15));
    }
  }
  for (const int *thing : CARTREE_ROAD)
  {
    const int px = thing[0] + 20 - road;
    if (px < -12 || px > WIDTH)
    {
      continue;
    }
    if (thing[1] == 0)
    {
      drawFigure(SMALL_TREE, SMALL_TREE_W, px, 1, false);
    }
    else if (thing[1] == 1)
    {
      drawFigure(t / 5 % 2 ? SNOWMAN_WAVE1 : SNOWMAN_WAVE2, SNOWMAN_W, px, 0, false);
    }
    else
    {
      drawFigure(px > 20 ? DEER_STAND : DEER_BACK, DEER_W, px, 0, true);
    }
  }
  const int house = CARTREE_HOUSE + 2 - road;
  drawArt(CARTREE_HOME, CARTREE_HOME_W, house, 1, false, colors);
  if (t % 3 == 0 && house < WIDTH - 3)
  {
    addSpark(house + 11, 9, 160, 0); // Дим
  }
  drawSnowfall();
  for (int px = 0; px < WIDTH; px++) // Засніжена дорога
  {
    dot(px, 0, (px + road) * 7 % 5 < 2 ? CRGB(22, 30, 54) : CRGB(40, 52, 86));
  }

  // Машина: підстрибує на вибоїнах, ялинка за нею трохи запізно
  const int bump = moving && (road % 23 == 4 || road % 37 == 9);
  const int late = moving && ((road - 1) % 23 == 4 || (road - 1) % 37 == 9);
  for (int px = car + CARTREE_CAR_W; px < car + CARTREE_CAR_W + 9 && moving; px++) // Світло фар
  {
    const int far = px - car - CARTREE_CAR_W;
    for (int8_t dy = -1; dy <= 1; dy++)
    {
      glow(px, 2 + bump + (far > 2 ? dy : 0), CRGB(120, 80, 20), 200 - far * 22);
    }
  }
  drawArt(CARTREE_CAR, CARTREE_CAR_W, car, bump, false, colors);
  for (byte wheel = 0; wheel < 2; wheel++) // Ковпаки крутяться
  {
    const int8_t spot[][2] = {{0, 1}, {1, 1}, {1, 0}, {0, 0}};
    const byte turn = road % 4;
    dot(car + 3 + wheel * 9 + spot[turn][0], bump + spot[turn][1], CRGB(190, 195, 210));
  }
  if (moving && t % 4 == 0) // Сніг з-під коліс
  {
    addSpark(car - 1 + random(2), random(0, 3), 200, 0);
  }
  drawSparks(12);

  const int hop = t - CARTREE_STOP - 20;
  const int tree = 23; // Де ялинка стане
  if (hop < 0)
  {
    const int shiver = hop > -12 && t / 2 % 2;
    drawArt(CARTREE_TIED, CARTREE_TIED_W, car - 2, 7 + late + shiver, false, colors);
  }
  else if (hop < 20) // Зістрибує з даху і випростується
  {
    const float way = hop / 19.0f;
    const float cx = 8 + (tree + 4 - 8) * way;
    const float lift = 3.5f * 4 * way * (1 - way);
    drawTilted(CARTREE_THIN, CARTREE_THIN_W, roundf(cx) - 1, roundf(3 * (1 - way) + lift), false, cx, 5 + 3 * (1 - way) + lift, -1.57f * (1 - way), colors);
  }
  else if (hop < 36)
  {
    const int shake = hop > 24 ? (hop / 2 % 2 ? 1 : -1) : 0;
    drawArt(CARTREE_THIN, CARTREE_THIN_W, tree + 3 + shake, 0, false, colors);
  }
  else
  {
    if (hop == 36) // Розпушилася, сніг розлетівся
    {
      for (byte i = 0; i < 14; i++)
      {
        addSpark(tree - 1 + random(11), random(1, 9), 255, 0);
      }
    }
    const int s = hop - 50;
    if (s > 0)
    {
      for (byte i = 0; i < 4; i++)
      {
        colors[5 + i] = i == 0 ? CRGB(255, 160, 10) % byte(170 + scale8(sin8(s * 9), 85)) : s > i * 6 ? bulbColor(i + s / 9) : CRGB(0, 60, 8);
      }
    }
    drawArt(CARTREE_FULL, CARTREE_FULL_W, tree, 0, false, colors);
    if (s > 0)
    {
      glow(tree + 3, 9, CRGB(120, 70, 0), sin8(s * 9));
      glow(tree + 5, 9, CRGB(120, 70, 0), sin8(s * 9));
    }
  }
  endScene(340);
}
