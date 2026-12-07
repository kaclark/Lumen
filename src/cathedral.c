// C11 / SDL2 / GLES2. Procedural geometry is uploaded once to the client GPU.
#include <GLES3/gl3.h>
#include <SDL.h>
#include <emscripten.h>
#include <emscripten/html5.h>
#include <lauxlib.h>
#include <lua.h>
#include <lualib.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define PI 3.141592653589793f
#define API EMSCRIPTEN_KEEPALIVE
#define MAXV 9000000
static float minf(float a, float b) { return a < b ? a : b; }
static float maxf(float a, float b) { return a > b ? a : b; }
static float clampf(float a, float b, float c) { return minf(c, maxf(b, a)); }
typedef struct {
  float x, y, z;
} V;
typedef struct {
  float p[3], n[3], c[3], uv[2], m, caster;
} Vertex;
static Vertex *verts;
static int count, opaqueCount, capacity;
static float color[3] = {.58, .52, .43}, mat, casts = 1;
static V add(V a, V b) { return (V){a.x + b.x, a.y + b.y, a.z + b.z}; }
static V sub(V a, V b) { return (V){a.x - b.x, a.y - b.y, a.z - b.z}; }
static V scale(V a, float s) { return (V){a.x * s, a.y * s, a.z * s}; }
static V cross(V a, V b) {
  return (V){a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z,
             a.x * b.y - a.y * b.x};
}
static float dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static V norm(V a) { return scale(a, 1 / maxf(.0001f, sqrtf(dot(a, a)))); }
static void col(float r, float g, float b, int m) {
  color[0] = r;
  color[1] = g;
  color[2] = b;
  mat = m;
}
static void vertex(V p, V n, float u, float v) {
  if (!isfinite(p.x) || !isfinite(p.y) || !isfinite(p.z) || !isfinite(n.x) ||
      !isfinite(n.y) || !isfinite(n.z)) {
    fprintf(stderr, "Non-finite procedural geometry at vertex %d\n", count);
    abort();
  }
  if (count >= MAXV) {
    fprintf(stderr, "Geometry capacity exceeded\n");
    abort();
  }
  if (count >= capacity) {
    capacity = capacity ? capacity * 2 : 65536;
    if (capacity > MAXV)
      capacity = MAXV;
    Vertex *next = realloc(verts, (size_t)capacity * sizeof(Vertex));
    if (!next) {
      fprintf(stderr, "Cannot allocate scene geometry\n");
      abort();
    }
    verts = next;
  }
  Vertex *a = &verts[count++];
  memcpy(a->p, &p, 12);
  memcpy(a->n, &n, 12);
  memcpy(a->c, color, 12);
  a->uv[0] = u;
  a->uv[1] = v;
  a->m = mat;
  a->caster = casts;
}
static void quad(V a, V b, V c, V d, float u0, float v0, float u1, float v1) {
  V n = norm(cross(sub(b, a), sub(c, a)));
  vertex(a, n, u0, v0);
  vertex(b, n, u1, v0);
  vertex(c, n, u1, v1);
  vertex(a, n, u0, v0);
  vertex(c, n, u1, v1);
  vertex(d, n, u0, v1);
}
static void box(float x, float y, float z, float w, float h, float d) {
  V a = {x - w / 2, y, z - d / 2}, b = {x + w / 2, y + h, z + d / 2};
  quad((V){a.x, a.y, a.z}, (V){a.x, b.y, a.z}, (V){b.x, b.y, a.z},
       (V){b.x, a.y, a.z}, 0, 0, w, h);
  quad((V){b.x, a.y, b.z}, (V){b.x, b.y, b.z}, (V){a.x, b.y, b.z},
       (V){a.x, a.y, b.z}, 0, 0, w, h);
  quad((V){a.x, a.y, b.z}, (V){a.x, b.y, b.z}, (V){a.x, b.y, a.z},
       (V){a.x, a.y, a.z}, 0, 0, d, h);
  quad((V){b.x, a.y, a.z}, (V){b.x, b.y, a.z}, (V){b.x, b.y, b.z},
       (V){b.x, a.y, b.z}, 0, 0, d, h);
  quad((V){a.x, b.y, a.z}, (V){a.x, b.y, b.z}, (V){b.x, b.y, b.z},
       (V){b.x, b.y, a.z}, 0, 0, w, d);
  quad((V){a.x, a.y, b.z}, (V){a.x, a.y, a.z}, (V){b.x, a.y, a.z},
       (V){b.x, a.y, b.z}, 0, 0, w, d);
}
static void tube(V a, V b, float r, int sides) {
  V axis = norm(sub(b, a)),
    u = norm(cross(axis, fabsf(axis.y) > .9f ? (V){1, 0, 0} : (V){0, 1, 0})),
    v = cross(axis, u);
  for (int i = 0; i < sides; i++) {
    float t = i * 2 * PI / sides, t2 = (i + 1) * 2 * PI / sides;
    V p = scale(add(scale(u, cosf(t)), scale(v, sinf(t))), r),
      q = scale(add(scale(u, cosf(t2)), scale(v, sinf(t2))), r);
    V np = norm(p), nq = norm(q);
    vertex(add(a, p), np, 0, 0);
    vertex(add(a, q), nq, 1, 0);
    vertex(add(b, q), nq, 1, 1);
    vertex(add(a, p), np, 0, 0);
    vertex(add(b, q), nq, 1, 1);
    vertex(add(b, p), np, 0, 1);
  }
}
static void pillar(float x, float z, float h, float r) {
  col(.68, .64, .53, r > .35f ? 8 : 0);
  tube((V){x, .3, z}, (V){x, h, z}, r, 16);
  box(x, 0, z, r * 2.7, .35, r * 2.7);
  box(x, h - .3, z, r * 2.55, .5, r * 2.55);
  for (int i = 0; i < 6; i++) {
    float a = i * PI / 3;
    tube((V){x + cosf(a) * r, .4, z + sinf(a) * r},
         (V){x + cosf(a) * r, h + .2, z + sinf(a) * r}, r * .18, 6);
  }
}
// Pointed arches, with a masonry spandrel up to the next course.
static void arch(V a, V b, float rise, float r, int fill, float top) {
  for (int i = 0; i < 28; i++) {
    float t = i / 28.f, t2 = (i + 1) / 28.f;
    V p = add(a, scale(sub(b, a), t)), q = add(a, scale(sub(b, a), t2));
    p.y += rise * powf(maxf(0.f, sinf(PI * t)), .75);
    q.y += rise * powf(maxf(0.f, sinf(PI * t2)), .75);
    tube(p, q, r, 6);
    if (fill) {
      V p2 = p, q2 = q;
      p2.y = top;
      q2.y = top;
      quad(p, q, q2, p2, 0, 0, 1, 1);
    }
  }
}
static void roseTracery(V center, int axis, float radius);
static void rose(V center, int axis, float radius) {
  col(.8, .85, 1, 3);
  V u = axis == 0 ? (V){1, 0, 0} : (V){0, 0, 1}, v = {0, 1, 0};
  quad(add(center, add(scale(u, -radius), scale(v, -radius))),
       add(center, add(scale(u, radius), scale(v, -radius))),
       add(center, add(scale(u, radius), scale(v, radius))),
       add(center, add(scale(u, -radius), scale(v, radius))), -1, -1, 1, 1);
  col(.44, .39, .32, 0);
  for (int j = 0; j < 3; j++) {
    float r = radius * (1 - j * .06f);
    for (int i = 0; i < 80; i++) {
      float t = i * 2 * PI / 80, t2 = (i + 1) * 2 * PI / 80;
      tube(add(center, add(scale(u, cosf(t) * r), scale(v, sinf(t) * r))),
           add(center, add(scale(u, cosf(t2) * r), scale(v, sinf(t2) * r))),
           .10, 6);
    }
  }
  roseTracery(center, axis, radius);
}
static void lancet(float x, float y, float z, float w, float h, int axis) {
  V u = axis ? (V){0, 0, 1} : (V){1, 0, 0};
  V c = {x, y, z};
  col(.7, .8, 1, 7);
  quad(add(c, scale(u, -w / 2)), add(c, scale(u, w / 2)),
       add(add(c, scale(u, w / 2)), (V){0, h, 0}),
       add(add(c, scale(u, -w / 2)), (V){0, h, 0}), -1, 0, 1, 1);
  col(.65, .57, .45, 0);
  tube(add(c, scale(u, -w / 2)),
       add(add(c, scale(u, -w / 2)), (V){0, h * .78f, 0}), .12, 6);
  tube(add(c, scale(u, w / 2)),
       add(add(c, scale(u, w / 2)), (V){0, h * .78f, 0}), .12, 6);
  arch(add(add(c, scale(u, -w / 2)), (V){0, h * .78f, 0}),
       add(add(c, scale(u, w / 2)), (V){0, h * .78f, 0}), h * .22, .13, 0, 0);
  tube(c, add(c, (V){0, h * .86f, 0}), .065, 6);
}
static void candle(float x, float y, float z, float h) {
  col(.52, .30, .08, 2);
  box(x, y, z, .24, .12, .24);
  tube((V){x, y, z}, (V){x, y + h * .6f, z}, .055, 8);
  col(.9, .79, .52, 0);
  tube((V){x, y + h * .6f, z}, (V){x, y + h, z}, .075, 8);
  col(1, .55, .12, 4);
  tube((V){x, y + h, z}, (V){x, y + h + .19f, z}, .035, 6);
}
#include "ornament.h"
static void scene(void) {
  verts = NULL;
  capacity = 0;
  casts = 0;
  col(.32, .29, .25, 1);
  box(0, -.35, 49, 37, .35, 100);
  casts = 1;
  // Regular structural bays, double aisles and three elevations.
  for (int side = -1; side <= 1; side += 2) {
    col(.36, .33, .29, 0);
    casts = 0;
    box(side * 18.3, 0, 26, .6, 28, 53);
    box(side * 18.3, 0, 83, .6, 28, 32);
    box(side * 6.7, 16.0, 26, .42, 17, 53);
    box(side * 6.7, 16.0, 83, .42, 17, 32);
    casts = 1;
    for (int i = 0; i <= 12; i++) {
      float z = 2 + i * 7.2f;
      pillar(side * 6.5, z, 11, .65);
      pillar(side * 12.4, z, 9.4, .43);
      tube((V){side * 6.3, 11, z}, (V){side * 6.3, 27, z}, .18, 8);
      if (i < 12 && i != 7 && i != 8) {
        col(.58, .52, .43, 0);
        arch((V){side * 6.5, 11, z}, (V){side * 6.5, 11, z + 7.2f}, 5, .25, 1,
             17);
        arch((V){side * 12.4f, 9.4, z}, (V){side * 12.4f, 9.4, z + 7.2f}, 3.5,
             .22, 1, 14);
        for (int j = 0; j < 2; j++) {
          float zz = z + .3f + j * 3.5f;
          arch((V){side * 6.35f, 17, zz}, (V){side * 6.35f, 17, zz + 3.1f}, 2.3,
               .12, 0, 0);
          pillar(side * 6.25, zz, 19, .12);
        }
        lancet(side * 6.10f, 22, z + 3.6f, 4.0, 8, 1);
        lancet(side * 17.65f, 10, z + 3.6f, 3.4, 10, 1);
        casts = 0;
        // Aisle barrel vault and horizontal cornices.
        col(.40, .36, .31, 0);
        for (int k = 0; k < 10; k++) {
          float a = k * PI / 10, b = (k + 1) * PI / 10;
          quad((V){side * (12.4f + 5.5f * cosf(a)), 9 + 4 * sinf(a), z},
               (V){side * (12.4f + 5.5f * cosf(b)), 9 + 4 * sinf(b), z},
               (V){side * (12.4f + 5.5f * cosf(b)), 9 + 4 * sinf(b), z + 7.2f},
               (V){side * (12.4f + 5.5f * cosf(a)), 9 + 4 * sinf(a), z + 7.2f},
               0, 0, 1, 1);
        }
        casts = 1;
      }
    }
    col(.57, .49, .39, 0);
    box(side * 6.36, 16, 46, .65, .22, 91);
    box(side * 6.36, 21, 46, .65, .22, 91);
  }
  // Ribbed central vault, with transverse and diagonal ribs.
  for (int bay = 0; bay < 13; bay++) {
    float z = 2 + bay * 7.2f;
    casts = 0;
    col(.33, .30, .265, 0);
    for (int i = 0; i < 24; i++) {
      float t = i / 24.f, t2 = (i + 1) / 24.f;
      float x = -6.5f + 13 * t, x2 = -6.5f + 13 * t2;
      float y = 26 + 7 * powf(maxf(0.f, sinf(t * PI)), .7f),
            y2 = 26 + 7 * powf(maxf(0.f, sinf(t2 * PI)), .7f);
      quad((V){x, y, z}, (V){x2, y2, z}, (V){x2, y2, z + 7.2f},
           (V){x, y, z + 7.2f}, 0, 0, 1, 1);
    }
    casts = 1;
    col(.57, .50, .40, 0);
    arch((V){-6.5, 26, z}, (V){6.5, 26, z}, 7, .15, 0, 0);
    arch((V){-6.5, 26, z}, (V){6.5, 26, z + 7.2f}, 7, .12, 0, 0);
    arch((V){6.5, 26, z}, (V){-6.5, 26, z + 7.2f}, 7, .12, 0, 0);
    col(.65, .45, .13, 2);
    box(0, 32.65, z + 3.6, .65, .3, .65);
  }
  // West end with monumental rose and organ gallery.
  col(.39, .35, .29, 0);
  casts = 0;
  box(0, 0, -.2, 37, 34, .6);
  casts = 1;
  rose((V){0, 23, .55}, 0, 4.85f);
  col(.25, .16, .08, 0);
  box(0, 10, 1, 12, 1, 3);
  for (int i = -18; i <= 18; i++) {
    col(.52, .43, .28, 2);
    float h = 3 + 3 * fabsf(sinf(i * .18f));
    tube((V){i * .27f, 11, 1.5}, (V){i * .27f, 11 + h, 1.5}, .10, 8);
  }
  // Transept walls, roses inspired by the 13.1m north and south windows.
  for (int s = -1; s <= 1; s += 2) {
    col(.39, .35, .30, 0);
    casts = 0;
    box(s * 23.6, 0, 60, .5, 34, 14);
    box(s * 20.8, 0, 53, 5.5, 34, .5);
    box(s * 20.8, 0, 67, 5.5, 34, .5);
    casts = 1;
    rose((V){s * 23.0f, 22, 60}, 1, 6.55);
  }
  casts = 0;
  // The transept barrel vault closes the arms above their rose windows.
  col(.34, .30, .255, 0);
  for (int k = 0; k < 28; k++) {
    float t = k / 28.f, t2 = (k + 1) / 28.f;
    float z = 53 + 14 * t, z2 = 53 + 14 * t2;
    float y = 26 + 7 * powf(maxf(0.f, sinf(PI * t)), .7f),
          y2 = 26 + 7 * powf(maxf(0.f, sinf(PI * t2)), .7f);
    quad((V){-23.5f, y, z}, (V){23.5f, y, z}, (V){23.5f, y2, z2},
         (V){-23.5f, y2, z2}, 0, 0, 1, 1);
  }
  casts = 1;
  col(.56, .49, .39, 0);
  for (int s = -1; s <= 1; s += 2)
    arch((V){s * 18.f, 26, 53}, (V){s * 18.f, 26, 67}, 7, .18, 0, 0);
  // Polygonal chevet and radiating chapel windows.
  for (int i = 0; i < 12; i++) {
    float a = i * PI / 12, b = (i + 1) * PI / 12;
    V p = {18 * cosf(a), 0, 88 + 10 * sinf(a)},
      q = {18 * cosf(b), 0, 88 + 10 * sinf(b)};
    col(.40, .36, .30, 0);
    casts = 0;
    quad(p, q, add(q, (V){0, 32, 0}), add(p, (V){0, 32, 0}), 0, 0, 1, 1);
    casts = 1;
    pillar(p.x, p.z, 24, .45);
  }
  for (int i = -2; i <= 2; i++)
    lancet(i * 3.0f, 17, 97.6f - abs(i) * .7f, 2.3, 12, 0);
  // Choir stalls, kneelers and nave seating leave a broad processional aisle.
  for (int side = -1; side <= 1; side += 2) {
    for (int row = 0; row < 17; row++) {
      float z = 15 + row * 2.3f;
      col(.19, .105, .048, 0);
      box(side * 3.8f, .52, z, 3.6, .16, .55);
      box(side * 3.8f, .58, z + .22f, 3.6, .85, .13);
      for (int j = -1; j <= 1; j += 2)
        box(side * 3.8f + j * 1.45f, 0, z, .15, .6, .45);
      col(.24, .13, .055, 0);
      box(side * 3.8f, .12, z - .75f, 3.4, .15, .25);
    }
    for (int row = 0; row < 7; row++) {
      col(.18, .085, .035, 0);
      box(side * 4.8f, 0, 72 + row * 2, 1.3, 1.7, 1.4);
      col(.53, .32, .09, 2);
      box(side * 4.8f, 1.7, 72 + row * 2, 1.5, .12, 1.5);
    }
  }
  // Raised sanctuary, carved altar, gilded cross and suspended lamps.
  col(.48, .44, .36, 1);
  box(0, 0, 85, 11, .24, 12);
  box(0, .24, 86, 9, .24, 10);
  box(0, .48, 87, 7, .24, 8);
  col(.56, .45, .28, 0);
  box(0, .72, 84, 4.3, 1.3, 1.55);
  col(.90, .85, .71, 0);
  box(0, 2.02, 84, 4.8, .18, 1.8);
  col(.28, .10, .25, 6);
  box(0, 1.05, 83.20, 1.2, 1.05, .035);
  col(.72, .49, .12, 2);
  box(0, 3.0, 90, .19, 7, .18);
  box(0, 7.3, 90, 3.2, .20, .18);
  col(.35, .22, .11, 2);
  tube((V){0, 5.8, 89.85}, (V){0, 7.6, 89.85}, .14, 10);
  tube((V){-1.1, 7.6, 89.85}, (V){1.1, 7.6, 89.85}, .10, 8);
  for (int i = -3; i <= 3; i++)
    if (i)
      candle(i * .68f, 2.2, 84, 1 + abs(i) * .12f);
  for (int side = -1; side <= 1; side += 2)
    for (int i = 0; i < 9; i++) {
      float z = 12 + i * 8;
      col(.42, .26, .07, 2);
      tube((V){side * 8, 10, z}, (V){side * 8, 6, z}, .025, 5);
      tube((V){side * 8 - .5f, 6, z}, (V){side * 8 + .5f, 6, z}, .05, 6);
      candle(side * 8 - .45f, 6, z, .45);
      candle(side * 8 + .45f, 6, z, .45);
    }
  for (int j = 0; j < 3; j++) {
    float z = 30 + j * 20;
    col(.55, .34, .085, 2);
    for (int i = 0; i < 36; i++) {
      float a = i * 2 * PI / 36, b = (i + 1) * 2 * PI / 36;
      tube((V){1.7f * cosf(a), 9, z + 1.7f * sinf(a)},
           (V){1.7f * cosf(b), 9, z + 1.7f * sinf(b)}, .065, 6);
    }
    for (int i = 0; i < 12; i++) {
      float a = i * PI / 6;
      candle(1.7f * cosf(a), 9, z + 1.7f * sinf(a), .5);
      if (i % 3 == 0) {
        col(.48, .31, .08, 2);
        tube((V){1.7f * cosf(a), 9, z + 1.7f * sinf(a)}, (V){0, 14, z}, .02, 5);
      }
    }
    col(.40, .27, .08, 2);
    tube((V){0, 14, z}, (V){0, 32, z}, .025, 5);
  }
  // Chapel candles and a modest congregation at prayer.
  for (int s = -1; s <= 1; s += 2)
    for (int i = 0; i < 30; i++)
      candle(s * (14.2f + (i % 5) * .35f), 1, 24 + (i / 5) * .3f,
             .35 + (i % 3) * .1f);
  for (int i = 0; i < 24; i++) {
    float x = (i % 2 ? 1 : -1) * (2.5f + (i % 3) * 1.0f),
          z = 24 + (i / 2) * 2.3f;
    col(.075 + (i % 3) * .025f, .06, .055, 0);
    tube((V){x, .55, z}, (V){x, 1.17, z}, .23, 10);
    col(.37, .24, .16, 0);
    tube((V){x, 1.17, z}, (V){x, 1.46, z}, .13, 10);
  }
  // Celebrant at the sanctuary. Vestment color is chosen by the calendar.
  col(.65, .56, .32, 6);
  tube((V){0, .72, 85.7}, (V){0, 2.05, 85.7}, .3, 12);
  col(.48, .31, .19, 0);
  tube((V){0, 2.05, 85.7}, (V){0, 2.4, 85.7}, .14, 10);
  richArchitecture();
  opaqueCount = count;
  dustMotes();
  // Luminous shafts are soft analytical volumes in the fragment shader, depth
  // tested.
  for (int s = -1; s <= 1; s += 2)
    for (int i = 1; i < 12; i++) {
      float z = 2 + i * 7.2f;
      col(.30, .40, .80, 5);
      quad((V){s * 6.2f, 28, z}, (V){s * 6.2f, 23, z + 3.0f},
           (V){-s * 4.0f, .05, z + 14}, (V){-s * 7.0f, .05, z + 10}, 0, 0, 1,
           1);
    }
}
#include "shaders.h"
static GLuint prog, post, shadowProg, blurProg, vbo, ibo, screenbuf, fbo, tex,
    depthbuf;
