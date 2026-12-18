// Дзвони грають «Щедрика»

#define BELLS 4
const float BELL_X[BELLS] = {5, 15.5f, 27.5f, 38};
const float BELL_SIZE[BELLS] = {4.4f, 3.9f, 3.5f, 3.1f};

// Скільки кроків тому вдарив дзвін, 999 - ще не бив
int sinceStrike(byte bell, int t)
{
  const int bar = 24; // Такт: чверть, дві восьмі, чверть - сі, ля, сі, соль
  const byte tune[][2] = {{3, 0}, {2, 8}, {3, 12}, {1, 16}};
  int since = 999;
  for (int start = 6; start <= t; start += bar)
  {
    const int number = start / bar;
    for (const byte *note : tune)
    {
      if (note[0] == bell && t >= start + note[1])
      {
        since = t - start - note[1];
      }
    }
    if (number >= 3 && bell == 0) // Вступає найбільший
    {
      since = t - start;
      if (number >= 7 && t >= start + 12)
      {
        since = t - start - 12;
      }
    }
  }
  return since;
}

void bellsScene()
{
  startScene();
  for (int px = 0; px < WIDTH; px++) // Ялинова гілка
  {
    dot(px, 9, px * 3 % 5 < 3 ? CRGB(0, 62, 10) : CRGB(0, 26, 4));
    if (px % 6 == 1)
    {
      dot(px, 9, CRGB(CHSV(px * 37, 240, sin8(sceneTime * 5 + px * 20))));
    }
  }
  for (byte bell = 0; bell < BELLS; bell++)
  {
    drawBell(BELL_X[bell], BELL_SIZE[bell], 0, sinceStrike(bell, sceneTime));
    dot(roundf(BELL_X[bell]), 9, CRGB(235, 0, 0));
  }
  endScene(290);
}
