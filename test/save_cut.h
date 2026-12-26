static bool s_nvs;
typedef struct { uint8_t ver, reach, sound, up, star[10]; uint16_t best[10]; uint8_t view; } keep1_t;      // how the ten level version kept it
static void load_(void)
{
    s_nvs = nvs_flash_init() == ESP_OK; nvs_handle_t h; if (!s_nvs || nvs_open("shball", NVS_READONLY, &h) != ESP_OK) return; union { keep_t k; keep1_t o; } u = {0}; size_t n = sizeof u; if (nvs_get_blob(h, "keep", &u, &n) == ESP_OK) {
        if (((u.k.ver == 3 && n == sizeof(keep_t)) || (u.k.ver == 2 && n == 72)) && u.k.reach <= 20 && u.k.up < 4) { u.k.sound &= 0x72; if (u.k.sound >> 4 > 5) u.k.sound &= 2; u.k.dim %= 3; if (u.k.view < 20 || u.k.view > 70) u.k.view = 45; if (u.k.ver == 2) { u.k.ver = 3; memset(u.k.best, 0, sizeof u.k.best); memset(u.k.most, 0, sizeof u.k.most); } KEEP = u.k; }      // version 2 kept points for each level, not times
        else if (u.k.ver == 1 && (n == 34 || n == 36) && u.o.reach < 10 && u.o.up < 4) { static const uint8_t NOW[10] = { 0, 1, 2, 3, 5, 6, 7, 8, 9, 19 }; for (int i = 0; i < 10; i++) { KEEP.star[NOW[i]] = u.o.star[i]; } KEEP.reach = u.o.reach < 4 ? u.o.reach : u.o.reach + 1; KEEP.up = u.o.up; if (n == 36 && u.o.view >= 20 && u.o.view <= 70) KEEP.view = u.o.view; }
    } nvs_close(h);
}
static void save_(void) { nvs_handle_t h; if (!s_nvs || nvs_open("shball", NVS_READWRITE, &h) != ESP_OK) return; if (nvs_set_blob(h, "keep", &KEEP, sizeof KEEP) == ESP_OK) nvs_commit(h); nvs_close(h); }
