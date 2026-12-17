// Бій сніжками

const char SANTA_THROW[] PROGMEM =
  ".....RRR..."
  "...WRRRR..S"
  "....WWWWW.R"
  "....SSKS.RR"
  "....WWWSWR."
  "....RWWWW.."
  "....RRRRR.."
  "....KKKYK.."
  "....RRRRR.."
  "....bb.bb..";
const char SANTA_READY[] PROGMEM =
  ".....RRR..."
  "...WRRRR..."
  "....WWWWW.."
  "....SSKS..."
  "....WWWSW.."
  "....RWWWW.."
  "....RRRRRS."
  "....KKKYK.."
  "....RRRRR.."
  "....bb.bb..";

// Кидок: від плеча до обличчя по дузі, 14 кроків
void drawThrow(int step, int from, int to, int radius)
{
  if (step < 0 || step > 14)
  {
    return;
  }
  const int px = from + (to - from) * step / 14;
  const int py = 6 + (step * (14 - step)) / 16;
  if (radius)
  {
    for (int i = -1; i <= 1; i++)
      for (int j = -1; j <= 1; j++)
        dot(px + i, py - 1 + j, figureColor(i == 1 && j == -1 ? 'w' : 'W'));
  }
  else
  {
    dot(px, py, figureColor('W'));
    glow(px + (from < to ? -1 : 1), py, CRGB(60, 70, 100), 255);
  }
}

void drawSplash(int step, int px, int py)
{
  if (step < 0 || step > 8)
  {
    return;
  }
  const int8_t way[][2] = {{-2, 1}, {-1, 2}, {1, 2}, {2, 1}, {-2, -1}, {2, -1}, {0, 2}, {0, -2}};
  for (byte i = 0; i < 8; i++)
  {
    glow(px + way[i][0] * (step + 2) / 4, py + way[i][1] * (step + 2) / 4 - step * step / 24, CRGB(190, 200, 220), 255 - step * 28);
  }
}

void snowballScene()
{
  startScene();
  const int t = sceneTime;
  const int snowman = 3;
  const int santa = 31;
  drawSnowfall();
  drawGround();

  // Сніговик кидає на 20, Санта відповідає на 64, снігова брила летить на 112
  const boolean hitSanta = t >= 34 && t < 42;
  const boolean hitSnowman = t >= 78 && t < 86;
  const boolean buried = t >= 130 && t < 176;
  const char *left = SNOWMAN_REST;
  if ((t > 10 && t < 20) || (t > 94 && t < 116))
  {
    left = t / 3 % 2 ? SNOWMAN_WAVE1 : SNOWMAN_WAVE2;
  }
  else if (hitSnowman)
  {
    left = SNOWMAN_BLINK;
  }
  else if (t > 136)
  {
    left = t / 5 % 2 ? SNOWMAN_WAVE1 : SNOWMAN_WAVE2;
  }
  drawFigure(left, SNOWMAN_W, snowman - (hitSnowman ? 1 : 0), 0, false);

  const boolean throwing = t > 52 && t < 64;
  if (buried) // Санта під снігом: видно тільки очі
  {
    for (int px = 0; px < 11; px++)
    {
      const int top = 9 - abs(px - 5) * abs(px - 5) / 4;
      for (int py = 0; py < top; py++)
      {
        dot(santa + px, py, figureColor(px > 7 ? 'w' : 'W'));
      }
    }
    if (t % 20 > 2)
    {
      dot(santa + 3, 6, CRGB(0, 0, 0));
      dot(santa + 6, 6, CRGB(0, 0, 0));
    }
    drawFigure("RRR" "RRR", 3, santa + 4, 8, false);
  }
  else
  {
    const boolean cheer = t >= 176;
    drawFigure(cheer ? (t / 6 % 2 ? SANTA_CHEER : SANTA_FRONT) : throwing ? SANTA_THROW : SANTA_READY, SANTA_W, santa + (hitSanta ? 1 : 0), 0, !cheer);
  }
  drawThrow(t - 20, snowman + 10, santa + 2, 0);
  drawSplash(t - 34, santa + 2, 6);
  drawThrow(t - 64, santa, snowman + 8, 0);
  drawSplash(t - 78, snowman + 8, 6);
  drawThrow(t - 116, snowman + 10, santa + 4, 1);
  drawSplash(t - 130, santa + 4, 7);
  endScene(220);
}
