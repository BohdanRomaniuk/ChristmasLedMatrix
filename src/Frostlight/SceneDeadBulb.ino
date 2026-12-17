// Перегоріла лампочка

// Ельф: 5 - зелений одяг, решта - звичайні букви. Вуха стирчать, ковпак із дзвіночком
#define DEADBULB_CARRY_W 13
const char DEADBULB_CARRY1[] PROGMEM = // Несе лампочку перед собою
  "....Y........"
  "...555......."
  "..55555......"
  "SSSKSKSSS...."
  "..SSRSS...SSS"
  "..55555555SS."
  "..5YYY55....."
  "..R...R......";
const char DEADBULB_CARRY2[] PROGMEM =
  "....Y........"
  "...555......."
  "..55555......"
  "SSSKSKSSS...."
  "..SSRSS...SSS"
  "..55555555SS."
  "..5YYY55....."
  "...R.R.......";
const char DEADBULB_LOOK[] PROGMEM = // Задер голову
  ".Y..........."
  ".555........."
  ".555SKSKS...."
  "SS55SSSSSS..."
  "...SSRSS..SSS"
  "..55555555SS."
  "..5YYY55....."
  "..R...R......";
#define DEADBULB_WORK_W 14
const char DEADBULB_WORK1[] PROGMEM = // Ліва рука тримає нову лампочку, права крутить
  ".....Y........"
  "....555......."
  "...55555......"
  ".SSSKSKSSS..SS"
  "...SSRSS...5SS"
  "..5555555555.."
  "S555YYY5......"
  "...R...R......";
const char DEADBULB_WORK2[] PROGMEM =
  ".....Y........"
  "....555......."
  "...55555....SS"
  ".SSSKSKSSS..SS"
  "...SSRSS...55."
  "..555555555..."
  "S555YYY5......"
  "...R...R......";
#define DEADBULB_JOY_W 13
const char DEADBULB_JOY1[] PROGMEM =
  "SS....Y....SS"
  ".5...555...5."
  ".5..55555..5."
  ".5SSSKSKSSS5."
  "..5.SRRRS.5.."
  "...5555555..."
  "....5YYY5...."
  "....R...R....";
const char DEADBULB_JOY2[] PROGMEM = // Присів
  "......Y......"
  ".....555....."
  "....55555...."
  "..SSSKSKSSS.."
  "S...SRRRS...S"
  ".55.55555.55."
  "...RR...RR...";
#define DEADBULB_STEP_W 9
const char DEADBULB_STEP[] PROGMEM = // Подарунок замість драбини
  "PPPPYPPPP"
  "PPPPYPPPP";
#define DEADBULB_GIFT_W 7
const char DEADBULB_GIFT[] PROGMEM =
  ".YY.YY."
  "..YYY.."
  "CCCYCCC"
  "CCCYCCC"
  "CCCYCCC";

CRGB deadbulbColor(byte number)
{
  const CRGB colors[] = {CRGB(255, 0, 0), CRGB(0, 190, 12), CRGB(0, 50, 255), CRGB(225, 0, 80), CRGB(255, 140, 4)};
  return colors[number % 5];
}

// Лампочка 3 x 4 вістрям донизу, над нею цоколь. light: 0 - сіре скло, 1 - горить, більше - сяє навколо.
// spot - стовпчик з відблиском (-1, 0, 1): коли лампочку крутять, він біжить
void deadbulbGlass(int cx, int bottom, CRGB color, float light, int spot)
{
  const boolean on = light > 0.05f;
  for (int dx = -4; dx <= 4 && on; dx++)
  {
    for (int dy = -3; dy <= 6; dy++)
    {
      const float away = sqrtf(dx * dx + (dy - 1.8f) * (dy - 1.8f));
      glow(cx + dx, bottom + dy, color, constrain(light * 25 - away * 8, 0.0f, 50.0f));
    }
  }
  for (int up = 0; up < 4; up++)
  {
    for (int dx = up ? -1 : 0; dx <= (up ? 1 : 0); dx++)
    {
      CRGB glass = on ? color % byte(255 * min(0.3f + light * 0.7f, 1.0f)) : CRGB(20, 22, 29);
      if (dx == spot && up > 1)
      {
        glass = on ? mixColors(glass, CRGB(255, 220, 170), 0.5f * min(light, 1.0f)) : CRGB(74, 80, 94);
      }
      dot(cx + dx, bottom + up, glass);
    }
  }
  fillBox(cx - 1, bottom + 4, 3, 1, CRGB(60, 66, 80));
}

