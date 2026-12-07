/* WebGL2: linear HDR, a static directional shadow map, separable bloom. */
EM_JS(int, enableHDR, (),
      { return !!GLctx.getExtension('EXT_color_buffer_float'); });
EM_JS(void, loadMaterial, (unsigned id, const char *name), {
  const gl = GLctx, texture = GL.textures[id], path = UTF8ToString(name);
  const img = new Image();
  window.materialStatus = window.materialStatus || {};
  window.materialStatus[path] = 'loading';
  const finish = (ok) => {
    window.materialStatus[path] = ok ? 'ready' : 'failed';
    window.lumenTextureReadyCount = (window.lumenTextureReadyCount || 0) + 1;
    if (window.lumenTextureReadyCount == 6) {
      window.gpuTexturesReady = true;
      if (window.lumenGeometryVertices)
        window.engineReady ?.(window.lumenGeometryVertices);
    }
  };
  img.onload = () => {
    const active = gl.getParameter(gl.ACTIVE_TEXTURE);
    gl.activeTexture(gl.TEXTURE0);
    const prior = gl.getParameter(gl.TEXTURE_BINDING_2D);
    gl.bindTexture(gl.TEXTURE_2D, texture);
    gl.pixelStorei(gl.UNPACK_FLIP_Y_WEBGL, false);
    gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, gl.RGBA, gl.UNSIGNED_BYTE, img);
    gl.generateMipmap(gl.TEXTURE_2D);
    gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER,
                     gl.LINEAR_MIPMAP_LINEAR);
    const ext = gl.getExtension('EXT_texture_filter_anisotropic');
    if (ext)
      gl.texParameterf(
          gl.TEXTURE_2D, ext.TEXTURE_MAX_ANISOTROPY_EXT,
          Math.min(8, gl.getParameter(ext.MAX_TEXTURE_MAX_ANISOTROPY_EXT)));
    gl.bindTexture(gl.TEXTURE_2D, prior);
    gl.activeTexture(active);
    finish(true);
  };
  img.onerror = () => {
    console.error('Material failed to load: ' + path);
    finish(false);
  };
  img.src = path;
});
EM_JS(int, supportedSamples, (int format,int requested), {const options=GLctx.getInternalformatParameter(GLctx.RENDERBUFFER,format,GLctx.SAMPLES);for(let n=requested;n>=2;n--)if(options.includes(n))return n;return 0;});
static void resizeMSAA(void){
 samples=quality==0?0:supportedSamples(hdr?GL_RGBA16F:GL_RGBA8,quality==2?4:2);
 glBindRenderbuffer(GL_RENDERBUFFER,msaaColor);glRenderbufferStorageMultisample(GL_RENDERBUFFER,samples,hdr?GL_RGBA16F:GL_RGBA8,samples?width:1,samples?height:1);glBindRenderbuffer(GL_RENDERBUFFER,msaaDepth);glRenderbufferStorageMultisample(GL_RENDERBUFFER,samples,GL_DEPTH_COMPONENT24,samples?width:1,samples?height:1);
 if(samples){glBindFramebuffer(GL_FRAMEBUFFER,msaaFbo);glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_RENDERBUFFER,msaaColor);glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,msaaDepth);if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)fail("Multisample framebuffer incomplete");}
}
static void bindMesh(void) {
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,ibo);
  glBindBuffer(GL_ARRAY_BUFFER, vbo);
  int sizes[] = {3, 3, 3, 2, 1, 1}, offsets[] = {0, 3, 6, 9, 11, 12};
  for (int i = 0; i < 6; i++) {
    glEnableVertexAttribArray(i);
    glVertexAttribPointer(i, sizes[i], GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          (void *)(size_t)(offsets[i] * 4));
  }
}
static void bindScreen(void) {
  for (int i = 1; i < 6; i++)
    glDisableVertexAttribArray(i);
  glBindBuffer(GL_ARRAY_BUFFER, screenbuf);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, 0);
}
static void bindTextureUnit(int unit, GLuint id) {
  glActiveTexture(GL_TEXTURE0 + unit);
  glBindTexture(GL_TEXTURE_2D, id);
}
static void allocateColor(GLuint texture, int w, int h) {
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, texture);
  glTexImage2D(GL_TEXTURE_2D, 0, hdr ? GL_RGBA16F : GL_RGBA8, w, h, 0, GL_RGBA,
               hdr ? GL_HALF_FLOAT : GL_UNSIGNED_BYTE, 0);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}
