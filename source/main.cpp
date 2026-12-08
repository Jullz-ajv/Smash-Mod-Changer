// Ultimate Mod Changer para Switch (by Jullz) - interfaz grafica (SDL2)
// Mismo estilo que la version de PC: fondo oscuro, cabecera roja, pestanas y listas.
// Controles con libnx (fiable), dibujo con SDL2 + SDL2_ttf + SDL2_gfx.

#include "core.hpp"          // toda la logica de datos (mods, perfiles, plugins...)

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL2_gfxPrimitives.h>

// ------------------------------------------------------------------ tema (igual al PC)
struct Col { Uint8 r, g, b, a; };
static const Col C_FONDO = {0x15, 0x17, 0x20, 255};
static const Col C_PANEL = {0x20, 0x23, 0x30, 255};
static const Col C_PANEL2 = {0x29, 0x2e, 0x3d, 255};
static const Col C_PAR = {0x24, 0x28, 0x35, 255};
static const Col C_SELF = {0xaa, 0x34, 0x30, 255};   // seleccion (rojo)
static const Col C_SEL_A = {0xbc, 0x46, 0x40, 255};  // degradado seleccion (arriba, mas suave)
static const Col C_SEL_B = {0x76, 0x29, 0x26, 255};  // degradado seleccion (abajo)
static const Col C_ORO = {0xf0, 0xbe, 0x50, 255};
static const Col C_ORO2 = {0xd2, 0x95, 0x2e, 255};   // oro oscuro (degradados)
static const Col C_TXT = {0xec, 0xed, 0xf3, 255};
static const Col C_SUAVE = {0xa6, 0xac, 0xbe, 255};
static const Col C_VERDE = {0x73, 0xd2, 0x97, 255};
static const Col C_ROJO = {0xf2, 0x76, 0x6e, 255};
static const Col C_CIAN = {0x7d, 0xb8, 0xff, 255};
static const Col C_BORDE = {0x37, 0x3d, 0x52, 255};
static const Col C_HEADER = {0xa6, 0x24, 0x20, 255};

static const int W = 1280, H = 720;

static SDL_Renderer* ren = nullptr;
static TTF_Font* f_big = nullptr;    // titulo
static TTF_Font* f_med = nullptr;    // normal
static TTF_Font* f_sml = nullptr;    // chico
static SDL_Texture* g_fondo = nullptr; static int g_fondo_w = 0, g_fondo_h = 0;
static SDL_Texture* g_logo = nullptr;  static int g_logo_w = 0, g_logo_h = 0;
static bool g_dirty = true;

static SDL_Texture* cargar_img(const char* ruta, int* w, int* h) {
    SDL_Surface* s = IMG_Load(ruta);
    if (!s) return nullptr;
    if (w) *w = s->w; if (h) *h = s->h;
    SDL_Texture* t = SDL_CreateTextureFromSurface(ren, s);
    SDL_FreeSurface(s);
    return t;
}

// ------------------------------------------------------------------ dibujo
static void box(int x, int y, int w, int h, Col c) {
    SDL_Rect r{x, y, w, h};
    SDL_SetRenderDrawColor(ren, c.r, c.g, c.b, c.a);
    SDL_RenderFillRect(ren, &r);
}
static void rbox(int x, int y, int w, int h, int rad, Col c) {
    roundedBoxRGBA(ren, x, y, x + w - 1, y + h - 1, rad, c.r, c.g, c.b, c.a);
}
static void rborde(int x, int y, int w, int h, int rad, Col c) {
    roundedRectangleRGBA(ren, x, y, x + w - 1, y + h - 1, rad, c.r, c.g, c.b, c.a);
}

// ---- piezas suaves estilo Smash (degradados + paralelogramos con anti-alias) ----
static Uint8 mix8(Uint8 a, Uint8 b, double t) { return (Uint8)(a + (b - a) * t); }
static Col mezcla(Col a, Col b, double t) { return {mix8(a.r,b.r,t), mix8(a.g,b.g,t), mix8(a.b,b.b,t), 255}; }

static void grad_v(int x, int y, int w, int h, Col top, Col bot) {
    for (int i = 0; i < h; i++) {
        double t = h > 1 ? (double)i / (h - 1) : 0;
        Col c = mezcla(top, bot, t);
        SDL_SetRenderDrawColor(ren, c.r, c.g, c.b, 255);
        SDL_RenderDrawLine(ren, x, y + i, x + w - 1, y + i);
    }
}
// paralelogramo: lado superior corrido 'sk' px a la derecha (inclinacion tipo Smash)
static void para(int x, int y, int w, int h, int sk, Col c) {
    Sint16 vx[4] = {(Sint16)(x + sk), (Sint16)(x + w + sk), (Sint16)(x + w), (Sint16)x};
    Sint16 vy[4] = {(Sint16)y, (Sint16)y, (Sint16)(y + h), (Sint16)(y + h)};
    filledPolygonRGBA(ren, vx, vy, 4, c.r, c.g, c.b, c.a);
    aapolygonRGBA(ren, vx, vy, 4, c.r, c.g, c.b, c.a);
}
static void para_borde(int x, int y, int w, int h, int sk, Col c) {
    Sint16 vx[4] = {(Sint16)(x + sk), (Sint16)(x + w + sk), (Sint16)(x + w), (Sint16)x};
    Sint16 vy[4] = {(Sint16)y, (Sint16)y, (Sint16)(y + h), (Sint16)(y + h)};
    aapolygonRGBA(ren, vx, vy, 4, c.r, c.g, c.b, c.a);
}
// paralelogramo con relleno en degradado vertical (recortado a la forma)
static void para_grad(int x, int y, int w, int h, int sk, Col top, Col bot) {
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
    for (int i = 0; i < h; i++) {
        double t = h > 1 ? (double)i / (h - 1) : 0;
        Col c = mezcla(top, bot, t);
        double f = 1.0 - (double)i / h;      // arriba corrido, abajo recto
        int xs = x + (int)(sk * f), xe = x + w + (int)(sk * f);
        SDL_SetRenderDrawColor(ren, c.r, c.g, c.b, 255);
        SDL_RenderDrawLine(ren, xs, y + i, xe, y + i);
    }
    para_borde(x, y, w, h, sk, bot);
}
// sombra suave bajo un panel/fila (profundidad, se ve menos plano)
static void sombra(int x, int y, int w, int h, int sk) {
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
    para(x + 2, y + 3, w, h, sk, {0, 0, 0, 38});
    para(x + 1, y + 2, w, h, sk, {0, 0, 0, 30});
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
}

// cache de texturas de texto
struct TKey { TTF_Font* f; Uint32 col; string s;
    bool operator<(const TKey& o) const {
        if (f != o.f) return f < o.f;
        if (col != o.col) return col < o.col;
        return s < o.s;
    } };
static std::map<TKey, SDL_Texture*> g_tcache;
static std::map<TKey, SDL_Point> g_tsize;

