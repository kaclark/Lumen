/* Build-time BVH ray tracing. Included after the real procedural scene by
 * bake-occlusion.py. No ray tracing runs on the player's GPU or during startup.
 */
typedef struct {
  V a, b, c, lo, hi, center;
} BakeTriangle;
typedef struct {
  V lo, hi;
  int start, length, left, right;
} BakeNode;
static BakeTriangle *triangles;
static BakeNode *nodes;
static int nodeCount, sortAxis;
static float component(V v, int a) { return a == 0 ? v.x : a == 1 ? v.y : v.z; }
static V minimum(V a, V b) {
  return (V){minf(a.x, b.x), minf(a.y, b.y), minf(a.z, b.z)};
}
static V maximum(V a, V b) {
  return (V){maxf(a.x, b.x), maxf(a.y, b.y), maxf(a.z, b.z)};
}
static int compareTriangle(const void *a, const void *b) {
  float d = component(((const BakeTriangle *)a)->center, sortAxis) -
            component(((const BakeTriangle *)b)->center, sortAxis);
  return (d > 0) - (d < 0);
}
static int buildNode(int start, int length) {
  int id = nodeCount++;
  BakeNode *n = &nodes[id];
  n->start = start;
  n->length = length;
  n->left = n->right = -1;
  n->lo = (V){1e9, 1e9, 1e9};
  n->hi = (V){-1e9, -1e9, -1e9};
  for (int i = start; i < start + length; i++) {
    n->lo = minimum(n->lo, triangles[i].lo);
    n->hi = maximum(n->hi, triangles[i].hi);
  }
  if (length <= 8)
    return id;
  V extent = sub(n->hi, n->lo);
  sortAxis = extent.x > extent.y ? (extent.x > extent.z ? 0 : 2)
                                 : (extent.y > extent.z ? 1 : 2);
  qsort(triangles + start, length, sizeof(*triangles), compareTriangle);
  n->left = buildNode(start, length / 2);
  n->right = buildNode(start + length / 2, length - length / 2);
  return id;
}
static int hitBox(V origin, V inverse, BakeNode *n, float limit) {
  float near = 0, far = limit;
  for (int a = 0; a < 3; a++) {
    float t0 = (component(n->lo, a) - component(origin, a)) *
               component(inverse, a),
          t1 = (component(n->hi, a) - component(origin, a)) *
               component(inverse, a);
    near = maxf(near, minf(t0, t1));
    far = minf(far, maxf(t0, t1));
    if (far < near)
      return 0;
  }
  return 1;
}
static float trace(V origin, V direction) {
  V inverse = {1 / (fabsf(direction.x) < 1e-8f ? 1e-8f : direction.x),
               1 / (fabsf(direction.y) < 1e-8f ? 1e-8f : direction.y),
               1 / (fabsf(direction.z) < 1e-8f ? 1e-8f : direction.z)};
  int stack[96], top = 0;
  stack[top++] = 0;
  float closest = 1.25f;
  while (top) {
    BakeNode *n = &nodes[stack[--top]];
    if (!hitBox(origin, inverse, n, closest))
      continue;
    if (n->left >= 0) {
      stack[top++] = n->left;
      stack[top++] = n->right;
      continue;
    }
    for (int i = n->start; i < n->start + n->length; i++) {
      BakeTriangle *t = &triangles[i];
      V e1 = sub(t->b, t->a), e2 = sub(t->c, t->a), p = cross(direction, e2);
      float det = dot(e1, p);
      if (fabsf(det) < 1e-8f)
        continue;
      float inv = 1 / det;
      V s = sub(origin, t->a);
      float u = dot(s, p) * inv;
      if (u < 0 || u > 1)
        continue;
      V q = cross(s, e1);
      float v = dot(direction, q) * inv;
      if (v < 0 || u + v > 1)
        continue;
      float distance = dot(e2, q) * inv;
      if (distance > .003f && distance < closest)
        closest = distance;
    }
  }
  return closest;
}
static unsigned char shade(Vertex *vertex) {
  V p, n;
  memcpy(&p, vertex->p, 12);
  memcpy(&n, vertex->n, 12);
  n = norm(n);
  V u = norm(cross(n, fabsf(n.y) > .9f ? (V){1, 0, 0} : (V){0, 1, 0})),
    v = cross(n, u);
  V origin = add(p, scale(n, .012f));
  float visibility = 0;
  for (int i = 0; i < 20; i++) {
    float a = i * 2.39996323f, r = sqrtf((i + .5f) / 20.f),
          z = sqrtf(1 - r * r);
    V dir = add(scale(n, z), add(scale(u, r * cosf(a)), scale(v, r * sinf(a))));
    float hit = trace(origin, dir);
    visibility += hit >= 1.249f ? 1.f : 1.f - expf(-hit * 2.4f);
  }
  return (unsigned char)(255 *
                         clampf(.18f + .82f * visibility / 20.f, .18f, 1.f));
}
int main(int argc, char **argv) {
  if (argc != 2)
    return 1;
  scene();
  triangles = malloc((size_t)(opaqueCount / 3) * sizeof(*triangles));
  nodes = calloc((size_t)(opaqueCount / 3) * 2, sizeof(*nodes));
  int length = 0;
  for (int i = 0; i < opaqueCount; i += 3) {
    int m = (int)verts[i].m;
    if (m == 4 || m == 12 || m == 17 || m == 18 || m == 19)
      continue;
    BakeTriangle *t = &triangles[length];
    memcpy(&t->a, verts[i].p, 12);
    memcpy(&t->b, verts[i + 1].p, 12);
    memcpy(&t->c, verts[i + 2].p, 12);
    if (dot(cross(sub(t->b, t->a), sub(t->c, t->a)),
            cross(sub(t->b, t->a), sub(t->c, t->a))) < 1e-10f)
      continue;
    t->lo = minimum(t->a, minimum(t->b, t->c));
    t->hi = maximum(t->a, maximum(t->b, t->c));
    t->center = scale(add(add(t->a, t->b), t->c), 1 / 3.f);
    length++;
  }
  buildNode(0, length);
  unsigned char *ao = malloc(count);
  for (int i = 0; i < count; i += 6) {
    ao[i] = shade(&verts[i]);
    ao[i + 1] = shade(&verts[i + 1]);
    ao[i + 2] = shade(&verts[i + 2]);
    ao[i + 3] = ao[i];
    ao[i + 4] = ao[i + 2];
    ao[i + 5] = shade(&verts[i + 5]);
  }
  FILE *file = fopen(argv[1], "wb");
  if (!file)
    return 2;
  unsigned char header[] = {count & 255, (count >> 8) & 255,
                            (count >> 16) & 255, (count >> 24) & 255};
  fwrite(header, 1, 4, file);
  fwrite(ao, 1, count, file);
  fclose(file);
  printf("Baked 20-ray contact occlusion for %d vertices; %d BVH triangles\n",
         count, length);
  return 0;
}
