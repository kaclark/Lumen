"""Exercise the real C mesh generator without SDL or a GPU."""

from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


@unittest.skipUnless(shutil.which("cc"), "native C compiler required")
class GeometryTest(unittest.TestCase):
    def test_chapel_budget_bounds_winding_and_indexed_mesh(self):
        source = (ROOT / "src/cathedral.c").read_text()
        geometry = source[
            source.index("#define PI") : source.index('#include "shaders.h"')
        ]
        checks = r"""
int main(void) {
  /* Test a pew in isolation: +Z points toward the altar. */
  chapelPew(1,6.0f);
  int backs=0,kneelers=0;float backZ=0;
  for(int i=0;i<count;i++) {
    if(verts[i].p[1]>1.05f){backZ+=verts[i].p[2];backs++;}
    if(verts[i].p[1]<.25f && verts[i].p[2]>6.5f)kneelers++;
  }
  if(!backs || backZ/backs>=5.9f || !kneelers)return 9;
  free(verts);verts=NULL;count=0;
  scene();
  if(count%6 || opaqueCount%6 || count>=MAXV)return 3;
  if(count/3>250000 || count/3<50000)return 7;
  for(int i=0;i<count;i++) {
    if(fabsf(verts[i].p[0])>5.5f || verts[i].p[1]>12.2f || verts[i].p[2]<-1 || verts[i].p[2]>19)return 8;
  }
  for(int i=0;i<count;i+=6) {
    /* The GPU compressor retains 0,1,2,5, so these must be duplicates. */
    if(memcmp(&verts[i],&verts[i+3],sizeof(Vertex)) || memcmp(&verts[i+2],&verts[i+4],sizeof(Vertex)))return 4;
  }
  int invalid=0;
  for(int i=0;i<count;i++) {
    float length=verts[i].n[0]*verts[i].n[0]+verts[i].n[1]*verts[i].n[1]+verts[i].n[2]*verts[i].n[2];
    if(!isfinite(length))invalid++;
    for(int k=0;k<3;k++)if(!isfinite(verts[i].p[k]))invalid++;
  }
  if(invalid)return 5;
  for(int i=0;i<opaqueCount;i+=3) {
    int material=(int)verts[i].m;
    if(material!=13 && material!=15 && material!=19 && material!=21 && material!=27)continue;
    V a,b,c,na,nb,nc;
    memcpy(&a,verts[i].p,12);memcpy(&b,verts[i+1].p,12);memcpy(&c,verts[i+2].p,12);
    memcpy(&na,verts[i].n,12);memcpy(&nb,verts[i+1].n,12);memcpy(&nc,verts[i+2].n,12);
    V face=cross(sub(b,a),sub(c,a));
    if(dot(face,face)>.00000001f && dot(face,add(add(na,nb),nc))<-.00001f) {
      fprintf(stderr,"Winding/normal mismatch at %d, material %d\n",i,material);return 6;
    }
  }
  printf("%d vertices, %d triangles; finite mesh and quad indexing verified\n",count,count/3);
  Vertex *original=malloc((size_t)count*sizeof(Vertex));memcpy(original,verts,(size_t)count*sizeof(Vertex));
  int unique=0;unsigned *indices=compactMesh(verts,count,&unique);
  if(!indices || unique>=count/6*4)return 10;
  for(int i=0;i<count;i++){
    if(indices[i]>=(unsigned)unique)return 11;
    Vertex expected=original[i];if(worldMappedMaterial((int)expected.m))expected.uv[0]=expected.uv[1]=0;
    if(memcmp(&verts[indices[i]],&expected,sizeof(Vertex)))return 12;
  }
  printf("%d shared GPU vertices, %zu buffer bytes; indexed attributes preserved\n",unique,(size_t)unique*sizeof(Vertex)+(size_t)count*sizeof(unsigned));
  free(indices);free(original);free(verts);return 0;
}
"""
        with tempfile.TemporaryDirectory() as tmp:
            c = Path(tmp) / "geometry.c"
            binary = Path(tmp) / "geometry"
            c.write_text(
                "#include <math.h>\n#include <stdio.h>\n#include <stdlib.h>\n#include <string.h>\n"
                + geometry
                + checks
            )
            subprocess.run(
                [
                    "cc",
                    "-std=c11",
                    "-O1",
                    "-I",
                    str(ROOT / "src"),
                    str(c),
                    "-lm",
                    "-o",
                    str(binary),
                ],
                check=True,
                capture_output=True,
            )
            result = subprocess.run([str(binary)], capture_output=True, text=True)
            self.assertEqual(result.returncode, 0, result.stderr + result.stdout)
            print(result.stdout.strip())