static SDL_Texture* tex_texto(TTF_Font* f, const string& s, Col c) {
    Uint32 key = (c.r << 24) | (c.g << 16) | (c.b << 8) | c.a;
    TKey k{f, key, s};
    auto it = g_tcache.find(k);
    if (it != g_tcache.end()) return it->second;
    if (g_tcache.size() > 3000) {
        for (auto& p : g_tcache) SDL_DestroyTexture(p.second);
        g_tcache.clear(); g_tsize.clear();
    }
    SDL_Color sc{c.r, c.g, c.b, 255};
    SDL_Surface* su = TTF_RenderUTF8_Blended(f, s.empty() ? " " : s.c_str(), sc);
    if (!su) return nullptr;
    SDL_Texture* t = SDL_CreateTextureFromSurface(ren, su);
    g_tsize[k] = {su->w, su->h};
    SDL_FreeSurface(su);
    g_tcache[k] = t;
    return t;
}
// align: 0=izq 1=centro 2=der
static void texto(TTF_Font* f, const string& s, int x, int y, Col c, int align = 0, int maxw = 0) {
    if (s.empty()) return;
    SDL_Texture* t = tex_texto(f, s, c);
    if (!t) return;
    Uint32 key = (c.r << 24) | (c.g << 16) | (c.b << 8) | c.a;
    SDL_Point sz = g_tsize[TKey{f, key, s}];
    int w = sz.x, h = sz.y;
    SDL_Rect src{0, 0, w, h};
    if (maxw > 0 && w > maxw) { src.w = maxw; w = maxw; }
    int dx = x;
    if (align == 1) dx = x - w / 2;
    else if (align == 2) dx = x - w;
    SDL_Rect dst{dx, y, w, h};
    SDL_RenderCopy(ren, t, &src, &dst);
}
static int ancho_texto(TTF_Font* f, const string& s) {
    int w = 0, h = 0; TTF_SizeUTF8(f, s.c_str(), &w, &h); return w;
}
static string recorta(TTF_Font* f, const string& s, int maxw) {
    if (ancho_texto(f, s) <= maxw) return s;
    string r = s;
    while (r.size() > 1 && ancho_texto(f, r + "...") > maxw) r.pop_back();
    return r + "...";
}

// ------------------------------------------------------------------ zonas tocables
struct Hit { SDL_Rect r; int kind; int data; };
static std::vector<Hit> g_hits;
enum { HK_TAB = 1, HK_ROW, HK_BTN };
enum { BTN_GUARDAR = 1, BTN_SMASH, BTN_USER_PREV, BTN_USER_NEXT, BTN_NINTENDO, BTN_NEXTENDO, BTN_SACAR };
static void hit(int x, int y, int w, int h, int kind, int data) { g_hits.push_back({{x, y, w, h}, kind, data}); }
static int hit_en(int px, int py, int kind) {
    for (int i = (int)g_hits.size() - 1; i >= 0; i--)
        if (g_hits[i].kind == kind) {
            SDL_Rect& r = g_hits[i].r;
            if (px >= r.x && px < r.x + r.w && py >= r.y && py < r.y + r.h) return g_hits[i].data;
        }
    return -1;
}

// ------------------------------------------------------------------ estado UI
enum Pantalla { P_PERSONAJES, P_MODS, P_PERFILES, P_PLUGINS, P_CHAR, P_SLOT, P_EFECTOS };
static int g_tab = 0;
static Pantalla g_pant = P_PERSONAJES;
static int g_sel = 0;
static int g_scroll = 0;
static string g_aviso;
static Uint32 g_aviso_t = 0;
static bool g_solo_activos = false;
static string g_pj_actual;
static int g_slot_actual = 0;

static vector<string> g_pjs;
static vector<int> g_lista_mods;
static vector<int> g_cands;
static vector<Problema> g_plug;

static const char* TABS[] = {"Personajes", "Todos los mods", "Perfiles", "Plugins"};
static const int NTABS = 4;

static void avisar(const string& s) { g_aviso = s; g_aviso_t = SDL_GetTicks(); g_dirty = true; }

static void recalcular_pjs() {
    std::set<string> set;
    for (auto& m : mods)
        for (auto& s : m.slots) set.insert(s.first);
    g_pjs.assign(set.begin(), set.end());
    std::sort(g_pjs.begin(), g_pjs.end(), [](const string& a, const string& b) {
        return strcasecmp(nombre_pj(a).c_str(), nombre_pj(b).c_str()) < 0;
    });
}
static void recalcular_mods_lista() {
    g_lista_mods.clear();
    for (size_t i = 0; i < mods.size(); i++)
        if (!g_solo_activos || marcados.count((int)i)) g_lista_mods.push_back((int)i);
}

// ------------------------------------------------------------------ geometria
static const int Y_HEADER = 72, Y_STATUS = Y_HEADER + 36, Y_TABS = Y_STATUS + 40;
static const int Y_LISTA = Y_TABS + 46, FILA = 40;
static const int Y_FOOT = H - 46;
static int filas_visibles() { return (Y_FOOT - 8 - Y_LISTA) / FILA; }

static void asegurar_visible(int n) {
    if (g_sel < 0) g_sel = 0;
    if (n > 0 && g_sel >= n) g_sel = n - 1;
    if (g_sel < 0) g_sel = 0;
    int fv = filas_visibles();
    if (g_sel < g_scroll) g_scroll = g_sel;
    if (g_sel >= g_scroll + fv) g_scroll = g_sel - fv + 1;
    if (g_scroll < 0) g_scroll = 0;
}

static string slots_txt(const Mod& m, const string& solo = "") {
    std::map<string, vector<int>> por;
    for (auto& s : m.slots)
        if (solo.empty() || s.first == solo) por[s.first].push_back(s.second);
    string r;
    for (auto& p : por) {
        if (!r.empty()) r += "  ";
        if (solo.empty()) r += nombre_pj(p.first) + " ";
        for (size_t i = 0; i < p.second.size(); i++) {
            char b[8]; snprintf(b, sizeof b, "%sC%02d", i ? "," : "", p.second[i]); r += b;
        }
    }
    return r;
}

// ------------------------------------------------------------------ piezas de UI
static void dibujar_header() {
    // foto de fondo (recorte superior, oscurecida y con tinte rojo) o degradado si no hay
    if (g_fondo) {
        SDL_Rect src{0, (int)(g_fondo_h * 0.18), g_fondo_w, (int)(g_fondo_h * 0.22)};
        SDL_Rect dst{0, 0, W, Y_HEADER};
        SDL_SetTextureColorMod(g_fondo, 150, 66, 60);   // oscurecer + tinte rojo
        SDL_RenderCopy(ren, g_fondo, &src, &dst);
    } else {
        SDL_SetRenderDrawColor(ren, C_HEADER.r, C_HEADER.g, C_HEADER.b, 255);
        SDL_Rect hr{0, 0, W, Y_HEADER}; SDL_RenderFillRect(ren, &hr);
    }
    // velo oscuro a la izquierda para que el texto se lea
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
    for (int x = 0; x < (int)(W * 0.7); x++) {
        double t = (double)x / (W * 0.7);
        Uint8 a = (Uint8)(170 * (1 - t));
        SDL_SetRenderDrawColor(ren, C_FONDO.r, C_FONDO.g, C_FONDO.b, a);
        SDL_RenderDrawLine(ren, x, 0, x, Y_HEADER);
    }
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
    // logo de Smash
    int lx = 20, lsz = 48;
    if (g_logo) { SDL_Rect d{lx, (Y_HEADER - lsz) / 2, lsz, lsz}; SDL_RenderCopy(ren, g_logo, nullptr, &d); }
    int tx = lx + (g_logo ? lsz + 14 : 0);
    texto(f_big, "ULTIMATE MOD CHANGER", tx, 14, C_TXT, 0);
    int tw = ancho_texto(f_big, "ULTIMATE MOD CHANGER");
    texto(f_med, "by Jullz", tx, 46, C_ORO, 0);
    (void)tw;
    SDL_SetRenderDrawColor(ren, C_ORO.r, C_ORO.g, C_ORO.b, 255);
    SDL_RenderDrawLine(ren, 0, Y_HEADER, W, Y_HEADER);
}

