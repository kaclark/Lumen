/* Reference-led south German Baroque chapel, 10 x 18 x 11.5 metres.
 * Architecture after Hofkirche/Asamkirche photographs; original composition.
 * Relief atlas supplies the fine carving inside real projecting architecture.
 */
// Rounded stone/wood edges catch light instead of ending in perfect box
// corners.
static void dressedBox(float x, float y, float z, float w, float h, float d) {
  if (minf(w, minf(h, d)) < .105f || h > 8 || w > 9 || d > 15) {
    box(x, y, z, w, h, d);
    return;
  }
  float r = minf(.035f, minf(w, minf(h, d)) * .19f),
        half[] = {w * .5f, h * .5f, d * .5f};
  V center = {x, y + h * .5f, z};
  for (int face = 0; face < 6; face++) {
    int axis = face / 2, a = (axis + 1) % 3, b = (axis + 2) % 3;
    float sign = face % 2 ? 1 : -1;
    for (int j = 0; j < 3; j++)
      for (int i = 0; i < 3; i++) {
        V points[4], normals[4];
        int is[] = {i, i + 1, i + 1, i}, js[] = {j, j, j + 1, j + 1};
        for (int k = 0; k < 4; k++) {
          float p[3] = {0}, q[3],
                coordsA[] = {-half[a], -half[a] + r, half[a] - r, half[a]},
                coordsB[] = {-half[b], -half[b] + r, half[b] - r, half[b]};
          p[axis] = sign * half[axis];
          p[a] = coordsA[is[k]];
          p[b] = coordsB[js[k]];
          for (int n = 0; n < 3; n++)
            q[n] = clampf(p[n], -half[n] + r, half[n] - r);
          V inner = {q[0], q[1], q[2]},
            normal = norm(sub((V){p[0], p[1], p[2]}, inner));
          points[k] = add(center, add(inner, scale(normal, r)));
          normals[k] = normal;
        }
        smoothQuad(points[0], points[1], points[2], points[3], normals[0],
                   normals[1], normals[2], normals[3]);
      }
  }
}
static void chapelGold(void) { col(.72, .49, .19, 2); }
static void chapelStucco(void) { col(.88, .87, .81, 15); }
#include "relief-data.h"
static float reliefDepth(int cell, int i, int j, float depth) {
  if (i < 0)
    i = 0;
  if (i > 24)
    i = 24;
  if (j < 0)
    j = 0;
  if (j > 24)
    j = 24;
  return reliefHeight[cell][24 - j][i] * (depth / 255.f);
}
static void relief(V c, V u, V v, float w, float h, int cell) {
  col(1, 1, 1, 19);
  V n = norm(cross(u, v));
  if (dot(n, sub(c, (V){0, 4, 9})) > 0)
    n = scale(n, -1);
  float depth = fminf(.055f, h * .04f), x = (cell % 2) * .5f,
        y = (cell / 2) * .5f;
  for (int j = 0; j < 24; j++)
    for (int i = 0; i < 24; i++) {
      if (!reliefCoverage[cell][23 - j][i])
        continue;
      V points[4], normals[4];
      float tx[4], ty[4];
      int is[] = {i, i + 1, i + 1, i}, js[] = {j, j, j + 1, j + 1};
      for (int k = 0; k < 4; k++) {
        int a = is[k], b = js[k];
        float height = reliefDepth(cell, a, b, depth);
        points[k] = add(c, add(add(scale(u, (a / 24.f - .5f) * w),
                                   scale(v, (b / 24.f - .5f) * h)),
                               scale(n, height)));
        float du = (reliefDepth(cell, a + 1, b, depth) -
                    reliefDepth(cell, a - 1, b, depth)) *
                   12 / w;
        float dv = (reliefDepth(cell, a, b + 1, depth) -
                    reliefDepth(cell, a, b - 1, depth)) *
                   12 / h;
        normals[k] = norm(sub(n, add(scale(u, du), scale(v, dv))));
        tx[k] = x + a / 48.f;
        ty[k] = y + .5f - b / 48.f;
      }
      int order[] = {0, 1, 2, 0, 2, 3};
      if (dot(cross(sub(points[1], points[0]), sub(points[2], points[0])), n) <
          0) {
        int reverse[] = {0, 3, 2, 0, 2, 1};
        memcpy(order, reverse, sizeof(order));
      }
      for (int k = 0; k < 6; k++) {
        int a = order[k];
        vertex(points[a], normals[a], tx[a], ty[a]);
      }
    }
}
static void roundedFrame(V c, V u, float w, float h, float r) {
  V v = {0, 1, 0};
  float half = w * .5f, spring = h - half;
  tube(add(c, scale(u, -half)), add(c, add(scale(u, -half), scale(v, spring))),
       r, 10);
  tube(add(c, scale(u, half)), add(c, add(scale(u, half), scale(v, spring))), r,
       10);
  tube(add(c, scale(u, -half)), add(c, scale(u, half)), r, 10);
  V prev = add(c, add(scale(u, half), scale(v, spring)));
  for (int i = 1; i <= 32; i++) {
    float a = i * PI / 32;
    V q = add(c,
              add(scale(u, cosf(a) * half), scale(v, spring + sinf(a) * half)));
    tube(prev, q, r, 10);
    prev = q;
  }
}
static void marbleColumn(float x, float z, float y, float h, float r) {
  col(.9, .9, .9, 20);
  dressedBox(x, y, z, r * 3, .22f, r * 3);
  chapelStucco();
  float base[][2] = {{0, r * 1.4f},
                     {.08f, r * 1.4f},
                     {.13f, r * 1.15f},
                     {.20f, r * 1.22f},
                     {.25f, r}};
  lathe(x, y + .22f, z, base, 5, 24);
  col(.8, .6, .5, 21);
  float shaft[][2] = {
      {0, r}, {h * .12f, r * 1.04f}, {h * .65f, r * .96f}, {h, r * .83f}};
  lathe(x, y + .47f, z, shaft, 4, 32);
  chapelGold();
  float cap[][2] = {{0, r * .85f},
                    {.08f, r},
                    {.17f, r * 1.12f},
                    {.34f, r * 1.35f},
                    {.43f, r * 1.45f}};
  lathe(x, y + .47f + h, z, cap, 5, 24);
  for (int side = -1; side <= 1; side += 2) {
    scroll3((V){x + side * r * .75f, y + h + .76f, z - r * 1.16f},
            (V){side, 0, 0}, (V){0, 1, 0}, r * .47f, 0, 1.25f);
  }

  dressedBox(x, y + h + .90f, z, r * 3.2f, .12f, r * 3.2f);
  // Orthographic relief supplements the capital's genuine curved silhouette.
  relief((V){x, y + h + .68f, z - r * 1.1f}, (V){1, 0, 0}, (V){0, 1, 0},
         r * 3.1f, .61f, 3);
}
static void wallCornice(int s, float y) {
  for (int i = 0; i < 9; i++) {
    float depth = .26f + .26f * sinf(i * PI / 8), height = .052f;
    col(.8, .8, .8, 20);
    if (i == 1 || i == 6)
      chapelGold();
    if (i == 4)
      chapelStucco();
    dressedBox(s * (4.95f - depth * .5f), y + i * .055f, 9, depth, height, 18);
  }
  for (int j = 0; j < 64; j++) {
    chapelGold();
    dressedBox(s * 4.68f, y + .04f, .2f + j * .28f, .16f, .12f, .075f);
  }
}
static void chapelWindow(int s, float z) {
  V u = {0, 0, 1}, v = {0, 1, 0};
  float x = s * 4.80f;
  col(.8, .85, .9, 17);
  V c = {x, 6.20f, z};
  quad(add(c, scale(u, -.68f)), add(c, scale(u, .68f)),
       add(add(c, scale(u, .68f)), scale(v, 2.4f)),
       add(add(c, scale(u, -.68f)), scale(v, 2.4f)), -1, 0, 1, 1);
  for (int i = 0; i < 3; i++) {
    chapelStucco();
    if (i == 1)
      chapelGold();
    roundedFrame((V){s * (4.77f - i * .045f), 6.12f - i * .06f, z}, u,
                 1.50f + i * .18f, 2.58f + i * .15f, .065f);
  }
  relief((V){s * 4.52f, 8.65f, z}, u, v, 2.3f, 1.05f, 3);
  col(.17, .19, .19, 20);
  for (int j = -1; j <= 1; j++)
    tube((V){s * 4.72f, 6.25f, z + j * .4f}, (V){s * 4.72f, 8.08f, z + j * .4f},
         .012f, 6);
  for (int j = 1; j < 5; j++)
    tube((V){s * 4.71f, 6.2f + j * .43f, z - .64f},
         (V){s * 4.71f, 6.2f + j * .43f, z + .64f}, .012f, 6);
}
static void chapelBay(int s, float z) {
  V u = {0, 0, 1}, v = {0, 1, 0};
  // Deep dark architectural niche, white marble lining, projecting altar shelf.
  col(.8, .8, .8, 20);
  dressedBox(s * 4.83f, .20f, z, .20f, 4.65f, 3.52f);
  col(.88, .87, .84, 8);
  dressedBox(s * 4.69f, .44f, z, .12f, 4.13f, 3.14f);
  col(.8, .8, .8, 20);
  dressedBox(s * 4.59f, 1.50f, z, .13f, 2.65f, 1.83f);
  chapelGold();
  roundedFrame((V){s * 4.48f, 1.48f, z}, u, 1.93f, 2.75f, .062f);
  relief((V){s * 4.50f, 2.76f, z}, u, v, 1.67f, 2.22f, 0);
  for (int t = -1; t <= 1; t += 2)
    relief((V){s * 4.60f, 2.85f, z + t * 1.34f}, u, v, .62f, 3.1f, 0);
  col(.8, .8, .8, 20);
  dressedBox(s * 4.44f, .92f, z, .70f, .25f, 2.78f);
  chapelStucco();
  dressedBox(s * 4.40f, 1.17f, z, .81f, .12f, 2.88f);
  relief((V){s * 4.02f, .59f, z}, u, v, 2.5f, .68f, 2);
  relief((V){s * 4.37f, 4.63f, z}, u, v, 3.3f, .8f, 2);
  chapelGold();
  candle(s * 4.20f, 1.29f, z, .45f);
  chapelWindow(s, z);
}
static void gallery(int s) {
  // Scalloped gallery projects into the room. Turned balusters cast real
  // shadows.
  for (int j = 0; j < 54; j++) {
    float z = .2f + j * .33f,
          x = s * (4.24f - .16f * cosf((z - 3.35f) * 2 * PI / 5.1f));
    chapelStucco();
    float shape[][2] = {{0, .065f},   {.06f, .085f}, {.12f, .045f},
                        {.29f, .07f}, {.40f, .035f}, {.55f, .065f}};
    lathe(x, 5.48f, z, shape, 6, 10);
    col(.9, .9, .9, 20);
    dressedBox(x, 6.03f, z, .21f, .12f, .35f);
    dressedBox(x, 5.33f, z, .34f, .15f, .35f);
  }
  for (int j = 0; j < 3; j++)
    relief((V){s * 4.08f, 5.05f, 3.35f + j * 5.1f}, (V){0, 0, 1}, (V){0, 1, 0},
           3.2f, .76f, 2);
}
static V ceilingPoint(float angle, float z, float inset) {
  return (V){(4.9f - inset) * cosf(angle), 8.4f + (3.1f - inset) * sinf(angle),
             z};
}
static void ceilingRib(float z, float thickness) {
  V prev = ceilingPoint(0, z, .025f);
  for (int i = 1; i <= 48; i++) {
    V p = ceilingPoint(i * PI / 48, z, .025f);
    float inOval =
        p.x * p.x / (3.08f * 3.08f) + (z - 9) * (z - 9) / (5.24f * 5.24f);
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
    V na = norm((V){-cosf(a) / 4.9f, -sinf(a) / 3.1f, 0}),
      nb = norm((V){-cosf(b) / 4.9f, -sinf(b) / 3.1f, 0});
    for (int j = 0; j < 30; j++) {
      float z = j * .6f, z2 = (j + 1) * .6f;
      smoothQuad(ceilingPoint(a, z, 0), ceilingPoint(b, z, 0),
                 ceilingPoint(b, z2, 0), ceilingPoint(a, z2, 0), na, nb, nb,
                 na);
    }
  }
  dressedBox(0, 11.55f, 9, 10.6f, .2f, 19);
  // Gilt coffer borders follow the ceiling rather than hovering beneath it.
  for (int j = 0; j < 5; j++) {
    chapelGold();
    ceilingRib(.55f + j * 4.2f, .038f);
  }
  for (int i = 1; i < 6; i++) {
    float a = i * PI / 6;
    chapelGold();
    float x = ceilingPoint(a, 0, 0).x;
    if (fabsf(x) < 3.08f) {
      float extent = 5.24f * sqrtf(1 - x * x / (3.08f * 3.08f));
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
      if (p.x * p.x / (3.08f * 3.08f) + (z - 9) * (z - 9) / (5.24f * 5.24f) <
          1.12f)
        continue;
      relief(p, u, v, 1.50f, 1.50f, 3);
    }
  // Original painted medallion lies on the barrel itself, in a gilded oval.
  // Forty-eight triangles carry the painted detail instead of extra sculptures.
  col(.85, .78, .64, 18);
  for (int i = 0; i < 24; i++) {
    float x = -2.85f + i * 5.70f / 24, x2 = -2.85f + (i + 1) * 5.70f / 24;
    float y = 8.4f + 3.1f * sqrtf(1 - x * x / (4.9f * 4.9f)) - .022f;
    float y2 = 8.4f + 3.1f * sqrtf(1 - x2 * x2 / (4.9f * 4.9f)) - .022f;
    quad((V){x, y, 3.95f}, (V){x2, y2, 3.95f}, (V){x2, y2, 14.05f},
         (V){x, y, 14.05f}, i / 24.f, 0, (i + 1) / 24.f, 1);
  }
  chapelGold();
  for (int j = 0; j < 3; j++) {
    V prev = {0};
    for (int i = 0; i <= 80; i++) {
      float a = i * 2 * PI / 80, x = cosf(a) * (2.87f + j * .07f);
      V p = {x, 8.4f + 3.1f * sqrtf(1 - x * x / (4.9f * 4.9f)) - .06f,
             9 + sinf(a) * (5.05f + j * .07f)};
      if (i)
        tube(prev, p, .026f, 8);
      prev = p;
    }
  }
  for (int i = 0; i < 24; i++) {
    float a = i * 2 * PI / 24, x = cosf(a) * 3.04f;
    V base = {x, 8.4f + 3.1f * sqrtf(1 - x * x / (4.9f * 4.9f)) - .095f,
              9 + sinf(a) * 5.25f};
    V u = norm((V){-sinf(a), sinf(a) * x * .15f, cosf(a)});
    V v = norm((V){cosf(a), -fabsf(cosf(a)) * .4f, sinf(a)});
    relief(base, u, v, .95f, .82f, 2);
  }
  casts = 1;
}
static void chapelAltar(void) {
  col(.8, .8, .8, 20);
  dressedBox(0, 0, 15.65f, 8.8f, .16f, 4.6f);
  col(.85, .85, .85, 8);
  dressedBox(0, .16f, 15.9f, 7.6f, .16f, 4.1f);
  col(.75, .75, .75, 20);
  dressedBox(0, .32f, 17.65f, 8.7f, 6.4f, .45f);
  col(.29, .04, .035, 24);
  dressedBox(0, 1.1f, 17.36f, 4.1f, 5.6f, .10f);
  for (int s = -1; s <= 1; s += 2) {
    for (int i = 0; i < 2; i++)
      marbleColumn(s * (2.15f + i * .70f), 17.0f - i * .24f, .32f, 4.65f, .24f);
    relief((V){s * 3.86f, 3.68f, 17.08f}, (V){1, 0, 0}, (V){0, 1, 0}, 1.44f,
           4.15f, 0);
    col(.85, .85, .85, 20);
    dressedBox(s * 2.45f, 6.38f, 17.0f, 2.25f, .28f, 1.2f);
    chapelGold();
    dressedBox(s * 2.45f, 6.7f, 16.98f, 2.4f, .09f, 1.3f);
    for (int j = 0; j < 4; j++) {
      col(.8, .8, .8, 20);
      if (j == 0 || j == 3)
        chapelGold();
      tube((V){s * 3.55f, 6.8f + j * .075f, 16.9f - j * .04f},
           (V){s * 1.0f, 7.8f + j * .075f, 16.9f - j * .04f}, .105f, 12);
    }
    relief((V){s * 2.25f, 7.35f, 16.7f}, (V){1, 0, 0}, (V){0, 1, 0}, 2.7f,
           1.55f, 3);
  }
  painting((V){0, 3.85f, 17.24f}, 3.12f, 4.35f, 0);
  relief((V){0, 7.62f, 16.68f}, (V){1, 0, 0}, (V){0, 1, 0}, 2.0f, 2.0f, 1);
  chapelGold();
  for (int i = 0; i < 48; i++) {
    float a = i * 2 * PI / 48;
    V d = {cosf(a), sinf(a), 0};
    tube(add((V){0, 8.5f, 17.10f}, scale(d, .64f)),
         add((V){0, 8.5f, 17.10f}, scale(d, i % 2 ? 1.15f : 1.40f)), .018f, 5);
  }
  col(.87, .87, .84, 8);
  dressedBox(0, .32f, 14.9f, 3.65f, 1.13f, 1.03f);
  col(.9, .9, .9, 20);
  dressedBox(0, .43f, 14.35f, 3.36f, .83f, .06f);
  relief((V){0, .86f, 14.28f}, (V){1, 0, 0}, (V){0, 1, 0}, 3.2f, 1.03f, 2);
  chapelStucco();
  dressedBox(0, 1.45f, 14.9f, 3.98f, .14f, 1.27f);
  col(.95, .95, .92, 15);
  dressedBox(0, 1.57f, 14.9f, 4.04f, .025f, 1.32f);
  dressedBox(0, 1.2f, 14.23f, 4.04f, .40f, .025f);
  for (int s = -1; s <= 1; s += 2)
    for (int j = 0; j < 3; j++)
      candle(s * (.95f + j * .40f), 1.60f, 15.03f, .40f + j * .13f);
  chapelGold();
  dressedBox(0, 1.62f, 15.11f, .06f, 1.35f, .06f);
  dressedBox(0, 2.49f, 15.11f, .69f, .06f, .06f);
  col(.9, .9, .9, 20);
  dressedBox(0, .98f, 16.65f, 1.3f, .83f, .6f);
  relief((V){0, 1.45f, 16.33f}, (V){1, 0, 0}, (V){0, 1, 0}, 1.3f, 1.15f, 1);
}
static void chapelChandelier(void) {
  chapelGold();
  V c = {0, 6.5f, 8.9f};
  ring3(c, (V){1, 0, 0}, (V){0, 0, 1}, .81f, .035f, 48);
  float profile[][2] = {
      {0, .06f}, {.15f, .12f}, {.35f, .06f}, {.62f, .15f}, {.9f, .04f}};
  lathe(0, 6.36f, 8.9f, profile, 5, 20);
  tube((V){0, 7.25f, 8.9f}, (V){0, 11.20f, 8.9f}, .018f, 6);
  for (int i = 0; i < 8; i++) {
    float a = i * PI / 4;
    V u = {cosf(a), 0, sinf(a)};
    scroll3(add(c, scale(u, .45f)), u, (V){0, 1, 0}, .33f, PI, 1.0f);
    candle(u.x * .81f, 6.5f, 8.9f + u.z * .81f, .35f);
    chapelGold();
    tube(add(c, scale(u, .78f)), (V){0, 7.30f, 8.9f}, .016f, 6);
  }
}
static void chapelScene(void) {
  verts = NULL;
  capacity = 0;
  casts = 0;
  col(.8, .8, .8, 1);
  for (int j = 0; j < 60; j++)
    for (int i = 0; i < 34; i++) {
      float x = -5 + i * 10.f / 34, z = j * .3f, xx = x + 10.f / 34;
      quad((V){x, 0, z}, (V){x, 0, z + .3f}, (V){xx, 0, z + .3f}, (V){xx, 0, z},
           0, 0, 1, 1);
    }
  chapelStucco();
  dressedBox(0, 0, -.17f, 10.5f, 11.5f, .3f);
  dressedBox(0, 0, 18.15f, 10.5f, 11.5f, .3f);
  for (int s = -1; s <= 1; s += 2) {
    chapelStucco();
    dressedBox(s * 5.03f, 0, 9, .30f, 8.45f, 18.4f);
    wallCornice(s, 5.15f);
    wallCornice(s, 8.15f);
    col(.9, .9, .9, 20);
    dressedBox(s * 4.82f, 0, 9, .25f, .22f, 18);
    for (int j = 0; j < 4; j++)
      for (int k = -1; k <= 1; k += 2)
        marbleColumn(s * 4.43f, .55f + j * 5.55f + k * .35f, .1f, 3.93f, .20f);
    for (int j = 0; j < 3; j++)
      chapelBay(s, 3.35f + j * 5.1f);
    gallery(s);
    // Four close-set pews; rounded arms and moulded end panels catch
    // candlelight.
    for (int j = 0; j < 4; j++) {
      float z = 4.0f + j * 1.9f;
      col(.20, .105, .05, 9);
      dressedBox(s * 2.25f, .44f, z, 2.5f, .13f, .53f);
      dressedBox(s * 2.25f, .55f, z + .2f, 2.5f, .66f, .12f);
      for (int t = -1; t <= 1; t += 2) {
        dressedBox(s * 2.25f + t * 1.2f, .05f, z, .14f, .82f, .65f);
        tube((V){s * 2.25f + t * 1.2f, .87f, z - .33f},
             (V){s * 2.25f + t * 1.2f, .87f, z + .29f}, .075f, 10);
      }
      dressedBox(s * 2.25f, .10f, z - .65f, 2.3f, .12f, .23f);
    }
  }
  casts = 1;
  chapelCeiling();
  chapelAltar();
  col(1, 1, 1, 18);
  quad((V){-4.15f, 7.85f, 17.92f}, (V){4.15f, 7.85f, 17.92f},
       (V){4.15f, 11.25f, 17.92f}, (V){-4.15f, 11.25f, 17.92f}, 0, 1, 1, 0);
  chapelGold();
  for (int j = 0; j < 3; j++) {
    V last = {0};
    for (int i = 0; i <= 96; i++) {
      float a = i * 2 * PI / 96;
      V p = {cosf(a) * (4.18f + j * .045f),
             9.55f + sinf(a) * (1.73f + j * .035f), 17.86f - j * .02f};
      if (i)
        tube(last, p, .035f, 8);
      last = p;
    }
  }
  chapelChandelier();
  // Entrance portal and a modest organ case, visible when looking back.
  col(.16, .085, .045, 9);
  dressedBox(0, 0, .14f, 2.15f, 3.20f, .18f);
  chapelGold();
  roundedFrame((V){0, .05f, .27f}, (V){1, 0, 0}, 2.4f, 3.65f, .065f);
  for (int i = -5; i <= 5; i++) {
    col(.45, .34, .19, 2);
    float h = 1.25f + .7f * (1 - abs(i) / 6.f);
    tube((V){i * .17f, 4.9f, .30f}, (V){i * .17f, 4.9f + h, .30f}, .06f, 10);
  }
  col(.22, .12, .055, 9);
  dressedBox(0, 4.55f, .15f, 2.5f, .35f, .45f);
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
