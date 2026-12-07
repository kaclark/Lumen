"""Check the real BVH against known surfaces and the shipped bake integrity."""

from pathlib import Path
import hashlib
import json
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


class OcclusionTest(unittest.TestCase):
    def test_baked_mesh_integrity(self):
        data = (ROOT / "gameplay/chapel-occlusion.bin").read_bytes()
        record = json.loads((ROOT / "gameplay/chapel-occlusion.json").read_text())
        self.assertEqual(record["sha256"], hashlib.sha256(data).hexdigest())
        self.assertEqual(int.from_bytes(data[:4], "little"), len(data) - 4)
        self.assertLess(min(data[4:]), 128)
        self.assertEqual(max(data[4:]), 255)

    @unittest.skipUnless(shutil.which("cc"), "native compiler required")
    def test_nearest_hit_misses_and_hemisphere_visibility(self):
        source = (ROOT / "src/cathedral.c").read_text()
        geometry = source[
            source.index("#define PI") : source.index('#include "shaders.h"')
        ]
        baker = (
            (ROOT / "scripts/occlusion.c")
            .read_text()
            .replace("int main(", "int bake_scene_main(")
        )
        checks = r"""
int main(void){
 triangles=calloc(12,sizeof(*triangles));nodes=calloc(24,sizeof(*nodes));
 for(int i=0;i<12;i++){
  BakeTriangle *t=&triangles[i];float z=(i+1)*.1f;
  t->a=(V){-10,-10,z};t->b=(V){10,-10,z};t->c=(V){0,10,z};
  t->lo=minimum(t->a,minimum(t->b,t->c));t->hi=maximum(t->a,maximum(t->b,t->c));t->center=scale(add(add(t->a,t->b),t->c),1/3.f);
 }
 buildNode(0,12);
 if(fabsf(trace((V){0,0,0},(V){0,0,1})-.1f)>.0001f)return 1;
 if(fabsf(trace((V){0,0,.25f},(V){0,0,1})-.05f)>.0001f)return 2;
 if(trace((V){0,0,0},(V){0,0,-1})!=1.25f)return 3;
 if(trace((V){0,0,0},(V){1,0,0})!=1.25f)return 4;
 Vertex vertex={0};vertex.n[2]=1;
 if(shade(&vertex)>160)return 5;
 vertex.n[2]=-1;if(shade(&vertex)!=255)return 6;
 return 0;
}
"""
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "bake.c"
            binary = Path(tmp) / "bake"
            path.write_text(
                "#include <math.h>\n#include <stdio.h>\n#include <stdlib.h>\n#include <string.h>\n"
                + geometry
                + baker
                + checks
            )
            subprocess.run(
                [
                    "cc",
                    "-std=c11",
                    "-O2",
                    "-I",
                    str(ROOT / "src"),
                    str(path),
                    "-lm",
                    "-o",
                    str(binary),
                ],
                check=True,
                capture_output=True,
            )
            result = subprocess.run([str(binary)], capture_output=True)
            self.assertEqual(result.returncode, 0)
