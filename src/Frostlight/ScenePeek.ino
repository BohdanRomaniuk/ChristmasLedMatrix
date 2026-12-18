// Хто там у вікні?

// Висота фігурки: вистрибує, чекає і ховається
int peekHeight(int step, int hold)
{
  const int8_t up[] = {-10, -8, -6, -4, -2, 0, 1, 1, 0};
  if (step < 0)
  {
    return -10;
  }
  if (step < 9)
  {
    return up[step];
  }
  return step < 9 + hold ? 0 : max(-10, -(step - 8 - hold) * 2);
}

void peekScene()
{
  startScene();
  const byte order[] = {0, 1, 2};
  const int places[] = {4, 28, 4};
  const int8_t looks[] = {0, 0, -1, -1, 0, 1, 1, 0};
  drawStars();
  for (byte i = 0; i < 3; i++)
  {
    const int s = sceneTime - i * 66;
    if (s >= 0 && s < 66)
    {
      const int bottom = peekHeight(s, 44);
      drawFace(order[i], places[i], bottom, s > 9 ? looks[(s - 9) / 6 % 8] : 0, s % 30 < 2);
    }
  }
  for (byte i = 0; i < 3; i++) // Разом
  {
    const int s = sceneTime - 206 - i * 5;
    if (s >= 0)
    {
      const int hop = s > 12 && s < 80 && (s + i * 4) / 6 % 2 ? -1 : 0;
      drawFace(i == 1 ? 2 : i == 2 ? 1 : 0, i == 0 ? 4 : i == 1 ? 22 : 32, peekHeight(s, 84) + hop, 0, s % 34 < 2);
    }
  }
  endScene(330);
}