static GLuint materialTex[5], shadowFbo, shadowTex, glowFbo[2], glowTex[2];
static GLuint msaaFbo, msaaColor, msaaDepth, volumeProg, volumeBlurProg,
    volumeFbo[2], volumeTex[2];
static int samples;
static float lightVP[16];
static int hdr;
static int width = 1280, height = 720;
static SDL_Window *window;
static float eyeX = 0, eyeY = 2, eyeZ = 11, yaw = 0, pitch = .15f, elapsed,
             sun = 1, bloom = .85f, exposure = 1.6f, rays = 1.2f,
             vest[3] = {.32, .09, .38};
static int active = 0, mode = 0, kneel = 0, quality = 1;
static double last;
static float touchX, touchZ;
static lua_State *L;
static int stageIndex;
static float stageTime;
static int queuedAdvance;
static int autoAdvance = 1;
EM_JS(void, ready, (int vertices), {
  window.lumenGeometryVertices = vertices;
  if (window.gpuTexturesReady)
    window.engineReady ?.(vertices);
});
EM_JS(void, reportStage, (int i, const char *name, float duration),
      { window.liturgyStage ?.(i, UTF8ToString(name), duration); });
static void fail(const char *s) {
  fprintf(stderr, "%s\n", s);
  emscripten_force_exit(1);
}
static GLuint shader(GLenum type, const char *source) {
  GLuint s = glCreateShader(type);
  glShaderSource(s, 1, &source, 0);
  glCompileShader(s);
  GLint ok;
  glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
  if (!ok) {
    char log[4096];
    glGetShaderInfoLog(s, sizeof log, 0, log);
    fail(log);
  }
  return s;
}
static GLuint program(const char *v, const char *f) {
  GLuint p = glCreateProgram();
  GLuint a = shader(GL_VERTEX_SHADER, v), b = shader(GL_FRAGMENT_SHADER, f);
  glAttachShader(p, a);
  glAttachShader(p, b);
  glLinkProgram(p);
  GLint ok;
  glGetProgramiv(p, GL_LINK_STATUS, &ok);
  if (!ok) {
    char log[4096];
    glGetProgramInfoLog(p, sizeof log, 0, log);
    fail(log);
  }
  glDeleteShader(a);
  glDeleteShader(b);
  return p;
}
static void mul(float *o, const float *a, const float *b) {
  float t[16];
  for (int c = 0; c < 4; c++)
    for (int r = 0; r < 4; r++) {
      t[c * 4 + r] = 0;
      for (int k = 0; k < 4; k++)
        t[c * 4 + r] += a[k * 4 + r] * b[c * 4 + k];
    }
  memcpy(o, t, sizeof t);
}
#include "renderer.h"
static void vpMatrix(float *out) {
  float aspect = (float)width / height, f = 1 / tanf(PI * .30f / 2),
        near = .35f, far = 150;
  float p[16] = {f / aspect,
                 0,
                 0,
                 0,
                 0,
                 f,
                 0,
                 0,
                 0,
                 0,
                 -(far + near) / (far - near),
                 -1,
                 0,
                 0,
                 -2 * far * near / (far - near),
                 0};
  V forward = {sinf(yaw) * cosf(pitch), sinf(pitch), cosf(yaw) * cosf(pitch)},
    right = norm(cross(forward, (V){0, 1, 0})), up = cross(right, forward),
    eye = {eyeX, eyeY, eyeZ};
  float v[16] = {right.x,          up.x,          -forward.x,        0,
                 right.y,          up.y,          -forward.y,        0,
                 right.z,          up.z,          -forward.z,        0,
                 -dot(right, eye), -dot(up, eye), dot(forward, eye), 1};
  mul(out, p, v);
}
API void cathedral_resize(int w, int h) {
  float ratio = quality == 0 ? .65f : quality == 2 ? 1.5f : 1.f;
  ratio = minf(ratio, minf(2560.f / maxf(w, 1), 1600.f / maxf(h, 1)));
  width = (int)maxf(w * ratio, 1);
  height = (int)maxf(h * ratio, 1);
  SDL_SetWindowSize(window, width, height);
  emscripten_set_canvas_element_size("#cathedral", width, height);
  allocateColor(tex, width, height);
  glBindRenderbuffer(GL_RENDERBUFFER, depthbuf);
  glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, width, height);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                         tex, 0);
  glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
                            GL_RENDERBUFFER, depthbuf);
  if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
    fail("HDR scene framebuffer incomplete");
  for (int i = 0; i < 2; i++) {
    allocateColor(glowTex[i], maxf(1, width / 2), maxf(1, height / 2));
    glBindFramebuffer(GL_FRAMEBUFFER, glowFbo[i]);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                           glowTex[i], 0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
      fail("Bloom framebuffer incomplete");
  }
  for (int i = 0; i < 2; i++) {
    allocateColor(volumeTex[i], maxf(1, width / 2), maxf(1, height / 2));
    glBindFramebuffer(GL_FRAMEBUFFER, volumeFbo[i]);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                           volumeTex[i], 0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
      fail("Volume framebuffer incomplete");
  }
  resizeMSAA();
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
}
static void stage(void) {
  lua_getglobal(L, mode == 3   ? "vespers"
                   : mode == 4 ? "compline"
                   : mode == 5 ? "tenebrae"
                               : "stages");
  lua_rawgeti(L, -1, stageIndex + 1);
  if (lua_isnil(L, -1)) {
    lua_pop(L, 2);
    stageIndex = 0;
    mode = 0;
    active = 1;
    reportStage(-1, "Ite, missa est", 0);
    return;
  }
  lua_getfield(L, -1, "name");
  const char *name = lua_tostring(L, -1);
  lua_getfield(L, -2, "seconds");
  stageTime = lua_tonumber(L, -1);
  reportStage(stageIndex, name, stageTime);
  lua_pop(L, 4);
}
API void cathedral_start(int m) {
  active = 1;
  mode = m;
  touchX = touchZ = 0;
  stageIndex = 0;
  stageTime = 0;
  queuedAdvance = 0;
  if (mode == 1 || mode >= 3) {
    eyeX = 0;
    eyeY = 1.65f;
    eyeZ = 54;
    yaw = 0;
    pitch = .08f;
    stage();
  }
}
API void cathedral_pause(int paused) {
  active = !paused;
  touchX = touchZ = 0;
}
API void cathedral_look(float x, float y) {
  yaw -= x * .0022f;
  pitch = clampf(pitch - y * .0022f, -1.35f, 1.35f);
}
API void cathedral_move(float x, float z) {
  touchX = clampf(x, -1, 1);
  touchZ = clampf(z, -1, 1);
}
API void cathedral_setting(int id, float v) {
  if (id == 0)
    sun = v;
  if (id == 1)
    bloom = v;
  if (id == 2)
    quality = (int)v;
  if (id == 3)
    kneel = (int)v;
  if (id == 4)
    autoAdvance = (int)v;
  if (id == 5)
    exposure = clampf(v, .5f, 3);
  if (id == 6)
    rays = clampf(v, 0, 3);
}
API void cathedral_vest(float r, float g, float b) {
  vest[0] = r;
  vest[1] = g;
  vest[2] = b;
}
API void cathedral_next(void) {
  if ((mode == 1 || mode >= 3) && active)
    queuedAdvance = 1;
}
API float cathedral_stat(int id) {
  switch (id) {
  case 0:
    return eyeX;
  case 1:
    return eyeZ;
  case 2:
    return active;
  case 3:
    return count;
  case 4:
    return stageIndex;
  case 5:
    return eyeY;
  case 6:
    return hdr;
  case 7:
    return samples;
  case 8:
    return count / 6 * 4;
  default:
    return 0;
  }
}
API void cathedral_view(int spot) {
  static float views[][5] = {{0, 2, 11, 0, .15f},
                             {0, 2.0f, 67, 0, .28f},
                             {8, 1.72f, 62.4f, 1.73f, .93f},
                             {0, 3, 8, PI, .55f},
                             {10, 1.65f, 27, -PI / 2, .12f}};
  spot = (int)clampf(spot, 0, 4);
  eyeX = views[spot][0];
  eyeY = views[spot][1];
  eyeZ = views[spot][2];
  yaw = views[spot][3];
  pitch = views[spot][4];
}
static int collision(float x, float z) {
  // Newly carved furnishings have the same physical presence as the old piers.
  if (fabsf(x) > 3.45f && fabsf(x) < 5.95f && z > 70.8f && z < 85.25f)
    return 1;
  for (int side = -1; side <= 1; side += 2) {
    for (int j = 0; j < 2; j++)
      if (fabsf(x - side * 3.6f) < 1.0f && fabsf(z - (85 + j * 7)) < 1.0f)
        return 1;
    if (fabsf(x - side * 5.2f) < 1.15f && fabsf(z - 90) < 1.15f)
      return 1;
    for (int j = 0; j < 5; j++)
      if (fabsf(x - side * 16.6f) < 1.15f && fabsf(z - (15 + j * 15)) < 2.2f)
        return 1;
  }
  if (fabsf(x) > 17.4 || z < 1.8 || z > 95)
    return 1;
  for (int i = 0; i < 13; i++) {
    float dz = z - (2 + i * 7.2f);
    if (dz * dz < 1.4f &&
        (fabsf(fabsf(x) - 6.5f) < 1.0f || fabsf(fabsf(x) - 12.4f) < .75f))
      return 1;
  }
  if (z > 14.2 && z < 53.5 && fabsf(x) > 1.65f && fabsf(x) < 5.95f) {
    float r = fmodf(z - 15 + 1.15f, 2.3f) - 1.15f;
    if (fabsf(r) < .48f)
      return 1;
  }
  if (z > 82.9f && z < 85.2f && fabsf(x) < 2.6)
    return 1;
  return 0;
}
static void frame(void) {
  double now = emscripten_get_now();
  float wallDt = minf((now - last) / 1000, 2.0f);
  float dt = minf(wallDt, .05f);
  last = now;
  elapsed += wallDt;
  SDL_Event e;
  while (SDL_PollEvent(&e)) {
    if (e.type == SDL_QUIT)
      emscripten_cancel_main_loop();
  }
  const Uint8 *keys = SDL_GetKeyboardState(0);
  if (active) {
    if (mode == 2) {
      float t = elapsed * .035f;
      eyeX = 2.2f * sinf(t);
      eyeZ = 16 + 40 * (.5f + .5f * sinf(t * .36f));
      eyeY = 4.1f + 1.8f * sinf(t * .7f);
      yaw = .25f * sinf(t * .6f);
      pitch = .28f + .2f * sinf(t * .4f);
    } else {
      if (keys[SDL_SCANCODE_LEFT])
        yaw += dt;
      if (keys[SDL_SCANCODE_RIGHT])
        yaw -= dt;
      if (keys[SDL_SCANCODE_UP])
        pitch = minf(1.35, pitch + dt);
      if (keys[SDL_SCANCODE_DOWN])
        pitch = maxf(-1.35, pitch - dt);
      float x = touchX + keys[SDL_SCANCODE_D] - keys[SDL_SCANCODE_A],
            z = touchZ + keys[SDL_SCANCODE_W] - keys[SDL_SCANCODE_S],
            speed = (keys[SDL_SCANCODE_LSHIFT] ? 5 : 2.6f) * dt;
      float len = sqrtf(x * x + z * z);
      if (len > 1) {
        x /= len;
        z /= len;
      }
      float dx = (sinf(yaw) * z - cosf(yaw) * x) * speed,
            dz = (cosf(yaw) * z + sinf(yaw) * x) * speed;
      if (!collision(eyeX + dx, eyeZ))
        eyeX += dx;
      if (!collision(eyeX, eyeZ + dz))
        eyeZ += dz;
      float floor = eyeZ > 80 ? .72f : 0;
      float target = (kneel ? 1.02f : 1.72f) + floor;
      eyeY += (target - eyeY) * (1.0f - expf(-wallDt * 3.0f));
    }
    if (mode == 1 || mode >= 3) {
      if (autoAdvance)
        stageTime -= wallDt;
      if (stageTime <= 0 || queuedAdvance) {
        queuedAdvance = 0;
        stageIndex++;
        stage();
      }
    }
  }
  float vp[16];
  vpMatrix(vp);
  glBindFramebuffer(GL_FRAMEBUFFER, samples ? msaaFbo : fbo);
  glViewport(0, 0, width, height);
  glClearColor(.008, .012, .02, 1);
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
  glEnable(GL_DEPTH_TEST);
  glDisable(GL_BLEND);
  glUseProgram(prog);
  glUniformMatrix4fv(glGetUniformLocation(prog, "uVP"), 1, GL_FALSE, vp);
  glUniformMatrix4fv(glGetUniformLocation(prog, "uLightVP"), 1, GL_FALSE,
                     lightVP);
  glUniform3f(glGetUniformLocation(prog, "uEye"), eyeX, eyeY, eyeZ);
  glUniform3fv(glGetUniformLocation(prog, "uVest"), 1, vest);
  glUniform1f(glGetUniformLocation(prog, "uTime"), elapsed);
  glUniform1f(glGetUniformLocation(prog, "uSun"), sun);
  const char *samplers[] = {"uStone", "uNormal", "uMarble", "uWood",
                            "uPainting"};
  for (int i = 0; i < 5; i++) {
    bindTextureUnit(i, materialTex[i]);
    glUniform1i(glGetUniformLocation(prog, samplers[i]), i);
  }
  bindTextureUnit(5, shadowTex);
  glUniform1i(glGetUniformLocation(prog, "uShadow"), 5);
  bindMesh();
  glDrawElements(GL_TRIANGLES, opaqueCount, GL_UNSIGNED_INT, 0);
  glEnable(GL_BLEND);
  glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE, GL_ZERO, GL_ONE);
  glDepthMask(GL_FALSE);
  glDrawElements(GL_TRIANGLES, count - opaqueCount, GL_UNSIGNED_INT,
                 (void *)((size_t)opaqueCount * sizeof(GLuint)));
  glDepthMask(GL_TRUE);
  glDisable(GL_BLEND);
  glDisable(GL_DEPTH_TEST);
  if (samples) {
    glBindFramebuffer(GL_READ_FRAMEBUFFER, msaaFbo);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, fbo);
    glBlitFramebuffer(0, 0, width, height, 0, 0, width, height,
                      GL_COLOR_BUFFER_BIT, GL_NEAREST);
  }
  volumePass();
  bloomPass();
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  glViewport(0, 0, width, height);
  glUseProgram(post);
  bindScreen();
  bindTextureUnit(0, tex);
  bindTextureUnit(1, glowTex[1]);
  bindTextureUnit(2, shadowTex);
  bindTextureUnit(3, volumeTex[0]);
  glUniform1i(glGetUniformLocation(post, "uVolume"), 3);
  glUniform1i(glGetUniformLocation(post, "uTex"), 0);
  glUniform1i(glGetUniformLocation(post, "uGlow"), 1);
  glUniform1i(glGetUniformLocation(post, "uShadow"), 2);
  glUniformMatrix4fv(glGetUniformLocation(post, "uLightVP"), 1, GL_FALSE,
                     lightVP);
  glUniformMatrix4fv(glGetUniformLocation(post, "uVP"), 1, GL_FALSE, vp);
  glUniform2f(glGetUniformLocation(post, "uSize"), width, height);
  glUniform1f(glGetUniformLocation(post, "uTime"), elapsed);
  glUniform1f(glGetUniformLocation(post, "uBloom"), bloom);
  glUniform1f(glGetUniformLocation(post, "uSun"), sun);
  glUniform1f(glGetUniformLocation(post, "uQuality"), hdr ? quality : 0);
  glUniform1f(glGetUniformLocation(post, "uExposure"), exposure);
  glUniform1f(glGetUniformLocation(post, "uRays"), rays);
  glUniform3f(glGetUniformLocation(post, "uEye"), eyeX, eyeY, eyeZ);
  V forward = {sinf(yaw) * cosf(pitch), sinf(pitch), cosf(yaw) * cosf(pitch)},
    right = norm(cross(forward, (V){0, 1, 0})), up = cross(right, forward);
  glUniform3f(glGetUniformLocation(post, "uForward"), forward.x, forward.y,
              forward.z);
  glUniform3f(glGetUniformLocation(post, "uRight"), right.x, right.y, right.z);
  glUniform3f(glGetUniformLocation(post, "uUp"), up.x, up.y, up.z);
  glDrawArrays(GL_TRIANGLES, 0, 6);
  glActiveTexture(GL_TEXTURE0);
  SDL_GL_SwapWindow(window);
}

