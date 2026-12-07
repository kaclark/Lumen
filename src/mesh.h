/* Share identical vertices across adjacent faces. Preserve all shading data;
 * only discard UVs for materials whose shaders use world-space coordinates. */
static int worldMappedMaterial(int material) {
  switch (material) {
  case 0:
  case 1:
  case 2:
  case 6:
  case 8:
  case 9:
  case 13:
  case 14:
  case 15:
  case 20:
  case 21:
  case 24:
  case 27:
    return 1;
  default:
    return 0;
  }
}
static unsigned *compactMesh(Vertex *buffer, int length, int *vertexCount) {
  unsigned capacity = 1;
  while (capacity < (unsigned)length * 2)
    capacity *= 2;
  unsigned *table = malloc((size_t)capacity * sizeof(unsigned));
  unsigned *indices = malloc((size_t)length * sizeof(unsigned));
  if (!table || !indices) {
    free(table);
    free(indices);
    return NULL;
  }
  memset(table, 255, (size_t)capacity * sizeof(unsigned));
  int count = 0;
  for (int i = 0; i < length; i++) {
    Vertex vertex = buffer[i];
    if (worldMappedMaterial((int)vertex.m))
      vertex.uv[0] = vertex.uv[1] = 0;
    unsigned hash = 2166136261u;
    const unsigned char *bytes = (const unsigned char *)&vertex;
    for (size_t j = 0; j < sizeof(Vertex); j++)
      hash = (hash ^ bytes[j]) * 16777619u;
    unsigned slot = hash & (capacity - 1);
    while (table[slot] != ~0u &&
           memcmp(&buffer[table[slot]], &vertex, sizeof(Vertex)))
      slot = (slot + 1) & (capacity - 1);
    if (table[slot] == ~0u) {
      table[slot] = count;
      buffer[count++] = vertex;
    }
    indices[i] = table[slot];
  }
  free(table);
  *vertexCount = count;
  return indices;
}
