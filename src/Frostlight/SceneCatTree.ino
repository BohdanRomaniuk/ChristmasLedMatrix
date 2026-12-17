// Кіт і ялинка

#define CATTREE_W 14
const char CATTREE_WALK1[] PROGMEM =
  "N........N...N"
  "N........NNNNN"
  ".N.......NENEN"
  ".NNnNNnNNNcFcN"
  "..NNnNNnNNNNN."
  "..NNNNNNNNNc.."
  "..N.N...N.N..."
  "..N..N..N..N..";
const char CATTREE_WALK2[] PROGMEM =
  ".N.......N...N"
  "N........NNNNN"
  "N........NENEN"
  ".NNnNNnNNNcFcN"
  "..NNnNNnNNNNN."
  "..NNNNNNNNNc.."
  "...NN....NN..."
  "..N.N...N.N...";
const char CATTREE_SIT1[] PROGMEM =
  ".......N...N.."
  ".......NNNNN.."
  ".......NENEN.."
  ".......NcFcN.."
  "......NNNNN..."
  "N....NnNNcc..."
  "N...NNnNNcc..."
  ".NNNNNNN.NNN..";
const char CATTREE_SIT2[] PROGMEM =
  ".......N...N.."
  ".......NNNNN.."
  ".......NENEN.."
  ".......NcFcN.."
  "......NNNNN..."
  ".....NnNNcc..."
  "NN..NNnNNcc..."
  "..NNNNNN.NNN..";
const char CATTREE_RAISE[] PROGMEM = // Замахується
  ".......N...N.."
  ".......NNNNN.N"
  ".......NENENNN"
  ".......NcFcNN."
  "......NNNNNN.."
  "N....NnNNcc..."
  "N...NNnNNcc..."
  ".NNNNNNN.NN...";
const char CATTREE_HIT[] PROGMEM = // Дістає лапою
  ".......N...N.."
  ".......NNNNN.."
  ".......NENEN.."
  ".......NcFcN.."
  "......NNNNNNNN"
  "N....NnNNcc.NN"
  "N...NNnNNcc..."
  ".NNNNNNN.NN...";
const char CATTREE_CROUCH1[] PROGMEM = // Прицілюється і крутить задом
  "N............."
  "N............."
  ".NNN.....N...N"
  ".NNnNN...NNNNN"
  "..NNnNNnNNENEN"
  "..NNNNNNNNcFcN"
  "..NN.NN..NNNN.";
const char CATTREE_CROUCH2[] PROGMEM =
  "..N..........."
  ".N............"
  "NNNN.....N...N"
  "NNnNN....NNNNN"
  ".NNnNNnNNNENEN"
  ".NNNNNNNNNcFcN"
  ".NN.NN...NNNN.";
const char CATTREE_LEAP[] PROGMEM =
  "N........N...N"
  ".N.......NNNNN"
  ".NNnNNnNNNENEN"
  "..NNnNNnNNcFcN"
  ".NNNNNNNNNNNNN"
  "NN..........NN";
#define CATTREE_HEAD_W 9
const char CATTREE_HEAD[] PROGMEM = // Голова із зіркою. 0 - зірка
  "....0...."
  "..00000.."
  "...000..."
  "N..0.0..N"
  "NN.....NN"
  "NNNNNNNNN"
  "NEENNNEEN"
  "NEKcFcKEN"
  ".NNcccNN.";
// Ялинка: стовбур у стовпчику 9, ліворуч довга гілка для кульки. 0 - зірка, 1-5 - вогники, 6, 7 - хвоя і хвоя в тіні
#define CATTREE_FIR_W 16
const char CATTREE_FIR[] PROGMEM =
  ".........0......"
  "........000....."
  "........666....."
  ".......61662...."
  "7666666666666..."
  ".......63666...."
  "....64666666567."
  "......6626616..."
  "...6165666366466"
  "........bbb.....";
#define CATTREE_DOWN_W 18
const char CATTREE_DOWN[] PROGMEM = // Лежить верхівкою ліворуч
  "..............6..."
  ".........6...66..."
  "........66..616..."
  "....6..626.6636..."
  "...66766667646bbb."
  "..66676366725666bb"
  ".166676666746616.."
  "6666476665266636..";
#define CATTREE_GIFT_W 5
const char CATTREE_GIFT[] PROGMEM =
  ".Y.Y."
  "..Y.."
  "RRYRR"
  "RRYRR"
  "YYYYY"
  "RRYRR"
  "RRYRR";