int main(void) {
  if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) != 0)
    fail(SDL_GetError());
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
  window = SDL_CreateWindow("Lumen — Notre-Dame", 0, 0, width, height,
                            SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
  if (!window || !SDL_GL_CreateContext(window))
    fail(SDL_GetError());
  hdr = enableHDR();
  prog = program(vs, fs);
  shadowProg = program(shadowVS, shadowFS);
  blurProg = program(postVS, blurFS);
  volumeProg = program(postVS, volumeFS);
  volumeBlurProg = program(postVS, volumeBlurFS);
  post = program(postVS, postFS);
  scene();
  glGenBuffers(1, &vbo);
  glBindBuffer(GL_ARRAY_BUFFER, vbo);
  uploadMesh();
  free(verts);
  verts = 0;
  float points[] = {-1, -1, 1, -1, 1, 1, -1, -1, 1, 1, -1, 1};
  glGenBuffers(1, &screenbuf);
  glBindBuffer(GL_ARRAY_BUFFER, screenbuf);
  glBufferData(GL_ARRAY_BUFFER, sizeof points, points, GL_STATIC_DRAW);
  bakeShadows();
  initMaterials();
  glGenFramebuffers(2, volumeFbo);
  glGenTextures(2, volumeTex);
  glGenFramebuffers(2, glowFbo);
  glGenTextures(2, glowTex);
  glGenFramebuffers(1, &msaaFbo);
  glGenRenderbuffers(1, &msaaColor);
  glGenRenderbuffers(1, &msaaDepth);
  glGenFramebuffers(1, &fbo);
  glGenTextures(1, &tex);
  glBindTexture(GL_TEXTURE_2D, tex);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glGenRenderbuffers(1, &depthbuf);
  cathedral_resize(width, height);
  L = luaL_newstate();
  luaL_openlibs(L);
  if (luaL_dofile(L, "gameplay/liturgy.lua"))
    fail(lua_tostring(L, -1));
  last = emscripten_get_now();
  ready(count);
  emscripten_set_main_loop(frame, 0, 1);
  return 0;
}