static void dibujar_status() {
    int y = Y_HEADER + 8;
    if (usuarios.empty()) return;
    rbox(16, y, 34, 26, 6, C_PANEL2);
    texto(f_med, "L", 33, y + 2, C_SUAVE, 1);
    hit(16, y, 34, 26, HK_BTN, BTN_USER_PREV);
    string u = usuarios[u_sel].nombre;
    texto(f_med, recorta(f_med, u, 360), 58, y + 2, C_CIAN, 0);
    int uw = std::min(360, ancho_texto(f_med, u));
    rbox(58 + uw + 10, y, 34, 26, 6, C_PANEL2);
    texto(f_med, "R", 58 + uw + 27, y + 2, C_SUAVE, 1);
    hit(58 + uw + 10, y, 34, 26, HK_BTN, BTN_USER_NEXT);
    string ed = "Editando: " + ws_editando + (cambios ? " *" : "");
    texto(f_med, ed, 660, y + 2, cambios ? C_ROJO : C_TXT, 1);
    string ac = "Smash carga: " + ws_activo;
    texto(f_med, ac, W - 20, y + 2, C_VERDE, 2);
}

static const int SK = 12;   // inclinacion comun
static void dibujar_tabs() {
    int x = 16, H34 = 34;
    for (int i = 0; i < NTABS; i++) {
        int tw = ancho_texto(f_med, TABS[i]) + 30;
        bool act = (g_pant <= P_PLUGINS) ? (g_tab == i) : (i == 0);
        if (act) {
            para_grad(x, Y_TABS, tw, H34, SK, C_ORO, C_ORO2);
            texto(f_med, TABS[i], x + SK + 12, Y_TABS + 5, {0x20, 0x14, 0x08, 255}, 0);
        } else {
            para(x, Y_TABS, tw, H34, SK, C_PANEL);
            para_borde(x, Y_TABS, tw, H34, SK, C_BORDE);
            texto(f_med, TABS[i], x + SK + 12, Y_TABS + 5, C_SUAVE, 0);
        }
        hit(x, Y_TABS, tw + SK, H34, HK_TAB, i);
        x += tw + SK + 6;
    }
    int bx = W - 16;
    const char* b2 = "Abrir Smash";
    int w2 = ancho_texto(f_med, b2) + 30;
    bx -= w2 + SK; para(bx, Y_TABS, w2, H34, SK, C_PANEL2); para_borde(bx, Y_TABS, w2, H34, SK, C_BORDE);
    texto(f_med, b2, bx + SK + 12, Y_TABS + 5, C_TXT, 0);
    hit(bx, Y_TABS, w2 + SK, H34, HK_BTN, BTN_SMASH);
    bx -= 10;
    const char* b1 = "Guardar";
    int w1 = ancho_texto(f_med, b1) + 30;
    bx -= w1 + SK;
    if (cambios) para_grad(bx, Y_TABS, w1, H34, SK, {0xd0, 0x3a, 0x34, 255}, {0x8c, 0x22, 0x1e, 255});
    else { para(bx, Y_TABS, w1, H34, SK, C_PANEL2); para_borde(bx, Y_TABS, w1, H34, SK, C_BORDE); }
    texto(f_med, b1, bx + SK + 12, Y_TABS + 5, C_TXT, 0);
    hit(bx, Y_TABS, w1 + SK, H34, HK_BTN, BTN_GUARDAR);
}

static void panel_lista() { rbox(12, Y_LISTA - 6, W - 24, Y_FOOT - Y_LISTA, 10, C_PANEL); }

static void fila_fondo(int iv, int fr, bool sel) {
    int y = Y_LISTA + iv * FILA, w = W - 44, sk = 9;
    if (sel) {
        sombra(20, y, w, FILA - 2, sk);
        para_grad(20, y, w, FILA - 2, sk, C_SEL_A, C_SEL_B);
        para_borde(20, y, w, FILA - 2, sk, C_ORO);
        para(12, y, 10, FILA - 2, 6, C_ORO);            // acento dorado inclinado
    } else {
        Col c = (fr % 2) ? C_PAR : C_PANEL;
        para(20, y, w, FILA - 2, sk, c);
    }
}

static void scrollbar(int total) {
    int fv = filas_visibles();
    if (total <= fv) return;
    int trackx = W - 22, tracky = Y_LISTA, trackh = fv * FILA;
    box(trackx, tracky, 5, trackh, C_PANEL2);
    int th = std::max(24, trackh * fv / total);
    int ty = tracky + (trackh - th) * g_scroll / std::max(1, total - fv);
    rbox(trackx, ty, 5, th, 2, C_BORDE);
}

static void dibujar_footer(const string& ayuda) {
    SDL_SetRenderDrawColor(ren, C_BORDE.r, C_BORDE.g, C_BORDE.b, 255);
    SDL_RenderDrawLine(ren, 0, Y_FOOT, W, Y_FOOT);
    texto(f_sml, ayuda, 18, Y_FOOT + 10, C_SUAVE, 0);
    if (!g_aviso.empty() && SDL_GetTicks() - g_aviso_t < 6000)
        texto(f_sml, g_aviso, W - 18, Y_FOOT + 10, C_ORO, 2);
}

// ------------------------------------------------------------------ pantallas
// ---- extras del HUD estilo Smash ----
static const Col CHIP[8] = {{0x6f,0xb2,0xff,255},{0x9a,0xa0,0xb5,255},{0xc9,0x6f,0xff,255},{0xf2,0xb6,0x32,255},
                            {0x5f,0xd3,0x8d,255},{0xff,0x6b,0x63,255},{0x8a,0x5f,0xd3,255},{0xd3,0x9a,0x5f,255}};

// filtro de la grilla de personajes
static int g_filtro = 0;
static const char* FILTRO_TXT[] = {"todos", "con choque", "con mods", "sin mods"};
static vector<string> g_pjs_f;
static int g_pj_idx = 0;  // para volver al mismo personaje con B
static void rebuild_pjs_f() {
    g_pjs_f.clear();
    auto occ = ocupacion();
    for (auto& pj : g_pjs) {
        int act = 0; bool ch = false;
        for (int s = 0; s < 8; s++) {
            auto it = occ.find({pj, s});
            if (it != occ.end() && !it->second.empty()) act++;
            if (it != occ.end() && it->second.size() > 1) ch = true;
        }
        bool ok = true;
        if (g_filtro == 1) ok = ch; else if (g_filtro == 2) ok = act > 0; else if (g_filtro == 3) ok = act == 0;
        if (ok) g_pjs_f.push_back(pj);
    }
    if (g_pjs_f.empty()) g_pjs_f = g_pjs;
}

// vista previa de un mod (si su carpeta trae preview.png/render.png, etc.)
static SDL_Texture* g_prev = nullptr; static string g_prev_key = "\x01"; static int g_prevw = 0, g_prevh = 0;
static SDL_Texture* preview_de(const string& mod) {
    if (mod == g_prev_key) return g_prev;
    if (g_prev) { SDL_DestroyTexture(g_prev); g_prev = nullptr; }
    g_prev_key = mod; g_prevw = g_prevh = 0;
    if (!mod.empty()) {
        const char* ns[] = {"preview.png", "preview.jpg", "render.png", "render.jpg", "thumb.png", nullptr};
        for (int i = 0; ns[i]; i++) {
            string p = RUTA_MODS + "/" + mod + "/" + ns[i];
            if (existe(p)) { g_prev = cargar_img(p.c_str(), &g_prevw, &g_prevh); if (g_prev) break; }
        }
    }
    return g_prev;
}
static void dibujar_preview(int x, int y, int w, int h, const string& mod) {
    sombra(x, y, w, h, 0);
    rbox(x, y, w, h, 12, C_PANEL2);
    rborde(x, y, w, h, 12, C_ORO);
    texto(f_med, "VISTA PREVIA", x + w / 2, y + 10, C_ORO, 1);
    int bw = w - 32, bh = bw, bx = x + 16, by = y + 42;
    box(bx, by, bw, bh, {0x0e, 0x10, 0x16, 255});
    rborde(bx, by, bw, bh, 8, C_BORDE);
    SDL_Texture* t = preview_de(mod);
    if (t && g_prevw > 0 && g_prevh > 0) {
        double s = std::min((double)bw / g_prevw, (double)bh / g_prevh);
        int iw = (int)(g_prevw * s), ih = (int)(g_prevh * s);
        SDL_Rect d{bx + (bw - iw) / 2, by + (bh - ih) / 2, iw, ih};
        SDL_RenderCopy(ren, t, nullptr, &d);
    } else {
        texto(f_sml, "(sin preview)", x + w / 2, by + bh / 2 - 8, C_SUAVE, 1);
    }
    texto(f_sml, mod.empty() ? "(slot original)" : recorta(f_sml, mod, w - 24), x + w / 2, by + bh + 10, C_TXT, 1);
}

