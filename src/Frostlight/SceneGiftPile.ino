// Забагато подарунків

// Коробка: стовпчик, ширина, висота, папір, коли падає / 2
#define GIFTPILE_BOXES 13
const byte GIFTPILE_BOX[GIFTPILE_BOXES][5] = {
  {14, 7, 5, 0, 0}, {0, 8, 5, 1, 7}, {29, 8, 5, 2, 14}, {37, 8, 4, 3, 21}, {8, 6, 4, 4, 27}, {21, 8, 3, 1, 33},
  {22, 8, 5, 4, 40}, {0, 6, 5, 3, 46}, {37, 8, 5, 0, 52}, {6, 8, 5, 2, 57}, {30, 7, 5, 1, 62}, {14, 7, 4, 3, 67}, {15, 5, 3, 2, 72}};

void giftpileDraw(const byte *box, float bottom)
{
  const CRGB paper[] = {CRGB(140, 0, 3), CRGB(0, 66, 9), CRGB(0, 32, 130), CRGB(100, 0, 58), CRGB(122, 64, 0)};
  const CRGB ribbon[] = {CRGB(170, 95, 0), CRGB(170, 0, 0), CRGB(105, 112, 128), CRGB(170, 95, 0), CRGB(105, 112, 128)};
  const int left = box[0], width = box[1] - 1, height = box[2], low = roundf(bottom); // Останній стовпчик - темна щілина
  const CRGB tie = ribbon[box[3]];
  const int middle = left + (width - 1) / 2, wide = width % 2 ? 1 : 2;
  fillBox(left - 1, low, width + 2, height, CRGB(0, 0, 0));
  fillBox(left, low, width, height, paper[box[3]]);
  fillBox(middle, low, wide, height, tie);
  if (height > 3)
  {
    fillBox(left, low + height / 2, width, 1, tie);
  }
  for (int8_t side = -1; side <= 1; side += 2) // Бант
  {
    const int px = side < 0 ? middle - 1 : middle + wide;
    dot(px, low + height, tie);
    dot(px + side, low + height + 1, tie);
  }
}

void giftpileScene()
{
  startScene();
  const int t = sceneTime;
  const int full = 158, out = 262; // Купа готова; коробки провалюються
  byte top[WIDTH];
  memset(top, 0, sizeof(top));
  drawStars();
  for (byte i = 0; i < GIFTPILE_BOXES; i++)
  {
    const byte *box = GIFTPILE_BOX[i];
    int floorY = 0;
    for (byte px = box[0]; px < box[0] + box[1]; px++)
    {
      floorY = max(floorY, int(top[px]));
    }
    for (byte px = box[0]; px < box[0] + box[1]; px++)
    {
      top[px] = floorY + box[2];
    }
    const int s = t - box[4] * 2;
    if (s < 0)
    {
      continue;
    }
    float bottom = floorY;
    if (s < 11)
    {
      bottom += (HEIGHT + 3 - floorY) * (1 - s * s / 121.0f);
    }
    else if (s < 17)
    {
      bottom += s > 11 && s < 16; // Підстрибнула
    }
    if (t > full && t < full + 22) // Хтось лізе з-під купи
    {
      bottom += (t / 2 + i) % 3 == 0;
    }
    if (t >= out)
    {
      const int fall = max(0, t - out - i * 37 % 13);
      bottom -= fall * fall * 0.12f;
    }
    giftpileDraw(box, bottom);
  }

  // Санта вигулькує з купи, роздивляється, а на нього падає ще один подарунок
  const int s = t - full - 14;
  if (s > 0)
  {
    const int face = 5, hit = 62;
    int bottom = s < 16 ? -10 + s * 10 / 16 : 0;
    if (s >= hit && s < hit + 10)
    {
      bottom = s < hit + 3 ? -2 : -1;
    }
    if (t > out + 34)
    {
      bottom = -(t - out - 34) / 2;
    }
    const int8_t looks[] = {0, -1, -1, 0, 1, 1, 0, 0};
    drawOutline(FACE_SANTA, FACE_W, face, bottom, false);
    drawFace(0, face, bottom, looks[s / 8 % 8], s % 32 < 3 || (s >= hit && s < hit + 16));
    const int drop = s - hit + 9;
    if (drop >= 0 && drop < 22) // Подарунок на маківку і вбік
    {
      const int px = face + 5 + (drop > 9 ? (drop - 9) * 1.4f : 0);
      const int py = drop <= 9 ? 16 - drop * 7 / 9 : 9 + (drop - 9) * (13 - drop + 9) / 12 - (drop > 15 ? (drop - 15) * 2 : 0);
      drawOutline(GIFT_BLUE, GIFT_W, px, py, false);
      drawFigure(GIFT_BLUE, GIFT_W, px, py, false);
    }
  }
  endScene(320);
}
