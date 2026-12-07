/* Small, separate streaming mesh. The chapel and its baked lighting stay static. */
static GLuint ceremonyVbo;
static Vertex *ceremonyVertices;
static int ceremonyCapacity, ceremonyCount, ceremonyRole, ceremonyVisible;
static float ceremonyBuilt = -100;
API void cathedral_ceremony(int role) { ceremonyRole = role; }
static void minister(float x,float y,float z,int priest,int singing,int faceAltar) {
  int first=count;
  col(.045,.035,.025,28);
  for(int side=-1;side<=1;side+=2)box(side*.10f,0,-.015f,.105f,.10f,.24f);
  float breath=.006f*sinf(elapsed*1.7f+x), gesture=0;
  if(priest && stageIndex==12)gesture=.22f;
  else if((priest && ceremonyRole==1)||(!priest && !faceAltar && ceremonyRole==2))gesture=.045f*sinf(elapsed*1.9f);
  // Flared garment: folded silhouette and normals rather than a solid cylinder.
  col(.79,.75,.66,28);
  for(int j=0;j<7;j++)for(int i=0;i<32;i++) {
    V p[4],n[4];
    for(int k=0;k<4;k++) {
      float t=(j+(k>1))/7.f,a=(i+(k==1||k==2))*2*PI/32;
      float r=(.29f-.13f*t)*(1+.085f*cosf(a*12)) + breath;
      p[k]=(V){r*cosf(a),.08f+t*1.23f,r*sinf(a)*.76f};
      n[k]=norm((V){cosf(a),.12f,sinf(a)/.76f});
    }
    smoothQuad(p[0],p[1],p[2],p[3],n[0],n[1],n[2],n[3]);
  }
  col(priest?.55f:.16f,priest?.38f:.035f,priest?.18f:.045f,priest?6:28);
  ellipsoid((V){0,1.12f+breath,0},(V){.265f,.39f,.19f},24,10);
  // Gold orphrey lies on the chasuble facing the congregation.
  if(priest){col(.69,.43,.12,2);box(0,.86f,-.187f,.055f,.52f,.012f);box(0,1.22f,-.189f,.25f,.045f,.014f);}
  col(.49,.30,.19,29);tube((V){0,1.39f,0},(V){0,1.51f,0},.065f,12);
  float nod=(ceremonyRole==1&&priest)?.014f*sinf(elapsed*2):0;
  ellipsoid((V){0,1.64f+breath,-nod},(V){.105f,.145f,.102f},20,12);
  col(.12,.065,.035,28);ellipsoid((V){0,1.71f+breath,.02f},(V){.11f,.09f,.092f},16,8);
  col(.49,.30,.19,29);ellipsoid((V){0,1.63f,-.103f-nod},(V){.022f,.034f,.027f},8,6);
  for(int side=-1;side<=1;side+=2){
    col(.08,.065,.05,28);ellipsoid((V){side*.042f,1.673f,-.095f-nod},(V){.012f,.007f,.006f},8,4);
    V shoulder={side*.22f,1.31f,0},elbow={side*(.24f+gesture),1.02f,-.05f},hand={side*(.075f+gesture*1.7f),1.12f+gesture,-.26f};
    col(.77,.73,.64,28);tube(shoulder,elbow,.075f,12);tube(elbow,hand,.06f,12);
    col(.49,.30,.19,29);ellipsoid(hand,(V){.037f,.065f,.032f},10,6);
  }
  if(faceAltar){
    col(.12,.025,.025,28);box(0,1.085f,-.28f,.27f,.025f,.18f);
    col(.72,.65,.49,28);box(0,1.11f,-.28f,.25f,.012f,.165f);
  }
  int speaking=(priest&&ceremonyRole==1)||(!priest&&!faceAltar&&ceremonyRole==2)||singing;
  col(.17,.045,.035,28);ellipsoid((V){0,1.585f,-.099f-nod},(V){.025f,speaking?.008f+.009f*(.5f+.5f*sinf(elapsed*15+x*3)):.004f,.006f},10,6);
  for(int i=first;i<count;i++){
    if(faceAltar){verts[i].p[0]*=-1;verts[i].p[2]*=-1;verts[i].n[0]*=-1;verts[i].n[2]*=-1;}
    verts[i].p[0]+=x;verts[i].p[1]+=y;verts[i].p[2]+=z;verts[i].caster=-.88f;
  }
}
static void drawCeremony(void) {
  if(!ceremonyVisible)return;
  if(!ceremonyVbo)glGenBuffers(1,&ceremonyVbo);
  if(elapsed-ceremonyBuilt>.10f || ceremonyBuilt<0){
    Vertex *saved=verts;int savedCount=count,savedCapacity=capacity;
    verts=ceremonyVertices;capacity=ceremonyCapacity;count=0;
    minister(.65f,.32f,15.85f,1,0,0);
    minister(-2.7f,.32f,13.8f,0,0,0);
    col(.13,.065,.025,28);box(-2.7f,.32f,13.46f,.50f,.08f,.42f);
    tube((V){-2.7f,.4f,13.46f},(V){-2.7f,1.50f,13.46f},.065f,12);
    box(-2.7f,1.5f,13.46f,.52f,.055f,.35f);
    col(.76,.69,.53,28);box(-2.7f,1.56f,13.46f,.29f,.025f,.23f);
    // Small choir on the actual organ gallery, looking toward the sanctuary.
    const float choirX[]={-3.90f,-3.12f,3.12f,3.90f};
    for(int i=0;i<4;i++)minister(choirX[i],4.17f,.78f,0,ceremonyRole==3,1);
    ceremonyVertices=verts;ceremonyCapacity=capacity;ceremonyCount=count;
    verts=saved;count=savedCount;capacity=savedCapacity;ceremonyBuilt=elapsed;
    glBindBuffer(GL_ARRAY_BUFFER,ceremonyVbo);
    glBufferData(GL_ARRAY_BUFFER,(size_t)ceremonyCount*sizeof(Vertex),ceremonyVertices,GL_STREAM_DRAW);
  }
  GLuint savedVbo=vbo;vbo=ceremonyVbo;bindMesh();vbo=savedVbo;
  glDrawArrays(GL_TRIANGLES,0,ceremonyCount);bindMesh();
}