static void initMaterials(void) {
  const char *paths[]={"textures/marble-dark.jpg","textures/baroque-relief.png","textures/marble.jpg","textures/wood.jpg","textures/saraceni.jpg","textures/chapel-fresco.jpg"};
  unsigned char fallback[][4]={{185,176,155,255},{128,128,255,255},{190,185,174,255},{100,63,35,255},{90,65,35,255},{180,155,120,255}};
  glGenTextures(6, materialTex);
  for (int i = 0; i < 6; i++) {
    glBindTexture(GL_TEXTURE_2D, materialTex[i]);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE,
                 fallback[i]);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S,
                    i >= 4 ? GL_CLAMP_TO_EDGE : GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T,
                    i >= 4 ? GL_CLAMP_TO_EDGE : GL_REPEAT);
    loadMaterial(materialTex[i], paths[i]);
  }
}
static void bakeShadows(void) {
  V target = {0, 3.5f, 9},
    light = add(target, scale(norm((V){.50f, .84f, -.21f}), 30)),
    f = norm(sub(target, light)), r = norm(cross(f, (V){0, 1, 0})),
    u = cross(r, f);
  float view[16] = {r.x,
                    u.x,
                    -f.x,
                    0,
                    r.y,
                    u.y,
                    -f.y,
                    0,
                    r.z,
                    u.z,
                    -f.z,
                    0,
                    -dot(r, light),
                    -dot(u, light),
                    dot(f, light),
                    1};
  float near = .1f, far = 65,
        ortho[16] = {1 / 13.f,
                     0,
                     0,
                     0,
                     0,
                     1 / 12.f,
                     0,
                     0,
                     0,
                     0,
                     -2 / (far - near),
                     0,
                     0,
                     0,
                     -(far + near) / (far - near),
                     1};
  mul(lightVP, ortho, view);
  glGenFramebuffers(1, &shadowFbo);
  glGenTextures(1, &shadowTex);
  glBindTexture(GL_TEXTURE_2D, shadowTex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, 1024, 1024, 0,
               GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, 0);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glBindFramebuffer(GL_FRAMEBUFFER, shadowFbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D,
                         shadowTex, 0);
  GLenum draw = GL_NONE;
  glDrawBuffers(1, &draw);
  glReadBuffer(GL_NONE);
  if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
    fail("Shadow framebuffer incomplete");
  glViewport(0, 0, 1024, 1024);
  glEnable(GL_DEPTH_TEST);
  glDepthMask(GL_TRUE);
  glClear(GL_DEPTH_BUFFER_BIT);
  glUseProgram(shadowProg);
  glUniformMatrix4fv(glGetUniformLocation(shadowProg, "uVP"), 1, GL_FALSE,
                     lightVP);
  bindMesh();
  glDrawElements(GL_TRIANGLES,opaqueCount,GL_UNSIGNED_INT,0);
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
}
static void bloomPass(void) {
  glUseProgram(blurProg);
  bindScreen();
  glViewport(0, 0, maxf(1, width / 2), maxf(1, height / 2));
  glUniform1i(glGetUniformLocation(blurProg, "uTex"), 0);
  for (int i = 0; i < 2; i++) {
    glBindFramebuffer(GL_FRAMEBUFFER, glowFbo[i % 2]);
    bindTextureUnit(0, i == 0 ? tex : glowTex[(i + 1) % 2]);
    glUniform1i(glGetUniformLocation(blurProg, "uExtract"), i == 0 ? 1 : 0);
    glUniform2f(glGetUniformLocation(blurProg, "uDirection"),
                i % 2 == 0 ? 2.4f / width : 0, i % 2 ? 2.4f / height : 0);
    glDrawArrays(GL_TRIANGLES, 0, 6);
  }
}

