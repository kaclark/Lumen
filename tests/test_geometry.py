"""Exercise the real C mesh generator without SDL or a GPU."""

from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


@unittest.skipUnless(shutil.which("cc"), "native C compiler required")
class GeometryTest(unittest.TestCase):
    def test_arch_profiles_vault_junctions_and_indexed_mesh(self):
        source = (ROOT / "src/cathedral.c").read_text()
        geometry = source[
            source.index("#define PI") : source.index('#include "shaders.h"')
        ]
        checks = r"""
int main(void) {
  V a={-6.5,26,2},b={6.5,26,2};
  V start=gothicPoint(a,b,7,0),end=gothicPoint(a,b,7,1),apex=gothicPoint(a,b,7,.5);
  if(fabsf(start.x-a.x)>.0001f || fabsf(end.x-b.x)>.0001f || fabsf(apex.y-33)>.0001f)return 1;
  for(int i=0;i<=100;i++) {
    float t=i/100.f;V point=gothicPoint(a,b,7,t);
    V web=vaultPoint(0,5.6,6.5,3.6,26,7,point.x/6.5f,-1);
    if(fabsf(web.y-point.y)>.002f)return 2;
  }
  scene();
  if(count%6 || opaqueCount%6 || count>=MAXV)return 3;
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
    if(material!=13 && material!=14)continue;
    V a,b,c,na,nb,nc;
    memcpy(&a,verts[i].p,12);memcpy(&b,verts[i+1].p,12);memcpy(&c,verts[i+2].p,12);
    memcpy(&na,verts[i].n,12);memcpy(&nb,verts[i+1].n,12);memcpy(&nc,verts[i+2].n,12);
    V face=cross(sub(b,a),sub(c,a));
    if(dot(face,face)>.00000001f && dot(face,add(add(na,nb),nc))<-.00001f) {
      fprintf(stderr,"Winding/normal mismatch at %d, material %d\n",i,material);return 6;
    }
  }
  printf("%d vertices, %d triangles; finite mesh and quad indexing verified\n",count,count/3);
  free(verts);return 0;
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