// Ялинка хилиться: ряди гілок лишаються цілими, тільки зсуваються і осідають
void cattreeLean(float angle, const CRGB *colors)
{
  for (int py = 0; py < HEIGHT; py++)
  {
    const int up = roundf(py / cosf(angle));
    for (int i = 0; i < CATTREE_FIR_W && up < HEIGHT; i++)
    {
      const char letter = CATTREE_FIR[(HEIGHT - 1 - up) * CATTREE_FIR_W + i];
      if (letter != '.')
      {
        dot(23 + i + roundf(up * sinf(angle)), py, artColor(letter, colors));
      }
    }
  }
}

// Точка на ялинці, що хилиться: side - відстань від стовбура, up - висота
void cattreeSpot(int side, int up, float angle, CRGB color)
{
  dot(32 + side + roundf(up * sinf(angle)), roundf(up * cosf(angle)), color);
}

void cattreeBall(float cx, float cy, CRGB color)
{
  drawDisc(cx, cy, 2.1f, CRGB(0, 0, 0), 1);
  drawDisc(cx, cy, 1.35f, color, 1);
  addLight(cx - 0.5f, cy + 0.6f, CRGB(80, 70, 60));
}

void cattreeScene()
{
  startScene();
  const int t = sceneTime;
  const int leap = 134, hit = 144, fall = 184, crash = 196, dark = 218, eyes = 246, pop = 264, light = 286;

  // Гірлянда: горить, після падіння миготить і гасне, наприкінці вмикається знову
  float power = 1;
  if (t >= crash && t < light)
  {
    power = t < dark && random(dark - crash) > t - crash ? 1 : 0.04f;
  }
  const CRGB gold = CRGB(255, 170, 24);
  CRGB colors[8];
  colors[0] = gold;
  for (byte i = 1; i < 6; i++)
  {
    const float on = t >= light ? passed(light + i * 2, light + 2 + i * 2) : power;
    colors[i] = bulbColor(i - 1) % byte(on * (90 + scale8(sin8(t * 8 + i * 51), 165)));
  }
  const float shade = t < crash ? 1 : 0.45f + 0.55f * eased(light, light + 10);
  colors[6] = CRGB(0, 78, 10) % byte(255 * shade);
  colors[7] = CRGB(0, 34, 5) % byte(255 * shade);

  for (int px = 0; px < WIDTH; px++) // Підлога
  {
    dot(px, 0, px % 6 < 5 ? CRGB(20, 8, 2) : CRGB(8, 3, 1));
  }
  drawArt(CATTREE_GIFT, CATTREE_GIFT_W, 40, 0, false, colors);

  worldShift = t < crash ? 2 : 7; // Ялинка стоїть і падає у правій секції
  if (t < crash)
  {
    float angle = 0;
    if (t >= hit)
    {
      angle = 0.4f * eased(hit, hit + 9) - 0.84f * eased(hit + 9, hit + 22) + 0.78f * eased(hit + 22, hit + 34) - 0.34f * eased(hit + 34, fall);
      const float drop = passed(fall, crash);
      angle -= 1.05f * drop * drop;
    }
    cattreeLean(angle, colors);
    if (t < hit)
    {
      const int first = t - 60, second = t - 92; // Двічі вдарив лапою
      float swing = 0.1f * sinf(t * 0.16f);
      swing += first > 0 ? 0.9f * expf(-first * 0.07f) * sinf(first * 0.42f) : 0;
      swing += second > 0 ? 1.2f * expf(-second * 0.045f) * sinf(second * 0.42f) : 0;
      cattreeBall(23 + 2.6f * sinf(swing), 5 - 2.6f * cosf(swing), CRGB(240, 0, 0));
      dot(roundf(23 + sinf(swing)), 4, CRGB(120, 70, 6));
    }
    else // У гілках видно тільки очі, вушка та хвіст
    {
      for (int8_t side = 0; side <= 4; side++)
      {
        cattreeSpot(side, 4, angle, side % 2 && t % 17 > 2 ? CRGB(170, 255, 50) : CRGB(0, 0, 0));
        cattreeSpot(side, 5, angle, side % 2 ? spriteColor('N') : CRGB(0, 0, 0));
      }
      for (int8_t i = 0; i < 5; i++)
      {
        cattreeSpot(-4 - i, 3 + roundf(sinf(t * 0.55f) * i * 0.45f), angle, spriteColor('N'));
      }
    }
  }
  else
  {
    const int since = t - crash;
    const int bounce = since >= 3 && since < 7 ? 1 : 0;
    for (int i = 0; i < 8 * CATTREE_DOWN_W; i++)
    {
      if (CATTREE_DOWN[i] != '.')
      {
        dot(16 + i % CATTREE_DOWN_W, 7 - i / CATTREE_DOWN_W + bounce, artColor(CATTREE_DOWN[i], colors));
      }
    }
    if (t >= eyes && t < pop) // Очі в темряві
    {
      fillBox(18, 3, 9, 2, CRGB(0, 0, 0));
      const int look = t < eyes + 6 ? 0 : t < eyes + 11 ? -1 : t < eyes + 16 ? 1 : 0;
      if (t != eyes + 6 && t != eyes + 11)
      {
        fillBox(19 + look, 3, 2, 2, CRGB(170, 255, 50));
        fillBox(24 + look, 3, 2, 2, CRGB(170, 255, 50));
        dot(20 + look, 3, CRGB(0, 0, 0));
        dot(24 + look, 3, CRGB(0, 0, 0));
      }
    }
    if (t >= pop) // Голова з'являється з гілок
    {
      const int8_t rise[] = {-2, 0, 2, 2, 2, 1};
      const int bottom = t < pop + 6 ? rise[t - pop] : 1;
      CRGB star[1];
      star[0] = mixColors(CRGB(255, 175, 20), CRGB(255, 205, 70), t >= light ? sin8(t * 12) / 255.0f : 0);
      drawOutline(CATTREE_HEAD, CATTREE_HEAD_W, 18, bottom, false);
      drawArt(CATTREE_HEAD, CATTREE_HEAD_W, 18, bottom, false, star);
      const int wink = t - pop;
      if ((wink > 14 && wink < 18) || (wink > 48 && wink < 52)) // Кліпає
      {
        for (byte i = 0; i < 2; i++)
        {
          fillBox(19 + i * 5, bottom + 2, 2, 1, spriteColor('N'));
          fillBox(19 + i * 5, bottom + 1, 2, 1, spriteColor('n'));
        }
      }
      for (int px = 16; px < 32; px++) // Нижня гілка лишається перед котом
      {
        dot(px, 0, colors[px % 3 == 0 ? 1 + px / 3 % 5 : 6]);
        if (px % 4 == 1)
        {
          dot(px, 1, colors[6]);
        }
      }
    }
    worldShift = 2;
    const int8_t balls[][3] = {{21, -9, 9}, {26, -19, 18}, {34, 3, 8}}; // Кульки розкочуються: звідки, як далеко, як довго
    for (byte i = 0; i < 3; i++)
    {
      const float way = 1 - expf(-since / (float)balls[i][2]);
      const float hop = fabsf(sinf(since * 0.28f + i)) * 3.5f * expf(-since * 0.12f);
      cattreeBall(balls[i][0] + balls[i][1] * way, 1 + hop, bulbColor(i + 1 + (i > 0)));
    }
  }
  if (t >= hit) // Червона кулька впала першою і котиться
  {
    worldShift = 0;
    const float way = t - hit;
    cattreeBall(23 - 20.5f * (1 - expf(-way / 15)), max(1.0f, 2.5f - way * 0.6f) + fabsf(sinf(way * 0.4f)) * 2.5f * expf(-way * 0.12f), CRGB(240, 0, 0));
  }

  worldShift = 0;
  drawSparks(16);
  if ((t >= hit && t < hit + 6) || (t >= crash && t < crash + 5))
  {
    for (byte i = 0; i < 5; i++)
    {
      addSpark(t < crash ? random(25, 41) : random(23, 41), random(1, 10), 220, 96);
    }
  }

  if (t >= light + 4 && t % 3 == 0) // Зірка виблискує
  {
    addSpark(29 + random(-5, 6), random(6, 10), 200, random(3) ? 36 : 0);
  }

  if (t < hit) // Кіт
  {
    const char *pose = t / 9 % 2 ? CATTREE_SIT1 : CATTREE_SIT2;
    int left = 8, bottom = 0;
    if (t < 34)
    {
      left = -14 + t * 22 / 34;
      pose = t / 3 % 2 ? CATTREE_WALK1 : CATTREE_WALK2;
    }
    else if ((t >= 55 && t < 60) || (t >= 86 && t < 92))
    {
      pose = CATTREE_RAISE;
    }
    else if ((t >= 60 && t < 64) || (t >= 92 && t < 96))
    {
      pose = CATTREE_HIT;
    }
    else if (t >= 108 && t < leap)
    {
      pose = t / 2 % 2 || t < 116 ? CATTREE_CROUCH1 : CATTREE_CROUCH2;
    }
    else if (t >= leap)
    {
      const float fly = passed(leap, hit);
      left = 8 + 12 * fly;
      bottom = 9 * fly * (1.35f - fly);
      pose = CATTREE_LEAP;
    }
    drawArt(pose, CATTREE_W, left, bottom, false, colors);
    if (t > 42 && t < 46) // Кліпає
    {
      dot(left + 8, 5, spriteColor('n'));
      dot(left + 10, 5, spriteColor('n'));
    }
  }
  endScene(330);
}