// retrato por personaje: imagen que el usuario pone en sd:/switch/UltimateModChanger/retratos/<nombre>.png
static std::map<string, SDL_Texture*> g_retr;
static std::map<string, SDL_Point> g_retr_sz;
static SDL_Texture* retrato_de(const string& pj) {
    auto it = g_retr.find(pj);
    if (it != g_retr.end()) return it->second;
    SDL_Texture* t = nullptr; int w = 0, h = 0;
    const char* ext[] = {".png", ".jpg", ".jpeg", ".gif", nullptr};
    for (int e = 0; ext[e] && !t; e++) {
        string p = string(ROOT) + "switch/UltimateModChanger/retratos/" + pj + ext[e];
        if (existe(p)) t = cargar_img(p.c_str(), &w, &h);
    }
    g_retr[pj] = t; g_retr_sz[pj] = {w, h};
    return t;
}

// animacion del personaje SELECCIONADO (si hay un .gif en retratos/). Solo 1 a la vez.
#if defined(SDL_IMAGE_VERSION_ATLEAST) && SDL_IMAGE_VERSION_ATLEAST(2, 6, 0)
  #define TIENE_ANIM 1
#else
  #define TIENE_ANIM 0
#endif
static string g_anim_key = "\x01";
static vector<SDL_Texture*> g_anim_fr;
static vector<int> g_anim_dl;
static int g_anim_w = 0, g_anim_h = 0;
static void cargar_anim(const string& pj) {
    if (pj == g_anim_key) return;
    for (auto t : g_anim_fr) if (t) SDL_DestroyTexture(t);
    g_anim_fr.clear(); g_anim_dl.clear(); g_anim_w = g_anim_h = 0; g_anim_key = pj;
#if TIENE_ANIM
    if (pj.empty()) return;
    string p = string(ROOT) + "switch/UltimateModChanger/retratos/" + pj + ".gif";
    if (!existe(p)) return;
    IMG_Animation* a = IMG_LoadAnimation(p.c_str());
    if (!a) return;
    if (a->count > 1) {
        g_anim_w = a->w; g_anim_h = a->h;
        for (int i = 0; i < a->count; i++) {
            SDL_Texture* t = a->frames[i] ? SDL_CreateTextureFromSurface(ren, a->frames[i]) : nullptr;
            g_anim_fr.push_back(t);
            g_anim_dl.push_back((a->delays && a->delays[i] > 0) ? std::max(20, a->delays[i]) : 80);
        }
    }
    IMG_FreeAnimation(a);
#endif
}
static SDL_Texture* anim_frame_actual(int* w, int* h) {
    if (g_anim_fr.size() < 2) return nullptr;
    int total = 0; for (int d : g_anim_dl) total += d;
    if (total <= 0) return nullptr;
    int t = (int)(SDL_GetTicks() % total), acc = 0, idx = 0;
    for (size_t i = 0; i < g_anim_dl.size(); i++) { acc += g_anim_dl[i]; if (t < acc) { idx = (int)i; break; } }
    if (w) *w = g_anim_w; if (h) *h = g_anim_h;
    return g_anim_fr[idx];
}

// arma un set aleatorio de mods sin choques
static void random_loadout() {
    marcados.clear();
    std::map<std::pair<string, int>, vector<int>> cand;
    for (size_t i = 0; i < mods.size(); i++)
        for (auto& s : mods[i].slots) cand[s].push_back((int)i);
    std::set<std::pair<string, int>> lleno;
    for (auto& kv : cand) {
        if (lleno.count(kv.first)) continue;
        int m = kv.second[rand() % kv.second.size()];
        marcados.insert(m);
        for (auto& s : mods[m].slots) lleno.insert(s);
    }
    cambios = true;
    avisar("Loadout aleatorio listo. Guarda para aplicar.");
}

// grilla de personajes (estilo CSS de Smash)
static const int GCOLS = 6, GX = 20, GY = Y_LISTA + 6, GAPX = 12, GAPY = 10;
static const int TILE_W = (W - 2 * GX - (GCOLS - 1) * GAPX) / GCOLS, TILE_H = 104, GSK = 16, GROWS = 4;
static void pant_personajes() {
    auto occ = ocupacion();
    int n = (int)g_pjs_f.size();
    if (g_sel >= n) g_sel = n ? n - 1 : 0;
    if (g_sel < 0) g_sel = 0;
    cargar_anim(n ? g_pjs_f[g_sel] : string());   // anima solo el seleccionado
    int selrow = g_sel / GCOLS, maxrow = (n + GCOLS - 1) / GCOLS;
    if (selrow < g_scroll) g_scroll = selrow;
    if (selrow >= g_scroll + GROWS) g_scroll = selrow - GROWS + 1;
    if (g_scroll > maxrow - GROWS) g_scroll = maxrow - GROWS;
    if (g_scroll < 0) g_scroll = 0;
    for (int r = 0; r < GROWS; r++) for (int c = 0; c < GCOLS; c++) {
        int idx = (g_scroll + r) * GCOLS + c;
        if (idx >= n) continue;
        const string& pj = g_pjs_f[idx];
        bool sel = idx == g_sel;
        int x = GX + c * (TILE_W + GAPX), y = GY + r * (TILE_H + GAPY);
        int act = 0; bool ch = false;
        for (int s = 0; s < 8; s++) {
            auto it = occ.find({pj, s});
            if (it != occ.end() && !it->second.empty()) act++;
            if (it != occ.end() && it->second.size() > 1) ch = true;
        }
        sombra(x, y, TILE_W, TILE_H, GSK);
        if (sel) { para_grad(x, y, TILE_W, TILE_H, GSK, C_ORO, C_ORO2);
                   para_borde(x, y, TILE_W, TILE_H, GSK, C_TXT); }
        else { para_grad(x, y, TILE_W, TILE_H, GSK, {0x24, 0x28, 0x3a, 255}, {0x14, 0x17, 0x22, 255});
               para_borde(x, y, TILE_W, TILE_H, GSK, ch ? C_ROJO : C_BORDE); }
        Col tc = sel ? Col{0x20, 0x14, 0x08, 255} : C_TXT;
        // retrato del personaje (si hay imagen en la carpeta retratos/) o la inicial
        int bxp = x + 14 + GSK / 2, byp = y + 16;
        para(bxp, byp, 52, 52, 8, sel ? Col{0x11, 0x13, 0x1a, 255} : Col{0x0e, 0x10, 0x16, 255});
        string nom = nombre_pj(pj);
        int rw = 0, rh = 0;
        SDL_Texture* rt = sel ? anim_frame_actual(&rw, &rh) : nullptr;   // gif animado solo en el seleccionado
        if (!rt) { rt = retrato_de(pj); if (rt) { SDL_Point sz = g_retr_sz[pj]; rw = sz.x; rh = sz.y; } }
        if (rt && rw > 0 && rh > 0) {
            int side = std::min(rw, rh); if (side < 1) side = 1;
            SDL_Rect src{(rw - side) / 2, (rh - side) / 2, side, side};   // recorte cuadrado al centro
            SDL_Rect dst{bxp + 4, byp + 4, 44, 44};
            SDL_RenderCopy(ren, rt, &src, &dst);
        } else {
            string ini(1, (char)toupper((unsigned char)(nom.empty() ? '?' : nom[0])));
            texto(f_big, ini, bxp + 30, byp + 8, C_ORO, 1);
        }
        texto(f_med, recorta(f_med, nom, TILE_W - 90), x + 78, y + 22, tc, 0);
        Col bc = ch ? C_ROJO : (act > 0 ? C_VERDE : C_SUAVE);
        para(x + 78, y + 56, TILE_W - 98, 30, 6, sel ? Col{0x11, 0x13, 0x1a, 220} : Col{0x0e, 0x10, 0x16, 200});
        char bb[32]; if (ch) snprintf(bb, sizeof bb, "CHOQUE"); else snprintf(bb, sizeof bb, "%d/8 slots", act);
        texto(f_sml, bb, x + 92, y + 61, bc, 0);
        hit(x, y, TILE_W + GSK, TILE_H, HK_ROW, idx);
    }
    dibujar_footer(string("A: abrir   Y: random   X: filtro (") + FILTRO_TXT[g_filtro] + ")   ZL/ZR: pestanas   L/R: usuario   +: guardar");
}

