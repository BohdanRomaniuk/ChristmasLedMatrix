// Дракон везе сани

#define SLEIGH_W 13
const char SLEIGH[] PROGMEM =
  ".....RRR....."
  "...WRRRR....."
  ".TT.WWWWW...."
  "TTT.SSKS....."
  "TTTTWWWSW...."
  "rrrrRWWRRS.rr"
  "rYrrrYrrrYrr."
  ".rrrrrrrrr..Y"
  "YYYYYYYYYYYY.";
const char SLEIGH_WAVE[] PROGMEM =
  ".....RRR....."
  "...WRRRR....."
  ".TT.WWWWW.S.."
  "TTT.SSKS..R.."
  "TTTTWWWSWR..."
  "rrrrRWWRR..rr"
  "rYrrrYrrrYrr."
  ".rrrrrrrrr..Y"
  "YYYYYYYYYYYY.";

// Уся картинка задом наперед
void mirrorMatrix()
{
  for (int px = 0; px < WIDTH / 2; px++)
  {
    for (int py = 0; py < HEIGHT; py++)
    {
      const int left = getPixelNumber(px, py), right = getPixelNumber(WIDTH - 1 - px, py);
      const CRGB color = leds[left];
      leds[left] = leds[right];
      leds[right] = color;
    }
  }
}

#define DRAGON_HEAD_W 11

// Вогонь із пащі вправо від точки
void drawFlame(int fromX, float fromY, float length, int t)
{
  for (int dx = 0; dx < length; dx++)
  {
    const float half = 0.6f + dx * 0.2f;
    for (int py = 0; py < HEIGHT; py++)
    {
      const float off = fabsf(py - fromY);
      const float heat = constrain((half + 0.6f - off) / 1.4f, 0.0f, 1.0f) * (1 - dx / (length + 1)) * (0.45f + inoise8(dx * 60 - t * 90 + 60000, py * 90) / 200.0f);
      CRGB color = heat > 0.66f ? mixColors(CRGB(255, 110, 0), CRGB(255, 220, 110), (heat - 0.66f) * 3) : mixColors(CRGB(90, 0, 0), CRGB(255, 110, 0), heat * 1.5f);
      mixPixel(fromX + dx, py, color, min(1.0f, heat * 2.4f));
    }
  }
}

const char DRAGONSLEIGH_HEAD[] PROGMEM =
  "..WRRR....."
  "..RRRRRR..."
  ".WWWWWWW..."
  ".RRRWKRRRRR"
  "YRRRRRRRRRR"
  "YRRRRRWRWR."
  ".YRRRRRRR..";
const char DRAGONSLEIGH_ROAR[] PROGMEM =
  "..WRRR....."
  "..RRRRRRRRR"
  ".WWWWWWWRRR"
  ".RRRWKRWRW."
  "YRRRRRA...."
  "YRRRRRAWA.."
  ".YRRRRRRRR.";
#define DRAGONSLEIGH_BODY 25 // Довжина тулуба

float dragonsleighPath(float px, int t)
{
  return 4.1f + 1.9f * sinf(px * 0.3f + t * 0.03f);
}

void dragonsleighScene()
{
  startScene();
  const int pass = 150; // Кроків на один проліт
  const boolean back = sceneTime >= pass;
  const int t = sceneTime % pass;
  drawStars();
  drawSparks(6);
  wallW = WALL_W;
  wallAt = back ? WIDTH - SECTION : SECTION;
  const float head = -11 + t * 0.68f;
  const float neck = head - 3;

  // Сани з Сантою на золотому повідку; на зворотному шляху їх добряче підкидає
  const int sleigh = roundf(neck - DRAGONSLEIGH_BODY - 4 - SLEIGH_W);
  const int bump = back ? (sin8(t * 12) > 128) + (sin8(t * 7 + 40) > 170) : sin8(t * 5) > 128;
  for (int px = sleigh + SLEIGH_W - 1; px < neck - DRAGONSLEIGH_BODY + 4; px++)
  {
    dot(px, 2 + bump, CRGB(130, 70, 0));
  }
  drawFigure(back || t / 6 % 2 ? SLEIGH_WAVE : SLEIGH, SLEIGH_W, sleigh, bump, false);
  if (sleigh >= -2 && sleigh < WIDTH + WALL_W) // Іскри з-під саней
  {
    const int led = sleigh - 1 < wallAt ? sleigh - 1 : max(wallAt, sleigh - 1 - WALL_W);
    const int px = back ? WIDTH - 1 - led : led;
    addSpark(px, random(0, 4), random(120, 255), random(4) ? random(24, 42) : 0);
  }

  for (int s = DRAGONSLEIGH_BODY; s >= 3; s--) // Тулуб від хвоста до шиї, як у сцені «Дракон»
  {
    const float px = neck + 3 - s;
    const float py = dragonsleighPath(px, sceneTime);
    const float radius = s < 8 ? 1.5f : 1.65f * (1 - (s - 8) / 30.0f);
    if (s % 4 == 0)
    {
      drawDisc(px, py + radius + 0.9f, 0.5f, CRGB(255, 140, 0), 1); // Гребінь
    }
    if (s == 11 || s == 12 || s == 20 || s == 21)
    {
      drawDisc(px + sinf(t * 0.3f + s) * 0.8f, py - radius - 0.8f, 0.5f, CRGB(200, 90, 0), 1); // Лапи
    }
    drawDisc(px, py, radius, s % 4 < 2 ? CRGB(215, 10, 0) : CRGB(140, 4, 0), 1);
    drawDisc(px, py - radius * 0.7f, radius * 0.3f, CRGB(255, 120, 10), 0.8f); // Золоте черево
  }

  const int mouth = constrain(int(roundf(dragonsleighPath(head + 2, sceneTime))), 3, 6);
  const boolean roar = back && t >= 22 && t < 50;
  drawSprite(roar ? DRAGONSLEIGH_ROAR : DRAGONSLEIGH_HEAD, DRAGON_HEAD_W, head - 3, mouth - 3, false);
  if (roar)
  {
    drawFlame(head + 5, mouth, min(22.0f, (t - 22) * 1.6f), sceneTime);
  }
  if (back)
  {
    mirrorMatrix();
  }
  endScene(300);
}
