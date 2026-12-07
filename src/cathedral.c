// C11 / SDL2 / WebGL2. Procedural geometry is uploaded once to the client GPU.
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
#define MAXV 750000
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
  a->caster = casts ? 1.f : -1.f;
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

#include "chapel.h"

#include "mesh.h"
static void scene(void) { chapelScene(); }
#include "shaders.h"
static GLuint prog, post, shadowProg, blurProg, vbo, ibo, screenbuf, fbo, tex,
    depthbuf;
static GLuint environmentTex;
static GLuint materialTex[6], shadowFbo, shadowTex, glowFbo[2], glowTex[2];
static GLuint msaaFbo, msaaColor, msaaDepth, volumeProg, volumeBlurProg,
    volumeFbo[2], volumeTex[2];
static int samples, illustrated, compactVertexCount;
static unsigned renderedFrames;
static float lightVP[16];
static int hdr;
static int width = 1280, height = 720;
static SDL_Window *window;
static float eyeX = 0, eyeY = 1.72f, eyeZ = 2.5f, yaw = 0, pitch = .26f,
             elapsed, sun = 1, bloom = .35f, exposure = 1.2f, rays = .65f,
             vest[3] = {.32, .09, .38};
static int active = 0, mode = 0, kneel = 0, quality = 1;
static double last;
static float touchX, touchZ;
static lua_State *L;
static int stageIndex;
static float stageTime;
static int queuedAdvance;
static int autoAdvance = 1, ceremonyHold;
EM_JS(void, ready, (int vertices), {
  window.lumenGeometryVertices = vertices;
  if (window.gpuTexturesReady)
    window.engineReady ?.(vertices);
});
EM_JS(void, reportStage, (int i, const char *name, float duration),
      { window.liturgyStage ?.(i, UTF8ToString(name), duration); });