static void pant_mods() {
    recalcular_mods_lista();
    asegurar_visible((int)g_lista_mods.size());
    int fv = filas_visibles();
    for (int i = 0; i < fv && g_scroll + i < (int)g_lista_mods.size(); i++) {
        int idx = g_scroll + i;
        int mi = g_lista_mods[idx];
        bool sel = idx == g_sel, on = marcados.count(mi), ch = en_choque(mi);
        fila_fondo(i, idx, sel);
        int y = Y_LISTA + i * FILA;
        rborde(36, y + 8, 22, 22, 4, on ? C_VERDE : C_BORDE);
        if (on) texto(f_med, "x", 47, y + 7, ch ? C_ROJO : C_VERDE, 1);
        Col cn = sel ? C_TXT : (on ? (ch ? C_ROJO : C_VERDE) : C_SUAVE);
        string nm = mods[mi].nombre + (mods[mi].tiene_plugin ? "  [plugin]" : "");
        texto(f_med, recorta(f_med, nm, 740), 72, y + 9, cn, 0);
        texto(f_sml, recorta(f_sml, slots_txt(mods[mi]), 330), W - 60, y + 11, sel ? C_TXT : C_SUAVE, 2);
        hit(18, y, W - 36, FILA - 2, HK_ROW, idx);
    }
    scrollbar((int)g_lista_mods.size());
    char info[80]; snprintf(info, sizeof info, "%zu activos de %zu   (rojo = choca)", marcados.size(), mods.size());
    dibujar_footer(string("A / toque: prender-apagar     X: ") + (g_solo_activos ? "ver todos" : "solo activos") + "     " + info);
}

static void pant_perfiles() {
    asegurar_visible((int)workspaces.size());
    int fv = filas_visibles();
    for (int i = 0; i < fv && g_scroll + i < (int)workspaces.size(); i++) {
        int idx = g_scroll + i;
        auto& w = workspaces[idx];
        bool sel = idx == g_sel;
        fila_fondo(i, idx, sel);
        int y = Y_LISTA + i * FILA + 9;
        int cnt = (int)json_numeros(leer(usuarios[u_sel].carpeta + "/" + w.second)).size();
        texto(f_med, recorta(f_med, w.first, 420), 34, y, C_TXT, 0);
        char b[40]; snprintf(b, sizeof b, "%d mods", cnt);
        texto(f_med, b, 520, y, sel ? C_TXT : C_SUAVE, 0);
        if (w.first == ws_activo) texto(f_med, "lo carga Smash", 700, y, C_VERDE, 0);
        if (w.first == ws_editando) texto(f_med, "editando", W - 60, y, C_ORO, 2);
        hit(18, Y_LISTA + i * FILA, W - 36, FILA - 2, HK_ROW, idx);
    }
    scrollbar((int)workspaces.size());
    dibujar_footer("A: editar este perfil     Y: editar + que Smash lo cargue     B: volver");
}

static void pant_plugins() {
    g_plug = revisar_plugins();
    int y = Y_LISTA + 4;
    texto(f_med, "Modo online actual: ", 30, y, C_SUAVE, 0);
    texto(f_med, modo_actual(), 30 + ancho_texto(f_med, "Modo online actual: "), y, C_CIAN, 0);
    y += 44;
    if (g_plug.empty()) texto(f_med, "Carpeta de plugins limpia.", 30, y, C_VERDE, 0);
    else {
        texto(f_med, "Archivos que pueden botar el juego:", 30, y, C_ROJO, 0);
        y += 36;
        for (auto& p : g_plug) {
            rbox(24, y, W - 48, 48, 8, C_PAR);
            texto(f_med, recorta(f_med, p.archivo, W - 120), 36, y + 4, C_TXT, 0);
            texto(f_sml, recorta(f_sml, p.motivo, W - 120), 36, y + 26, C_SUAVE, 0);
            y += 56;
        }
    }
    int by = Y_FOOT - 56, x = 24;
    auto btn = [&](int w, const char* t, Col c, int id) {
        rbox(x, by, w, 40, 8, c); texto(f_med, t, x + w / 2, by + 8, C_TXT, 1);
        hit(x, by, w, 40, HK_BTN, id); x += w + 12;
    };
    if (!g_plug.empty()) btn(230, "Sacar los problemas", C_SELF, BTN_SACAR);
    btn(280, "Modo NINTENDO (P. Link)", C_PANEL2, BTN_NINTENDO);
    btn(290, "Modo NEXTENDO (P. Mario)", C_PANEL2, BTN_NEXTENDO);
    dibujar_footer("Toca un boton.     B: volver");
}

