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
  int rows = size > .45f    ? 10
             : size <= .33f ? 4
                            : 6,
      columns = size <= .33f ? 3 : 4;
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
