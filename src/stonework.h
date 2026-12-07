/* Cut-stone construction. Dimensions are metres; all surfaces remain quad based
 * for the indexed WebGL upload. Profiles, not polygon counts, define the work.
 */
static void stoneQuad(V a, V b, V c, V d, V na, V nb, V nc, V nd) {
  // Keep the geometric winding and interpolated normals in agreement.
  // Lathed and sculpted surfaces use different parameter directions.
  if (dot(cross(sub(b, a), sub(c, a)), add(add(na, nb), add(nc, nd))) < 0) {
    V tmp = b;
    b = d;
    d = tmp;
    tmp = nb;
    nb = nd;
    nd = tmp;
  }
  vertex(a, na, 0, 0);
  vertex(b, nb, 1, 0);
  vertex(c, nc, 1, 1);
  vertex(a, na, 0, 0);
  vertex(c, nc, 1, 1);
  vertex(d, nd, 0, 1);
}
static float stoneSeed(float a) {
  return sinf(a * 127.1f + 311.7f) * .5f + .5f;
}
static void stoneDrum(float x, float y, float z, float h, float r, int slices) {
  /* A shallow arris catches grazing light, with a genuinely recessed bed joint.
   */
  float levels[] = {0, .012f, h - .012f, h};
  float radii[] = {r - .006f, r, r, r - .006f};
  for (int j = 0; j < 3; j++)
    for (int i = 0; i < slices; i++) {
      float a = i * 2 * PI / slices, b = (i + 1) * 2 * PI / slices;
      float slope =
          -(radii[j + 1] - radii[j]) / maxf(.001f, levels[j + 1] - levels[j]);
      V na = norm((V){cosf(a), slope, sinf(a)}),
        nb = norm((V){cosf(b), slope, sinf(b)});
      stoneQuad(
          (V){x + radii[j] * cosf(a), y + levels[j], z + radii[j] * sinf(a)},
          (V){x + radii[j] * cosf(b), y + levels[j], z + radii[j] * sinf(b)},
          (V){x + radii[j + 1] * cosf(b), y + levels[j + 1],
              z + radii[j + 1] * sinf(b)},
          (V){x + radii[j + 1] * cosf(a), y + levels[j + 1],
              z + radii[j + 1] * sinf(a)},
          na, nb, nb, na);
    }
}
static void stoneShaft(float x, float z, float bottom, float top, float r,
                       int sides) {
  sides = minf(sides, r < .2f ? 12 : 32);
  int courses = (int)ceilf((top - bottom) / .52f);
  float h = (top - bottom) / courses;
  for (int j = 0; j < courses; j++) {
    float shade = .94f + .08f * stoneSeed(x * 4 + z * 9 + j * 3);
    col(.68f * shade, .65f * shade, .59f * shade, 13);
    stoneDrum(x, bottom + j * h + .002f, z, h - .004f, r, sides);
  }
}
static void stonePier(float x, float z, float h, float r) {
  col(.66, .63, .57, 13);
  box(x, 0, z, r * 2.9f, .16f, r * 2.9f);
  stoneDrum(x, .16f, z, .18f, r * 1.48f, 48);
  stoneDrum(x, .34f, z, .16f, r * 1.30f, 48);
  stoneShaft(x, z, .5f, h - .5f, r, 32);
  for (int i = 0; i < 6; i++) {
    float a = i * PI / 3;
    stoneShaft(x + cosf(a) * r * .94f, z + sinf(a) * r * .94f, .5f, h - .48f,
               r * .20f, 16);
  }
}
/* A two-centred circular Gothic arch: vertical spring tangents, pointed crown.
 * Uniform angle sampling avoids the straight spring segments of a sine arch. */
