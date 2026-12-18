// Санта і ялинка

const char SANTA_WALK1[] PROGMEM =
  ".....RRR..."
  "...WRRRR..."
  "....WWWWW.."
  ".TT.SSKS..."
  "TTTTWWWSW.."
  "TTTTRWWWW.."
  "TTTTRRRRRS."
  ".TT.KKKYK.."
  "....RRRRR.."
  "....bb.bb..";
const char SANTA_WALK2[] PROGMEM =
  ".....RRR..."
  "...WRRRR..."
  "....WWWWW.."
  ".TT.SSKS..."
  "TTTTWWWSW.."
  "TTTTRWWWW.."
  "TTTTRRRRRS."
  ".TT.KKKYK.."
  "....RRRRR.."
  ".....bbb...";
const char GIFT_RED[] PROGMEM = "RYR" "YYY" "RYR";
const char GIFT_PINK[] PROGMEM = "PYP" "YYY" "PYP";

void drawGift(byte kind, int left, int bottom)
{
  drawFigure(kind == 0 ? GIFT_RED : kind == 1 ? GIFT_BLUE : GIFT_PINK, GIFT_W, left, bottom, false);
}

void santaScene()
{
  startScene();
  const int t = sceneTime;
  const int treeLeft = 30;
  const int stop = 10;
  const int arrive = (stop + SANTA_W) * 2;
  const int lit = arrive + 90;
  drawSnowfall();
  drawGround();
  drawFigure(TREE, TREE_W, treeLeft, 0, false);

  const byte bulbs[][2] = {{4, 7}, {3, 6}, {5, 5}, {3, 4}, {5, 4}, {2, 3}, {6, 3}, {4, 2}, {2, 1}, {6, 1}};
  if (t >= lit)
  {
    for (int i = treeLeft; i < treeLeft + TREE_W; i++)
    {
      for (byte j = 1; j < HEIGHT; j++)
      {
        leds[getPixelNumber(i, j)].nscale8_video(70);
      }
    }
    for (byte i = 0; i < 10; i++)
    {
      const byte light = sin8((t - lit) * 9 + i * 77);
      dot(treeLeft + bulbs[i][0], bulbs[i][1], CHSV(i * 70, 235, light > 90 ? 255 : 60));
    }
    const byte star = 150 + scale8(sin8((t - lit) * 12), 105);
    dot(treeLeft + 4, 9, CRGB(star, star * 2 / 3, 10));
    glow(treeLeft + 3, 9, CRGB(90, 50, 0), star);
    glow(treeLeft + 5, 9, CRGB(90, 50, 0), star);
  }

  const int places[] = {treeLeft - 3, treeLeft + 8, treeLeft + 11};
  for (byte i = 0; i < 3; i++) // Подарунки вилітають з мішка
  {
    const int s = t - arrive - 8 - i * 24;
    if (s < 0)
    {
      continue;
    }
    const int fly = min(s, 18);
    const int from = stop + 2;
    drawGift(i, from + (places[i] - from) * fly / 18, fly > 8 ? 6 - (fly - 8) * 3 / 5 : 6);
  }

  if (t < arrive)
  {
    drawFigure(t / 4 % 2 ? SANTA_WALK1 : SANTA_WALK2, SANTA_W, t / 2 - SANTA_W, 0, false);
  }
  else if (t < lit)
  {
    drawFigure(SANTA_WALK1, SANTA_W, stop, 0, false);
  }
  else
  {
    drawFigure(t / 7 % 2 ? SANTA_CHEER : SANTA_FRONT, SANTA_W, stop, 0, false);
  }
  endScene(lit + 110);
}
