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
  int step = ((w < 1.6f && h < 1.6f) || (w < 1.1f && h < 2.0f)) ? 2 : 1;
  for (int j = 0; j < 24; j += step)
    for (int i = 0; i < 24; i += step) {
      if (!reliefCoverage[cell][23 - j][i] &&
          (step == 1 || (!reliefCoverage[cell][22 - j][i] &&
                         !reliefCoverage[cell][23 - j][i + 1] &&
                         !reliefCoverage[cell][22 - j][i + 1])))
        continue;
      V points[4], normals[4];
      float tx[4], ty[4];
      int is[] = {i, i + step, i + step, i}, js[] = {j, j, j + step, j + step};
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
// Swept ogee/torus sections give arches their depth and several highlight
// edges.
static void archSurround(V c, V u, V n, float width, float height) {
  float r = width * .5f, spring = height - r;
  const float offsets[] = {0, .035f, .065f, .095f, .14f, .18f, .22f, .25f};
  const float depth[] = {0, .045f, .085f, .065f, .13f, .15f, .10f, .025f};
  for (int j = 0; j < 7; j++) {
    chapelStucco();
    if (j == 1 || j == 4)
      chapelGold();
    if (j == 6)
      col(.65, .56, .43, 8);
    for (int i = 0; i < 32; i++) {
      float a = i * PI / 32, b = (i + 1) * PI / 32;
      V points[4];
      float angles[] = {a, b, b, a};
      int rows[] = {j, j, j + 1, j + 1};
      for (int k = 0; k < 4; k++) {
        int row = rows[k];
        float angle = angles[k];
        points[k] = add(
            c, add(add(scale(u, cosf(angle) * (r + offsets[row])),
                       (V){0, spring + sinf(angle) * (r + offsets[row]), 0}),
                   scale(n, depth[row])));
      }
      V normals[4],
          face = cross(sub(points[1], points[0]), sub(points[2], points[0]));
      for (int k = 0; k < 4; k++) {
        float angle = angles[k], dr = offsets[j + 1] - offsets[j],
              dd = depth[j + 1] - depth[j];
        V tangent = add(scale(u, -sinf(angle)), (V){0, cosf(angle), 0});
        V profile =
            add(add(scale(u, cosf(angle) * dr), (V){0, sinf(angle) * dr, 0}),
                scale(n, dd));
        normals[k] = norm(cross(tangent, profile));
        if (dot(normals[k], face) < 0)
          normals[k] = scale(normals[k], -1);
      }
      smoothQuad(points[0], points[1], points[2], points[3], normals[0],
                 normals[1], normals[2], normals[3]);
    }
    for (int side = -1; side <= 1; side += 2) {
      V a = add(c, add(scale(u, side * (r + offsets[j])), scale(n, depth[j]))),
        b = add(c, add(scale(u, side * (r + offsets[j + 1])),
                       scale(n, depth[j + 1])));
      quad(a, add(a, (V){0, spring, 0}), add(b, (V){0, spring, 0}), b, 0, 0, 1,
           1);
    }
  }
}
static float shaftRadius(float angle, float t, float r) {
  float entasis = 1.015f - .18f * t + .04f * sinf(t * PI);
  float flute = powf(.5f + .5f * cosf(angle * 20), 1.35f) *
                powf(maxf(0, sinf(t * PI)), .45f);
  return r * entasis - r * .085f * flute;
}
static void flutedShaft(float x, float y, float z, float h, float r) {
  for (int j = 0; j < 6; j++)
    for (int i = 0; i < 80; i++) {
      V points[4], normals[4];
      float as[] = {i * 2 * PI / 80, (i + 1) * 2 * PI / 80,
                    (i + 1) * 2 * PI / 80, i * 2 * PI / 80},
            ts[] = {j / 6.f, j / 6.f, (j + 1) / 6.f, (j + 1) / 6.f};
      for (int k = 0; k < 4; k++) {
        float a = as[k], t = ts[k], radius = shaftRadius(a, t, r),
              da = (shaftRadius(a + .001f, t, r) -
                    shaftRadius(a - .001f, t, r)) /
                   .002f;
        float lo = maxf(0, t - .001f), hi = minf(1, t + .001f),
              slope = (shaftRadius(a, hi, r) - shaftRadius(a, lo, r)) /
                      ((hi - lo) * h);
        points[k] = (V){x + cosf(a) * radius, y + t * h, z + sinf(a) * radius};
        normals[k] = norm((V){cosf(a) + sinf(a) * da / radius, -slope,
                              sinf(a) - cosf(a) * da / radius});
      }
      smoothQuad(points[0], points[1], points[2], points[3], normals[0],
                 normals[1], normals[2], normals[3]);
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
  flutedShaft(x, y + .47f, z, h, r);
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
  for (int i = 0; i < 8; i++) {
    float a = i * PI / 4;
    V outward = {cosf(a), 0, sinf(a)}, tangent = {-sinf(a), 0, cosf(a)};
    chapelGold();
    leaf3((V){x + outward.x * r * .82f, y + h + .45f, z + outward.z * r * .82f},
          (V){outward.x * .45f, 1, outward.z * .45f}, tangent, .32f);
  }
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
static V conchPoint(int side, float z, float a, float phi) {
  V p = {side * (4.22f + .64f * cosf(a) * cosf(phi)), 3.78f + .97f * sinf(phi),
         z + .97f * sinf(a) * cosf(phi)};
  V n = norm((V){-side * cosf(a) * cosf(phi) / .64f, -sinf(phi) / .97f,
                 -sinf(a) * cosf(phi) / .97f});
  float fold = .032f * cosf(a * 16) * powf(sinf(phi * 2), 2);
  return add(p, scale(n, fold));
}
static void scallopedConch(int side, float z) {
  for (int i = 0; i < 64; i++)
    for (int j = 0; j < 12; j++) {
      V p[4], n[4];
      float as[] = {-PI / 2 + i * PI / 64, -PI / 2 + (i + 1) * PI / 64,
                    -PI / 2 + (i + 1) * PI / 64, -PI / 2 + i * PI / 64},
            ps[] = {j * PI / 24, j * PI / 24, (j + 1) * PI / 24,
                    (j + 1) * PI / 24};
      for (int k = 0; k < 4; k++) {
        float a = as[k], phi = ps[k];
        p[k] = conchPoint(side, z, a, phi);
        V da = sub(conchPoint(side, z, a + .001f, phi),
                   conchPoint(side, z, a - .001f, phi)),
          dp = sub(conchPoint(side, z, a, phi + .001f),
                   conchPoint(side, z, a, phi - .001f));
        V inward = norm((V){-side * cosf(a) * cosf(phi) / .64f,
                            -sinf(phi) / .97f, -sinf(a) * cosf(phi) / .97f});
        V normal = cross(da, dp);
        if (dot(normal, normal) < 1e-13f)
          n[k] = inward;
        else {
          n[k] = norm(normal);
          if (dot(n[k], inward) < 0)
            n[k] = scale(n[k], -1);
        }
      }
      smoothQuad(p[0], p[1], p[2], p[3], n[0], n[1], n[2], n[3]);
    }
}
static void chapelBay(int s, float z) {
  V u = {0, 0, 1}, v = {0, 1, 0}, out = {-s, 0, 0};
  // The conch is an actual half-cylinder and half-dome, 64 cm behind its rim.
  col(.46, .41, .32, 27);
  for (int i = 0; i < 24; i++) {
    float a = -PI / 2 + i * PI / 24, b = -PI / 2 + (i + 1) * PI / 24;
    for (int j = 0; j < 5; j++) {
      float y = 1.48f + j * .46f, y2 = y + .46f;
      V pa = {s * (4.22f + .64f * cosf(a)), y, z + .97f * sinf(a)},
        pb = {s * (4.22f + .64f * cosf(b)), y, z + .97f * sinf(b)};
      V na = norm((V){-s * cosf(a) / .64f, 0, -sinf(a) / .97f}),
        nb = norm((V){-s * cosf(b) / .64f, 0, -sinf(b) / .97f});
      smoothQuad(pa, pb, add(pb, (V){0, y2 - y, 0}), add(pa, (V){0, y2 - y, 0}),
                 na, nb, nb, na);
    }
  }
  scallopedConch(s, z);
  casts = 1;
  archSurround((V){s * 4.22f, 1.46f, z}, u, out, 1.94f, 3.29f);
  // Raised marble dado, gilded inset fields, and projecting side-altar mensa.
  col(.7, .7, .7, 20);
  dressedBox(s * 4.43f, .12f, z, .81f, .8f, 3.52f);
  col(.67, .44, .30, 21);
  dressedBox(s * 4.00f, .28f, z, .08f, .48f, 2.97f);
  relief((V){s * 3.94f, .55f, z}, u, v, 2.5f, .7f, 2);
  col(.70, .61, .46, 8);
  dressedBox(s * 4.39f, 1.04f, z, .95f, .20f, 2.68f);
  chapelGold();
  dressedBox(s * 4.35f, 1.22f, z, 1.03f, .055f, 2.77f);
  relief((V){s * 4.80f, 2.72f, z}, u, v, 1.45f, 2.25f, 0);
  for (int t = -1; t <= 1; t += 2) {
    col(.32, .28, .22, 8);
    dressedBox(s * 4.53f, 1.5f, z + t * 1.46f, .53f, 3.08f, .38f);
    relief((V){s * 4.23f, 3.0f, z + t * 1.46f}, u, v, .57f, 2.82f, 0);
  }
  relief((V){s * 4.12f, 4.83f, z}, u, v, 3.1f, .83f, 2);
  chapelGold();
  candle(s * 4.09f, 1.28f, z, .43f);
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
    box(x, 6.03f, z, .21f, .12f, .35f);
    box(x, 5.33f, z, .34f, .15f, .35f);
  }
  for (int j = 0; j < 3; j++)
    relief((V){s * 4.08f, 5.05f, 3.35f + j * 5.1f}, (V){0, 0, 1}, (V){0, 1, 0},
           3.2f, .76f, 2);
}
static V ceilingPoint(float angle, float z, float inset) {
  return (V){(4.9f - inset) * cosf(angle), 8.4f + (3.1f - inset) * sinf(angle),
             z};
}
static float ceilingOval(float a, float z) {
  V p = ceilingPoint(a, z, 0);
  return p.x * p.x / (3.46f * 3.46f) + (z - 9) * (z - 9) / (5.78f * 5.78f);
}
static void vaultCoffer(float a0, float a1, float z0, float z1) {
  // A recessed painted field, surrounded by a deep multi-section cornice.
  col(.17, .235, .22, 15);
  for (int i = 0; i < 6; i++)
    for (int j = 0; j < 4; j++) {
      float a = a0 + (a1 - a0) * i / 6, b = a0 + (a1 - a0) * (i + 1) / 6,
            z = z0 + (z1 - z0) * j / 4, zz = z0 + (z1 - z0) * (j + 1) / 4;
      V na = norm((V){-cosf(a) / 4.9f, -sinf(a) / 3.1f, 0}),
        nb = norm((V){-cosf(b) / 4.9f, -sinf(b) / 3.1f, 0});
      smoothQuad(ceilingPoint(a, z, .012f), ceilingPoint(b, z, .012f),
                 ceilingPoint(b, zz, .012f), ceilingPoint(a, zz, .012f), na, nb,
                 nb, na);
    }
  const float inset[] = {0, .04f, .08f, .12f, .15f, .20f, .26f},
              depth[] = {.025f, .11f, .16f, .13f, .22f, .24f, .025f};
  casts = 1;
  for (int row = 0; row < 6; row++) {
    chapelStucco();
    if (row == 1 || row == 3)
      chapelGold();
    for (int side = 0; side < 4; side++)
      for (int i = 0; i < 8; i++) {
        V p[4];
        int rs[] = {row, row, row + 1, row + 1};
        float ts[] = {i / 8.f, (i + 1) / 8.f, (i + 1) / 8.f, i / 8.f};
        for (int k = 0; k < 4; k++) {
          int r = rs[k];
          float pad = inset[r], aa = a0 + pad / 4.4f, ab = a1 - pad / 4.4f,
                za = z0 + pad, zb = z1 - pad, a, z;
          if (side < 2) {
            a = side == 0 ? aa : ab;
            z = za + (zb - za) * ts[k];
          } else {
            z = side == 2 ? za : zb;
            a = aa + (ab - aa) * ts[k];
          }
          p[k] = ceilingPoint(a, z, depth[r]);
        }
        quad(p[0], p[1], p[2], p[3], 0, 0, 1, 1);
      }
  }
  float a = (a0 + a1) * .5f, z = (z0 + z1) * .5f;
  V center = ceilingPoint(a, z, .06f),
    u = norm((V){-4.9f * sinf(a), 3.1f * cosf(a), 0}), v = {0, 0, -1};
  relief(ceilingPoint(a, z, .025f), u, v, .98f, 1.90f, 0);
  center = ceilingPoint(a, z, .14f);
  chapelGold();
  ellipsoid(center, (V){.085f, .085f, .085f}, 10, 6);
  for (int i = 0; i < 6; i++) {
    float t = i * PI / 3;
    V radial = add(scale(u, cosf(t)), scale(v, sinf(t))),
      side = add(scale(u, -sinf(t)), scale(v, cosf(t)));
    leaf3(center, radial, side, .30f);
  }
  casts = 0;
}
static void ovalCornice(void) {
  const float offsets[] = {0, .045f, .085f, .12f, .18f, .25f, .34f, .43f},
              depth[] = {.04f, .11f, .15f, .12f, .22f, .25f, .13f, .025f};
  casts = 1;
  for (int j = 0; j < 7; j++) {
    chapelStucco();
    if (j == 1 || j == 4 || j == 5)
      chapelGold();
    for (int i = 0; i < 96; i++) {
      V p[4];
      float as[] = {i * 2 * PI / 96, (i + 1) * 2 * PI / 96,
                    (i + 1) * 2 * PI / 96, i * 2 * PI / 96};
      int rs[] = {j, j, j + 1, j + 1};
      for (int k = 0; k < 4; k++) {
        int r = rs[k];
        float a = as[k], x = cosf(a) * (2.87f + offsets[r]);
        p[k] = (V){x, 8.4f + 3.1f * sqrtf(1 - x * x / (4.9f * 4.9f)) - depth[r],
                   9 + sinf(a) * (5.05f + offsets[r] * 1.3f)};
      }
      quad(p[0], p[1], p[2], p[3], 0, 0, 1, 1);
    }
  }
  casts = 0;
}
static void chapelCeiling(void) {
  casts = 0;
  col(.48, .43, .33, 15);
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
  // Forty-eight candidate fields; omit those inside the central fresco crown.
  for (int j = 0; j < 6; j++)
    for (int i = 0; i < 8; i++) {
      float a = .018f + i * PI / 8, b = (i + 1) * PI / 8 - .018f,
            z = .16f + j * 2.95f, zz = z + 2.69f;
      float closest = 100;
      for (int ai = 0; ai <= 4; ai++)
        for (int zi = 0; zi <= 4; zi++)
          closest = minf(closest, ceilingOval(a + (b - a) * ai / 4,
                                              z + (zz - z) * zi / 4));
      if (closest > 1.02f)
        vaultCoffer(a, b, z, zz);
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
  ovalCornice();
  for (int i = 0; i < 24; i++) {
    float a = i * 2 * PI / 24, x = cosf(a) * 3.35f;
    V base = {x, 8.4f + 3.1f * sqrtf(1 - x * x / (4.9f * 4.9f)) - .095f,
              9 + sinf(a) * 5.72f};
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
      marbleColumn(s * (2.15f + i * .70f), 17.0f - i * .24f, .32f, 5.04f, .24f);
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
static void chapelPew(int side, float z) {
  float x = side * 2.25f;
  col(.20, .105, .05, 9);
  dressedBox(x, .44f, z, 2.5f, .13f, .53f);
  // Altar lies at +Z: backs are behind the seats, kneelers in front.
  dressedBox(x, .55f, z - .24f, 2.5f, .66f, .12f);
  for (int t = -1; t <= 1; t += 2) {
    dressedBox(x + t * 1.2f, .05f, z, .14f, .82f, .65f);
    tube((V){x + t * 1.2f, .87f, z - .29f}, (V){x + t * 1.2f, .87f, z + .33f},
         .075f, 10);
  }
  dressedBox(x, .10f, z + .65f, 2.3f, .12f, .23f);
  // Raised rails and recessed-looking wood panels articulate the back.
  for (int i = -2; i <= 2; i++) {
    box(x + i * .44f, .66f, z - .309f, .018f, .43f, .018f);
  }
  tube((V){x - 1.2f, 1.17f, z - .24f}, (V){x + 1.2f, 1.17f, z - .24f}, .038f,
       8);
}
static void chapelOrgan(void) {
  // The case and gallery are attached to the rear wall, with real support
  // brackets.
  col(.8, .8, .8, 20);
  dressedBox(0, 3.93f, .48f, 9.05f, .24f, 1.35f);
  for (int j = 0; j < 4; j++) {
    chapelStucco();
    if (j == 1)
      chapelGold();
    box(0, 3.80f + j * .055f, 1.10f, 9.18f + j * .035f, .05f, .20f + j * .035f);
  }
  for (int side = -1; side <= 1; side += 2)
    for (int j = 0; j < 2; j++) {
      float x = side * (2.65f + j * 1.18f);
      col(.55, .50, .40, 27);
      const float profile[][2] = {{-.02f, 3.18f}, {.25f, 3.18f}, {.39f, 3.36f},
                                  {.56f, 3.55f},  {.80f, 3.71f}, {1.15f, 3.79f},
                                  {1.15f, 3.96f}, {-.02f, 3.96f}};
      for (int i = 0; i < 8; i++) {
        int k = (i + 1) % 8;
        V a = {x - .18f, profile[i][1], profile[i][0]},
          b = {x + .18f, profile[i][1], profile[i][0]},
          c = {x + .18f, profile[k][1], profile[k][0]},
          d = {x - .18f, profile[k][1], profile[k][0]};
        quad(a, b, c, d, 0, 0, 1, 1);
        for (int side = -1; side <= 1; side += 2) {
          V center = {x + side * .18f, 3.83f, .22f};
          quad(center, (V){x + side * .18f, profile[i][1], profile[i][0]},
               (V){x + side * .18f, profile[k][1], profile[k][0]}, center, 0, 0,
               1, 1);
        }
      }
      chapelGold();
      leaf3((V){x, 3.23f, .22f}, (V){0, .74f, .67f}, (V){-1, 0, 0}, .52f);
    }
  for (int i = -11; i <= 11; i++) {
    chapelStucco();
    float profile[][2] = {{0, .065f},    {.06f, .085f}, {.14f, .04f},
                          {.30f, .065f}, {.44f, .035f}, {.56f, .065f}};
    lathe(i * .38f, 4.17f, 1.11f, profile, 6, 10);
  }
  col(.9, .9, .9, 20);
  dressedBox(0, 4.73f, 1.11f, 9.2f, .12f, .23f);
  // Three towers and two pipe flats with deep projecting cornices.
  col(.18, .085, .035, 9);
  dressedBox(0, 4.22f, .30f, 6.0f, 3.65f, .42f);
  chapelGold();
  box(0, 4.34f, .56f, 5.8f, .075f, .08f);
  for (int t = -1; t <= 1; t++) {
    float x = t * 2.05f;
    col(.18, .085, .035, 9);
    dressedBox(x, 4.45f, .53f, 1.20f, 3.42f, .53f);
    for (int side = -1; side <= 1; side += 2) {
      chapelGold();
      float shaft[][2] = {{0, .07f},
                          {.12f, .095f},
                          {.18f, .065f},
                          {2.85f, .065f},
                          {3.0f, .10f}};
      lathe(x + side * .57f, 4.65f, .84f, shaft, 5, 12);
    }
    for (int j = 0; j < 3; j++) {
      chapelGold();
      if (j == 1)
        col(.25, .12, .045, 9);
      box(x, 7.82f + j * .075f, .60f, 1.37f + j * .08f, .07f, .78f);
    }
    relief((V){x, 8.28f, .99f}, (V){1, 0, 0}, (V){0, 1, 0}, 1.72f, 1.02f, 3);
  }
  for (int i = -14; i <= 14; i++) {
    float x = i * .18f,
          h = 2.05f + .50f * cosf(x * PI / 2.05f) * cosf(x * PI / 2.05f);
    col(.62, .53, .34, 2);
    tube((V){x, 4.72f, .96f}, (V){x, 4.72f + h, .96f}, .065f, 12);
    col(.07, .045, .025, 9);
    box(x, 4.92f, .99f, .07f, .045f, .07f);
  }
  // The painted tympanum closes the large bare area above the organ.
  col(1, 1, 1, 18);
  quad((V){-4.15f, 8.37f, .05f}, (V){4.15f, 8.37f, .05f},
       (V){4.15f, 10.95f, .05f}, (V){-4.15f, 10.95f, .05f}, 0, 1, 1, 0);
  for (int j = 0; j < 3; j++) {
    chapelGold();
    if (j == 1)
      chapelStucco();
    V last = {0};
    for (int i = 0; i <= 64; i++) {
      float a = i * 2 * PI / 64;
      V p = {cosf(a) * (4.15f + j * .045f),
             9.66f + sinf(a) * (1.29f + j * .04f), .12f + j * .035f};
      if (i)
        tube(last, p, .035f, 8);
      last = p;
    }
  }
  // Arched double doors beneath the gallery.
  col(.14, .075, .035, 9);
  box(0, 0, .15f, 2.15f, 2.48f, .17f);
  for (int i = 0; i < 24; i++) {
    float a = i * PI / 24, b = (i + 1) * PI / 24;
    quad((V){0, 2.48f, .25f},
         (V){1.075f * cosf(a), 2.48f + 1.075f * sinf(a), .25f},
         (V){1.075f * cosf(b), 2.48f + 1.075f * sinf(b), .25f},
         (V){0, 2.48f, .25f}, 0, 0, 1, 1);
  }
  archSurround((V){0, .02f, .26f}, (V){1, 0, 0}, (V){0, 0, 1}, 2.15f, 3.55f);
  chapelGold();
  box(0, .08f, .30f, .018f, 2.9f, .03f);
  for (int side = -1; side <= 1; side += 2) {
    for (int j = 0; j < 2; j++) {
      col(.22, .12, .055, 9);
      dressedBox(side * .53f, .25f + j * 1.13f, .29f, .85f, .94f, .045f);
    }
    chapelGold();
    ellipsoid((V){side * .16f, 1.35f, .36f}, (V){.035f, .065f, .035f}, 8, 6);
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
  col(.50, .45, .35, 15);
  dressedBox(0, 0, -.17f, 10.5f, 11.5f, .3f);
  dressedBox(0, 0, 18.15f, 10.5f, 11.5f, .3f);
  for (int s = -1; s <= 1; s += 2) {
    casts = 0;
    col(.47, .40, .30, 15);
    dressedBox(s * 5.03f, 0, 9, .30f, 8.45f, 18.4f);
    casts = 1;
    wallCornice(s, 5.15f);
    wallCornice(s, 8.15f);
    col(.9, .9, .9, 20);
    dressedBox(s * 4.82f, 0, 9, .25f, .22f, 18);
    casts = 1;
    for (int j = 0; j < 4; j++)
      for (int k = -1; k <= 1; k += 2)
        marbleColumn(s * 4.43f, .55f + j * 5.55f + k * .35f, .1f, 4.03f, .20f);
    for (int j = 0; j < 3; j++)
      chapelBay(s, 3.35f + j * 5.1f);
    gallery(s);
    for (int j = 0; j < 4; j++) {
      float z = .55f + j * 5.55f;
      col(.43, .32, .23, 8);
      dressedBox(s * 4.70f, 6.2f, z, .36f, 1.85f, .72f);
      relief((V){s * 4.48f, 7.12f, z}, (V){0, 0, 1}, (V){0, 1, 0}, .70f, 1.85f,
             0);
      chapelGold();
      box(s * 4.65f, 6.16f, z, .48f, .075f, .88f);
      box(s * 4.65f, 8.03f, z, .48f, .075f, .88f);
    }
    for (int j = 0; j < 4; j++)
      chapelPew(s, 4.0f + j * 1.9f);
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
  chapelOrgan();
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