// Наскільки горить лампочка number: спершу мерехтить, гасне після спалаху, наприкінці сяє
float deadbulbLight(byte number, int burst, int lit)
{
  const int t = sceneTime, away = abs(number - 4);
  if (t >= lit + away * 5)
  {
    const float flash = max(0.0f, 0.8f - (t - lit - away * 5) * 0.08f);
    return 1.2f + flash + 0.22f * sinf(t * 0.35f - away * 1.4f);
  }
  if (t < burst - 18 || (number != 4 && t < burst + 2 + away * 2))
  {
    return 0.45f + 0.3f * sinf(t * 0.22f + number * 2.1f);
  }
  return number == 4 && t < burst ? (random(3) ? 0.15f : 0.95f) : 0;
}

void deadbulbScene()
{
  startScene();
  const int t = sceneTime;
  const int burst = 60, enter = 90, look = 118, hop = 136, turn = 148, toss = 178, swap = 188, screw = 204, lit = 232, down = 262, joy = 272;
  const CRGB colors[] = {CRGB(0, 0, 0), CRGB(0, 0, 0), CRGB(0, 0, 0), CRGB(0, 0, 0), CRGB(0, 0, 0), CRGB(0, 130, 18)};

  for (int px = 0; px < WIDTH; px++) // Підлога і дріт
  {
    dot(px, 0, px % 6 < 5 ? CRGB(16, 7, 2) : CRGB(6, 3, 1));
    dot(px, px % 6 == 4 ? 8 : 9, CRGB(0, 44, 10));
  }
  const int run = (t - lit) * 6 / 5; // Світло біжить дротом від нової лампочки
  for (int8_t side = -1; side <= 1 && t >= lit; side += 2)
  {
    for (byte i = 0; i < 4 && run < 28; i++)
    {
      const int px = 25 + side * (run - i);
      glow(px, px % 6 == 4 ? 8 : 9, CRGB(255, 190, 90), 255 - i * 64);
    }
  }
  for (byte i = 0; i < 8; i++)
  {
    const boolean away = i == 4 && t >= toss - 4 && t < lit; // Цоколь порожній
    if (!away)
    {
      const boolean turning = i == 4 && t >= turn && t < toss;
      deadbulbGlass(1 + i * 6, 5 - (turning && t >= turn + 20 ? 1 : 0), deadbulbColor(i), deadbulbLight(i, burst, lit), turning ? (t - turn) / 3 % 3 - 1 : t < burst || t >= lit ? 0 : -1);
    }
    fillBox(i * 6, 9, 3, 1, CRGB(60, 66, 80));
  }
  if (t >= burst && t < burst + 5) // Лампочка луснула
  {
    drawDisc(25, 6.5f, 3.2f - (t - burst) * 0.3f, CRGB(255, 225, 170), 1 - (t - burst) * 0.2f);
  }
  for (byte i = 0; i < 9 && t >= burst && t < burst + 22; i++) // Іскри летять донизу
  {
    const float s = t - burst, pace = (i - 4) * 0.5f + 0.13f;
    addLight(25 + pace * s * 0.7f, 6.5f + (0.35f + i % 3 * 0.12f) * s - 0.045f * s * s, CRGB(255, 150, 40) % byte(255 - s * 11));
  }

  drawArt(DEADBULB_STEP, DEADBULB_STEP_W, 11, 0, false, colors);
  if (t < hop + 9) // Бант, доки на нього не стали
  {
    drawArt("YY.YY.YYY.", 5, 13, 2, false, colors);
  }
  drawArt(DEADBULB_GIFT, DEADBULB_GIFT_W, 37, 0, false, colors);

  if (t >= enter)
  {
    // Де ельф і що робить
    const char *pose = DEADBULB_CARRY1;
    int width = DEADBULB_CARRY_W, left = 1, bottom = 0;
    float bulbX = 12, bulbY = 4;
    int spin = 0;
    if (t < look) // Прийшов підстрибцем
    {
      left = -13 + (t - enter) / 2;
      bottom = t / 4 % 2;
      pose = bottom ? DEADBULB_CARRY2 : DEADBULB_CARRY1;
      bulbX = left + 11;
      bulbY = 4 + bottom;
    }
    else if (t < hop) // Дивиться вгору
    {
      pose = t < hop - 4 ? DEADBULB_LOOK : DEADBULB_CARRY1;
    }
    else if (t < hop + 10) // Вистрибує на подарунок
    {
      const float fly = passed(hop, hop + 10);
      left = 1 + roundf(10 * fly);
      bottom = roundf(2 * fly + 10 * fly * (1 - fly));
      pose = DEADBULB_CARRY2;
      bulbX = 12 - 4 * fly;
      bulbY = 4 - 2 * fly + 8 * fly * (1 - fly);
    }
    else if (t < down) // Працює
    {
      width = DEADBULB_WORK_W;
      left = 10;
      bottom = 2;
      const boolean busy = t < toss - 4 || (t >= screw && t < lit);
      pose = busy ? (t / 4 % 2 ? DEADBULB_WORK1 : DEADBULB_WORK2) : t < toss + 3 || t >= swap + 8 ? DEADBULB_WORK2 : DEADBULB_WORK1;
      bulbX = 8;
      bulbY = 2;
      if (t >= swap) // Перекладає нову лампочку в праву руку, підносить і вкручує
      {
        bulbX = 8 + 17 * eased(swap, swap + 10);
        bulbY = 2 + 2 * eased(swap + 8, swap + 15) + (t >= lit - 8 ? 1 : 0);
        spin = t >= screw ? 1 - (t - screw) / 3 % 3 : 0;
      }
    }
    else
    {
      width = DEADBULB_JOY_W;
      left = 22;
      pose = DEADBULB_JOY1;
      if (t < joy) // Зістрибує
      {
        const float fly = passed(down, joy);
        left = 9 + roundf(13 * fly);
        bottom = roundf(2 - 2 * fly + 6 * fly * (1 - fly));
      }
      else
      {
        const int8_t jump[] = {0, 0, 0, 1, 2, 2, 2, 2, 1, 0};
        const int s = (t - joy) % 12;
        pose = s < 3 || s > 10 ? DEADBULB_JOY2 : DEADBULB_JOY1;
        bottom = s < 10 ? jump[s] : 0;
      }
    }
    drawOutline(pose, width, left, bottom, false);
    if (t < lit) // Нова лампочка світить у руках
    {
      for (int8_t dx = -2; dx <= 2; dx++)
      {
        for (int8_t dy = -1; dy <= 4; dy++)
        {
          dot(roundf(bulbX) + dx, roundf(bulbY) + dy, CRGB(0, 0, 0));
        }
      }
    }
    drawArt(pose, width, left, bottom, false, colors);
    if (t < lit)
    {
      deadbulbGlass(roundf(bulbX), roundf(bulbY), deadbulbColor(4), 1.5f + 0.15f * sinf(t * 0.4f), spin);
    }
  }

  if (t >= toss - 4 && t < toss + 18) // Стара лампочка летить через плече
  {
    const float fly = passed(toss, toss + 12);
    if (fly < 1)
    {
      const float px = 25 - 22 * fly, py = 5 + 18 * fly * (1 - fly) - 4 * fly;
      drawDisc(px, py, 1.8f, CRGB(0, 0, 0), 1);
      drawDisc(px, py, 1.1f, CRGB(80, 86, 104), 1);
      dot(roundf(px + cosf(t * 1.3f)), roundf(py + sinf(t * 1.3f)), CRGB(190, 200, 220));
    }
    else if (t < toss + 15)
    {
      addSpark(3 + random(-2, 3), random(0, 4), 255, 0);
      addSpark(3 + random(-3, 4), random(0, 3), 200, 0);
    }
  }
  if (t == lit || (t >= joy && t % 4 == 0))
  {
    addSpark(t == lit ? 25 : random(WIDTH), t == lit ? 9 : random(3, 10), 255, t % 8 ? 0 : 36);
  }
  drawSparks(18);
  endScene(332);
}
