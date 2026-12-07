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
static void enrichedPillar(float x, float z, float h, float r) {
  col(.68, .64, .56, 13);
  float base[][2] = {{0, r * 1.5f},     {.10f, r * 1.5f},  {.16f, r * 1.35f},
                     {.24f, r * 1.35f}, {.31f, r * 1.18f}, {.40f, r * 1.30f},
                     {.48f, r * 1.30f}, {.56f, r},         {.65f, r}};
  lathe(x, .02, z, base, 9, 28);
  carvedCapital(x, h - .18f, z, r);
  col(.66, .62, .54, 13);
  ring3((V){x, .44f, z}, (V){1, 0, 0}, (V){0, 0, 1}, r * 1.31f, .035f, 32);
  ring3((V){x, h + .12f, z}, (V){1, 0, 0}, (V){0, 0, 1}, r * 1.55f, .025f, 32);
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
static void richArchitecture(void) {
  // Mouldings follow the rhythm of the entire nave.
  for (int s = -1; s <= 1; s += 2) {
    for (int i = 0; i <= 12; i++) {
      float z = 2 + i * 7.2f;
      enrichedPillar(s * 6.5f, z, 11, .65f);
      enrichedPillar(s * 12.4f, z, 9.4f, .43f);
      if (i < 12 && i != 7 && i != 8) {
        for (int j = 0; j < 3; j++) {
          col(.67 + j * .02f, .64 + j * .02f, .57 + j * .02f, 13);
          arch((V){s * (6.22f - j * .10f), 11 + j * .10f, z},
               (V){s * (6.22f - j * .10f), 11 + j * .10f, z + 7.2f}, 5,
               .055f + j * .015f, 0, 0);
        }
        rosette((V){s * 6.08f, 20.35f, z + 3.6f}, (V){0, 0, 1}, (V){0, 1, 0},
                .43f, 8);
        for (int k = 0; k < 8; k++) {
          float zz = z + .45f + k * .88f;
          col(.53, .35, .13, 2);
          box(s * 6.08f, 15.55f, zz, .22f, .30f, .19f);
        }
      }
    }
    for (int k = 0; k < 4; k++) {
      float y = 15.7f + k * .11f;
      col(.57, .47, .30, k == 1 ? 2 : 0);
      box(s * 6.02f, y, 26, .16f, .055f, 51);
      box(s * 6.02f, y, 82, .16f, .055f, 31);
    }
    // Side chapel shrines with fluted pilasters and devotional paintings.
    for (int i = 0; i < 5; i++) {
      float z = 15 + i * 15.0f;
      col(.27, .20, .13, 9);
      box(s * 16.6f, 0, z, 1.7f, 1.6f, 3.8f);
      col(.73, .66, .52, 8);
      box(s * 16.6f, 1.6f, z, 2.0f, .16f, 4.1f);
      saint((V){s * 16.6f, 1.76f, z}, 2.7f, i % 2);
      for (int j = -1; j <= 1; j += 2) {
        col(.62, .48, .29, 0);
        pillar(s * 17.0f, z + j * 2.0f, 6.6f, .20f);
      }
      col(.67, .41, .11, 2);
      arch((V){s * 16.8f, 6.4f, z - 2}, (V){s * 16.8f, 6.4f, z + 2}, 1.9f, .11f,
           0, 0);
    }
  }
  // Gilt vault bosses, carved foliated rosettes and lierne ribs.
  for (int bay = 0; bay < 13; bay++) {
    float z = 2 + bay * 7.2f;
    rosette((V){0, 32.55f, z + 3.6f}, (V){1, 0, 0}, (V){0, 0, 1}, .61f, 12);
    for (int s = -1; s <= 1; s += 2) {
      col(.66, .43, .14, 2);
      arch((V){s * 6.22f, 26.1f, z + .12f}, (V){-s * 6.22f, 26.1f, z + 7.08f},
           6.65f, .035f, 0, 0);
      tube((V){s * 3.45f, 30.25f, z + .25f}, (V){s * 3.45f, 30.25f, z + 6.95f},
           .065f, 8);
      for (int j = 0; j < 2; j++) {
        V c = {s * 3.3f, 30.10f, z + 1.8f + j * 3.6f};
        rosette(c, (V){1, 0, 0}, (V){0, 0, 1}, .25f, 6);
      }
    }
  }
  // Marble dado, walnut wainscot and gilded relief work in the choir.
  for (int s = -1; s <= 1; s += 2)
    for (int i = 0; i < 7; i++) {
      float z = 72 + i * 2;
      col(.18, .09, .035, 9);
      box(s * 4.7f, 1.5f, z, 1.9f, 3.3f, 1.85f);
      col(.62, .37, .075, 2);
      for (int j = 0; j < 3; j++)
        box(s * 3.72f, 1.7f + j * 1.35f, z, .07f, .055f, 1.70f);
      rosette((V){s * 3.68f, 3.2f, z}, (V){0, 0, 1}, (V){0, 1, 0}, .38f, 8);
      scroll3((V){s * 3.64f, 4.2f, z}, (V){0, 0, 1}, (V){0, 1, 0}, .45f, 0,
              1.4f);
    }
  // Monumental baldachin: four vine-wrapped columns, cornices and curling
  // crown.
  for (int s = -1; s <= 1; s += 2)
    for (int t = 0; t < 2; t++) {
      float z = 85 + t * 7.0f;
      col(.67, .61, .48, 8);
      box(s * 3.6f, .72f, z, 1.45f, 1.35f, 1.45f);
      solomonic(s * 3.6f, 2.07f, z, 9.8f, .40f);
    }
  for (int j = 0; j < 7; j++) {
    float y = 11.7f + j * .16f, w = 8.7f + (.3f * sinf(j * 1.7f));
    col(.64, .40, .11, 2);
    box(0, y, 85, w, .10f, .65f);
    box(0, y, 92, w, .10f, .65f);
    box(-3.65f, y, 88.5f, .65f, .10f, 7.6f);
    box(3.65f, y, 88.5f, .65f, .10f, 7.6f);
  }
  for (int s = -1; s <= 1; s += 2)
    for (int t = -1; t <= 1; t += 2) {
      V prev = {0};
      col(.68, .43, .12, 2);
      for (int i = 0; i <= 36; i++) {
        float a = i / 36.f;
        V q = {s * 3.65f * (1 - a) + s * .30f * sinf(a * PI * 2),
               12.8f + 4.5f * sinf(a * PI / 2), 88.5f + t * 3.5f * (1 - a)};
        if (i)
          tube(prev, q, .10f, 10);
        prev = q;
      }
      scroll3((V){s * 3.8f, 13.3f, 88.5f + t * 3.5f}, (V){s, 0, 0},
              (V){0, 1, 0}, .75f, PI, 1.3f);
    }
  col(.69, .43, .10, 2);
  ellipsoid((V){0, 17.5f, 88.5f}, (V){.22f, .3f, .22f}, 20, 12);
  box(0, 17.7f, 88.5f, .09f, 1.05f, .09f);
  box(0, 18.3f, 88.5f, .60f, .08f, .08f);
  // A sunburst glory behind the crucifix; luminous rays are actual gilded
  // relief.
  col(.76, .51, .15, 2);
  ring3((V){0, 7.2f, 91.7f}, (V){1, 0, 0}, (V){0, 1, 0}, 2.05f, .07f, 96);
  for (int i = 0; i < 64; i++) {
    float a = i * 2 * PI / 64, r = 2.4f + (i % 3) * .20f;
    V v = {cosf(a), sinf(a), 0};
    tube(add((V){0, 7.2f, 91.7f}, scale(v, 1.85f)),
         add((V){0, 7.2f, 91.7f}, scale(v, r)), i % 2 ? .023f : .055f, 7);
  }
  // Framed Baroque painting and standing marble figures behind the sanctuary.
  painting((V){0, 9.7f, 95.8f}, 6.6f, 8.7f, 0);
  for (int s = -1; s <= 1; s += 2) {
    col(.68, .62, .50, 8);
    box(s * 5.2f, .72f, 90.0f, 1.7f, 1.25f, 1.7f);
    saint((V){s * 5.2f, 1.97f, 90}, 4.6f, 1);
  }
  // Altar frontal: polished marble, a gilded monogram and relief garlands.
  col(.73, .65, .48, 8);
  box(0, .76f, 83.9f, 4.15f, 1.20f, 1.25f);
  col(.62, .39, .095, 2);
  box(0, .84f, 83.24f, 4, .06f, .10f);
  box(0, 1.84f, 83.24f, 4, .06f, .10f);
  for (int s = -1; s <= 1; s += 2) {
    box(s * 1.94f, .85f, 83.24f, .055f, 1.05f, .10f);
    scroll3((V){s * 1.18f, 1.35f, 83.20f}, (V){s, 0, 0}, (V){0, 1, 0}, .43f, 0,
            1.2f);
  }
  rosette((V){0, 1.40f, 83.17f}, (V){1, 0, 0}, (V){0, 1, 0}, .37f, 12);
  // Double-tier chandeliers with filigree scroll arms, crystal drops and
  // chains.
  for (int k = 0; k < 3; k++) {
    float z = 30 + k * 20;
    for (int level = 0; level < 2; level++) {
      float r = level ? 1.05f : 1.85f, y = 9 + level * 1.2f;
      col(.64, .40, .095, 2);
      ring3((V){0, y, z}, (V){1, 0, 0}, (V){0, 0, 1}, r, .045f, 72);
      for (int j = 0; j < 16; j++) {
        float a = j * PI / 8;
        V u = {cosf(a), 0, sinf(a)};
        scroll3(add((V){0, y, z}, scale(u, r * .6f)), u, (V){0, 1, 0}, r * .28f,
                0, 1.0f);
        col(.72, .67, .48, 2);
        ellipsoid(add((V){0, y - .45f, z}, scale(u, r)),
                  (V){.035f, .15f, .035f}, 8, 8);
        if (level)
          candle(cosf(a) * r, y, z + sinf(a) * r, .38f);
      }
    }
  }
  // A generous organ case with carved panels, gilded crowns and balustrade.
  for (int s = -1; s <= 1; s += 2) {
    col(.21, .10, .037, 9);
    box(s * 4.1f, 10.8f, 1.6f, 2.5f, 6.8f, 1.7f);
    for (int j = 0; j < 5; j++) {
      col(.65, .47, .18, 2);
      tube((V){s * 4.1f + (j - 2) * .31f, 11.4f, 2.55f},
           (V){s * 4.1f + (j - 2) * .31f, 16.6f - abs(j - 2) * .4f, 2.55f},
           .12f, 18);
    }
    scroll3((V){s * 4.1f, 17.4f, 2.6f}, (V){1, 0, 0}, (V){0, 1, 0}, 1.1f, 0,
            1.4f);
  }
  for (int j = -16; j <= 16; j++) {
    col(.58, .39, .14, 2);
    float z = 2.85f;
    float prof[][2] = {
        {0, .06f}, {.2f, .055f}, {.35f, .10f}, {.5f, .055f}, {.85f, .045f}};
    lathe(j * .34f, 10.2f, z, prof, 5, 10);
  }
  col(.30, .16, .06, 9);
  box(0, 11.15f, 2.85f, 11.8f, .14f, .25f);
}
static void roseTracery(V center, int axis, float radius) {
  V u = axis ? (V){0, 0, 1} : (V){1, 0, 0}, v = {0, 1, 0},
    normal = axis ? (V){center.x > 0 ? -1 : 1, 0, 0} : (V){0, 0, 1};
  center = add(center, scale(normal, .08f));
  col(.43, .39, .31, 0);
  ring3(center, u, v, radius * .20f, .09f, 80);
  ring3(center, u, v, radius * .87f, .08f, 96);
  for (int petal = 0; petal < 16; petal++) {
    float a = petal * PI / 8;
    V radial = add(scale(u, cosf(a)), scale(v, sinf(a))),
      side = add(scale(u, -sinf(a)), scale(v, cosf(a)));
    for (int s = -1; s <= 1; s += 2) {
      V last = {0};
      for (int i = 0; i <= 28; i++) {
        float t = i / 28.f, r = radius * (.22f + .65f * t),
              w = radius * .092f * powf(maxf(0.f, sinf(PI * t)), .8f);
        V p = add(center, add(scale(radial, r), scale(side, s * w)));
        if (i)
          tube(last, p, .055f, 8);
        last = p;
      }
    }
    V c = add(center, scale(radial, radius * .65f));
    ring3(c, side, radial, radius * .105f, .04f, 40);
    for (int j = 0; j < 4; j++) {
      float b = j * PI / 2;
      V c2 = add(c, add(scale(side, cosf(b) * radius * .041f),
                        scale(radial, sinf(b) * radius * .041f)));
      ring3(c2, side, radial, radius * .041f, .022f, 20);
    }
  }
  col(.62, .44, .18, 2);
  rosette(center, u, v, radius * .16f, 8);
}
static void dustMotes(void) {
  unsigned seed = 41377;
  casts = 0;
  col(.8, .65, .35, 12);
  for (int i = 0; i < 460; i++) {
    seed = seed * 1664525u + 1013904223u;
    float x = ((seed >> 8) % 10000) / 10000.f * 11 - 5.5f;
    seed = seed * 1664525u + 1013904223u;
    float y = ((seed >> 8) % 10000) / 10000.f * 28 + 1;
    seed = seed * 1664525u + 1013904223u;
    float z = ((seed >> 8) % 10000) / 10000.f * 90 + 3;
    float size = .007f + (i % 4) * .003f;
    quad((V){x - size, y - size, z}, (V){x + size, y - size, z},
         (V){x + size, y + size, z}, (V){x - size, y + size, z}, 0, 0, 1, 1);
  }
  casts = 1;
}