static V gothicPoint(V a, V b, float rise, float t) {
  V span = sub(b, a);
  float length = sqrtf(dot(span, span)), half = length * .5f;
  float radius = (rise * rise + half * half) / (2 * half);
  float alpha = atan2f(rise, radius - half), s = t <= .5f ? t * 2 : (1 - t) * 2;
  float angle = s * alpha, along = radius * (1 - cosf(angle));
  if (t > .5f)
    along = length - along;
  V p = add(a, scale(span, along / length));
  p.y += radius * sinf(angle);
  return p;
}
static V gothicTangent(V a, V b, float rise, float t, int right) {
  float e = .0001f;
  /* Keep the two sides of the pointed apex separate. */
  if (fabsf(t - .5f) < e)
    t += right ? e : -e;
  return norm(sub(gothicPoint(a, b, rise, minf(1, t + e)),
                  gothicPoint(a, b, rise, maxf(0, t - e))));
}
static void gothicMoulding(V a, V b, float rise, float width, float depth,
                           float offset) {
  V normal = norm(cross(norm(sub(b, a)), (V){0, 1, 0}));
  const int segments = width < .10f ? 32 : 48, sides = width < .10f ? 8 : 12;
  for (int i = 0; i < segments; i++) {
    float t = i / (float)segments, t2 = (i + 1) / (float)segments;
    V p = gothicPoint(a, b, rise, t), q = gothicPoint(a, b, rise, t2);
    V tp = gothicTangent(a, b, rise, t, i >= segments / 2),
      tq = gothicTangent(a, b, rise, t2, i >= segments / 2);
    V up = norm(cross(normal, tp)), uq = norm(cross(normal, tq));
    p = add(p, scale(up, offset));
    q = add(q, scale(uq, offset));
    for (int j = 0; j < sides; j++) {
      float aa = j * 2 * PI / sides, bb = (j + 1) * 2 * PI / sides;
      V ap = add(scale(up, cosf(aa) * width), scale(normal, sinf(aa) * depth));
      V bp = add(scale(up, cosf(bb) * width), scale(normal, sinf(bb) * depth));
      V aq = add(scale(uq, cosf(aa) * width), scale(normal, sinf(aa) * depth));
      V bq = add(scale(uq, cosf(bb) * width), scale(normal, sinf(bb) * depth));
      V na = norm(
          add(scale(up, cosf(aa) / width), scale(normal, sinf(aa) / depth)));
      V nb = norm(
          add(scale(up, cosf(bb) / width), scale(normal, sinf(bb) / depth)));
      V nc = norm(
          add(scale(uq, cosf(bb) / width), scale(normal, sinf(bb) / depth)));
      V nd = norm(
          add(scale(uq, cosf(aa) / width), scale(normal, sinf(aa) / depth)));
      stoneQuad(add(p, ap), add(p, bp), add(q, bq), add(q, aq), na, nb, nc, nd);
    }
  }
}
static void stoneArch(V a, V b, float rise, float r, int fill, float top) {
  float saved[3];
  memcpy(saved, color, sizeof saved);
  int savedMat = mat;
  if (savedMat == 0)
    mat = 13;
  if (fill) {
    V normal = norm(cross(norm(sub(b, a)), (V){0, 1, 0}));
    for (int i = 0; i < 48; i++) {
      float t = (i + .025f) / 48.f, t2 = (i + .975f) / 48.f;
      V p = gothicPoint(a, b, rise, t), q = gothicPoint(a, b, rise, t2);
      V up = norm(cross(normal, gothicTangent(a, b, rise, t, i >= 24)));
      V uq = norm(cross(normal, gothicTangent(a, b, rise, t2, i >= 24)));
      V pp = add(p, scale(up, r * 2.4f)), qq = add(q, scale(uq, r * 2.4f));
      float shade = .94f + .10f * stoneSeed(i + a.z * 3);
      col(saved[0] * shade, saved[1] * shade, saved[2] * shade, 13);
      for (int s = -1; s <= 1; s += 2) {
        V d = scale(normal, s * r * 1.9f);
        quad(add(p, d), add(q, d), add(qq, d), add(pp, d), 0, 0, 1, 1);
      }
      V d = scale(normal, r * 1.9f);
      quad(sub(p, d), add(p, d), add(q, d), sub(q, d), 0, 0, 1, 1);
      quad(sub(pp, d), add(pp, d), add(qq, d), sub(qq, d), 0, 0, 1, 1);
      quad(sub(p, d), add(p, d), add(pp, d), sub(pp, d), 0, 0, 1, 1);
      quad(sub(q, d), add(q, d), add(qq, d), sub(qq, d), 0, 0, 1, 1);
      /* Spandrel above the dressed arch, separate from radial voussoirs. */
      col(saved[0], saved[1], saved[2], 0);
      V ptop = pp, qtop = qq;
      ptop.y = top;
      qtop.y = top;
      quad(pp, qq, qtop, ptop, 0, 0, 1, 1);
    }
    col(saved[0] * 1.08f, saved[1] * 1.08f, saved[2] * 1.08f, 13);
    gothicMoulding(a, b, rise, r * .48f, r * 2.18f, -r * .16f);
    gothicMoulding(a, b, rise, r * .22f, r * 2.25f, r * .55f);
    gothicMoulding(a, b, rise, r * .24f, r * 2.1f, r * 2.35f);
  } else {
    gothicMoulding(a, b, rise, r, r, 0);
  }
  col(saved[0], saved[1], saved[2], savedMat);
}
/* Bevelled faces of individual fitted ashlar blocks on the accessible walls. */
static void ashlarWalls(void) {
  for (int s = -1; s <= 1; s += 2)
    for (int row = 0; row < 19; row++)
      for (int j = 0; j < 99; j++) {
        float z = j + ((row % 2) * .5f), y = row * .49f;
        if (z > 52.5f && z < 67.5f)
          continue;
        float shade = .94f + .1f * stoneSeed(row * 71 + j * 17);
        col(.68f * shade, .65f * shade, .59f * shade, 13);
        float x = s * 17.985f, w = .987f, h = .478f, b = .014f;
        V a = {x, y, z - w * .5f}, bb = {x, y, z + w * .5f},
          c = {x, y + h, z + w * .5f}, d = {x, y + h, z - w * .5f};
        V aa = {x - s * b, y + b, z - w * .5f + b},
          bbb = {x - s * b, y + b, z + w * .5f - b};
        V cc = {x - s * b, y + h - b, z + w * .5f - b},
          dd = {x - s * b, y + h - b, z - w * .5f + b};
        quad(aa, bbb, cc, dd, 0, 0, 1, 1);
        quad(a, bb, bbb, aa, 0, 0, 1, 1);
        quad(bb, c, cc, bbb, 0, 0, 1, 1);
        quad(c, d, dd, cc, 0, 0, 1, 1);
        quad(d, a, aa, dd, 0, 0, 1, 1);
      }
}
/* Four curved webs meet along actual groins, rather than a striped barrel.
 * The diagonal has the same crown height as each transverse arch. */