static void pant_char() {
    auto occ = ocupacion();
    texto(f_big, nombre_pj(g_pj_actual) + "  (" + g_pj_actual + ")", 30, Y_LISTA - 2, C_ORO, 0);
    int y0 = Y_LISTA + 44, barw = 946;
    for (int s = 0; s < 8; s++) {
        bool sel = s == g_sel;
        int y = y0 + s * 46;
        if (sel) { sombra(24, y, barw, 42, 11); para_grad(24, y, barw, 42, 11, C_SEL_A, C_SEL_B);
                   para_borde(24, y, barw, 42, 11, C_ORO); para(16, y, 10, 42, 6, C_ORO); }
        else para(24, y, barw, 42, 11, s % 2 ? C_PAR : C_PANEL2);
        char cs[6]; snprintf(cs, sizeof cs, "C%02d", s);
        para(44, y + 7, 52, 28, 7, CHIP[s]);
        texto(f_med, cs, 77, y + 11, {0x11, 0x13, 0x1a, 255}, 1);
        auto& v = occ[{g_pj_actual, s}];
        if (v.empty()) texto(f_med, "(original del juego)", 110, y + 9, sel ? C_TXT : C_SUAVE, 0);
        else if (v.size() == 1) texto(f_med, recorta(f_med, mods[v[0]].nombre, barw - 130), 110, y + 9, sel ? C_TXT : C_VERDE, 0);
        else {
            string j; for (int i : v) j += (j.empty() ? "" : " | ") + mods[i].nombre;
            texto(f_med, "CHOQUE: " + recorta(f_med, j, barw - 200), 110, y + 9, C_ROJO, 0);
        }
        hit(24, y, barw, 42, HK_ROW, s);
    }
    // fila extra: EFECTOS (one slot effect) del personaje
    {
        int s = 8; bool sel = s == g_sel; int y = y0 + s * 46;
        if (sel) { sombra(24, y, barw, 42, 11); para_grad(24, y, barw, 42, 11, C_SEL_A, C_SEL_B);
                   para_borde(24, y, barw, 42, 11, C_ORO); para(16, y, 10, 42, 6, C_ORO); }
        else para(24, y, barw, 42, 11, C_PANEL2);
        para(44, y + 7, 70, 28, 7, {0x8a, 0x5f, 0xd3, 255});   // chip FX (morado)
        texto(f_med, "FX", 82, y + 11, {0x11, 0x13, 0x1a, 255}, 1);
        int nef = 0, tot = 0;
        for (size_t i = 0; i < mods.size(); i++) if (mods[i].efectos.count(g_pj_actual)) {
            tot++; if (marcados.count((int)i)) nef++;
        }
        char t[80]; snprintf(t, sizeof t, "Efectos  (%d activos de %d)", nef, tot);
        texto(f_med, t, 124, y + 9, sel ? C_TXT : (nef > 0 ? C_VERDE : C_SUAVE), 0);
        hit(24, y, barw, 42, HK_ROW, s);
    }
    auto& vs = occ[{g_pj_actual, g_sel}];
    dibujar_preview(1000, y0, 246, 320, (g_sel < 8 && !vs.empty()) ? mods[vs[0]].nombre : string());
    dibujar_footer("A: elegir mod / efectos del personaje     Y: dejar original     B: volver");
}

static vector<int> efectos_de(const string& pj) {
    vector<int> v;
    for (size_t i = 0; i < mods.size(); i++) if (mods[i].efectos.count(pj)) v.push_back((int)i);
    return v;
}
// "todos los slots" o "solo C00 C02..." segun a que afecta el efecto
static string efecto_slots_txt(const std::set<int>& s) {
    if (s.count(-1)) return "todos los slots";
    string r;
    for (int n : s) { char c[6]; snprintf(c, sizeof c, "C%02d", n); r += (r.empty() ? "" : " ") + string(c); }
    return r.empty() ? "todos los slots" : ("solo " + r);
}

static void pant_efectos() {
    auto ef = efectos_de(g_pj_actual);
    int total = (int)ef.size();
    asegurar_visible(total);
    texto(f_med, nombre_pj(g_pj_actual) + "  -  efectos (one slot effect)", 30, Y_LISTA - 2, C_ORO, 0);
    int fv = filas_visibles() - 1, base = Y_LISTA + 36, barw = 946;
    if (total == 0)
        texto(f_med, "No tienes mods de efectos para este personaje.", 40, base + 10, C_SUAVE, 0);
    for (int i = 0; i < fv && g_scroll + i < total; i++) {
        int idx = g_scroll + i; bool sel = idx == g_sel; int mi = ef[idx]; bool on = marcados.count(mi);
        int y = base + i * FILA;
        if (sel) { sombra(24, y, barw, FILA - 2, 9); para_grad(24, y, barw, FILA - 2, 9, C_SEL_A, C_SEL_B);
                   para_borde(24, y, barw, FILA - 2, 9, C_ORO); para(16, y, 10, FILA - 2, 6, C_ORO); }
        else para(24, y, barw, FILA - 2, 9, idx % 2 ? C_PAR : C_PANEL);
        texto(f_med, on ? "[x]" : "[ ]", 40, y + 9, on ? C_VERDE : C_SUAVE, 0);
        texto(f_med, recorta(f_med, mods[mi].nombre, barw - 320), 90, y + 9, sel ? C_TXT : (on ? C_VERDE : C_TXT), 0);
        auto itf = mods[mi].efectos.find(g_pj_actual);
        if (itf != mods[mi].efectos.end()) {
            bool glob = itf->second.count(-1);
            texto(f_sml, efecto_slots_txt(itf->second), barw - 10, y + 11, glob ? C_SUAVE : C_CIAN, 2);
        }
        hit(24, y, barw, FILA - 2, HK_ROW, idx);
    }
    scrollbar(total);
    dibujar_preview(1000, base, 246, 320, (total > 0 && g_sel < total) ? mods[ef[g_sel]].nombre : string());
    dibujar_footer("A: prender/apagar efecto     B: volver   (cian = slot especifico)");
}

static void pant_slot() {
    g_cands.clear();
    for (size_t i = 0; i < mods.size(); i++)
        if (mods[i].slots.count({g_pj_actual, g_slot_actual})) g_cands.push_back((int)i);
    int total = (int)g_cands.size() + 1;
    asegurar_visible(total);
    char t[80]; snprintf(t, sizeof t, "%s  C%02d  -  elige un mod", nombre_pj(g_pj_actual).c_str(), g_slot_actual);
    texto(f_med, t, 30, Y_LISTA - 2, C_ORO, 0);
    int fv = filas_visibles() - 1, base = Y_LISTA + 36, barw = 946;
    for (int i = 0; i < fv && g_scroll + i < total; i++) {
        int idx = g_scroll + i; bool sel = idx == g_sel;
        int y = base + i * FILA;
        if (sel) { sombra(24, y, barw, FILA - 2, 9); para_grad(24, y, barw, FILA - 2, 9, C_SEL_A, C_SEL_B);
                   para_borde(24, y, barw, FILA - 2, 9, C_ORO); para(16, y, 10, FILA - 2, 6, C_ORO); }
        else para(24, y, barw, FILA - 2, 9, idx % 2 ? C_PAR : C_PANEL);
        if (idx == 0) texto(f_med, "(original del juego)", 40, y + 9, sel ? C_TXT : C_SUAVE, 0);
        else {
            int mi = g_cands[idx - 1];
            bool on = marcados.count(mi);
            texto(f_med, on ? "[x]" : "[ ]", 40, y + 9, on ? C_VERDE : C_SUAVE, 0);
            texto(f_med, recorta(f_med, mods[mi].nombre, barw - 260), 90, y + 9, sel ? C_TXT : (on ? C_VERDE : C_TXT), 0);
            texto(f_sml, recorta(f_sml, slots_txt(mods[mi], g_pj_actual), 160), barw - 10, y + 11, C_SUAVE, 2);
        }
        hit(24, y, barw, FILA - 2, HK_ROW, idx);
    }
    scrollbar(total);
    string mf = (g_sel > 0 && g_sel - 1 < (int)g_cands.size()) ? mods[g_cands[g_sel - 1]].nombre : string();
    dibujar_preview(1000, base, 246, 320, mf);
    dibujar_footer("A: poner este     Y: dejarlo SOLO en este slot (crea copia)     B: volver");
}

