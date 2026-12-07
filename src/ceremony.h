/* Ceremony audio provides role signals; placeholder human meshes are retired. */
static int ceremonyCount, ceremonyRole, ceremonyVisible;
API void cathedral_ceremony(int role) { ceremonyRole = role; }
static void drawCeremony(void) {}