// Each procedural quad originally emits six vertices. Compact it to four and
// preserve winding with indices: less GPU memory without losing detail.
static void uploadMesh(void){
 if(count%6)fail("Incomplete procedural quad");
 GLuint *indices=malloc((size_t)count*sizeof(GLuint));if(!indices)fail("Cannot allocate mesh indices");
 int compact=0;
 for(int i=0;i<count;i+=6){Vertex a=verts[i],b=verts[i+1],c=verts[i+2],d=verts[i+5];verts[compact]=a;verts[compact+1]=b;verts[compact+2]=c;verts[compact+3]=d;GLuint pattern[]={0,1,2,0,2,3};for(int j=0;j<6;j++)indices[i+j]=compact+pattern[j];compact+=4;}
 glBindBuffer(GL_ARRAY_BUFFER,vbo);glBufferData(GL_ARRAY_BUFFER,(size_t)compact*sizeof(Vertex),verts,GL_STATIC_DRAW);glGenBuffers(1,&ibo);glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,ibo);glBufferData(GL_ELEMENT_ARRAY_BUFFER,(size_t)count*sizeof(GLuint),indices,GL_STATIC_DRAW);free(indices);
}

static void volumePass(void){
 glViewport(0,0,maxf(1,width/4),maxf(1,height/4));glBindFramebuffer(GL_FRAMEBUFFER,volumeFbo[0]);glUseProgram(volumeProg);bindScreen();bindTextureUnit(0,tex);bindTextureUnit(1,shadowTex);glUniform1i(glGetUniformLocation(volumeProg,"uTex"),0);glUniform1i(glGetUniformLocation(volumeProg,"uShadow"),1);glUniformMatrix4fv(glGetUniformLocation(volumeProg,"uLightVP"),1,GL_FALSE,lightVP);glUniform2f(glGetUniformLocation(volumeProg,"uSize"),width,height);glUniform1f(glGetUniformLocation(volumeProg,"uQuality"),quality);glUniform3f(glGetUniformLocation(volumeProg,"uEye"),eyeX,eyeY,eyeZ);
 V forward={sinf(yaw)*cosf(pitch),sinf(pitch),cosf(yaw)*cosf(pitch)},right=norm(cross(forward,(V){0,1,0})),up=cross(right,forward);glUniform3f(glGetUniformLocation(volumeProg,"uForward"),forward.x,forward.y,forward.z);glUniform3f(glGetUniformLocation(volumeProg,"uRight"),right.x,right.y,right.z);glUniform3f(glGetUniformLocation(volumeProg,"uUp"),up.x,up.y,up.z);glDrawArrays(GL_TRIANGLES,0,6);
 glUseProgram(volumeBlurProg);glUniform1i(glGetUniformLocation(volumeBlurProg,"uTex"),0);glUniform1i(glGetUniformLocation(volumeBlurProg,"uDepth"),1);bindTextureUnit(1,tex);
 for(int i=0;i<2;i++){glBindFramebuffer(GL_FRAMEBUFFER,volumeFbo[(i+1)%2]);bindTextureUnit(0,volumeTex[i%2]);glUniform2f(glGetUniformLocation(volumeBlurProg,"uDirection"),i==0?4.f/width:0,i==1?4.f/height:0);glDrawArrays(GL_TRIANGLES,0,6);}
}

