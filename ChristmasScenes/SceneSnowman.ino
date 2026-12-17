// Сніговики ліплять себе

#define HAT_W 5
const char HAT[] PROGMEM =
  ".HHH."
  "HHHHH";

// Снігова куля, що котиться. Центр у сотих долях діода
void drawBall(int centerX, int centerY, int radius)
{
  const float angle = -centerX / (float)max(radius, 1);
  const int markX = centerX + cos(angle) * radius * 0.55;
  const int markY = centerY + sin(angle) * radius * 0.55;
  for (int px = (centerX - radius) / 100 - 1; px <= (centerX + radius) / 100 + 1; px++)
  {
    for (int py = 0; py < HEIGHT; py++)
    {
      const long dx = px * 100 + 50 - centerX;
      const long dy = py * 100 + 50 - centerY;
      if (dx * dx + dy * dy <= (long)radius * radius)
      {
        const boolean mark = abs(px * 100 + 50 - markX) < 60 && abs(py * 100 + 50 - markY) < 60;
        const boolean shade = (dx - dy) * 10 > radius * 10L && dx * dx + dy * dy > (long)radius * radius * 4 / 10;
        dot(px, py, figureColor(mark || shade ? 'w' : 'W'));
      }
    }
  }
}

void snowmanScene()
{
  startScene();
  const int left = 5; // У лівій секції, а права повторює її дзеркально
  const int center = (left + 5) * 100 + 50;
  drawGround();
  wallW = WIDTH; // Що виходить за ліву секцію - не видно

  const int t = sceneTime;
  if (t < 60) // Котиться нижня куля і росте
  {
    const int radius = 120 + t * 4;
    drawBall(-300 + (center + 300L) * t / 60, min(radius, 360), min(radius, 360));
  }
  else if (t < 110) // Друга куля приїжджає справа і застрибує нагору
  {
    const int s = t - 60;
    drawBall(center, 320, 360);
    const int cx = SECTION * 100 + 300 - (SECTION * 100 + 300L - center) * min(s, 46) / 46;
    const int cy = s < 34 ? 250 : min(780, 250 + (s - 34) * 60);
    drawBall(cx, cy, 260);
  }
  else if (t < 124)
  {
    drawBall(center, 320, 360);
    drawBall(center, 680, 260);
    drawFigure(HAT, HAT_W, left + 3, 8 + (123 - t) / 2, false);
  }
  else
  {
    const int s = t - 124;
    const char *pose = SNOWMAN_REST;
    if (s > 20 && s < 80)
    {
      pose = s / 5 % 2 ? SNOWMAN_WAVE1 : SNOWMAN_WAVE2;
    }
    else if (s % 34 < 3)
    {
      pose = SNOWMAN_BLINK;
    }
    const int sway = s > 92 ? (s / 8 % 2 ? 1 : -1) : 0; // Танцює
    drawFigure(pose, SNOWMAN_W, left + sway, 0, s > 92 && s / 16 % 2);
  }
  twinSection();
  wallW = 0;
  drawSnowfall();
  endScene(290);
}