static float vaultCurve(float u, float rise, float half) {
  float radius = (rise * rise + half * half) / (2 * half);
  float x = (1 - fabsf(u)) * half;
  return sqrtf(maxf(0, 2 * radius * x - x * x));
}
static float vaultSlope(float u, float rise, float half) {
  float radius = (rise * rise + half * half) / (2 * half),
        x = (1 - fabsf(u)) * half;
  return (u < 0 ? 1 : -1) * (radius - x) * half /
         maxf(.02f, vaultCurve(u, rise, half));
}
static V vaultPoint(float x, float z, float hx, float hz, float y, float rise,
                    float u, float v) {
  return (V){x + u * hx,
             y + maxf(vaultCurve(u, rise, hx), vaultCurve(v, rise, hx)),
             z + v * hz};
}
static void groinVault(float x, float z, float hx, float hz, float y,
                       float rise) {
  /* Four triangular patches tessellate towards the boss: the ridge is a mesh
   * boundary, so interpolation never washes out the groin. */
  const int steps = 16;
  casts = 0;
  col(.65, .63, .57, 14);
  for (int sector = 0; sector < 4; sector++)
    for (int j = 0; j < steps; j++)
      for (int i = 0; i < steps; i++) {
        V points[4], normals[4];
        float us[4], vs[4];
        float rs[] = {j / (float)steps, j / (float)steps,
                      (j + 1) / (float)steps, (j + 1) / (float)steps};
        float ss[] = {
            -1 + 2 * i / (float)steps, -1 + 2 * (i + 1) / (float)steps,
            -1 + 2 * (i + 1) / (float)steps, -1 + 2 * i / (float)steps};
        for (int k = 0; k < 4; k++) {
          float u = rs[k], v = rs[k] * ss[k];
          if (sector == 1) {
            float tmp = u;
            u = -v;
            v = tmp;
          }
          if (sector == 2) {
            u = -u;
            v = -v;
          }
          if (sector == 3) {
            float tmp = u;
            u = v;
            v = -tmp;
          }
          us[k] = u;
          vs[k] = v;
          points[k] = vaultPoint(x, z, hx, hz, y, rise, u, v);
          float du = 0, dv = 0;
          if (sector == 0 || sector == 2)
            dv = vaultSlope(v, rise, hx);
          else
            du = vaultSlope(u, rise, hx);
          normals[k] = norm((V){du / hx, -1, dv / hz});
        }
        /* A centre quad degenerates into a valid triangle; six-vertex layout
         * stays. */
        for (int k = 0; k < 6; k++) {
          int ids[] = {0, 3, 2, 0, 2, 1}, a = ids[k];
          vertex(points[a], normals[a], us[a] * hx, vs[a] * hz);
        }
      }
  casts = 1;
  col(.66, .63, .56, 13);
  for (int s = -1; s <= 1; s += 2) {
    V prev = {0};
    for (int k = 0; k <= 64; k++) {
      float t = k / 64.f, u = -1 + 2 * t, v = s * u;
      V p = vaultPoint(x, z, hx, hz, y - .08f, rise, u, v);
      if (k)
        tube(prev, p, .145f, 12);
      prev = p;
    }
  }
}