EM_JS(void, startupFailed, (const char *message), {
  window.engineFailed?.(UTF8ToString(message));
});
static void fail(const char *s) {
  startupFailed(s);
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

#include "ceremony.h"
static void vpMatrix(float *out) {
  float aspect = (float)width / height, f = 1 / tanf(PI * .30f / 2),
        near = .12f, far = 40;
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
  float ratio = quality == 0 ? .70f : 1.f;
  float limitW=quality==2?2560.f:1920.f,limitH=quality==2?1600.f:1200.f;
  ratio=minf(ratio,minf(limitW/maxf(w,1),limitH/maxf(h,1)));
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
    allocateColor(volumeTex[i], maxf(1, width / 4), maxf(1, height / 4));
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
  ceremonyVisible = m == 1;
  touchX = touchZ = 0;
  stageIndex = 0;
  stageTime = 0;
  queuedAdvance = 0;
  if (mode == 1 || mode >= 3) {
    eyeX = 0;
    eyeY = 1.65f;
    eyeZ = 8.0f;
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
  if(id==7)illustrated=v>.5f;
  if(id==8)ceremonyHold=v>.5f;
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
    return compactVertexCount;
  case 9:
    return (compactVertexCount + ceremonyCount) * sizeof(Vertex) + count * sizeof(GLuint);
  case 10:
    return renderedFrames;
  case 11:
    return ceremonyCount;
  case 12:
    return ceremonyRole;
  case 13:
    return ceremonyHold;
  default:
    return 0;
  }
}
API void cathedral_view(int spot) {
  static float views[][5] = {{0, 1.72f, 2.5f, 0, .26f},
                             {0, 1.72f, 10.3f, 0, .37f},
                             {-1.0f, 1.72f, 8.5f, -1.2f, .55f},
                             {0, 1.72f, 11, PI, .32f},
                             {-2.8f, 1.72f, 7.1f, .97f, 1.12f}};
  spot = (int)clampf(spot, 0, 4);
  eyeX = views[spot][0];
  eyeY = views[spot][1];
  eyeZ = views[spot][2];
  yaw = views[spot][3];
  pitch = views[spot][4];
}
static int collision(float x, float z) {
  if (fabsf(x) > 4.12f || z < .55f || z > 17.5f)
    return 1;
  if (fabsf(x) > 3.78f)
    for (int j = 0; j < 3; j++)
      if (fabsf(z - (3.35f + j * 5.1f)) < 1.65f)
        return 1;
  if (fabsf(x) < 2.2f && z > 14.0f && z < 15.8f)
    return 1;
  if (fabsf(x) > 3.10f && z > 15.6f)
    return 1;
  if (z > 16.5f && fabsf(x) < 3.0f)
    return 1;
  if (fabsf(x) > 0.86f && fabsf(x) < 3.79f)
    for (int j = 0; j < 4; j++)
      if (z > 4 + j * 1.9f - .48f && z < 4 + j * 1.9f + .82f)
        return 1;
  return 0;
}
EM_JS(int, documentVisible, (), { return !document.hidden; });
static void frame(void) {
  double now = emscripten_get_now();
  static double lastDraw;
  if (!documentVisible()) {
    last = now;
    return;
  }
  // 30 fps while visiting; 4 fps behind the entrance and paused dialogs.
  if (now - lastDraw < (active ? 1000.0 / 30.0 : 250.0))
    return;
  double interval=active?1000.0/30.0:250.0;
  lastDraw = now-fmod(now-lastDraw,interval);
  renderedFrames++;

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
      eyeX = .55f * sinf(t);
      eyeZ = 3.8f + 6.0f * (.5f + .5f * sinf(t * .36f));
      eyeY = 1.85f + .15f * sinf(t * .7f);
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
            speed = (keys[SDL_SCANCODE_LSHIFT] ? 3 : 1.8f) * dt;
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
      float floor = eyeZ > 13.35f ? .32f : 0;
      float target = (kneel ? 1.02f : 1.72f) + floor;
      eyeY += (target - eyeY) * (1.0f - expf(-wallDt * 3.0f));
    }
    if (mode == 1 || mode >= 3) {
      if (autoAdvance && !ceremonyHold)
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
  const char *samplers[] = {"uDark", "uRelief",   "uMarble",
                            "uWood",  "uPainting", "uFresco"};
  for (int i = 0; i < 6; i++) {
    bindTextureUnit(i, materialTex[i]);
    glUniform1i(glGetUniformLocation(prog, samplers[i]), i);
  }
  glUniform1i(glGetUniformLocation(prog,"uIllustrated"),illustrated);
  glUniform1i(glGetUniformLocation(prog,"uCapture"),0);
  glActiveTexture(GL_TEXTURE7);glBindTexture(GL_TEXTURE_CUBE_MAP,environmentTex);
  glUniform1i(glGetUniformLocation(prog,"uEnvironment"),7);
  bindTextureUnit(6, shadowTex);
  glUniform1i(glGetUniformLocation(prog, "uShadow"), 6);
  bindMesh();
  glDrawElements(GL_TRIANGLES, opaqueCount, GL_UNSIGNED_INT, 0);
  drawCeremony();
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
  glUniform1i(glGetUniformLocation(post,"uIllustrated"),illustrated);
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
  window = SDL_CreateWindow("Lumen — A Baroque Chapel", 0, 0, width, height,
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
  FILE *occlusion=fopen("gameplay/chapel-occlusion.bin","rb");
  if(!occlusion)fail("Baked chapel lighting is missing");
  unsigned char header[4];
  if(fread(header,1,4,occlusion)!=4)fail("Baked chapel lighting is incomplete");
  unsigned total=header[0]|header[1]<<8|header[2]<<16|header[3]<<24;
  if(total!=(unsigned)count)fail("Baked chapel lighting does not match the geometry");
  for(int i=0;i<count;i++){int a=fgetc(occlusion);if(a<0)fail("Baked chapel lighting is truncated");verts[i].caster=copysignf(a/255.f,verts[i].caster);}
  fclose(occlusion);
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