// ------------------------------------------------------------------ acciones
static bool guardar_ui() {
    bool ok = guardar();
    avisar(ok ? "Guardado '" + ws_editando + "' (" + std::to_string(marcados.size()) + " mods)."
             : "ERROR: no pude guardar el perfil.");
    return ok;
}
static void elegir_mod_slot(int idx) {
    for (int c : g_cands) marcados.erase(c);
    if (idx > 0) {
        int m = g_cands[idx - 1];
        for (auto& s : mods[m].slots) {
            if (s.first != g_pj_actual) continue;
            for (size_t i = 0; i < mods.size(); i++)
                if ((int)i != m && mods[i].slots.count(s)) marcados.erase((int)i);
        }
        marcados.insert(m);
    }
    cambios = true;
    g_pant = P_CHAR; g_sel = g_slot_actual; g_scroll = 0;
}
// Dejar un mod (que trae varios slots) SOLO en el slot actual: crea una copia reversible.
static void dejar_un_slot_ui() {
    if (g_sel <= 0 || g_sel - 1 >= (int)g_cands.size()) { avisar("Y: elige un mod de la lista (no 'original')."); return; }
    int mi = g_cands[g_sel - 1];
    if (mods[mi].slots.size() <= 1) { avisar("Ese mod ya trae un solo slot."); return; }
    std::set<string> activos_nom;
    for (int i : marcados) if (i >= 0 && i < (int)mods.size()) activos_nom.insert(mods[i].nombre);
    string origen = mods[mi].nombre;
    string copia = crear_mod_un_slot(origen, g_slot_actual);
    if (copia.empty()) { avisar("No pude crear la copia de 1 slot."); return; }
    cargar_mods(nullptr);
    recalcular_pjs();
    marcados.clear();
    for (size_t i = 0; i < mods.size(); i++) if (activos_nom.count(mods[i].nombre)) marcados.insert((int)i);
    int ci = -1;
    for (size_t i = 0; i < mods.size(); i++) if (mods[i].nombre == copia) { ci = (int)i; break; }
    if (ci >= 0) {
        for (size_t i = 0; i < mods.size(); i++)
            if ((int)i != ci && (mods[i].nombre == origen || mods[i].slots.count({g_pj_actual, g_slot_actual})))
                marcados.erase((int)i);
        marcados.insert(ci);
        cambios = true;
    }
    char cs[6]; snprintf(cs, sizeof cs, "C%02d", g_slot_actual);
    avisar(string("Creé '") + copia + "' solo en " + cs + ". Guarda para aplicar.");
    g_pant = P_CHAR; g_sel = g_slot_actual; g_scroll = 0;
}

static void entrar_tab(int i) { g_tab = i; g_sel = 0; g_scroll = 0; g_pant = (Pantalla)i; }

static int lista_total() {
    switch (g_pant) {
        case P_PERSONAJES: rebuild_pjs_f(); return (int)g_pjs_f.size();
        case P_MODS: recalcular_mods_lista(); return (int)g_lista_mods.size();
        case P_PERFILES: return (int)workspaces.size();
        case P_CHAR: return 9;   // 8 slots + fila de efectos
        case P_SLOT: { int n = 0; for (auto& m : mods) if (m.slots.count({g_pj_actual, g_slot_actual})) n++; return n + 1; }
        case P_EFECTOS: return (int)efectos_de(g_pj_actual).size();
        default: return 0;
    }
}

static void activar_fila(int idx) {
    if (g_pant == P_PERSONAJES) {
        if (idx < (int)g_pjs_f.size()) { g_pj_idx = idx; g_pj_actual = g_pjs_f[idx]; g_pant = P_CHAR; g_sel = 0; g_scroll = 0; }
    } else if (g_pant == P_MODS) {
        recalcular_mods_lista();
        if (idx < (int)g_lista_mods.size()) {
            int mi = g_lista_mods[idx];
            if (marcados.count(mi)) marcados.erase(mi); else marcados.insert(mi);
            cambios = true;
        }
    } else if (g_pant == P_PERFILES) {
        if (idx < (int)workspaces.size()) { cargar_ws(workspaces[idx].first); avisar("Editando '" + ws_editando + "'."); }
    } else if (g_pant == P_CHAR) {
        if (idx == 8) { g_pant = P_EFECTOS; g_sel = 0; g_scroll = 0; }
        else { g_slot_actual = idx; g_pant = P_SLOT; g_sel = 0; g_scroll = 0; }
    } else if (g_pant == P_EFECTOS) {
        auto ef = efectos_de(g_pj_actual);
        if (idx < (int)ef.size()) {
            int mi = ef[idx];
            if (marcados.count(mi)) marcados.erase(mi); else marcados.insert(mi);
            cambios = true;
        }
    } else if (g_pant == P_SLOT) {
        elegir_mod_slot(idx);
    }
}

static void accion_boton(int id) {
    switch (id) {
        case BTN_GUARDAR: guardar_ui(); break;
        case BTN_SMASH:
            if (cambios) guardar_ui();
            if (ws_activo != ws_editando) { activar_ws(ws_editando); avisar("Smash cargara '" + ws_editando + "'."); }
            { Result rc = appletRequestLaunchApplication(0x01006A800016E000ULL, NULL);
              if (R_FAILED(rc)) avisar("Guardado. Abre Smash tu mismo (no puedo lanzarlo desde aqui)."); }
            break;
        case BTN_USER_PREV: case BTN_USER_NEXT:
            if (usuarios.size() > 1) {
                int nu = (u_sel + (id == BTN_USER_NEXT ? 1 : (int)usuarios.size() - 1)) % (int)usuarios.size();
                cargar_usuario(nu); recalcular_pjs(); g_sel = 0; g_scroll = 0;
                avisar("Usuario: " + usuarios[u_sel].nombre);
            }
            break;
        case BTN_NINTENDO: avisar(cambiar_modo(false)); break;
        case BTN_NEXTENDO: avisar(cambiar_modo(true)); break;
        case BTN_SACAR: { int n = sacar_plugins(g_plug); avisar(std::to_string(n) + " archivo(s) a _REVISAR_Y_BORRAR."); } break;
    }
}

static void fondo_pantalla() {
    grad_v(0, 0, W, H, {0x10, 0x12, 0x1b, 255}, {0x06, 0x07, 0x0b, 255});
    // franjas diagonales rojas muy sutiles (onda Smash)
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
    for (int k = 0; k < 3; k++) {
        int bx = (int)(W * (0.30 + 0.26 * k));
        Sint16 vx[4] = {(Sint16)bx, (Sint16)(bx + 60), (Sint16)(bx + 60 + 220), (Sint16)(bx + 220)};
        Sint16 vy[4] = {(Sint16)H, (Sint16)H, 0, 0};
        filledPolygonRGBA(ren, vx, vy, 4, 0xb0, 0x2a, 0x26, 9);
    }
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
}

static void render() {
    g_hits.clear();
    fondo_pantalla();
    dibujar_header();
    dibujar_status();
    dibujar_tabs();
    if (g_pant != P_PLUGINS) panel_lista();
    switch (g_pant) {
        case P_PERSONAJES: pant_personajes(); break;
        case P_MODS: pant_mods(); break;
        case P_PERFILES: pant_perfiles(); break;
        case P_PLUGINS: pant_plugins(); break;
        case P_CHAR: pant_char(); break;
        case P_SLOT: pant_slot(); break;
        case P_EFECTOS: pant_efectos(); break;
    }
    SDL_RenderPresent(ren);
}

