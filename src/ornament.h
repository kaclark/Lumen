/* Original Baroque-inspired ornament. All geometry is generated in C. */
static void smoothQuad(V a, V b, V c, V d, V na, V nb, V nc, V nd) {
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
static void ellipsoid(V center, V size, int slices, int stacks) {
  for (int j = 0; j < stacks; j++)
    for (int i = 0; i < slices; i++) {
      float a = i * 2 * PI / slices, b = (i + 1) * 2 * PI / slices,
            t = -PI / 2 + j * PI / stacks, t2 = -PI / 2 + (j + 1) * PI / stacks;
      V n0 = {cosf(t) * cosf(a), sinf(t), cosf(t) * sinf(a)},
        n1 = {cosf(t) * cosf(b), sinf(t), cosf(t) * sinf(b)},
        n2 = {cosf(t2) * cosf(b), sinf(t2), cosf(t2) * sinf(b)},
        n3 = {cosf(t2) * cosf(a), sinf(t2), cosf(t2) * sinf(a)};
      V ns[] = {n0, n1, n2, n3}, p[4], n[4];
      for (int k = 0; k < 4; k++) {
        p[k] = add(center,
                   (V){ns[k].x * size.x, ns[k].y * size.y, ns[k].z * size.z});
        n[k] = norm((V){ns[k].x / size.x, ns[k].y / size.y, ns[k].z / size.z});
      }
      smoothQuad(p[0], p[1], p[2], p[3], n[0], n[1], n[2], n[3]);
    }
}
static void lathe(float x, float y, float z, const float profile[][2], int rows,
                  int slices) {
  for (int j = 0; j < rows - 1; j++)
    for (int i = 0; i < slices; i++) {
      float a = i * 2 * PI / slices, b = (i + 1) * 2 * PI / slices,
            r = profile[j][1], r2 = profile[j + 1][1], y0 = profile[j][0] + y,
            y1 = profile[j + 1][0] + y;
      V na = norm((V){cosf(a), -(r2 - r) / maxf(y1 - y0, .001f), sinf(a)}),
        nb = norm((V){cosf(b), -(r2 - r) / maxf(y1 - y0, .001f), sinf(b)});
      smoothQuad((V){x + r * cosf(a), y0, z + r * sinf(a)},
                 (V){x + r * cosf(b), y0, z + r * sinf(b)},
                 (V){x + r2 * cosf(b), y1, z + r2 * sinf(b)},
                 (V){x + r2 * cosf(a), y1, z + r2 * sinf(a)}, na, nb, nb, na);
    }
}
static void ring3(V center, V u, V v, float radius, float thickness,
                  int segments) {
  for (int i = 0; i < segments; i++) {
    float a = i * 2 * PI / segments, b = (i + 1) * 2 * PI / segments;
    tube(add(center,
             add(scale(u, cosf(a) * radius), scale(v, sinf(a) * radius))),
         add(center,
             add(scale(u, cosf(b) * radius), scale(v, sinf(b) * radius))),
         thickness, 8);
  }
}
static void scroll3(V center, V u, V v, float size, float phase, float turns) {
  V previous = {0};
  for (int k = 0; k <= 40; k++) {
    float t = k / 40.f, a = phase + t * turns * 2 * PI,
          r = size * (1 - t) * .90f + .025f;
    V p = add(center, add(scale(u, cosf(a) * r), scale(v, sinf(a) * r)));
    if (k)
      tube(previous, p, .025f + size * .024f, 7);
    previous = p;
  }
}
/* A solid, curled acanthus blade in its local frame. Lobes, valleys and the
 * raised midrib are part of the surface, with analytically sampled normals. */
static V leafPoint(V base, V axis, V side, V out, float size, float t, float w,
                   int back) {
  float lobes = .82f + .18f * cosf(t * PI * 10);
  float width = powf(maxf(0, sinf(t * PI)), .72f) * size * .30f * lobes;
  float curl = size * (.13f * sinf(t * PI) + .30f * t * t * t);
  float ridge = size * .095f * powf(1 - w * w, 2) * sinf(t * PI);
  float veins =
      size * .018f * cosf(t * PI * 12 + fabsf(w) * 7) * fabsf(w) * sinf(t * PI);
  float thickness = back ? -.018f * size : .018f * size;
  return add(base, add(scale(axis, t * size),
                       add(scale(side, w * width),
                           scale(out, curl + ridge + veins + thickness))));
}
static void leaf3(V base, V direction, V side, float size) {
  V axis = norm(direction), u = norm(side), out = norm(cross(axis, u));
  int rows = size > .45f ? 10 : 6, columns = 4;
  for (int back = 0; back < 2; back++)
    for (int j = 0; j < rows; j++)
      for (int i = 0; i < columns; i++) {
        V p[4], n[4];
        float ts[] = {j / (float)rows, j / (float)rows, (j + 1) / (float)rows,
                      (j + 1) / (float)rows};
        float ws[] = {
            -1 + 2 * i / (float)columns, -1 + 2 * (i + 1) / (float)columns,
            -1 + 2 * (i + 1) / (float)columns, -1 + 2 * i / (float)columns};
        for (int k = 0; k < 4; k++) {
          float t = ts[k], w = ws[k], e = .001f;
          p[k] = leafPoint(base, axis, u, out, size, t, w, back);
          V dt = sub(
              leafPoint(base, axis, u, out, size, minf(.9999f, t + e), w, back),
              leafPoint(base, axis, u, out, size, maxf(.0001f, t - e), w,
                        back));
          V dw = sub(
              leafPoint(base, axis, u, out, size, t, minf(1, w + e), back),
              leafPoint(base, axis, u, out, size, t, maxf(-1, w - e), back));
          n[k] = scale(norm(cross(dw, dt)), back ? -1 : 1);
        }
        smoothQuad(p[0], p[1], p[2], p[3], n[0], n[1], n[2], n[3]);
      }
  /* Close both cut edges; the foliage has thickness at close range. */
  for (int s = -1; s <= 1; s += 2)
    for (int j = 0; j < rows; j++) {
      float t = j / (float)rows, t2 = (j + 1) / (float)rows;
      quad(leafPoint(base, axis, u, out, size, t, s, 0),
           leafPoint(base, axis, u, out, size, t2, s, 0),
           leafPoint(base, axis, u, out, size, t2, s, 1),
           leafPoint(base, axis, u, out, size, t, s, 1), 0, 0, 1, 1);
    }
}
static void carvedCapital(float x, float y, float z, float r) {
  col(.69, .65, .57, 13);
  float profile[][2] = {
      {-.70f, r * .97f},  {-.61f, r * 1.05f}, {-.55f, r * 1.15f},
      {-.49f, r * 1.10f}, {-.40f, r * 1.05f}, {-.15f, r * 1.28f},
      {.04f, r * 1.48f},  {.12f, r * 1.55f},  {.19f, r * 1.40f},
      {.23f, r * 1.62f},  {.32f, r * 1.62f}};
  lathe(x, y, z, profile, 11, 24);
  for (int j = 0; j < 2; j++)
    for (int i = 0; i < 12; i++) {
      float a = (i + .5f * j) * PI / 6;
      V base = {x + cosf(a) * r, y - .60f + j * .23f, z + sinf(a) * r};
      leaf3(base, (V){cosf(a) * .65f, 1, sinf(a) * .65f},
            (V){-sinf(a), 0, cosf(a)}, r * .8f);
    }
  col(.65, .61, .53, 13);
  for (int i = 0; i < 8; i++) {
    float a = i * PI / 4;
    V u = {cosf(a), 0, sinf(a)},
      c = {x + u.x * r * 1.27f, y - .03f, z + u.z * r * 1.27f};
    scroll3(c, (V){-sinf(a), 0, cosf(a)}, (V){0, 1, 0}, r * .23f, 0, 1.1f);
  }
}
static void rosette(V center, V u, V v, float radius, int petals) {
  col(.67, .42, .105, 2);
  ring3(center, u, v, radius, .025f, 32);
  ring3(center, u, v, radius * .72f, .018f, 28);
  for (int i = 0; i < petals; i++) {
    float a = i * 2 * PI / petals;
    V radial = add(scale(u, cosf(a)), scale(v, sinf(a))),
      side = add(scale(u, -sinf(a)), scale(v, cosf(a)));
    leaf3(center, radial, side, radius * .86f);
  }
  ellipsoid(center, (V){radius * .16f, radius * .16f, radius * .16f}, 10, 6);
}
static void saint(V p, float h, int pose) {
  col(.70, .66, .55, 8);
  float skirt[15][2];
  for (int j = 0; j < 15; j++) {
    float t = j / 14.f;
    skirt[j][0] = t * h * .70f;
    skirt[j][1] = h * (.17f - .085f * t + .025f * sinf(t * 5));
  }
  lathe(p.x, p.y, p.z, skirt, 15, 24);
  // Raised drapery ridges, cuffs, hands, and the carved oval of the face.
  for (int k = 0; k < 12; k++) {
    float a = k * PI / 6;
    V last = {0};
    for (int j = 0; j <= 20; j++) {
      float t = j / 20.f, r = h * (.168f - .075f * t + .026f * sinf(t * 5));
      V q = {p.x + cosf(a + t * .3f) * r, p.y + t * h * .7f,
             p.z + sinf(a + t * .3f) * r};
      if (j)
        tube(last, q, h * .007f, 5);
      last = q;
    }
  }
  ellipsoid(add(p, (V){0, h * .71f, 0}), (V){h * .13f, h * .12f, h * .10f}, 18,
            12);
  ellipsoid(add(p, (V){0, h * .88f, -h * .025f}),
            (V){h * .077f, h * .108f, h * .075f}, 24, 16);
  ellipsoid(add(p, (V){0, h * .88f, -h * .096f}),
            (V){h * .014f, h * .033f, h * .026f}, 12, 8);
  for (int s = -1; s <= 1; s += 2) {
    V shoulder = add(p, (V){s * h * .12f, h * .73f, 0}),
      elbow = add(p, (V){s * h * .17f, h * .59f, -h * .04f}),
      hand = add(p, (V){s * h * (pose ? .045f : .14f), h * (pose ? .67f : .50f),
                        -h * .11f});
    tube(shoulder, elbow, h * .045f, 12);
    tube(elbow, hand, h * .032f, 12);
    ellipsoid(hand, (V){h * .025f, h * .04f, h * .023f}, 12, 8);
  }
  col(.63, .42, .12, 2);
  ring3(add(p, (V){0, h * .91f, h * .025f}), (V){1, 0, 0}, (V){0, 1, 0},
        h * .12f, h * .006f, 40);
}
static void painting(V center, float width, float height, int axis) {
  V u = axis ? (V){0, 0, 1} : (V){1, 0, 0};
  V v = {0, 1, 0};
  col(.8, .8, .8, 10);
  quad(add(center, add(scale(u, -width / 2), scale(v, -height / 2))),
       add(center, add(scale(u, width / 2), scale(v, -height / 2))),
       add(center, add(scale(u, width / 2), scale(v, height / 2))),
       add(center, add(scale(u, -width / 2), scale(v, height / 2))), 0, 1, 1,
       0);
  for (int j = 0; j < 5; j++) {
    float d = .045f + j * .07f;
    col(.55 + j * .026f, .31 + j * .025f, .065 + j * .012f, 2);
    V a = add(center, add(scale(u, -width / 2 - d), scale(v, -height / 2 - d))),
      b = add(center, add(scale(u, width / 2 + d), scale(v, -height / 2 - d))),
      c = add(center, add(scale(u, width / 2 + d), scale(v, height / 2 + d))),
      e = add(center, add(scale(u, -width / 2 - d), scale(v, height / 2 + d)));
    tube(a, b, .035f + (j % 2) * .025f, 8);
    tube(b, c, .035f + (j % 2) * .025f, 8);
    tube(c, e, .035f + (j % 2) * .025f, 8);
    tube(e, a, .035f + (j % 2) * .025f, 8);
  }
  for (int s = -1; s <= 1; s += 2)
    for (int t = -1; t <= 1; t += 2)
      rosette(add(center, add(scale(u, s * (width / 2 + .22f)),
                              scale(v, t * (height / 2 + .22f)))),
              u, v, .23f, 6);
}
static void solomonic(float x, float y, float z, float h, float r) {
  col(.36, .20, .10, 8);
  float profile[][2] = {
      {0, r * 1.6f},       {.2f, r * 1.6f},     {.3f, r * 1.3f},
      {.5f, r * 1.3f},     {.65f, r},           {h - .7f, r},
      {h - .5f, r * 1.3f}, {h - .2f, r * 1.4f}, {h, r * 1.5f}};
  lathe(x, y, z, profile, 9, 32);
  for (int k = 0; k < 6; k++) {
    V prev = {0};
    col(.66, .39, .085, 2);
    for (int j = 0; j <= 88; j++) {
      float t = j / 88.f, a = k * PI / 3 + t * PI * 5;
      V q = {x + cosf(a) * r * 1.02f, y + .6f + t * (h - 1.2f),
             z + sinf(a) * r * 1.02f};
      if (j)
        tube(prev, q, .055f, 8);
      prev = q;
      if (j % 11 == 0)
        leaf3(q, (V){cosf(a), .6f, sinf(a)}, (V){-sinf(a), 0, cosf(a)}, .34f);
    }
  }
  carvedCapital(x, y + h - .12f, z, r);
}
