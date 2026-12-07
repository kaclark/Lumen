/* An original, intimate Baroque chapel. Metres: 10 wide, 18 long, 8.6 high.
 * Detail is concentrated in the reredos, cornice and ceiling, not repeated
 * through a cathedral. Keep the complete scene under 250,000 triangles. */
static void chapelGold(void) { col(.64f, .39f, .105f, 2); }
static void chapelStucco(void) { col(.70f, .64f, .52f, 15); }
static void roundedFrame(V center, V u, float width, float height,
                         float radius) {
  V v = {0, 1, 0};
  float r = width * .5f, spring = height - r;
  tube(add(center, scale(u, -r)),
       add(add(center, scale(u, -r)), scale(v, spring)), radius, 10);
  tube(add(center, scale(u, r)),
       add(add(center, scale(u, r)), scale(v, spring)), radius, 10);
  tube(add(center, scale(u, -r)), add(center, scale(u, r)), radius, 10);
  V prev = add(add(center, scale(u, r)), scale(v, spring));
  for (int i = 1; i <= 32; i++) {
    float a = i * PI / 32;
    V p =
        add(center, add(scale(u, cosf(a) * r), scale(v, spring + sinf(a) * r)));
    tube(prev, p, radius, 10);
    prev = p;
  }
}
static void chapelWindow(int side, float z) {
  V c = {side * 4.81f, 3.55f, z}, u = {0, 0, 1};
  col(.82, .71, .43, 17);
  quad(add(c, scale(u, -.68f)), add(c, scale(u, .68f)),
       add(add(c, scale(u, .68f)), (V){0, 2.7f, 0}),
       add(add(c, scale(u, -.68f)), (V){0, 2.7f, 0}), -1, 0, 1, 1);
  for (int j = 0; j < 3; j++) {
    chapelStucco();
    if (j == 1)
      chapelGold();
    roundedFrame((V){side * (4.77f - j * .035f), 3.48f - j * .05f, z}, u,
                 1.5f + j * .18f, 2.82f + j * .13f, .065f);
  }
  // Lead cames are modelled, with a small amber medallion in the shader.
  col(.13, .10, .065, 2);
  tube((V){side * 4.73f, 3.6f, z}, (V){side * 4.73f, 6.1f, z}, .018f, 6);
  for (int i = 1; i < 5; i++)
    tube((V){side * 4.73f, 3.55f + i * .43f, z - .65f},
         (V){side * 4.73f, 3.55f + i * .43f, z + .65f}, .015f, 6);
  chapelGold();
  ring3((V){side * 4.71f, 4.85f, z}, u, (V){0, 1, 0}, .30f, .025f, 32);
}
static void chapelPilaster(int side, float z) {
  float x = side * 4.63f;
  col(.34, .27, .19, 8);
  box(x, 0, z, .66f, .26f, .87f);
  chapelStucco();
  box(x, .26f, z, .51f, .18f, .73f);
  col(.39, .29, .20, 8);
  box(x, .44f, z, .36f, 4.88f, .54f);
  // Recessed fluting on the visible face; a few smooth shafts give a deep
  // profile.
  for (int k = -1; k <= 1; k++) {
    chapelStucco();
    tube((V){side * 4.39f, .59f, z + k * .14f},
         (V){side * 4.39f, 5.17f, z + k * .14f}, .035f, 8);
  }
  chapelGold();
  box(x, 5.26f, z, .61f, .12f, .82f);
  // A restrained number of solid acanthus leaves at each capital.
  for (int k = -2; k <= 2; k++)
    leaf3((V){side * 4.36f, 5.04f, z + k * .12f}, (V){-side * .28f, 1, 0},
          (V){0, 0, 1}, .43f);
  box(x, 5.48f, z, .68f, .12f, .95f);
}
static void chapelPanel(int side, float z) {
  float x = side * 4.77f;
  col(.29, .17, .10, 8);
  box(side * 4.86f, .16f, z, .20f, 1.55f, 3.75f);
  chapelGold();
  for (int j = 0; j < 2; j++) {
    float y = .32f + j * 1.19f;
    tube((V){x, y, z - 1.64f}, (V){x, y, z + 1.64f}, .022f, 6);
  }
  for (int s = -1; s <= 1; s += 2)
    tube((V){x, .32f, z + s * 1.64f}, (V){x, 1.51f, z + s * 1.64f}, .022f, 6);
  rosette((V){side * 4.73f, .92f, z}, (V){0, 0, 1}, (V){0, 1, 0}, .24f, 6);
}
static V ceilingPoint(float angle, float z, float inset) {
  return (V){(4.9f - inset) * cosf(angle), 5.8f + (2.8f - inset) * sinf(angle),
             z};
}
static void ceilingRib(float z, float thickness) {
  V prev = ceilingPoint(0, z, .025f);
  for (int i = 1; i <= 48; i++) {
    V p = ceilingPoint(i * PI / 48, z, .025f);
    float inOval =
        p.x * p.x / (1.92f * 1.92f) + (z - 9) * (z - 9) / (3.55f * 3.55f);
    if (inOval > 1.0f)
      tube(prev, p, thickness, 8);
    prev = p;
  }
}
static void chapelCeiling(void) {
  casts = 0;
  chapelStucco();
  // Smooth barrel, with explicit normals; a sealed roof backs the curved shell.
  for (int i = 0; i < 48; i++) {
    float a = i * PI / 48, b = (i + 1) * PI / 48;
    V na = norm((V){-cosf(a) / 4.9f, -sinf(a) / 2.8f, 0}),
      nb = norm((V){-cosf(b) / 4.9f, -sinf(b) / 2.8f, 0});
    smoothQuad(ceilingPoint(a, 0, 0), ceilingPoint(b, 0, 0),
               ceilingPoint(b, 18, 0), ceilingPoint(a, 18, 0), na, nb, nb, na);
  }
  box(0, 8.65f, 9, 10.6f, .2f, 19);
  // Gilt coffer borders follow the ceiling rather than hovering beneath it.
  for (int j = 0; j < 5; j++) {
    chapelGold();
    ceilingRib(.55f + j * 4.2f, .038f);
  }
  for (int i = 1; i < 6; i++) {
    float a = i * PI / 6;
    chapelGold();
    float x = ceilingPoint(a, 0, 0).x;
    if (fabsf(x) < 1.92f) {
      float extent = 3.55f * sqrtf(1 - x * x / (1.92f * 1.92f));
      tube(ceilingPoint(a, .55f, .025f), ceilingPoint(a, 9 - extent, .025f),
           .032f, 8);
      tube(ceilingPoint(a, 9 + extent, .025f), ceilingPoint(a, 17.35f, .025f),
           .032f, 8);
    } else
      tube(ceilingPoint(a, .55f, .025f), ceilingPoint(a, 17.35f, .025f), .032f,
           8);
  }
  for (int j = 0; j < 4; j++)
    for (int i = 0; i < 6; i++) {
      float a = (i + .5f) * PI / 6, z = 2.65f + j * 4.2f;
      V p = ceilingPoint(a, z, .045f), u = {-sinf(a), cosf(a), 0},
        v = {0, 0, 1};
      if (p.x * p.x / (1.92f * 1.92f) + (z - 9) * (z - 9) / (3.55f * 3.55f) <
          1.12f)
        continue;
      chapelGold();
      ring3(p, u, v, .37f, .027f, 24);
      // A few large sculpted flowers are legible from the floor.
      rosette(p, u, v, .22f, 6);
    }
  // Original painted medallion lies on the barrel itself, in a gilded oval.
  // Forty-eight triangles carry the painted detail instead of extra sculptures.
  col(.85, .78, .64, 18);
  for (int i = 0; i < 24; i++) {
    float x = -1.72f + i * 3.44f / 24, x2 = -1.72f + (i + 1) * 3.44f / 24;
    float y = 5.8f + 2.8f * sqrtf(1 - x * x / (4.9f * 4.9f)) - .022f;
    float y2 = 5.8f + 2.8f * sqrtf(1 - x2 * x2 / (4.9f * 4.9f)) - .022f;
    quad((V){x, y, 5.65f}, (V){x2, y2, 5.65f}, (V){x2, y2, 12.35f},
         (V){x, y, 12.35f}, i / 24.f, 0, (i + 1) / 24.f, 1);
  }
  chapelGold();
  for (int j = 0; j < 3; j++) {
    V prev = {0};
    for (int i = 0; i <= 80; i++) {
      float a = i * 2 * PI / 80, x = cosf(a) * (1.74f + j * .07f);
      V p = {x, 5.8f + 2.8f * sqrtf(1 - x * x / (4.9f * 4.9f)) - .06f,
             9 + sinf(a) * (3.36f + j * .07f)};
      if (i)
        tube(prev, p, .026f, 8);
      prev = p;
    }
  }
  for (int i = 0; i < 20; i++) {
    float a = i * 2 * PI / 20, x = cosf(a) * 1.92f;
    V base = {x, 5.8f + 2.8f * sqrtf(1 - x * x / (4.9f * 4.9f)) - .09f,
              9 + sinf(a) * 3.55f};
    chapelStucco();
    leaf3(base, (V){cosf(a), -.12f, sinf(a)}, (V){-sinf(a), 0, cosf(a)}, .48f);
  }
  casts = 1;
}
static void chapelAltar(void) {
  col(.41, .33, .24, 8);
  box(0, 0, 15.65f, 8.8f, .16f, 4.6f);
  col(.60, .53, .42, 8);
  box(0, .16f, 15.9f, 7.6f, .16f, 4.1f);
  // Reredos: paired twisted columns and a real seventeenth-century painting.
  col(.22, .13, .075, 8);
  box(0, .32f, 17.6f, 5.6f, .66f, .58f);
  for (int s = -1; s <= 1; s += 2) {
    col(.35, .24, .14, 8);
    box(s * 2.22f, .32f, 17.25f, .83f, .61f, .85f);
    solomonic(s * 2.22f, .93f, 17.28f, 4.65f, .235f);
    col(.25, .16, .10, 8);
    box(s * 3.8f, .32f, 16.45f, .87f, .75f, .85f);
    saint((V){s * 3.8f, 1.07f, 16.45f}, 2.25f, 1);
    // Bracket scrolls and garlands surround the painted altarpiece.
    chapelGold();
    scroll3((V){s * 2.85f, 4.7f, 17.25f}, (V){s, 0, 0}, (V){0, 1, 0}, .55f, PI,
            1.2f);
    for (int j = 0; j < 4; j++)
      leaf3((V){s * (2.58f + .07f * j), 3.6f - j * .4f, 17.18f},
            (V){s * .2f, -1, 0}, (V){s, 0, 0}, .38f);
  }
  painting((V){0, 3.65f, 17.48f}, 3.0f, 3.85f, 0);
  chapelGold();
  for (int j = 0; j < 4; j++)
    box(0, 5.56f + j * .09f, 17.25f, 5.4f + j * .10f, .07f, .71f);
  // Broken pediment curls open towards a radiant oval above the painting.
  for (int s = -1; s <= 1; s += 2) {
    tube((V){s * 2.78f, 5.93f, 17.25f}, (V){s * .75f, 6.69f, 17.25f}, .10f, 12);
    scroll3((V){s * 1.0f, 6.42f, 17.25f}, (V){s, 0, 0}, (V){0, 1, 0}, .39f, PI,
            1.0f);
  }
  ring3((V){0, 6.55f, 17.21f}, (V){1, 0, 0}, (V){0, 1, 0}, .47f, .065f, 40);
  for (int i = 0; i < 32; i++) {
    float a = i * 2 * PI / 32;
    V v = {cosf(a), sinf(a), 0};
    tube(add((V){0, 6.55f, 17.2f}, scale(v, .58f)),
         add((V){0, 6.55f, 17.2f}, scale(v, i % 2 ? .91f : .76f)), .018f, 5);
  }
  // Marble altar with inset panels and seasonal antependium.
  col(.37, .24, .14, 8);
  box(0, .32f, 14.9f, 3.65f, 1.13f, 1.03f);
  col(.74, .66, .52, 8);
  box(0, 1.45f, 14.9f, 3.98f, .14f, 1.27f);
  chapelGold();
  box(0, .44f, 14.36f, 3.52f, .05f, .04f);
  box(0, 1.34f, 14.36f, 3.52f, .05f, .04f);
  col(.4, .1, .4, 6);
  box(0, .47f, 14.33f, 1.03f, .88f, .025f);
  rosette((V){0, .91f, 14.30f}, (V){1, 0, 0}, (V){0, 1, 0}, .26f, 8);
  for (int s = -1; s <= 1; s += 2)
    for (int j = 0; j < 2; j++)
      candle(s * (1.20f + j * .36f), 1.59f, 15.03f, .55f + j * .15f);
  chapelGold();
  box(0, 1.62f, 15.11f, .075f, 1.35f, .07f);
  box(0, 2.49f, 15.11f, .69f, .065f, .07f);
  // Small tabernacle behind the freestanding altar.
  col(.42, .30, .16, 8);
  box(0, .98f, 17.03f, 1.3f, .83f, .6f);
  chapelGold();
  roundedFrame((V){0, 1.05f, 16.69f}, (V){1, 0, 0}, .68f, .68f, .04f);
}
static void chapelChandelier(void) {
  chapelGold();
  V c = {0, 4.85f, 8.9f};
  ring3(c, (V){1, 0, 0}, (V){0, 0, 1}, .81f, .035f, 48);
  float profile[][2] = {
      {0, .06f}, {.15f, .12f}, {.35f, .06f}, {.62f, .15f}, {.9f, .04f}};
  lathe(0, 4.71f, 8.9f, profile, 5, 20);
  tube((V){0, 5.6f, 8.9f}, (V){0, 8.35f, 8.9f}, .018f, 6);
  for (int i = 0; i < 8; i++) {
    float a = i * PI / 4;
    V u = {cosf(a), 0, sinf(a)};
    scroll3(add(c, scale(u, .45f)), u, (V){0, 1, 0}, .33f, PI, 1.0f);
    candle(u.x * .81f, 4.85f, 8.9f + u.z * .81f, .35f);
    chapelGold();
    tube(add(c, scale(u, .78f)), (V){0, 5.65f, 8.9f}, .016f, 6);
  }
}
static void chapelScene(void) {
  verts = NULL;
  capacity = 0;
  casts = 0;
  col(.5, .45, .35, 1);
  box(0, -.22f, 9, 10, .22f, 18);
  chapelStucco();
  box(0, 0, -.17f, 10.5f, 8.7f, .3f);
  box(0, 0, 18.15f, 10.5f, 8.7f, .3f);
  for (int s = -1; s <= 1; s += 2) {
    chapelStucco();
    box(s * 5.03f, 0, 9, .30f, 5.85f, 18.4f);
    for (int j = 0; j < 4; j++) {
      float y = 5.55f + j * .065f;
      chapelStucco();
      if (j == 1)
        chapelGold();
      box(s * 4.80f, y, 9, .35f + j * .035f, .06f, 18);
    }
    col(.34, .24, .15, 8);
    box(s * 4.82f, 0, 9, .24f, .17f, 18);
    for (int j = 0; j < 4; j++)
      chapelPilaster(s, .55f + j * 5.55f);
    for (int j = 0; j < 3; j++) {
      float z = 3.35f + j * 5.1f;
      chapelWindow(s, z);
      chapelPanel(s, z);
      // Gilded wall sconces sit below each window.
      chapelGold();
      scroll3((V){s * 4.49f, 2.3f, z}, (V){-s, 0, 0}, (V){0, 1, 0}, .23f, PI,
              1.2f);
      candle(s * 4.30f, 2.3f, z, .37f);
    }
    // Four close-set pews; rounded arms and moulded end panels catch
    // candlelight.
    for (int j = 0; j < 4; j++) {
      float z = 4.0f + j * 1.9f;
      col(.20, .105, .05, 9);
      box(s * 2.25f, .44f, z, 2.5f, .13f, .53f);
      box(s * 2.25f, .55f, z + .2f, 2.5f, .66f, .12f);
      for (int t = -1; t <= 1; t += 2) {
        box(s * 2.25f + t * 1.2f, .05f, z, .14f, .82f, .65f);
        tube((V){s * 2.25f + t * 1.2f, .87f, z - .33f},
             (V){s * 2.25f + t * 1.2f, .87f, z + .29f}, .075f, 10);
      }
      box(s * 2.25f, .10f, z - .65f, 2.3f, .12f, .23f);
    }
  }
  casts = 1;
  chapelCeiling();
  chapelAltar();
  chapelChandelier();
  // Entrance portal and a modest organ case, visible when looking back.
  col(.16, .085, .045, 9);
  box(0, 0, .14f, 2.15f, 3.20f, .18f);
  chapelGold();
  roundedFrame((V){0, .05f, .27f}, (V){1, 0, 0}, 2.4f, 3.65f, .065f);
  for (int i = -5; i <= 5; i++) {
    col(.45, .34, .19, 2);
    float h = 1.25f + .7f * (1 - abs(i) / 6.f);
    tube((V){i * .17f, 4.9f, .30f}, (V){i * .17f, 4.9f + h, .30f}, .06f, 10);
  }
  col(.22, .12, .055, 9);
  box(0, 4.55f, .15f, 2.5f, .35f, .45f);
  opaqueCount = count;
  // A small population of dust quads; no congregation meshes or repeated nave.
  casts = 0;
  col(.8, .65, .35, 12);
  unsigned seed = 173;
  for (int i = 0; i < 72; i++) {
    seed = seed * 1664525u + 1013904223u;
    float x = ((seed >> 8) % 1000) / 1000.f * 8 - 4;
    seed = seed * 1664525u + 1013904223u;
    float y = ((seed >> 8) % 1000) / 1000.f * 6 + .5f;
    seed = seed * 1664525u + 1013904223u;
    float z = ((seed >> 8) % 1000) / 1000.f * 16 + 1;
    quad((V){x - .006f, y - .006f, z}, (V){x + .006f, y - .006f, z},
         (V){x + .006f, y + .006f, z}, (V){x - .006f, y + .006f, z}, 0, 0, 1,
         1);
  }
  casts = 1;
}