// A tiny room probe supplies real view-dependent architectural reflections.
// Six 64px faces are captured once after material downloads, not every frame.
API void cathedral_environment(void){
 GLuint fallback,framebuffer,depth;
 glGenTextures(1,&environmentTex);glGenTextures(1,&fallback);
 glActiveTexture(GL_TEXTURE7);glBindTexture(GL_TEXTURE_CUBE_MAP,fallback);
 unsigned char black[]={0,0,0,255};
 for(int i=0;i<6;i++)glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X+i,0,GL_RGBA,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,black);
 glTexParameteri(GL_TEXTURE_CUBE_MAP,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_CUBE_MAP,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
 glBindTexture(GL_TEXTURE_CUBE_MAP,environmentTex);
 for(int i=0;i<6;i++)glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X+i,0,hdr?GL_RGBA16F:GL_RGBA8,64,64,0,GL_RGBA,hdr?GL_HALF_FLOAT:GL_UNSIGNED_BYTE,NULL);
 glTexParameteri(GL_TEXTURE_CUBE_MAP,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_CUBE_MAP,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
 glTexParameteri(GL_TEXTURE_CUBE_MAP,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_CUBE_MAP,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_CUBE_MAP,GL_TEXTURE_WRAP_R,GL_CLAMP_TO_EDGE);
 glBindTexture(GL_TEXTURE_CUBE_MAP,fallback);
 glGenFramebuffers(1,&framebuffer);glBindFramebuffer(GL_FRAMEBUFFER,framebuffer);
 glGenRenderbuffers(1,&depth);glBindRenderbuffer(GL_RENDERBUFFER,depth);glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,64,64);glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depth);
 V center={0,3.8f,9},directions[]={{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}},ups[]={{0,-1,0},{0,-1,0},{0,0,1},{0,0,-1},{0,-1,0},{0,-1,0}};
 glUseProgram(prog);glUniform1i(glGetUniformLocation(prog,"uCapture"),1);glUniform1i(glGetUniformLocation(prog,"uEnvironment"),7);
 const char *samplers[]={"uDark","uRelief","uMarble","uWood","uPainting","uFresco"};
 for(int i=0;i<6;i++){bindTextureUnit(i,materialTex[i]);glUniform1i(glGetUniformLocation(prog,samplers[i]),i);}
 bindTextureUnit(6,shadowTex);glUniform1i(glGetUniformLocation(prog,"uShadow"),6);
 glUniformMatrix4fv(glGetUniformLocation(prog,"uLightVP"),1,GL_FALSE,lightVP);glUniform3f(glGetUniformLocation(prog,"uEye"),0,3.8f,9);glUniform3fv(glGetUniformLocation(prog,"uVest"),1,vest);glUniform1f(glGetUniformLocation(prog,"uSun"),sun);
 glViewport(0,0,64,64);glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);glDisable(GL_BLEND);bindMesh();
 for(int i=0;i<6;i++){
  glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_CUBE_MAP_POSITIVE_X+i,environmentTex,0);
  if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)fail("Room reflection capture failed");
  V f=directions[i],r=norm(cross(f,ups[i])),u=cross(r,f);
  float view[]={r.x,u.x,-f.x,0,r.y,u.y,-f.y,0,r.z,u.z,-f.z,0,-dot(r,center),-dot(u,center),dot(f,center),1};
  float projection[]={1,0,0,0,0,1,0,0,0,0,-1.001f,-1,0,0,-.10005f,0},vp[16];mul(vp,projection,view);
  glUniformMatrix4fv(glGetUniformLocation(prog,"uVP"),1,GL_FALSE,vp);
  glClearColor(.025,.03,.04,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);glDrawElements(GL_TRIANGLES,opaqueCount,GL_UNSIGNED_INT,0);
 }
 glBindFramebuffer(GL_FRAMEBUFFER,0);glActiveTexture(GL_TEXTURE7);glBindTexture(GL_TEXTURE_CUBE_MAP,environmentTex);glGenerateMipmap(GL_TEXTURE_CUBE_MAP);glTexParameteri(GL_TEXTURE_CUBE_MAP,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
 glUniform1i(glGetUniformLocation(prog,"uCapture"),0);glViewport(0,0,width,height);
 glDeleteTextures(1,&fallback);glDeleteRenderbuffers(1,&depth);glDeleteFramebuffers(1,&framebuffer);
}
