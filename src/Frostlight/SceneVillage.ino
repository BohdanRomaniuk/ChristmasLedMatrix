// Святвечір у селі

void drawSky(CRGB top, CRGB bottom)
{
  for (int py = 0; py < HEIGHT; py++)
  {
    const CRGB color = mixColors(bottom, top, py / (float)(HEIGHT - 1));
    for (int px = 0; px < WIDTH; px++)
    {
      dot(px, py, color);
    }
  }
}

#define HOUSE_W 9
const char HOUSE[] PROGMEM =
  "......x.."
  "...WW.x.."
  "..wwwwx.."
  ".wwwwwww."
  "wwwwwwwww"
  ".xxxxxxx."
  ".xxxxxxx."
  ".xxxxxxx.";
#define TALL_HOUSE_W 7
const char TALL_HOUSE[] PROGMEM =
  "...W..."
  "..www.."
  ".wwwww."
  "wwwwwww"
  ".xxxxx."
  ".xxxxx."
  ".xxxxx."
  ".xxxxx.";
#define LONG_HOUSE_W 12
const char LONG_HOUSE[] PROGMEM =
  ".x.........."
  ".xWWWWWWWW.."
  ".wwwwwwwwww."
  "wwwwwwwwwwww"
  ".xxxxxxxxxx."
  ".xxxxxxxxxx."
  ".xxxxxxxxxx.";
#define HARE_W 6
const char HARE_JUMP[] PROGMEM =
  "..WW.."
  "WKWWW."
  "FWWWWW"
  "W....W";
const char HARE_SIT[] PROGMEM =
  ".W.W.."
  ".W.W.."
  "WKWWW."
  "FWWWWW"
  ".WW.WW";
#define VILLAGE_TREE_W 9
const char VILLAGE_TREE[] PROGMEM =
  "....0...."
  "....G...."
  "...GGG..."
  "...G1G..."
  "..GGGGG.."
  "..3GGG2.."
  ".GGG1GGG."
  ".G2GGG3G."
  "....b....";
// Вікна: стовпчик, ряд, ширина, висота, коли засвітити / 2, коли погасити / 2
const byte VILLAGE_WINDOWS[][6] = {
  {2, 2, 1, 2, 8, 136}, {5, 2, 1, 2, 22, 145}, {12, 4, 1, 1, 34, 128}, {14, 4, 1, 1, 15, 140}, {13, 2, 1, 1, 42, 150},
  {35, 2, 2, 2, 12, 142}, {39, 2, 1, 2, 30, 132}, {42, 2, 2, 2, 25, 148}};

void villageScene()
{
  startScene();
  const int t = sceneTime;
  const int lit = 108; // Ялинка загорілася
  const float night = eased(10, 100);
  drawSky(mixColors(CRGB(4, 4, 30), CRGB(1, 1, 9), night), mixColors(CRGB(40, 12, 26), CRGB(2, 3, 16), night));
  if (night > 0.5f)
  {
    drawStars();
  }
  const float way = t / 320.0f; // Місяць пливе по дузі
  drawDisc(28 + way * 13, 7.2f + 0.8f * sinf(way * TURN / 2), 1.5f, CRGB(150, 128, 80), 1);

  drawSprite(HOUSE, HOUSE_W, 0, 1, false);
  drawSprite(TALL_HOUSE, TALL_HOUSE_W, 10, 1, false);
  drawSprite(LONG_HOUSE, LONG_HOUSE_W, 33, 1, false);
  for (int px = 0; px < WIDTH; px++)
  {
    dot(px, 0, px * 7 % 5 < 2 ? CRGB(20, 28, 52) : CRGB(32, 43, 74));
  }
  for (const byte *window : VILLAGE_WINDOWS)
  {
    if (t < window[4] * 2 || t >= window[5] * 2)
    {
      continue;
    }
    fillBox(window[0], window[1], window[2], window[3], CRGB(225, 96, 8));
    glow(window[0], 0, CRGB(225, 96, 8), 60); // Світло на снігу
  }
  if (t > 64) // Гірлянди під дахами
  {
    const byte eaves[][3] = {{0, 9, 4}, {10, 7, 5}, {33, 12, 4}};
    for (byte n = 0; n < 3; n++)
    {
      for (byte i = 0; i < eaves[n][1]; i += 2)
      {
        if (t > 64 + n * 12 + i)
        {
          dot(eaves[n][0] + i, eaves[n][2], bulbColor(i / 2 + n) % byte((t / 8 + i / 2) % 2 ? 230 : 110));
        }
      }
    }
  }

  // Ялинка: темний контур, щоб не зливалася з хатами, і лампочки
  const float light = passed(lit, lit + 30);
  const CRGB star = mixColors(CRGB(30, 14, 0), CRGB(255, 160, 10), light * (0.75f + 0.25f * sinf(t * 0.25f)));
  CRGB colors[] = {star, CRGB(0, 0, 0), CRGB(0, 0, 0), CRGB(0, 0, 0)};
  for (byte i = 1; i < 4; i++)
  {
    colors[i] = light > i * 0.3f ? bulbColor(t / 10 + i * 2) : CRGB(0, 40, 6);
  }
  drawArt(VILLAGE_TREE, VILLAGE_TREE_W, 23, 1, false, colors);
  if (light > 0.95f)
  {
    const byte shine = sin8(t * 8);
    for (int8_t i = -1; i <= 1; i += 2)
    {
      glow(27 + i, 9, CRGB(120, 70, 0), shine);
    }
    for (int px = 23; px < 34; px++)
    {
      glow(px, 0, bulbColor(t / 10 + px / 3), 60);
    }
  }

  const byte chimneys[][2] = {{6, 9}, {34, 8}};
  for (const byte *chimney : chimneys) // Дим
  {
    for (byte i = 0; i < 3; i++)
    {
      const float rise = fmodf(t * 0.05f + i * 0.9f + chimney[0], 2.7f);
      addLight(chimney[0] + rise * 0.9f, chimney[1] + rise * 0.8f - 0.3f, CRGB(44, 44, 56) % byte(250 - rise * 85));
    }
  }
  drawSnowfall();
  if (t >= 150) // Заєць прискакав подивитися на ялинку, посидів і побіг далі
  {
    const int hop = 10, stop = 4; // Скільки стрибків до ялинки
    const int in = t - 150, out = t - 238;
    const int moves = out >= 0 ? stop + out / hop : min(in / hop, stop);
    const int step = out >= 0 ? out % hop : in / hop < stop ? in % hop : hop;
    const int up = step < 6 ? step * (6 - step) / 4 : 0;
    const boolean looks = out < 0 && in >= hop * stop;
    drawSprite(up ? HARE_JUMP : HARE_SIT, HARE_W, WIDTH + 5 - moves * 5 - (step < hop ? min(step, 5) : 0), up + (looks && in % 40 < 3), false);
  }
  endScene(320);
}