int main(int, char**) {
    romfsInit();
    SDL_Init(SDL_INIT_VIDEO);
    TTF_Init();
    SDL_Window* win = SDL_CreateWindow("UMC", 0, 0, W, H, 0);
    ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
    IMG_Init(IMG_INIT_JPG | IMG_INIT_PNG);
    f_big = TTF_OpenFont("romfs:/font_bold.ttf", 30);
    f_med = TTF_OpenFont("romfs:/font_bold.ttf", 21);
    f_sml = TTF_OpenFont("romfs:/font.ttf", 18);
    for (TTF_Font* f : {f_big, f_med, f_sml}) if (f) {
        TTF_SetFontHinting(f, TTF_HINTING_LIGHT);   // bordes mas suaves
        TTF_SetFontKerning(f, 1);
    }
    g_fondo = cargar_img("romfs:/fondo.jpg", &g_fondo_w, &g_fondo_h);
    g_logo = cargar_img("romfs:/logo.png", &g_logo_w, &g_logo_h);

    padConfigureInput(1, HidNpadStyleSet_NpadStandard);
    PadState pad; padInitializeDefault(&pad);
    hidInitializeTouchScreen();
    srand((unsigned)time(nullptr));

    bool datos_ok = false;
    cargar_usuarios();
    if (!usuarios.empty()) {
        cargar_mods(nullptr);
        cargar_usuario(0);
        for (size_t i = 0; i < usuarios.size(); i++)
            if (usuarios[i].carpeta.find("1152921504611340241") != string::npos) { cargar_usuario((int)i); break; }
        recalcular_pjs();
        datos_ok = true;
        if (!revisar_plugins().empty()) avisar("OJO: hay archivos raros en Plugins que pueden botar el juego.");
    }

    int tx0 = 0, ty0 = 0, scroll0 = 0; bool drag = false, touching = false;
    static int rep = 0;

    while (appletMainLoop()) {
        padUpdate(&pad);
        u64 kd = padGetButtonsDown(&pad);
        u64 kh = padGetButtons(&pad);

        if (!datos_ok) {
            fondo_pantalla(); dibujar_header();
            texto(f_med, "No encontre la configuracion de ARCropolis en la SD.", 40, 200, C_TXT, 0);
            texto(f_med, "Abre Smash una vez con mods para que se cree, y vuelve a entrar.", 40, 244, C_SUAVE, 0);
            texto(f_med, "+ para salir", 40, 300, C_ORO, 0);
            SDL_RenderPresent(ren);
            if (kd & HidNpadButton_Plus) break;
            svcSleepThread(60000000ULL);
            continue;
        }

        int total = lista_total();
        u64 dirs = HidNpadButton_AnyUp | HidNpadButton_AnyDown;
        u64 kdir = kd;
        if (kh & dirs) { rep++; if (rep > 18 && rep % 3 == 0) kdir |= (kh & dirs); } else rep = 0;

        if (g_pant == P_PERSONAJES) {   // navegacion 2D en la grilla
            int cols = GCOLS;
            if (kdir & HidNpadButton_AnyUp) { if (g_sel - cols >= 0) g_sel -= cols; g_dirty = true; }
            if (kdir & HidNpadButton_AnyDown) { if (g_sel + cols < total) g_sel += cols; g_dirty = true; }
            if (kd & HidNpadButton_AnyLeft) { if (g_sel % cols > 0) g_sel--; g_dirty = true; }
            if (kd & HidNpadButton_AnyRight) { if (g_sel % cols < cols - 1 && g_sel + 1 < total) g_sel++; g_dirty = true; }
            if (total) { if (g_sel < 0) g_sel = 0; if (g_sel >= total) g_sel = total - 1; } else g_sel = 0;
        } else {
            if (kdir & HidNpadButton_AnyUp) { g_sel--; g_dirty = true; }
            if (kdir & HidNpadButton_AnyDown) { g_sel++; g_dirty = true; }
            if (total) { if (g_sel < 0) g_sel = total - 1; if (g_sel >= total) g_sel = 0; } else g_sel = 0;
            if (kd & HidNpadButton_AnyLeft) { if (g_pant <= P_PLUGINS && g_tab > 0) entrar_tab(g_tab - 1); g_dirty = true; }
            if (kd & HidNpadButton_AnyRight) { if (g_pant <= P_PLUGINS && g_tab < NTABS - 1) entrar_tab(g_tab + 1); g_dirty = true; }
        }
        if (kd & HidNpadButton_ZL) { if (g_pant <= P_PLUGINS && g_tab > 0) entrar_tab(g_tab - 1); g_dirty = true; }
        if (kd & HidNpadButton_ZR) { if (g_pant <= P_PLUGINS && g_tab < NTABS - 1) entrar_tab(g_tab + 1); g_dirty = true; }
        if (kd & HidNpadButton_A) { if (total) activar_fila(g_sel); g_dirty = true; }
        if (kd & HidNpadButton_B) {
            if (g_pant == P_SLOT) { g_pant = P_CHAR; g_sel = g_slot_actual; g_scroll = 0; }
            else if (g_pant == P_CHAR) { g_pant = P_PERSONAJES; g_tab = 0; g_sel = g_pj_idx; g_scroll = 0; }
            else if (g_pant == P_EFECTOS) { g_pant = P_CHAR; g_sel = 8; g_scroll = 0; }
            g_dirty = true;
        }
        if (kd & HidNpadButton_X) {
            if (g_pant == P_MODS) { g_solo_activos = !g_solo_activos; g_sel = 0; g_scroll = 0; }
            else if (g_pant == P_PERSONAJES) { g_filtro = (g_filtro + 1) % 4; g_sel = 0; g_scroll = 0; }
            g_dirty = true;
        }
        if (kd & HidNpadButton_Y) {
            if (g_pant == P_PERSONAJES) {
                random_loadout();
            } else if (g_pant == P_PERFILES && total) {
                cargar_ws(workspaces[g_sel].first);
                avisar(activar_ws(ws_editando) ? "Smash cargara '" + ws_editando + "'." : "No pude activar.");
            } else if (g_pant == P_CHAR) {
                for (size_t i = 0; i < mods.size(); i++)
                    if (mods[i].slots.count({g_pj_actual, g_sel})) marcados.erase((int)i);
                cambios = true;
            } else if (g_pant == P_SLOT) {
                dejar_un_slot_ui();
            }
            g_dirty = true;
        }
        if ((kd & HidNpadButton_L) || (kd & HidNpadButton_R)) {
            if (usuarios.size() > 1) accion_boton((kd & HidNpadButton_R) ? BTN_USER_NEXT : BTN_USER_PREV);
            g_dirty = true;
        }
        if (kd & HidNpadButton_Plus) { if (cambios) guardar_ui(); break; }

        // touch
        HidTouchScreenState ts;
        if (hidGetTouchScreenStates(&ts, 1) && ts.count > 0) {
            int cx = ts.touches[0].x, cy = ts.touches[0].y;
            if (!touching) { touching = true; tx0 = cx; ty0 = cy; drag = false; scroll0 = g_scroll; }
            else if (abs(cy - ty0) > 12) {
                drag = true;
                if (g_pant == P_PERSONAJES) {
                    int maxrow = (total + GCOLS - 1) / GCOLS;
                    g_scroll = scroll0 + (ty0 - cy) / (TILE_H + GAPY);
                    if (g_scroll < 0) g_scroll = 0;
                    if (g_scroll > std::max(0, maxrow - GROWS)) g_scroll = std::max(0, maxrow - GROWS);
                } else {
                    int fv = filas_visibles();
                    g_scroll = scroll0 + (ty0 - cy) / FILA;
                    if (g_scroll < 0) g_scroll = 0;
                    if (g_scroll > std::max(0, total - fv)) g_scroll = std::max(0, total - fv);
                }
                g_dirty = true;
            }
        } else if (touching) {
            touching = false;
            if (!drag) {
                int tb = hit_en(tx0, ty0, HK_TAB), bt = hit_en(tx0, ty0, HK_BTN), rw = hit_en(tx0, ty0, HK_ROW);
                if (tb >= 0 && g_pant <= P_PLUGINS) entrar_tab(tb);
                else if (bt >= 0) accion_boton(bt);
                else if (rw >= 0) { g_sel = rw; activar_fila(rw); }
                g_dirty = true;
            }
        }

        asegurar_visible(lista_total());
        bool animando = (g_pant == P_PERSONAJES && g_anim_fr.size() >= 2);
        if (g_dirty) { render(); g_dirty = false; }
        else if (animando) { render(); svcSleepThread(70000000ULL); }  // ~14 fps para el gif del seleccionado
        else svcSleepThread(16000000ULL);
    }

    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    IMG_Quit();
    TTF_Quit();
    SDL_Quit();
    romfsExit();
    return 0;
}
