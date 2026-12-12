// Ultimate Mod Changer para Switch (by Jullz) - interfaz grafica (SDL2)
// Mismo estilo que la version de PC: fondo oscuro, cabecera roja, pestanas y listas.
// Controles con libnx (fiable), dibujo con SDL2 + SDL2_ttf + SDL2_gfx.

#include "core.hpp"          // toda la logica de datos (mods, perfiles, plugins...)
#include "red.hpp"           // auto-actualizador (HTTPS a GitHub)

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL2_gfxPrimitives.h>
#include <cmath>
#include <thread>
#include <atomic>
#include <mutex>

// ------------------------------------------------------------------ tema (igual al PC)
struct Col { Uint8 r, g, b, a; };
// --- paleta estilo Smash (rojo / carbon / blanco) ---
static const Col C_FONDO = {0x12, 0x0b, 0x0e, 255};
static const Col C_PANEL = {0x1c, 0x17, 0x1c, 255};
static const Col C_PANEL2 = {0x26, 0x1f, 0x25, 255};
static const Col C_PAR = {0x20, 0x1a, 0x1f, 255};
static const Col C_SELF = {0xe0, 0x33, 0x2b, 255};   // rojo Smash
static const Col C_SEL_A = {0xe0, 0x33, 0x2b, 255};  // degradado seleccion (arriba)
static const Col C_SEL_B = {0x7e, 0x18, 0x15, 255};  // degradado seleccion (abajo)
static const Col C_ORO = {0xf7, 0xc3, 0x4a, 255};    // acentos
static const Col C_ORO2 = {0xd2, 0x95, 0x2e, 255};
static const Col C_TXT = {0xf4, 0xf5, 0xf8, 255};
static const Col C_SUAVE = {0x90, 0x8a, 0x92, 255};
static const Col C_VERDE = {0x6f, 0xe0, 0x9b, 255};
static const Col C_ROJO = {0xff, 0x5a, 0x50, 255};
static const Col C_CIAN = {0x7d, 0xb8, 0xff, 255};
static const Col C_BORDE = {0x3a, 0x33, 0x39, 255};
static const Col C_HEADER = {0x9e, 0x20, 0x1b, 255};
static const Col C_HEADER2 = {0x4a, 0x0f, 0x0e, 255};
static const Col C_REDGLOW = {0xff, 0x3a, 0x2e, 255};

// ------------------------------------------------------------------ idioma (ES / EN)
enum { L_ES = 0, L_EN = 1 };
static int g_idioma = L_ES;
static bool g_sonido = true;   // tick de navegacion (se puede apagar; se recuerda)
enum TxtId {
    S_BY, S_PROFILE, S_TAB1, S_TAB2, S_TAB3, S_TAB4, S_TAB5, S_TAB6, S_SAVE, S_OPEN,
    S_GAMEORIG, S_CLASH, S_PREVIEW, S_NOPREVIEW, S_ORIGSLOT, S_ALLSLOTS, S_ONLY, S_NOEFFECTS,
    S_FOOT_GRID, S_FOOT_CHAR, S_FOOT_SLOT, S_FOOT_EFFECTS, S_FOOT_PROFILES, S_PICKMOD, S_EFFTITLE,
    S_ONLINEMODE, S_CLEANPLUG, S_BADFILES, S_REMOVE, S_MODE_OFF, S_MODE_NEXT,
    S_NOCONFIG1, S_NOCONFIG2, S_QUIT, S_SHOWALL, S_ONLYACTIVE, S_FOOT_MODS,
    S_LOADEDBY, S_EDITING, S_MODSWORD, S_FXCOUNT, S_CYANCLUE,
    S_FOOT_STAGES, S_FOOT_HUD, S_NOSTAGES, S_NOHUD, S_COUNT
};
static const char* STR[S_COUNT][2] = {
    /*BY*/        {"by Jullz", "by Jullz"},
    /*PROFILE*/   {"Perfil: ", "Profile: "},
    /*TAB1*/      {"PERSONAJES", "CHARACTERS"},
    /*TAB2*/      {"STAGES", "STAGES"},
    /*TAB3*/      {"HUD", "HUD"},
    /*TAB4*/      {"TODOS LOS MODS", "ALL MODS"},
    /*TAB5*/      {"PERFILES", "PROFILES"},
    /*TAB6*/      {"PLUGINS", "PLUGINS"},
    /*SAVE*/      {"GUARDAR", "SAVE"},
    /*OPEN*/      {"ABRIR SMASH", "OPEN SMASH"},
    /*GAMEORIG*/  {"(original del juego)", "(game original)"},
    /*CLASH*/     {"CHOQUE", "CLASH"},
    /*PREVIEW*/   {"VISTA PREVIA", "PREVIEW"},
    /*NOPREVIEW*/ {"(sin preview)", "(no preview)"},
    /*ORIGSLOT*/  {"(slot original)", "(original slot)"},
    /*ALLSLOTS*/  {"todos los slots", "all slots"},
    /*ONLY*/      {"solo ", "only "},
    /*NOEFFECTS*/ {"No tienes mods de efectos para este personaje.", "No effect mods for this character."},
    /*FOOT_GRID*/ {"A  abrir      Y  random      X  filtro      ZL/ZR  pestanas      L/R  usuario      +  guardar",
                   "A  open      Y  random      X  filter      ZL/ZR  tabs      L/R  user      +  save"},
    /*FOOT_CHAR*/ {"A  elegir mod / efectos      Y  dejar original      B  volver",
                   "A  pick mod / effects      Y  keep original      B  back"},
    /*FOOT_SLOT*/ {"A  poner      Y  solo este slot      X  cambiar de slot      B  volver",
                   "A  set      Y  only this slot      X  change slot      B  back"},
    /*FOOT_EFFECTS*/ {"A  prender/apagar efecto      B  volver", "A  toggle effect      B  back"},
    /*FOOT_PROFILES*/{"A  editar      Y  editar y cargar en Smash      X  restaurar respaldo      B  volver",
                      "A  edit      Y  edit and load in Smash      X  restore backup      B  back"},
    /*PICKMOD*/   {"elige un mod", "pick a mod"},
    /*EFFTITLE*/  {"efectos (one slot effect)", "effects (one slot effect)"},
    /*ONLINEMODE*/{"Modo online actual: ", "Current online mode: "},
    /*CLEANPLUG*/ {"Carpeta de plugins limpia.", "Plugins folder is clean."},
    /*BADFILES*/  {"Archivos que pueden botar el juego:", "Files that may crash the game:"},
    /*REMOVE*/    {"Sacar los problemas", "Remove the problems"},
    /*MODE_OFF*/  {"Modo ONLINE OFICIAL", "OFFICIAL ONLINE mode"},
    /*MODE_NEXT*/ {"Modo NEXTENDO", "NEXTENDO mode"},
    /*NOCONFIG1*/ {"No encontre la configuracion de ARCropolis en la SD.", "ARCropolis config not found on the SD."},
    /*NOCONFIG2*/ {"Abre Smash una vez con mods para que se cree, y vuelve a entrar.",
                   "Open Smash once with mods so it gets created, then come back."},
    /*QUIT*/      {"+ para salir", "+ to quit"},
    /*SHOWALL*/   {"ver todos", "show all"},
    /*ONLYACTIVE*/{"solo activos", "active only"},
    /*FOOT_MODS*/ {"A  prender/apagar      X  ", "A  toggle      X  "},
    /*LOADEDBY*/  {"lo carga Smash", "loaded by Smash"},
    /*EDITING*/   {"editando", "editing"},
    /*MODSWORD*/  {"mods", "mods"},
    /*FXCOUNT*/   {"Efectos", "Effects"},
    /*CYANCLUE*/  {"(cian = slot especifico)", "(cyan = specific slot)"},
    /*FOOT_STAGES*/{"A  prender/apagar      X  ", "A  toggle      X  "},
    /*FOOT_HUD*/  {"A  prender/apagar      X  ", "A  toggle      X  "},
    /*NOSTAGES*/  {"No tienes mods de stages instalados.", "No stage mods installed."},
    /*NOHUD*/     {"No tienes mods de HUD instalados.", "No HUD mods installed."},
};
static const char* T(int id) { return STR[id][g_idioma]; }
static string Ts(int id) { return string(T(id)); }
static void cargar_idioma() {
    string s = leer(string(ROOT) + "switch/UltimateModChanger/idioma.txt");
    g_idioma = (s.find("en") != string::npos) ? L_EN : L_ES;
}
static void guardar_idioma() {
    mkdirs(string(ROOT) + "switch/UltimateModChanger");
    escribir(string(ROOT) + "switch/UltimateModChanger/idioma.txt", g_idioma == L_EN ? "en" : "es");
}
static bool leer_sonido() {
    string s = leer(string(ROOT) + "switch/UltimateModChanger/sonido.txt");
    return s.find("off") == string::npos;   // por defecto encendido
}
static void guardar_sonido() {
    mkdirs(string(ROOT) + "switch/UltimateModChanger");
    escribir(string(ROOT) + "switch/UltimateModChanger/sonido.txt", g_sonido ? "on" : "off");
}
static void guardar_usuario_sel() {   // recuerda el ultimo usuario usado
    if (u_sel < 0 || u_sel >= (int)usuarios.size()) return;
    string c = usuarios[u_sel].carpeta;
    size_t p = c.find_last_of('/');
    mkdirs(string(ROOT) + "switch/UltimateModChanger");
    escribir(string(ROOT) + "switch/UltimateModChanger/usuario.txt", p == string::npos ? c : c.substr(p + 1));
}

static const int W = 1280, H = 720;

static SDL_Renderer* ren = nullptr;
static TTF_Font* f_big = nullptr;    // titulo (Bebas)
static TTF_Font* f_tab = nullptr;    // tabs / nombres grandes (Bebas)
static TTF_Font* f_med = nullptr;    // normal (Saira)
static TTF_Font* f_sml = nullptr;    // chico (Saira)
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
// brillo (halo) alrededor de algo seleccionado: varios paralelogramos expandidos
static void glow(int x, int y, int w, int h, int sk, Col c) {
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
    for (int i = 6; i >= 1; i--) {
        Uint8 a = (Uint8)(60 / i);
        para(x - i, y - i, w + i * 2, h + i * 2, sk, {c.r, c.g, c.b, a});
    }
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
}
// estrella de 5 puntas (favorito)
static void estrella(int cx, int cy, int r, Col c) {
    Sint16 vx[10], vy[10];
    for (int i = 0; i < 10; i++) {
        double ang = -1.5707963 + i * 0.6283185;      // -90deg + i*36deg
        double rr = (i % 2 == 0) ? r : r * 0.45;
        vx[i] = (Sint16)(cx + rr * cos(ang));
        vy[i] = (Sint16)(cy + rr * sin(ang));
    }
    filledPolygonRGBA(ren, vx, vy, 10, c.r, c.g, c.b, 255);
    aapolygonRGBA(ren, vx, vy, 10, 0x12, 0x0b, 0x0e, 255);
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
static int alto_texto(TTF_Font* f, const string& s) {
    int w = 0, h = 0; TTF_SizeUTF8(f, s.c_str(), &w, &h); return h;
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
enum { BTN_GUARDAR = 1, BTN_SMASH, BTN_USER_PREV, BTN_USER_NEXT, BTN_NINTENDO, BTN_NEXTENDO, BTN_SACAR, BTN_LANG_ES, BTN_LANG_EN, BTN_UPDATE, BTN_SONIDO, BTN_GB_FOTO };

// --- auto-actualizador ---
#ifndef UMC_VER
#define UMC_VER "dev"
#endif
static const char* VER_APP = UMC_VER;   // viene de APP_VERSION en el Makefile (siempre en sync)
static const string REPO_API = "https://api.github.com/repos/Jullz-ajv/Ultimate-Mod-Changer/releases/latest";
static string RUTA_NRO = string(ROOT) + "switch/UltimateModChanger/UltimateModChanger.nro";  // ruta por defecto; en main() se reemplaza por la ruta real de lanzamiento (argv)
static InfoUpd g_upd;            // resultado de la ultima consulta
static bool g_upd_pend = false;  // hay update bajado para instalar (segundo toque)
static void render();            // (definida mas abajo)
static void flujo_update();      // (definida mas abajo)
static string pedir_texto(const char* guia, const string& ini);   // (definida mas abajo)
static void prog_carga(int done, int total);   // repinta la barra de progreso (definida mas abajo)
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
enum Pantalla { P_PERSONAJES, P_STAGES, P_HUD, P_MODS, P_PERFILES, P_PLUGINS, P_CHAR, P_SLOT, P_EFECTOS, P_CHANGELOG, P_GB };
static int g_tab = 0;
static Pantalla g_pant = P_PERSONAJES;
static int g_sel = 0;
static int g_scroll = 0;
static int g_scroll_off = 0;        // desplazamiento fino (px) dentro de la fila superior: scroll tactil suave
static bool g_touch_scroll = false; // true mientras se arrastra o hay inercia (desactiva el reencuadre a la seleccion)
static double g_fling = 0;          // velocidad de inercia (px/frame) tras soltar el dedo
static double g_posf = 0;           // posicion de scroll en pixeles con sub-pixel (estilo iOS)
static bool   g_rest = false;       // reposo tras scroll tactil: no re-encajar a fila hasta que haya navegacion
static Uint32 g_last_ms = 0;        // ultimo instante medido, para fisica por tiempo real (fluidez pareja a cualquier fps)
static Uint32 g_sel_t = 0;          // instante del ultimo cambio de seleccion (para animar el marcador)
static double g_ul_x = -1, g_ul_w = 0;   // subrayado dorado deslizante de las pestanas (posicion animada)
static Uint32 g_trans_t = 0;        // momento del ultimo cambio de pantalla (para el fundido)
static int g_fling_pant = -1;       // pantalla donde empezo el arrastre/inercia (para no "colarse" a otra)

// --- sonido: tick corto al moverse entre opciones (cola de audio SDL, sin libs extra) ---
static SDL_AudioDeviceID g_audio = 0;
// blip con barrido de frecuencia f0->f1, ataque rapido y decaimiento exponencial (suena mas "jugoso")
static void beep(double f0, double f1, int ms, double vol) {
    if (!g_audio || !g_sonido) return;
    const int sr = 32000; int n = sr * ms / 1000; if (n > 6400) n = 6400; if (n < 1) return;
    static Sint16 buf[6400];
    double ph = 0.0;
    for (int k = 0; k < n; k++) {
        double t = (double)k / n;
        double env = exp(-4.2 * t) * (t < 0.012 ? t / 0.012 : 1.0);   // ataque corto + cola exp
        double f = f0 + (f1 - f0) * t;
        ph += 2.0 * 3.14159265358979 * f / sr;                        // fase acumulada (barrido limpio)
        double w = 0.72 * sin(ph) + 0.22 * sin(2 * ph) + 0.06 * sin(3 * ph);
        buf[k] = (Sint16)(w * env * vol * 3000.0);
    }
    SDL_ClearQueuedAudio(g_audio);                        // no acumular en navegacion rapida
    SDL_QueueAudio(g_audio, buf, n * sizeof(Sint16));
}
static void tick(double freq, int ms) { beep(freq, freq * 1.02, ms, 0.6); }   // navegar (compat)
static void son_ok()    { beep(760, 1500, 95, 1.0); }    // seleccionar / confirmar (sube)
static void son_back()  { beep(1000, 560, 90, 0.85); }   // volver (baja)
static string g_aviso;
static Uint32 g_aviso_t = 0;
static bool g_solo_activos = false;
static string g_pj_actual;
static int g_slot_actual = 0;

static vector<string> g_pjs;
static vector<int> g_lista_mods;
static vector<int> g_cands;
static bool g_pick_dest = false;   // overlay: elegir slot destino al "cambiar de slot"
static int  g_pick_mi   = -1;      // mod seleccionado para mover
static int  g_pick_slot = 0;       // slot destino resaltado (0..7)
// --- operacion de copia de slot (SINCRONA, con barra de carga en tiempo real) ---
static bool g_cargando = false;   // mostrando overlay de carga
static int  g_op_tipo  = 0;       // 1=cambiar slot, 2=dejar 1 slot (solo para el texto)
static int  g_carga_hechos = 0, g_carga_total = 0;   // progreso (archivos)
static Uint32 g_carga_ult = 0;    // throttle de repintado
static vector<Problema> g_plug;
static vector<Plug2> g_plugs;   // todos los plugins (activos + desactivados)

static const char* TABS[] = {"Personajes", "Stages", "HUD", "Todos los mods", "Perfiles", "Plugins"};
static const int NTABS = 6;

static void avisar(const string& s) { g_aviso = s; g_aviso_t = SDL_GetTicks(); g_dirty = true; }
// ancho animado del marcador de seleccion: crece 2->10 px en ~140ms (feedback suave al seleccionar)
static int marca_w() {
    Uint32 e = SDL_GetTicks() - g_sel_t;
    if (e >= 140) return 10;
    double t = e / 140.0; t = 1.0 - (1.0 - t) * (1.0 - t);   // ease-out
    return 2 + (int)(8 * t);
}

static void recalcular_pjs() {
    std::set<string> set;
    for (auto& m : mods)
        for (auto& s : m.slots) set.insert(s.first);
    g_pjs.assign(set.begin(), set.end());
    std::sort(g_pjs.begin(), g_pjs.end(), [](const string& a, const string& b) {
        return strcasecmp(nombre_pj(a).c_str(), nombre_pj(b).c_str()) < 0;
    });
}
static std::set<string> g_favs;    // personajes favoritos
static string g_busca;             // texto de busqueda (en minusculas)
static int g_orden = 0;            // 0=original, 1=nombre A-Z, 2=nombre Z-A
static void ordenar_lista(vector<int>& v) {
    if (!g_orden) return;
    std::sort(v.begin(), v.end(), [](int a, int b) {
        int c = minus(mods[a].nombre).compare(minus(mods[b].nombre));
        return g_orden == 1 ? c < 0 : c > 0;
    });
}
static void recalcular_mods_lista() {
    if (g_touch_scroll && !g_lista_mods.empty()) return;   // no reconstruir en pleno scroll (mantiene 60fps)
    g_lista_mods.clear();
    for (size_t i = 0; i < mods.size(); i++) {
        if (g_solo_activos && !marcados.count((int)i)) continue;
        if (!g_busca.empty() && minus(mods[i].nombre).find(g_busca) == string::npos) continue;
        g_lista_mods.push_back((int)i);
    }
    ordenar_lista(g_lista_mods);
}
static vector<int> g_lista_stages, g_lista_hud;
static void recalcular_stages_lista() {
    if (g_touch_scroll && !g_lista_stages.empty()) return;
    g_lista_stages.clear();
    for (size_t i = 0; i < mods.size(); i++) {
        if (mods[i].stages.empty()) continue;
        if (g_solo_activos && !marcados.count((int)i)) continue;
        if (!g_busca.empty() && minus(mods[i].nombre).find(g_busca) == string::npos) continue;
        g_lista_stages.push_back((int)i);
    }
    ordenar_lista(g_lista_stages);
}
static void recalcular_hud_lista() {
    if (g_touch_scroll && !g_lista_hud.empty()) return;
    g_lista_hud.clear();
    for (size_t i = 0; i < mods.size(); i++) {
        if (!mods[i].hud) continue;
        // un mod que ocupa slots de personaje es un skin (aunque traiga ui/message
        // para renombrar); uno con stages es de escenario; uno con efectos por
        // personaje es de efectos: ninguno va en HUD (que es solo UI global).
        if (!mods[i].slots.empty() || !mods[i].stages.empty() || !mods[i].efectos.empty()) continue;
        if (g_solo_activos && !marcados.count((int)i)) continue;
        if (!g_busca.empty() && minus(mods[i].nombre).find(g_busca) == string::npos) continue;
        g_lista_hud.push_back((int)i);
    }
    ordenar_lista(g_lista_hud);
}

// ============ GameBanana: buscar y traer foto/autor para un mod ============
struct GBItem { long id = 0; string nombre; };
static vector<GBItem> g_gb;        // resultados actuales
static int g_gb_mod = -1;          // indice de 'mods' al que le asignamos foto
static string g_gb_estado;         // mensaje de estado en pantalla
static string g_gb_autor, g_gb_desc;
// --- busqueda asincrona (para que el spinner gire sin congelar la UI) ---
static std::atomic<bool> g_gb_buscando{false};   // hay un hilo buscando
static std::atomic<bool> g_gb_listo{false};      // el hilo termino y dejo resultados por consumir
static std::mutex g_gb_mtx;                       // protege g_gb_tmp / g_gb_err_tmp / g_gb_q
static vector<GBItem> g_gb_tmp;                   // resultado del hilo
static string g_gb_err_tmp;                       // error de red del hilo
static string g_gb_q;                             // consulta en curso (para el mensaje final)

static string url_encode(const string& s) {
    static const char* h = "0123456789ABCDEF";
    string o;
    for (unsigned char c : s) {
        if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') o += (char)c;
        else { o += '%'; o += h[c >> 4]; o += h[c & 15]; }
    }
    return o;
}
// valor string de la 1a "key":"..." desde 'from'
static string js_str(const string& s, const string& key, size_t from = 0) {
    string pat = "\"" + key + "\"";
    size_t p = s.find(pat, from); if (p == string::npos) return "";
    p = s.find(':', p + pat.size()); if (p == string::npos) return "";
    p++; while (p < s.size() && (s[p] == ' ' || s[p] == '\t' || s[p] == '\n')) p++;
    if (p >= s.size() || s[p] != '"') return "";
    p++; string o;
    while (p < s.size()) {
        char c = s[p++];
        if (c == '\\' && p < s.size()) { char e = s[p++];
            if (e == 'n' || e == 't' || e == 'r') o += ' ';
            else if (e == 'u') { if (p + 4 <= s.size()) p += 4; }
            else o += e;
            continue; }
        if (c == '"') break;
        o += c;
    }
    return o;
}
static long js_int(const string& s, const string& key, size_t from = 0) {
    string pat = "\"" + key + "\"";
    size_t p = s.find(pat, from); if (p == string::npos) return -1;
    p = s.find(':', p + pat.size()); if (p == string::npos) return -1;
    p++; while (p < s.size() && s[p] == ' ') p++;
    long v = 0; bool any = false;
    while (p < s.size() && s[p] >= '0' && s[p] <= '9') { v = v * 10 + (s[p] - '0'); p++; any = true; }
    return any ? v : -1;
}
// limpia el nombre de carpeta de la consola para que GameBanana lo encuentre:
// "Mystic Armor Link C00_C07 - Link" -> "Mystic Armor Link"
static string gb_limpiar_nombre(const string& n) {
    string s = n;
    size_t g = s.rfind(" - ");               // quita el " - <personaje>" del final
    if (g != string::npos && g > 2) s = s.substr(0, g);
    string o; bool par = false;
    size_t i = 0;
    while (i < s.size()) {
        char c = s[i];
        if (c == '[' || c == '(' || c == '{') { par = true; i++; continue; }
        if (c == ']' || c == ')' || c == '}') { par = false; i++; continue; }
        if (par) { i++; continue; }
        // token cNN / cNN_cNN / cNN-cNN -> fuera
        if ((c == 'c' || c == 'C') && (i == 0 || s[i-1] == ' ' || s[i-1] == '_' || s[i-1] == '-')
            && i + 2 < s.size() && isdigit((unsigned char)s[i+1]) && isdigit((unsigned char)s[i+2])) {
            i += 3;
            while (i < s.size() && (isdigit((unsigned char)s[i]) || s[i]=='_' || s[i]=='-' ||
                   s[i]=='c' || s[i]=='C')) i++;
            o += ' ';
            continue;
        }
        o += (c == '_') ? ' ' : c;
        i++;
    }
    // colapsa espacios
    string r; bool sp = false;
    for (char c : o) { if (c == ' ') { if (!sp && !r.empty()) r += ' '; sp = true; } else { r += c; sp = false; } }
    while (!r.empty() && r.back() == ' ') r.pop_back();
    return r.empty() ? n : r;
}
static vector<GBItem> gb_buscar(const string& q) {
    vector<GBItem> out;
    string url = "https://gamebanana.com/apiv11/Util/Search/Results?_sModelName=Mod&_sOrder=best_match"
                 "&_idGameRow=6498&_nPage=1&_nPerpage=20&_sSearchString=" + url_encode(q);
    string body;
    if (!http_get(url, body)) return out;   // g_red_err trae el detalle si fallo
    size_t p = body.find("\"_aRecords\"");
    if (p == string::npos) p = 0;
    while (out.size() < 20) {
        size_t idp = body.find("\"_idRow\"", p);
        if (idp == string::npos) break;
        size_t nxt = body.find("\"_idRow\"", idp + 8);
        string seg = body.substr(idp, (nxt == string::npos ? body.size() : nxt) - idp);  // un registro
        long id = js_int(seg, "_idRow");
        string model = js_str(seg, "_sModelName");
        string nm = js_str(seg, "_sName");
        if (id > 0 && model == "Mod" && !nm.empty()) out.push_back({id, nm});
        p = idp + 8;
    }
    return out;
}
// lanza la busqueda en un hilo aparte: la UI sigue viva y el spinner gira.
// El hilo solo escribe en g_gb_tmp/g_gb_err_tmp bajo mutex y marca g_gb_listo al final.
static void gb_lanzar_busqueda(const string& q) {
    if (g_gb_buscando) return;                 // ya hay una en curso
    g_gb.clear(); g_red_err.clear();
    { std::lock_guard<std::mutex> lk(g_gb_mtx); g_gb_q = q; g_gb_tmp.clear(); g_gb_err_tmp.clear(); }
    g_gb_estado = (g_idioma == L_ES ? "Buscando en GameBanana..." : "Searching GameBanana...");
    g_gb_listo = false; g_gb_buscando = true;
    std::thread([q]() {
        vector<GBItem> r = gb_buscar(q);   // sin excepciones (el proyecto compila con -fno-exceptions)
        {
            std::lock_guard<std::mutex> lk(g_gb_mtx);
            g_gb_tmp = std::move(r);
            g_gb_err_tmp = g_red_err;           // gb_buscar deja el error aqui
        }
        g_gb_listo = true;
        g_gb_buscando = false;
    }).detach();
}
// url de la 1a imagen + autor + descripcion corta de un mod
static bool gb_detalle(long id, string& img_url, string& autor, string& desc) {
    string url = "https://gamebanana.com/apiv11/Mod/" + std::to_string(id) +
                 "?_csvProperties=_aPreviewMedia,_aSubmitter,_sText,_aCategory";
    string body;
    if (!http_get(url, body)) return false;
    size_t ip = body.find("\"_aImages\"");
    string base = js_str(body, "_sBaseUrl", ip == string::npos ? 0 : ip);
    string file = js_str(body, "_sFile", ip == string::npos ? 0 : ip);
    if (base.empty() || file.empty()) return false;
    img_url = base + "/" + file;
    size_t sp = body.find("\"_aSubmitter\"");
    autor = js_str(body, "_sName", sp == string::npos ? 0 : sp);
    string raw = js_str(body, "_sText");
    desc.clear(); bool tag = false;
    for (char c : raw) {
        if (c == '<') tag = true;
        else if (c == '>') tag = false;
        else if (!tag) desc += c;
        if (desc.size() >= 160) break;
    }
    return true;
}
static void abrir_gb(int mod_idx) {
    if (mod_idx < 0 || mod_idx >= (int)mods.size()) return;
    g_gb_mod = mod_idx;
    g_gb_autor.clear(); g_gb_desc.clear();
    g_pant = P_GB; g_sel = 0; g_scroll = 0;
    // teclado editable pre-rellenado con el nombre del mod (los nombres de la consola
    // suelen venir "sucios"; asi puedes ajustar la busqueda antes de buscar)
    string q = pedir_texto(g_idioma == L_ES ? "Buscar foto en GameBanana (puedes editarlo)"
                                            : "Search image on GameBanana (editable)", gb_limpiar_nombre(mods[mod_idx].nombre));
    if (q.empty()) q = gb_limpiar_nombre(mods[mod_idx].nombre);
    gb_lanzar_busqueda(q);   // busca en un hilo; el spinner gira mientras tanto
}
static void gb_usar(int k) {
    if (k < 0 || k >= (int)g_gb.size() || g_gb_mod < 0) return;
    g_gb_estado = (g_idioma == L_ES ? "Bajando imagen..." : "Downloading image...");
    render();
    string img, autor, desc;
    if (!gb_detalle(g_gb[k].id, img, autor, desc)) {
        g_gb_estado = (g_idioma == L_ES ? "Ese mod no tiene imagen." : "That mod has no image.");
        return;
    }
    g_gb_autor = autor; g_gb_desc = desc;
    string ext = ".jpg"; size_t dot = img.find_last_of('.');
    if (dot != string::npos) { string e = minus(img.substr(dot));
        if (e == ".png" || e == ".jpg" || e == ".jpeg" || e == ".webp") ext = (e == ".jpeg" ? ".jpg" : e); }
    string dest = RUTA_MODS + "/" + mods[g_gb_mod].nombre + "/preview" + ext;
    if (http_descargar(img, dest)) {
        mods[g_gb_mod].preview = "preview" + ext;
        g_gb_estado = (g_idioma == L_ES ? "Foto guardada. Autor: " : "Image saved. Author: ") + autor;
    } else {
        g_gb_estado = (g_idioma == L_ES ? "No pude bajar la imagen." : "Couldn't download the image.");
    }
}

// ------------------------------------------------------------------ geometria
static const int Y_HEADER = 86, Y_TABS = Y_HEADER + 12;
static const int Y_LISTA = Y_TABS + 50, FILA = 40;
// desplazamiento Y para centrar verticalmente el texto de una fila de listado
static int dy_fila(TTF_Font* f) { return (FILA - alto_texto(f, "Mg")) / 2; }
static const int Y_FOOT = H - 44;
static int filas_visibles() { return (Y_FOOT - 8 - Y_LISTA) / FILA; }

static void asegurar_visible(int n) {
    if (g_sel < 0) g_sel = 0;
    if (n > 0 && g_sel >= n) g_sel = n - 1;
    if (g_sel < 0) g_sel = 0;
    if (g_touch_scroll || g_rest) return;   // scroll tactil o reposo: la posicion la deja el dedo, no la seleccion
    g_scroll_off = 0;                // navegacion normal: alineado a fila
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

// stages que reemplaza un mod, con nombre bonito
static string stages_txt(const Mod& m) {
    string r;
    for (auto& id : m.stages) {
        if (!r.empty()) r += ", ";
        r += nombre_stage(id);
    }
    return r;
}
// categorias de HUD que toca un mod (texto corto segun idioma)
static string hud_txt(const Mod& m) {
    struct { unsigned f; const char* es; const char* en; } cats[] = {
        {HUD_FUENTE,   "Fuente",   "Font"},
        {HUD_OPENING,  "Opening",  "Opening"},
        {HUD_TITULO,   "Inicio",   "Title"},
        {HUD_MENUS,    "Menus",    "Menus"},
        {HUD_CARGA,    "Carga",    "Loading"},
        {HUD_PARTIDA,  "HUD pelea","Match HUD"},
        {HUD_ANUNCIOS, "Anuncios", "Announcer"},
        {HUD_EFECTOS,  "Efectos",  "Effects"},
        {HUD_MENSAJES, "Textos",   "Text"},
        {HUD_AJUSTE,   "Ajuste",   "Setting"},
        {HUD_OTRO,     "UI varios","UI misc"},
    };
    string r;
    for (auto& c : cats)
        if (m.hud & c.f) { if (!r.empty()) r += ", "; r += (g_idioma == L_ES ? c.es : c.en); }
    return r;
}

// ------------------------------------------------------------------ piezas de UI
static void dibujar_header() {
    // banda roja angular
    para_grad(0, 0, W + 30, Y_HEADER, 0, C_HEADER, C_HEADER2);
    // textura diagonal muy sutil
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(ren, 255, 255, 255, 10);
    for (int i = -Y_HEADER; i < W; i += 24) SDL_RenderDrawLine(ren, i, 0, i + Y_HEADER, Y_HEADER);
    // linea brillante inferior
    SDL_SetRenderDrawColor(ren, C_REDGLOW.r, C_REDGLOW.g, C_REDGLOW.b, 255);
    SDL_Rect gl{0, Y_HEADER - 5, W, 5}; SDL_RenderFillRect(ren, &gl);
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
    // emblema (un poco mas grande, con mas protagonismo sin invadir el header)
    int lsz = 64;
    if (g_logo) { SDL_Rect d{16, (Y_HEADER - lsz) / 2, lsz, lsz}; SDL_RenderCopy(ren, g_logo, nullptr, &d); }
    int tx = 16 + (g_logo ? lsz + 16 : 0);
    texto(f_big, "ULTIMATE MOD CHANGER", tx, 10, C_TXT, 0);
    int tw = ancho_texto(f_big, "ULTIMATE MOD CHANGER");
    // "by Jullz  vX.Y.Z"
    texto(f_sml, Ts(S_BY) + "   v" + VER_APP, tx + tw + 14, 36, {0xff, 0xd9, 0xc9, 255}, 0);

    // --- lado derecho (una sola fila, centrada): [Actualizar]  Perfil: Consola X  [ES][EN] ---
    int cy0 = Y_HEADER / 2, rx = W - 20;
    int ph = 38, ppy = cy0 - ph / 2;
    // pildoras ES / EN (lo mas a la derecha)
    int ppw = 56;
    for (int k = 1; k >= 0; k--) {                 // EN (derecha), luego ES
        const char* lbl = k ? "EN" : "ES";
        bool on = k ? (g_idioma == L_EN) : (g_idioma == L_ES);
        rx -= ppw;
        if (on) para(rx, ppy, ppw, ph, 8, C_TXT);
        else { para(rx, ppy, ppw, ph, 8, {0, 0, 0, 90}); para_borde(rx, ppy, ppw, ph, 8, {255, 255, 255, 130}); }
        texto(f_tab, lbl, rx + (ppw + 8) / 2, cy0 - alto_texto(f_tab, lbl) / 2, on ? Col{0x24, 0x08, 0x08, 255} : C_TXT, 1);
        hit(rx, ppy, ppw + 8, ph, HK_BTN, k ? BTN_LANG_EN : BTN_LANG_ES);
        rx -= 6;
    }
    // Perfil: Consola X (a la izquierda de ES/EN)
    if (!usuarios.empty()) {
        rx -= 12;
        string pf = recorta(f_med, Ts(S_PROFILE) + usuarios[u_sel].nombre, 300);
        texto(f_med, pf, rx, cy0 - alto_texto(f_med, pf) / 2, {0xff, 0xcf, 0xc2, 255}, 2);
        rx -= ancho_texto(f_med, pf) + 16;
    }
    // boton Actualizar (se queda donde estaba, a la izquierda del grupo)
    rx -= 14;
    const char* ub = (g_idioma == L_ES) ? "ACTUALIZAR" : "UPDATE";
    int ubw = ancho_texto(f_tab, ub) + 28;
    rx -= ubw;
    para_grad(rx, ppy, ubw, ph, 8, C_ORO, {0xc8, 0x8a, 0x1a, 255});
    para_borde(rx, ppy, ubw, ph, 8, {0, 0, 0, 120});
    texto(f_tab, ub, rx + (ubw + 8) / 2, cy0 - alto_texto(f_tab, ub) / 2, {0x24, 0x12, 0x05, 255}, 1);
    hit(rx, ppy, ubw + 8, ph, HK_BTN, BTN_UPDATE);
    // toggle de sonido (pastilla chica a la izquierda de Actualizar) con icono de bocina
    rx -= 10; int sw = 46; rx -= sw;
    para(rx, ppy, sw, ph, 8, g_sonido ? Col{0x2f, 0x6f, 0xd0, 255} : Col{0, 0, 0, 90});
    if (!g_sonido) para_borde(rx, ppy, sw, ph, 8, {255, 255, 255, 110});
    int ix = rx + sw / 2 + 2, iy = cy0;
    boxRGBA(ren, ix - 9, iy - 4, ix - 5, iy + 4, 255, 255, 255, 255);
    filledTrigonRGBA(ren, ix - 5, iy - 8, ix - 5, iy + 8, ix + 1, iy, 255, 255, 255, 255);
    if (g_sonido) { arcRGBA(ren, ix + 1, iy, 5, -50, 50, 255, 255, 255, 255); arcRGBA(ren, ix + 1, iy, 9, -50, 50, 255, 255, 255, 230); }
    else { thickLineRGBA(ren, ix + 4, iy - 5, ix + 12, iy + 5, 2, 0xff, 0x66, 0x66, 255);
           thickLineRGBA(ren, ix + 4, iy + 5, ix + 12, iy - 5, 2, 0xff, 0x66, 0x66, 255); }
    hit(rx, ppy, sw + 8, ph, HK_BTN, BTN_SONIDO);
}

static void dibujar_status() {}   // integrado en el header

static const int SK = 14;   // inclinacion comun
static void dibujar_tabs() {
    int x = 16, HT = 38;
    int tgt_x = 24, tgt_w = 40;                 // destino del subrayado (pestana activa)
    for (int i = 0; i < NTABS; i++) {
        const char* lab = T(S_TAB1 + i);
        int lw = ancho_texto(f_tab, lab);
        int tw = lw + 34;                        // mismo ancho/hit que antes (no rompe el touch)
        bool act = (g_pant <= P_PLUGINS) ? (g_tab == i) : (i == 0);
        int lx = x + SK + 14;
        texto(f_tab, lab, lx, Y_TABS + 6, act ? C_TXT : C_SUAVE, 0);
        if (act) { tgt_x = lx; tgt_w = lw; }
        hit(x, Y_TABS, tw + SK, HT, HK_TAB, i);
        x += tw + SK + 8;
    }
    // subrayado dorado que se desliza suave hacia la pestana activa (estilo iOS/demo)
    if (g_ul_x < 0) { g_ul_x = tgt_x; g_ul_w = tgt_w; }
    g_ul_x += (tgt_x - g_ul_x) * 0.35;          // se desliza durante el fundido de cambio de pestana (180ms)
    g_ul_w += (tgt_w - g_ul_w) * 0.35;
    int ux = (int)(g_ul_x + 0.5), uw = (int)(g_ul_w + 0.5), uy = Y_TABS + HT - 3;
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
    roundedBoxRGBA(ren, ux - 2, uy - 1, ux + uw + 2, uy + 3, 2, C_ORO.r, C_ORO.g, C_ORO.b, 70);  // glow
    roundedBoxRGBA(ren, ux, uy, ux + uw, uy + 2, 1, C_ORO.r, C_ORO.g, C_ORO.b, 255);             // linea
    int bx = W - 16;
    const char* b2 = T(S_OPEN);
    int w2 = ancho_texto(f_tab, b2) + 30;
    bx -= w2 + SK; para(bx, Y_TABS, w2, HT, SK, C_PANEL2); para_borde(bx, Y_TABS, w2, HT, SK, C_BORDE);
    texto(f_tab, b2, bx + SK + 12, Y_TABS + 6, C_TXT, 0);
    hit(bx, Y_TABS, w2 + SK, HT, HK_BTN, BTN_SMASH);
    bx -= 10;
    const char* b1 = T(S_SAVE);
    int w1 = ancho_texto(f_tab, b1) + 30;
    bx -= w1 + SK;
    if (cambios) { glow(bx, Y_TABS, w1, HT, SK, C_SELF); para_grad(bx, Y_TABS, w1, HT, SK, C_SELF, C_SEL_B); }
    else { para(bx, Y_TABS, w1, HT, SK, C_PANEL2); para_borde(bx, Y_TABS, w1, HT, SK, C_BORDE); }
    texto(f_tab, b1, bx + SK + 12, Y_TABS + 6, C_TXT, 0);
    hit(bx, Y_TABS, w1 + SK, HT, HK_BTN, BTN_GUARDAR);
    // indicador: que perfil carga Smash (en el hueco central de la fila de pestanas)
    int hueco = (bx - 14) - (x + 16);
    if (hueco > 160 && !ws_activo.empty()) {
        string ind = (g_idioma == L_ES ? "Smash carga: " : "Smash loads: ") + recorta(f_sml, ws_activo, hueco - 150);
        texto(f_sml, ind, x + 16, Y_TABS + 12, C_VERDE, 0);
    }
}

static void panel_lista() { rbox(12, Y_LISTA - 6, W - 24, Y_FOOT - Y_LISTA, 10, C_PANEL); }

static void fila_fondo(int iv, int fr, bool sel) {
    int y = Y_LISTA + iv * FILA - g_scroll_off, w = W - 44, sk = 9;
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
    double pos = (double)g_scroll + (double)g_scroll_off / FILA;   // posicion continua (offset fino incluido)
    double maxp = std::max(1, total - fv);
    int ty = tracky + (int)((trackh - th) * std::min(1.0, pos / maxp));
    rbox(trackx, ty, 5, th, 2, C_BORDE);
}

// color de pastilla si 'tok' es un boton; si no, devuelve false (se dibuja como texto)
// tipo de glyph del boton: -1 = no es boton; 0 = cara (circulo); 1 = gatillo/hombro
// (cuadrado); 2 = click de stick (circulo con efecto de inercia/pulsar)
static int tipo_boton(const string& t, Col& col) {
    if (t == "A") { col = {0x3a, 0xa0, 0x4a, 255}; return 0; }   // verde
    if (t == "B") { col = {0xc8, 0x3a, 0x33, 255}; return 0; }   // rojo
    if (t == "X") { col = {0x2f, 0x6f, 0xd0, 255}; return 0; }   // azul
    if (t == "Y") { col = {0xd8, 0x9a, 0x2a, 255}; return 0; }   // amarillo
    if (t == "L3" || t == "R3") { col = {0x5a, 0x53, 0x5c, 255}; return 2; }
    static const char* g[] = {"ZL", "ZR", "L", "R", "+", "-", "ZL/ZR", "L/R", nullptr};
    for (int i = 0; g[i]; i++) if (t == g[i]) { col = {0x4a, 0x44, 0x4c, 255}; return 1; }
    return -1;
}
static void dibujar_footer(const string& ayuda) {
    SDL_SetRenderDrawColor(ren, C_BORDE.r, C_BORDE.g, C_BORDE.b, 255);
    SDL_RenderDrawLine(ren, 0, Y_FOOT, W, Y_FOOT);
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
    int x = 18, y = Y_FOOT + 10;
    size_t i = 0;
    bool prev_glyph = true;                              // la 1a instruccion va con mayuscula
    while (i < ayuda.size()) {
        int sp = 0;
        while (i < ayuda.size() && ayuda[i] == ' ') { i++; sp++; }
        if (sp) x += 5 + (sp > 3 ? (sp - 3) * 3 : 0);
        if (i >= ayuda.size()) break;
        size_t j = i;
        while (j < ayuda.size() && ayuda[j] != ' ') j++;
        string tok = ayuda.substr(i, j - i);
        i = j;
        Col bc;
        int tp = tipo_boton(tok, bc);
        // instruccion de texto que arranca justo despues de un boton: primera letra mayuscula
        if (tp < 0 && prev_glyph && !tok.empty() && tok[0] >= 'a' && tok[0] <= 'z') tok[0] -= 32;
        int tw = ancho_texto(f_sml, tok), th = alto_texto(f_sml, tok);
        int cy = y + th / 2;
        Col blanco = {0xff, 0xff, 0xff, 255};
        if (tp == 0) {                                   // boton de cara: circulo (ajustado a la letra, un pelin mas grande)
            int r = tw / 2 + 6, cx = x + r;
            filledCircleRGBA(ren, cx, cy, r, bc.r, bc.g, bc.b, 255);
            aacircleRGBA(ren, cx, cy, r, 0, 0, 0, 255);
            texto(f_sml, tok, cx, cy - th / 2, blanco, 1);
            x += 2 * r + 6; prev_glyph = true;
        } else if (tp == 1) {                            // gatillo/hombro: cuadrado
            int pw = tw + 14, ph = th + 6, py = y - 3;
            roundedBoxRGBA(ren, x, py, x + pw, py + ph, 3, bc.r, bc.g, bc.b, 255);
            roundedRectangleRGBA(ren, x, py, x + pw, py + ph, 3, 0, 0, 0, 255);
            texto(f_sml, tok, x + pw / 2, py + (ph - th) / 2, blanco, 1);
            x += pw + 6; prev_glyph = true;
        } else if (tp == 2) {                            // click de stick: circulo con inercia
            int r = tw / 2 + 6, cx = x + r;
            filledCircleRGBA(ren, cx + 2, cy + 2, r, bc.r, bc.g, bc.b, 90);   // ghost = inercia
            filledCircleRGBA(ren, cx, cy, r, bc.r, bc.g, bc.b, 255);
            aacircleRGBA(ren, cx, cy, r, 0, 0, 0, 255);
            aacircleRGBA(ren, cx, cy, r - 3, 0xff, 0xff, 0xff, 110);          // anillo = pulsar
            texto(f_sml, tok, cx, cy - th / 2, blanco, 1);
            x += 2 * r + 7; prev_glyph = true;
        } else {                                         // texto normal
            texto(f_sml, tok, x, y, C_SUAVE, 0);
            x += tw + 4; prev_glyph = false;
        }
    }
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
    if (!g_aviso.empty() && SDL_GetTicks() - g_aviso_t < 6000)
        texto(f_sml, g_aviso, W - 18, Y_FOOT + 10, C_ORO, 2);
}

// ------------------------------------------------------------------ pantallas
// ---- extras del HUD estilo Smash ----
static const Col CHIP[8] = {{0x6f,0xb2,0xff,255},{0x9a,0xa0,0xb5,255},{0xc9,0x6f,0xff,255},{0xf2,0xb6,0x32,255},
                            {0x5f,0xd3,0x8d,255},{0xff,0x6b,0x63,255},{0x8a,0x5f,0xd3,255},{0xd3,0x9a,0x5f,255}};

// filtro de la grilla de personajes
static int g_filtro = 0;
static const char* FILTRO_TXT[4][2] = {
    {"todos", "all"}, {"con choque", "clashing"}, {"con mods", "with mods"}, {"sin mods", "no mods"}};
static vector<string> g_pjs_f;
static int g_pj_idx = 0;  // para volver al mismo personaje con B
static void cargar_favs() {
    g_favs.clear();
    string s = leer(string(ROOT) + "switch/UltimateModChanger/favoritos.txt");
    size_t p = 0;
    while (p < s.size()) {
        size_t e = s.find('\n', p); if (e == string::npos) e = s.size();
        string l = s.substr(p, e - p);
        while (!l.empty() && (l.back() == '\r' || l.back() == ' ' || l.back() == '\t')) l.pop_back();
        if (!l.empty()) g_favs.insert(l);
        p = e + 1;
    }
}
static void guardar_favs() {
    string s; for (auto& f : g_favs) s += f + "\n";
    mkdirs(string(ROOT) + "switch/UltimateModChanger");
    escribir(string(ROOT) + "switch/UltimateModChanger/favoritos.txt", s);
}
static string pedir_texto(const char* guia, const string& ini) {   // teclado en pantalla
    char out[160] = {0};
    SwkbdConfig kbd;
    if (R_SUCCEEDED(swkbdCreate(&kbd, 0))) {
        swkbdConfigMakePresetDefault(&kbd);
        swkbdConfigSetGuideText(&kbd, guia);
        if (!ini.empty()) swkbdConfigSetInitialText(&kbd, ini.c_str());
        Result r = swkbdShow(&kbd, out, sizeof out);
        swkbdClose(&kbd);
        if (R_FAILED(r)) return ini;
    }
    return string(out);
}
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
        if (ok && !g_busca.empty())
            ok = minus(nombre_pj(pj)).find(g_busca) != string::npos || minus(pj).find(g_busca) != string::npos;
        if (ok) g_pjs_f.push_back(pj);
    }
    if (g_pjs_f.empty() && g_busca.empty() && g_filtro == 0) g_pjs_f = g_pjs;
    // favoritos primero (orden estable)
    std::stable_sort(g_pjs_f.begin(), g_pjs_f.end(),
                     [](const string& a, const string& b) { return g_favs.count(a) > g_favs.count(b); });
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
    texto(f_med, T(S_PREVIEW), x + w / 2, y + 10, C_ORO, 1);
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
        texto(f_sml, T(S_NOPREVIEW), x + w / 2, by + bh / 2 - 8, C_SUAVE, 1);
    }
    texto(f_sml, mod.empty() ? Ts(S_ORIGSLOT) : recorta(f_sml, mod, w - 24), x + w / 2, by + bh + 10, C_TXT, 1);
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

// miniatura de preview de un mod (preview.webp/png/jpg en la raiz del mod)
static std::map<int, SDL_Texture*> g_prevcache;
static std::map<int, SDL_Point> g_prevsz;
static SDL_Texture* preview_de(int mi, int* w, int* h) {
    auto it = g_prevcache.find(mi);
    if (it != g_prevcache.end()) { *w = g_prevsz[mi].x; *h = g_prevsz[mi].y; return it->second; }
    if (g_prevcache.size() > 150) {   // tope de seguridad
        for (auto& p : g_prevcache) if (p.second) SDL_DestroyTexture(p.second);
        g_prevcache.clear(); g_prevsz.clear();
    }
    SDL_Texture* t = nullptr; int ww = 0, hh = 0;
    if (!mods[mi].preview.empty()) {
        string p = RUTA_MODS + "/" + mods[mi].nombre + "/" + mods[mi].preview;
        if (existe(p)) t = cargar_img(p.c_str(), &ww, &hh);
    }
    g_prevcache[mi] = t; g_prevsz[mi] = {ww, hh};
    *w = ww; *h = hh;
    return t;
}
static void limpiar_previews() {   // los indices cambian al recargar mods -> invalidar cache
    for (auto& p : g_prevcache) if (p.second) SDL_DestroyTexture(p.second);
    g_prevcache.clear(); g_prevsz.clear();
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
    return;   // animacion de GIF desactivada (los .gif se muestran estaticos como cualquier imagen)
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
    avisar(g_idioma == L_ES ? "Loadout aleatorio listo. Guarda para aplicar." : "Random loadout ready. Save to apply.");
}

// grilla de personajes (estilo CSS de Smash)
static const int GCOLS = 6, GX = 20, GY = Y_LISTA + 4, GAPX = 12, GAPY = 8;
static const int TILE_W = (W - 2 * GX - (GCOLS - 1) * GAPX) / GCOLS, TILE_H = 120, GSK = 14, GROWS = 4, NAMEBAR = 30;
static void pant_personajes() {
    auto occ = ocupacion();
    int n = (int)g_pjs_f.size();
    if (g_sel >= n) g_sel = n ? n - 1 : 0;
    if (g_sel < 0) g_sel = 0;
    cargar_anim(n ? g_pjs_f[g_sel] : string());   // anima solo el seleccionado
    int selrow = g_sel / GCOLS, maxrow = (n + GCOLS - 1) / GCOLS;
    if (!g_touch_scroll) {                               // navegacion normal: sigue a la seleccion
        g_scroll_off = 0;
        if (selrow < g_scroll) g_scroll = selrow;
        if (selrow >= g_scroll + GROWS) g_scroll = selrow - GROWS + 1;
    }
    if (g_scroll > std::max(0, maxrow - GROWS)) g_scroll = std::max(0, maxrow - GROWS);
    if (g_scroll < 0) g_scroll = 0;
    SDL_Rect clg{0, GY, W, Y_FOOT - 8 - GY}; SDL_RenderSetClipRect(ren, &clg);
    for (int r = 0; r <= GROWS; r++) for (int c = 0; c < GCOLS; c++) {
        int idx = (g_scroll + r) * GCOLS + c;
        if (idx >= n) continue;
        const string& pj = g_pjs_f[idx];
        bool sel = idx == g_sel;
        int x = GX + c * (TILE_W + GAPX), y = GY + r * (TILE_H + GAPY) - g_scroll_off;
        int act = 0; bool ch = false;
        for (int s = 0; s < 8; s++) {
            auto it = occ.find({pj, s});
            if (it != occ.end() && !it->second.empty()) act++;
            if (it != occ.end() && it->second.size() > 1) ch = true;
        }
        int pa_h = TILE_H - NAMEBAR;            // zona de retrato
        if (sel) {
            Uint32 se = SDL_GetTicks() - g_sel_t;          // pop al seleccionar/activar
            double pop = se < 160 ? (1.0 - se / 160.0) : 0.0;   // 1 -> 0
            int gi = (int)(6 * pop);                        // el glow "rebota" un poco mas grande y se asienta
            glow(x - gi, y - gi, TILE_W + 2 * gi, TILE_H + 2 * gi, GSK, C_SELF);
            if (se < 180) {                                 // contorno dorado que aterriza sobre el tile
                double p = se / 180.0; int a = (int)(210 * (1.0 - p)); int gw = (int)(7 * (1.0 - p));
                para_borde(x - gw, y - gw, TILE_W + 2 * gw, TILE_H + 2 * gw, GSK, Col{C_ORO.r, C_ORO.g, C_ORO.b, (Uint8)a});
            }
        }
        // cuerpo del tile
        para_grad(x, y, TILE_W, TILE_H, GSK, {0x24, 0x1b, 0x20, 255}, {0x10, 0x0c, 0x10, 255});
        string nom = nombre_pj(pj);
        // retrato (gif animado si es el seleccionado) ajustado por contain (sin cortar)
        int rw = 0, rh = 0;
        SDL_Texture* rt = sel ? anim_frame_actual(&rw, &rh) : nullptr;
        if (!rt) { rt = retrato_de(pj); if (rt) { SDL_Point sz = g_retr_sz[pj]; rw = sz.x; rh = sz.y; } }
        if (rt && rw > 0 && rh > 0) {
            int aw = TILE_W - 20, ah = pa_h - 6;
            double s = std::min((double)aw / rw, (double)ah / rh);
            int iw = (int)(rw * s), ih = (int)(rh * s);
            SDL_Rect dst{x + GSK / 2 + (TILE_W - iw) / 2, y + (pa_h - ih) / 2, iw, ih};
            SDL_RenderCopy(ren, rt, nullptr, &dst);
        } else {
            string ini(1, (char)toupper((unsigned char)(nom.empty() ? '?' : nom[0])));
            texto(f_big, ini, x + GSK / 2 + TILE_W / 2, y + pa_h / 2 - 26, {0x55, 0x4a, 0x52, 255}, 1);
        }
        // barra de nombre (abajo)
        int bary = y + pa_h;
        // barra de nombre: la inclinacion debe seguir la del tile a esa altura (no la total),
        // si no el paralelogramo se sale del cuadro. skn = GSK * NAMEBAR / TILE_H.
        int skn = (GSK * NAMEBAR + TILE_H / 2) / TILE_H;
        if (sel) para_grad(x, bary, TILE_W, NAMEBAR, skn, C_SELF, C_SEL_B);
        else para(x, bary, TILE_W, NAMEBAR, skn, {0x16, 0x0f, 0x13, 235});
        int nth = alto_texto(f_tab, nom);
        texto(f_tab, recorta(f_tab, nom, TILE_W - 24), x + skn + 10, bary + (NAMEBAR - nth) / 2, C_TXT, 0);
        // badge de slots (esquina sup-der)
        int bw = 56, bby = y + 8, bbh = 24, bbsk = 6, bbx = x + TILE_W - bw;
        Col bc = ch ? C_ROJO : (act > 0 ? C_VERDE : C_SUAVE);
        para(bbx, bby, bw, bbh, bbsk, {0, 0, 0, 150});
        char bb[16]; if (ch) snprintf(bb, sizeof bb, "%s", T(S_CLASH)); else snprintf(bb, sizeof bb, "%d/8", act);
        texto(f_sml, bb, bbx + bbsk / 2 + bw / 2, bby + (bbh - alto_texto(f_sml, bb)) / 2, bc, 1);   // centrado
        if (g_favs.count(pj)) estrella(x + GSK / 2 + 16, y + 20, 11, C_ORO);   // favorito
        // marco
        Col mc = sel ? C_TXT : (ch ? C_SELF : C_BORDE);
        para_borde(x, y, TILE_W, TILE_H, GSK, mc);
        if (sel) para_borde(x - 1, y - 1, TILE_W + 2, TILE_H + 2, GSK, mc);   // mas grueso
        hit(x, y, TILE_W + GSK, TILE_H, HK_ROW, idx);
    }
    SDL_RenderSetClipRect(ren, nullptr);
    string pie = Ts(S_FOOT_GRID) + "   (" + FILTRO_TXT[g_filtro][g_idioma] + ")" +
                 (g_idioma == L_ES ? "   L3 fav  R3 buscar" : "   L3 fav  R3 search");
    if (!g_busca.empty()) pie += "  [" + g_busca + "]";
    dibujar_footer(pie);
}

static void boton_foto_gb() {   // pastilla tocable para traer la foto del mod seleccionado desde GameBanana
    // se ubica a la IZQUIERDA de los botones Guardar/Abrir (misma cuenta que dibujar_tabs) para no chocar
    int bx = W - 16;
    bx -= (ancho_texto(f_tab, T(S_OPEN)) + 30) + SK;   // boton Abrir
    bx -= 10;
    bx -= (ancho_texto(f_tab, T(S_SAVE)) + 30) + SK;   // boton Guardar
    int h = 38, y = Y_TABS, w = 150, x = bx - 12 - w;
    para_grad(x, y, w, h, 10, C_ORO, C_ORO2);
    para_borde(x, y, w, h, 10, {0, 0, 0, 120});
    texto(f_tab, g_idioma == L_ES ? "FOTO GB" : "GB IMAGE", x + (w + 10) / 2,
          y + (h - alto_texto(f_tab, "M")) / 2, Col{0x24, 0x12, 0x05, 255}, 1);
    hit(x, y, w + 10, h, HK_BTN, BTN_GB_FOTO);
}
static void pant_mods() {
    recalcular_mods_lista();
    boton_foto_gb();
    asegurar_visible((int)g_lista_mods.size());
    int fv = filas_visibles();
    SDL_Rect cl{0, Y_LISTA, W, Y_FOOT - 8 - Y_LISTA}; SDL_RenderSetClipRect(ren, &cl);
    for (int i = 0; i <= fv && g_scroll + i < (int)g_lista_mods.size(); i++) {
        int idx = g_scroll + i;
        int mi = g_lista_mods[idx];
        bool sel = idx == g_sel, on = marcados.count(mi), ch = en_choque(mi);
        fila_fondo(i, idx, sel);
        int y = Y_LISTA + i * FILA - g_scroll_off;
        Col chk = ch ? C_ROJO : C_VERDE;
        rborde(37, y + 9, 22, 22, 5, on ? chk : C_BORDE);
        if (on) roundedBoxRGBA(ren, 41, y + 13, 54, y + 26, 3, chk.r, chk.g, chk.b, 255);  // relleno centrado
        Col cn = sel ? C_TXT : (on ? chk : C_SUAVE);
        string nm = mods[mi].nombre + (mods[mi].tiene_plugin ? "  [plugin]" : "");
        texto(f_med, recorta(f_med, nm, 740), 72, y + dy_fila(f_med), cn, 0);
        texto(f_sml, recorta(f_sml, slots_txt(mods[mi]), 330), W - 60, y + dy_fila(f_sml), sel ? C_TXT : C_SUAVE, 2);
        hit(18, y, W - 36, FILA - 2, HK_ROW, idx);
    }
    SDL_RenderSetClipRect(ren, nullptr);
    scrollbar((int)g_lista_mods.size());
    char info[48]; snprintf(info, sizeof info, "%zu / %zu", marcados.size(), mods.size());
    string pie = Ts(S_FOOT_MODS) + (g_solo_activos ? T(S_SHOWALL) : T(S_ONLYACTIVE)) + "      " + info +
                 (g_idioma == L_ES ? "   Y resolver choques   R3 buscar" : "   Y resolve clashes   R3 search");
    if (!g_busca.empty()) pie += "  [" + g_busca + "]";
    dibujar_footer(pie);
}

// lista de toggles para Stages / HUD (misma mecanica que "Todos los mods")
static void pant_toggle_lista(const vector<int>& lista, int modo, int footid, int vacioid) {
    boton_foto_gb();
    asegurar_visible((int)lista.size());
    int fv = filas_visibles();
    if (lista.empty() && g_busca.empty() && !g_solo_activos)
        texto(f_med, T(vacioid), W / 2, Y_LISTA + 44, C_SUAVE, 1);
    SDL_Rect clt{0, Y_LISTA, W, Y_FOOT - 8 - Y_LISTA}; SDL_RenderSetClipRect(ren, &clt);
    for (int i = 0; i <= fv && g_scroll + i < (int)lista.size(); i++) {
        int idx = g_scroll + i;
        int mi = lista[idx];
        bool sel = idx == g_sel, on = marcados.count(mi);
        fila_fondo(i, idx, sel);
        int y = Y_LISTA + i * FILA - g_scroll_off;
        // checkbox
        rborde(30, y + 9, 22, 22, 5, on ? C_VERDE : C_BORDE);
        if (on) roundedBoxRGBA(ren, 34, y + 13, 47, y + 26, 3, C_VERDE.r, C_VERDE.g, C_VERDE.b, 255);
        // miniatura del mod (preview.webp/png/jpg si el mod lo trae)
        int bx = 60, by = y + 5, bw = 54, bh = FILA - 12;
        box(bx, by, bw, bh, {0x0d, 0x08, 0x0a, 255});
        int pw = 0, ph = 0; SDL_Texture* pt = preview_de(mi, &pw, &ph);
        if (pt && pw > 0 && ph > 0) {
            double s = std::min((double)bw / pw, (double)bh / ph);
            int dw = (int)(pw * s), dh = (int)(ph * s);
            SDL_Rect dst = {bx + (bw - dw) / 2, by + (bh - dh) / 2, dw, dh};
            SDL_RenderCopy(ren, pt, nullptr, &dst);
        } else {
            texto(f_sml, "?", bx + bw / 2, by + 3, C_BORDE, 1);
        }
        rborde(bx, by, bw, bh, 4, sel ? C_ORO : C_BORDE);
        Col cn = sel ? C_TXT : (on ? C_VERDE : C_SUAVE);
        texto(f_med, recorta(f_med, mods[mi].nombre, 520), 126, y + dy_fila(f_med), cn, 0);
        string sub = (modo == 0) ? stages_txt(mods[mi]) : hud_txt(mods[mi]);
        texto(f_sml, recorta(f_sml, sub, 330), W - 60, y + dy_fila(f_sml), sel ? C_TXT : (modo == 0 ? C_CIAN : C_SUAVE), 2);
        hit(18, y, W - 36, FILA - 2, HK_ROW, idx);
    }
    SDL_RenderSetClipRect(ren, nullptr);
    scrollbar((int)lista.size());
    char info[48]; snprintf(info, sizeof info, "%zu", lista.size());
    string pie = Ts(footid) + (g_solo_activos ? T(S_SHOWALL) : T(S_ONLYACTIVE)) + "      " + info +
                 (g_idioma == L_ES ? "   R3 buscar" : "   R3 search");
    if (!g_busca.empty()) pie += "  [" + g_busca + "]";
    dibujar_footer(pie);
}
static void pant_stages() { recalcular_stages_lista(); pant_toggle_lista(g_lista_stages, 0, S_FOOT_STAGES, S_NOSTAGES); }
static void pant_hud()    { recalcular_hud_lista();    pant_toggle_lista(g_lista_hud, 1, S_FOOT_HUD, S_NOHUD); }

static void pant_perfiles() {
    asegurar_visible((int)workspaces.size());
    int fv = filas_visibles();
    SDL_Rect clp{0, Y_LISTA, W, Y_FOOT - 8 - Y_LISTA}; SDL_RenderSetClipRect(ren, &clp);
    for (int i = 0; i <= fv && g_scroll + i < (int)workspaces.size(); i++) {
        int idx = g_scroll + i;
        auto& w = workspaces[idx];
        bool sel = idx == g_sel;
        fila_fondo(i, idx, sel);
        int yf = Y_LISTA + i * FILA - g_scroll_off;
        int y = yf + dy_fila(f_med);                 // centrado vertical (antes quedaba muy abajo)
        int cnt = (int)json_numeros(leer(usuarios[u_sel].carpeta + "/" + w.second)).size();
        texto(f_med, recorta(f_med, w.first, 420), 34, y, C_TXT, 0);
        char b[40]; snprintf(b, sizeof b, "%d %s", cnt, T(S_MODSWORD));
        texto(f_med, b, 520, y, sel ? C_TXT : C_SUAVE, 0);
        if (w.first == ws_activo) texto(f_med, T(S_LOADEDBY), 700, y, C_VERDE, 0);
        if (w.first == ws_editando) texto(f_med, T(S_EDITING), W - 60, y, C_ORO, 2);
        hit(18, yf, W - 36, FILA - 2, HK_ROW, idx);
    }
    SDL_RenderSetClipRect(ren, nullptr);
    scrollbar((int)workspaces.size());
    dibujar_footer(T(S_FOOT_PROFILES));
}

static void pant_plugins() {
    g_plug = revisar_plugins();
    g_plugs = listar_plugins_todos();
    int total = (int)g_plugs.size();
    // --- barra inferior: modo online + botones ---
    int by = Y_FOOT - 48, bx = W - 20;
    auto btnR = [&](const char* t, Col c, int id) {
        int w = ancho_texto(f_tab, t) + 26; bx -= w + SK;
        para(bx, by, w, 36, SK, c); para_borde(bx, by, w, 36, SK, C_BORDE);
        texto(f_tab, t, bx + SK + 10, by + 5, C_TXT, 0);
        hit(bx, by, w + SK, 36, HK_BTN, id); bx -= 10;
    };
    btnR(T(S_MODE_NEXT), C_PANEL2, BTN_NEXTENDO);
    btnR(T(S_MODE_OFF), C_PANEL2, BTN_NINTENDO);
    if (!g_plug.empty()) btnR(T(S_REMOVE), C_SELF, BTN_SACAR);
    texto(f_med, Ts(S_ONLINEMODE) + modo_actual(), 24, by + 6, C_CIAN, 0);
    // --- lista de plugins ---
    int base = Y_LISTA;
    rbox(12, base - 6, W - 24, (by - 12) - (base - 6), 10, C_PANEL);
    int fv = (by - 12 - base) / FILA;
    // scroll propio (la lista es mas corta que el resto por la barra de botones)
    if (!g_touch_scroll) {                       // navegacion normal sigue a la seleccion; el touch no
        g_scroll_off = 0;
        if (g_sel < g_scroll) g_scroll = g_sel;
        if (g_sel >= g_scroll + fv) g_scroll = g_sel - fv + 1;
    }
    if (g_scroll > std::max(0, total - fv)) g_scroll = std::max(0, total - fv);
    if (g_scroll < 0) g_scroll = 0;
    if (total == 0)
        texto(f_med, g_idioma == L_ES ? "No hay plugins en la carpeta." : "No plugins in the folder.",
              40, base + 14, C_SUAVE, 0);
    SDL_Rect clpg{0, base, W, (by - 12) - base}; SDL_RenderSetClipRect(ren, &clpg);
    for (int i = 0; i <= fv && g_scroll + i < total; i++) {
        int idx = g_scroll + i; bool sel = idx == g_sel; auto& p = g_plugs[idx];
        int y = base + i * FILA - g_scroll_off;
        if (sel) { sombra(20, y, W - 44, FILA - 2, 9); para_grad(20, y, W - 44, FILA - 2, 9, C_SEL_A, C_SEL_B);
                   para_borde(20, y, W - 44, FILA - 2, 9, C_ORO); }
        else para(20, y, W - 44, FILA - 2, 9, idx % 2 ? C_PAR : C_PANEL2);
        // estado (activo = verde)
        texto(f_tab, p.activo ? "ON" : "OFF", 48, y + dy_fila(f_tab), p.activo ? C_VERDE : C_SUAVE, 1);
        Col nc = p.activo ? (sel ? C_TXT : C_TXT) : C_SUAVE;
        texto(f_med, recorta(f_med, p.nombre, W - 220), 96, y + dy_fila(f_med), nc, 0);
        bool problema = false;
        for (auto& pr : g_plug) if (pr.archivo == p.nombre) problema = true;
        if (problema) texto(f_sml, g_idioma == L_ES ? "puede botar el juego" : "may crash", W - 56, y + dy_fila(f_sml), C_ROJO, 2);
        hit(20, y, W - 44, FILA - 2, HK_ROW, idx);
    }
    SDL_RenderSetClipRect(ren, nullptr);
    scrollbar(total);
    dibujar_footer(g_idioma == L_ES ? "A  on/off      X  cambiar modo online      Y  sacar problemas      R3  buscar actualizacion"
                                    : "A  on/off      X  switch online mode      Y  remove problems      R3  check for updates");
}

static void pant_char() {
    auto occ = ocupacion();
    texto(f_big, nombre_pj(g_pj_actual) + "  (" + g_pj_actual + ")", 30, Y_LISTA - 2, C_ORO, 0);
    int y0 = Y_LISTA + 44, barw = 946;
    for (int s = 0; s < 8; s++) {
        bool sel = s == g_sel;
        int y = y0 + s * 46;
        if (sel) { sombra(24, y, barw, 42, 11); para_grad(24, y, barw, 42, 11, C_SEL_A, C_SEL_B);
                   para_borde(24, y, barw, 42, 11, C_ORO); para(16, y, marca_w(), 42, 6, C_ORO); }
        else para(24, y, barw, 42, 11, s % 2 ? C_PAR : C_PANEL2);
        char cs[6]; snprintf(cs, sizeof cs, "C%02d", s);
        // chip redondeado con brillo (bevel) y el CXX centrado
        Col ck = CHIP[s];
        roundedBoxRGBA(ren, 44, y + 6, 102, y + 36, 8, ck.r, ck.g, ck.b, 255);
        roundedBoxRGBA(ren, 47, y + 8, 99, y + 20, 6,
                       (Uint8)std::min(255, ck.r + 50), (Uint8)std::min(255, ck.g + 50), (Uint8)std::min(255, ck.b + 50), 80);
        roundedRectangleRGBA(ren, 44, y + 6, 102, y + 36, 8, 0x12, 0x0b, 0x0e, 255);
        texto(f_tab, cs, 73, y + 7, {0x14, 0x0e, 0x10, 255}, 1);
        auto& v = occ[{g_pj_actual, s}];
        if (v.empty()) texto(f_med, T(S_GAMEORIG), 110, y + dy_fila(f_med), sel ? C_TXT : C_SUAVE, 0);
        else if (v.size() == 1) texto(f_med, recorta(f_med, mods[v[0]].nombre, barw - 130), 110, y + dy_fila(f_med), sel ? C_TXT : C_VERDE, 0);
        else {
            string j; for (int i : v) j += (j.empty() ? "" : " | ") + mods[i].nombre;
            texto(f_med, Ts(S_CLASH) + ": " + recorta(f_med, j, barw - 200), 110, y + dy_fila(f_med), C_ROJO, 0);
        }
        hit(24, y, barw, 42, HK_ROW, s);
    }
    // fila extra: EFECTOS (one slot effect) del personaje
    {
        int s = 8; bool sel = s == g_sel; int y = y0 + s * 46;
        if (sel) { sombra(24, y, barw, 42, 11); para_grad(24, y, barw, 42, 11, C_SEL_A, C_SEL_B);
                   para_borde(24, y, barw, 42, 11, C_ORO); para(16, y, marca_w(), 42, 6, C_ORO); }
        else para(24, y, barw, 42, 11, C_PANEL2);
        roundedBoxRGBA(ren, 44, y + 6, 114, y + 36, 8, 0x8a, 0x5f, 0xd3, 255);
        roundedBoxRGBA(ren, 47, y + 8, 111, y + 20, 6, 0xb4, 0x8f, 0xf0, 80);
        roundedRectangleRGBA(ren, 44, y + 6, 114, y + 36, 8, 0x12, 0x0b, 0x0e, 255);
        texto(f_tab, "FX", 79, y + 7, {0x14, 0x0e, 0x10, 255}, 1);
        int nef = 0, tot = 0;
        for (size_t i = 0; i < mods.size(); i++) if (mods[i].efectos.count(g_pj_actual)) {
            tot++; if (marcados.count((int)i)) nef++;
        }
        string tt = Ts(S_FXCOUNT) + "  (" + std::to_string(nef) + "/" + std::to_string(tot) + ")";
        texto(f_med, tt, 124, y + dy_fila(f_med), sel ? C_TXT : (nef > 0 ? C_VERDE : C_SUAVE), 0);
        hit(24, y, barw, 42, HK_ROW, s);
    }
    auto& vs = occ[{g_pj_actual, g_sel}];
    dibujar_preview(1000, y0, 246, 320, (g_sel < 8 && !vs.empty()) ? mods[vs[0]].nombre : string());
    dibujar_footer(Ts(S_FOOT_CHAR) + (g_idioma == L_ES ? "      X  resolver choque" : "      X  resolve clash"));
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
    texto(f_med, nombre_pj(g_pj_actual) + "  -  " + Ts(S_EFFTITLE), 30, Y_LISTA - 2, C_ORO, 0);
    int fv = filas_visibles() - 1, base = Y_LISTA + 36, barw = 946;
    if (total == 0)
        texto(f_med, "No tienes mods de efectos para este personaje.", 40, base + 10, C_SUAVE, 0);
    SDL_Rect cle{0, base, W, Y_FOOT - 8 - base}; SDL_RenderSetClipRect(ren, &cle);
    for (int i = 0; i <= fv && g_scroll + i < total; i++) {
        int idx = g_scroll + i; bool sel = idx == g_sel; int mi = ef[idx]; bool on = marcados.count(mi);
        int y = base + i * FILA - g_scroll_off;
        if (sel) { sombra(24, y, barw, FILA - 2, 9); para_grad(24, y, barw, FILA - 2, 9, C_SEL_A, C_SEL_B);
                   para_borde(24, y, barw, FILA - 2, 9, C_ORO); para(16, y, marca_w(), FILA - 2, 6, C_ORO); }
        else para(24, y, barw, FILA - 2, 9, idx % 2 ? C_PAR : C_PANEL);
        texto(f_med, on ? "[x]" : "[ ]", 40, y + dy_fila(f_med), on ? C_VERDE : C_SUAVE, 0);
        texto(f_med, recorta(f_med, mods[mi].nombre, barw - 320), 90, y + dy_fila(f_med), sel ? C_TXT : (on ? C_VERDE : C_TXT), 0);
        auto itf = mods[mi].efectos.find(g_pj_actual);
        if (itf != mods[mi].efectos.end()) {
            bool glob = itf->second.count(-1);
            texto(f_sml, efecto_slots_txt(itf->second), barw - 10, y + dy_fila(f_sml), glob ? C_SUAVE : C_CIAN, 2);
        }
        hit(24, y, barw, FILA - 2, HK_ROW, idx);
    }
    SDL_RenderSetClipRect(ren, nullptr);
    scrollbar(total);
    dibujar_preview(1000, base, 246, 320, (total > 0 && g_sel < total) ? mods[ef[g_sel]].nombre : string());
    dibujar_footer(Ts(S_FOOT_EFFECTS) + "   " + T(S_CYANCLUE));
}

static void pant_slot() {
    g_cands.clear();
    for (size_t i = 0; i < mods.size(); i++)
        if (mods[i].slots.count({g_pj_actual, g_slot_actual})) g_cands.push_back((int)i);
    int total = (int)g_cands.size() + 1;
    asegurar_visible(total);
    char t[96]; snprintf(t, sizeof t, "%s  C%02d  -  %s", nombre_pj(g_pj_actual).c_str(), g_slot_actual, T(S_PICKMOD));
    texto(f_med, t, 30, Y_LISTA - 2, C_ORO, 0);
    int fv = filas_visibles() - 1, base = Y_LISTA + 36, barw = 946;
    SDL_Rect cls{0, base, W, Y_FOOT - 8 - base}; SDL_RenderSetClipRect(ren, &cls);
    for (int i = 0; i <= fv && g_scroll + i < total; i++) {
        int idx = g_scroll + i; bool sel = idx == g_sel;
        int y = base + i * FILA - g_scroll_off;
        if (sel) { sombra(24, y, barw, FILA - 2, 9); para_grad(24, y, barw, FILA - 2, 9, C_SEL_A, C_SEL_B);
                   para_borde(24, y, barw, FILA - 2, 9, C_ORO); para(16, y, marca_w(), FILA - 2, 6, C_ORO); }
        else para(24, y, barw, FILA - 2, 9, idx % 2 ? C_PAR : C_PANEL);
        if (idx == 0) texto(f_med, T(S_GAMEORIG), 40, y + dy_fila(f_med), sel ? C_TXT : C_SUAVE, 0);
        else {
            int mi = g_cands[idx - 1];
            bool on = marcados.count(mi);
            texto(f_med, on ? "[x]" : "[ ]", 40, y + dy_fila(f_med), on ? C_VERDE : C_SUAVE, 0);
            // miniatura del skin (preview del mod)
            int bx = 92, by = y + 5, bw = 50, bh = FILA - 12;
            box(bx, by, bw, bh, {0x0d, 0x08, 0x0a, 255});
            int pw = 0, ph = 0; SDL_Texture* pt = preview_de(mi, &pw, &ph);
            if (pt && pw > 0 && ph > 0) {
                double s = std::min((double)bw / pw, (double)bh / ph);
                int dw = (int)(pw * s), dh = (int)(ph * s);
                SDL_Rect d = {bx + (bw - dw) / 2, by + (bh - dh) / 2, dw, dh};
                SDL_RenderCopy(ren, pt, nullptr, &d);
            }
            rborde(bx, by, bw, bh, 4, sel ? C_ORO : C_BORDE);
            texto(f_med, recorta(f_med, mods[mi].nombre, barw - 330), 152, y + dy_fila(f_med), sel ? C_TXT : (on ? C_VERDE : C_TXT), 0);
            texto(f_sml, recorta(f_sml, slots_txt(mods[mi], g_pj_actual), 150), barw - 10, y + dy_fila(f_sml), C_SUAVE, 2);
        }
        hit(24, y, barw, FILA - 2, HK_ROW, idx);
    }
    SDL_RenderSetClipRect(ren, nullptr);
    scrollbar(total);
    string mf = (g_sel > 0 && g_sel - 1 < (int)g_cands.size()) ? mods[g_cands[g_sel - 1]].nombre : string();
    dibujar_preview(1000, base, 246, 320, mf);
    dibujar_footer(T(S_FOOT_SLOT));
}

// ------------------------------------------------------------------ acciones
static bool guardar_ui() {
    bool ok = guardar();
    if (g_idioma == L_ES) avisar(ok ? "Guardado '" + ws_editando + "' (" + std::to_string(marcados.size()) + " mods)." : "ERROR: no pude guardar el perfil.");
    else avisar(ok ? "Saved '" + ws_editando + "' (" + std::to_string(marcados.size()) + " mods)." : "ERROR: could not save the profile.");
    return ok;
}
// Deja 1 skin por slot en TODO el perfil. Itera porque quitar un mod (que puede
// ocupar varios slots) cambia la ocupacion. Devuelve cuantos desactivo.
static int resolver_todos_choques() {
    int total = 0;
    for (int pasada = 0; pasada < 32; pasada++) {
        auto occ = ocupacion();
        int quitados = 0;
        for (auto& e : occ)
            if (e.second.size() > 1)
                for (size_t k = 1; k < e.second.size(); k++)
                    if (marcados.erase(e.second[k])) quitados++;
        total += quitados;
        if (!quitados) break;
    }
    if (total) cambios = true;
    return total;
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
static void render();   // fwd (ya declarada mas arriba, se usa aqui para pintar el overlay)

// ---- Operacion de copia de slot (SINCRONA) con pantalla de carga ----
// Pinta el overlay de carga, copia los archivos (sin hilos: evita el acceso
// concurrente a la SD que crasheaba), y luego ENCIENDE la copia nueva y APAGA
// la skin de origen. tipo 1 = cambiar slot (from->to) ; tipo 2 = dejar 1 slot (keep=from).
static void ejecutar_op_slot(int tipo, const string& origen, int from, int to) {
    bool es = (g_idioma == L_ES);
    int destino = (tipo == 1) ? to : from;
    std::set<string> activos;
    for (int i : marcados) if (i >= 0 && i < (int)mods.size()) activos.insert(mods[i].nombre);
    g_op_tipo = tipo; g_cargando = true;
    g_carga_hechos = 0; g_carga_total = 0; g_carga_ult = 0;
    render();   // overlay inicial ("preparando...")
    g_copia_cb = prog_carga;   // la copia repinta la barra en tiempo real
    string copia = (tipo == 1) ? crear_mod_cambia_slot(origen, from, to)
                               : crear_mod_un_slot(origen, from);
    g_copia_cb = nullptr;
    g_cargando = false;
    if (copia.empty()) {
        avisar(tipo == 1 ? (es ? "No pude crear la copia en el nuevo slot." : "Could not create the copy on the new slot.")
                         : (es ? "No pude crear la copia de 1 slot." : "Could not create the single-slot copy."));
        return;
    }
    cargar_mods(nullptr);
    limpiar_previews();
    recalcular_pjs();
    marcados.clear();
    for (size_t i = 0; i < mods.size(); i++)   // reactiva lo que estaba, MENOS la skin de origen
        if (activos.count(mods[i].nombre) && mods[i].nombre != origen) marcados.insert((int)i);
    int ci = -1;
    for (size_t i = 0; i < mods.size(); i++) if (mods[i].nombre == copia) { ci = (int)i; break; }
    if (ci >= 0) {
        for (size_t i = 0; i < mods.size(); i++)
            if ((int)i != ci && (mods[i].nombre == origen || mods[i].slots.count({g_pj_actual, destino})))
                marcados.erase((int)i);   // apaga la fuente y conflictos del slot destino
        marcados.insert(ci);              // enciende la copia nueva
        cambios = true;
    }
    char cs[6]; snprintf(cs, sizeof cs, "C%02d", destino);
    avisar(es ? (string("Listo: '") + copia + "' activa en " + cs + ". Guarda para aplicar.")
              : (string("Done: '") + copia + "' active on " + cs + ". Save to apply."));
    g_slot_actual = destino; g_pant = P_CHAR; g_sel = destino; g_scroll = 0;
}

// Dejar un mod (que trae varios slots) SOLO en el slot actual: crea una copia reversible.
static void dejar_un_slot_ui() {
    if (g_sel <= 0 || g_sel - 1 >= (int)g_cands.size()) { avisar(g_idioma == L_ES ? "Y: elige un mod de la lista (no 'original')." : "Y: pick a mod from the list (not 'original')."); return; }
    int mi = g_cands[g_sel - 1];
    if (mods[mi].slots.size() <= 1) { avisar(g_idioma == L_ES ? "Ese mod ya trae un solo slot." : "That mod already has a single slot."); return; }
    ejecutar_op_slot(2, mods[mi].nombre, g_slot_actual, g_slot_actual);
}

// Mover la skin del slot actual a OTRO slot (reversible, no borra el original).
// Abre el selector visual de slot destino (C00..C07) para la skin seleccionada.
static void cambiar_slot_abrir() {
    bool es = (g_idioma == L_ES);
    if (g_sel <= 0 || g_sel - 1 >= (int)g_cands.size()) { avisar(es ? "X: elige una skin de la lista (no 'original')." : "X: pick a skin (not 'original')."); return; }
    g_pick_mi = g_cands[g_sel - 1];
    auto occ = ocupacion();
    g_pick_slot = (g_slot_actual + 1) % 8;
    for (int s = 0; s < 8; s++) if (s != g_slot_actual && occ[{g_pj_actual, s}].empty()) { g_pick_slot = s; break; }
    g_pick_dest = true;
    g_dirty = true;
}

static void entrar_tab(int i) { g_tab = i; g_sel = 0; g_scroll = 0; g_pant = (Pantalla)i; }

static int lista_total() {
    switch (g_pant) {
        case P_PERSONAJES: rebuild_pjs_f(); return (int)g_pjs_f.size();
        case P_MODS: recalcular_mods_lista(); return (int)g_lista_mods.size();
        case P_STAGES: recalcular_stages_lista(); return (int)g_lista_stages.size();
        case P_HUD: recalcular_hud_lista(); return (int)g_lista_hud.size();
        case P_PERFILES: return (int)workspaces.size();
        case P_CHAR: return 9;   // 8 slots + fila de efectos
        case P_SLOT: { int n = 0; for (auto& m : mods) if (m.slots.count({g_pj_actual, g_slot_actual})) n++; return n + 1; }
        case P_EFECTOS: return (int)efectos_de(g_pj_actual).size();
        case P_PLUGINS: g_plugs = listar_plugins_todos(); return (int)g_plugs.size();
        case P_GB: return (int)g_gb.size();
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
    } else if (g_pant == P_STAGES || g_pant == P_HUD) {
        if (g_pant == P_STAGES) recalcular_stages_lista(); else recalcular_hud_lista();
        const vector<int>& L = (g_pant == P_STAGES) ? g_lista_stages : g_lista_hud;
        if (idx < (int)L.size()) {
            int mi = L[idx];
            if (marcados.count(mi)) marcados.erase(mi); else marcados.insert(mi);
            cambios = true;
        }
    } else if (g_pant == P_PERFILES) {
        if (idx < (int)workspaces.size()) { cargar_ws(workspaces[idx].first); avisar((g_idioma == L_ES ? "Editando '" : "Editing '") + ws_editando + "'."); }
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
    } else if (g_pant == P_PLUGINS) {
        if (idx >= 0 && idx < (int)g_plugs.size()) {
            bool estaba = g_plugs[idx].activo;
            bool ok = toggle_plugin(g_plugs[idx]);
            if (ok) avisar(g_idioma == L_ES ? (estaba ? "Plugin desactivado." : "Plugin activado.")
                                            : (estaba ? "Plugin disabled." : "Plugin enabled."));
            else avisar(g_idioma == L_ES ? "No pude mover el plugin." : "Could not move the plugin.");
            g_plugs = listar_plugins_todos();
        }
    }
}

static void accion_boton(int id) {
    switch (id) {
        case BTN_LANG_ES: g_idioma = L_ES; guardar_idioma(); break;
        case BTN_LANG_EN: g_idioma = L_EN; guardar_idioma(); break;
        case BTN_SONIDO: g_sonido = !g_sonido; guardar_sonido(); if (g_sonido) tick(1500, 12); break;
        case BTN_GB_FOTO: {
            int mi = -1;
            if (g_pant == P_MODS && g_sel < (int)g_lista_mods.size()) mi = g_lista_mods[g_sel];
            else if (g_pant == P_STAGES && g_sel < (int)g_lista_stages.size()) mi = g_lista_stages[g_sel];
            else if (g_pant == P_HUD && g_sel < (int)g_lista_hud.size()) mi = g_lista_hud[g_sel];
            if (mi >= 0) abrir_gb(mi);
            break;
        }
        case BTN_UPDATE: flujo_update(); break;
        case BTN_GUARDAR: guardar_ui(); break;
        case BTN_SMASH:
            if (cambios) guardar_ui();
            if (ws_activo != ws_editando) { activar_ws(ws_editando); avisar((g_idioma == L_ES ? "Smash cargara '" : "Smash will load '") + ws_editando + "'."); }
            { Result rc = appletRequestLaunchApplication(0x01006A800016E000ULL, NULL);
              if (R_FAILED(rc)) avisar(g_idioma == L_ES ? "Guardado. Abre Smash tu mismo (no puedo lanzarlo desde aqui)." : "Saved. Open Smash yourself (can't launch it from here)."); }
            break;
        case BTN_USER_PREV: case BTN_USER_NEXT:
            if (usuarios.size() > 1) {
                int nu = (u_sel + (id == BTN_USER_NEXT ? 1 : (int)usuarios.size() - 1)) % (int)usuarios.size();
                cargar_usuario(nu); recalcular_pjs(); g_sel = 0; g_scroll = 0;
                guardar_usuario_sel();
                avisar((g_idioma == L_ES ? "Usuario: " : "User: ") + usuarios[u_sel].nombre);
            }
            break;
        case BTN_NINTENDO: avisar(cambiar_modo(false, g_idioma == L_EN)); break;
        case BTN_NEXTENDO: avisar(cambiar_modo(true, g_idioma == L_EN)); break;
        case BTN_SACAR: { int n = sacar_plugins(g_plug); avisar(std::to_string(n) + (g_idioma == L_ES ? " archivo(s) a _REVISAR_Y_BORRAR." : " file(s) moved to _REVISAR_Y_BORRAR.")); } break;
    }
}

static void fondo_pantalla(bool glow = true) {
    grad_v(0, 0, W, H, {0x14, 0x0c, 0x10, 255}, {0x05, 0x04, 0x06, 255});
    // arte de fondo (romfs:/fondo.jpg) como wallpaper, igual que en la version de PC
    if (g_fondo && g_fondo_w > 0 && g_fondo_h > 0) {
        double s = std::max((double)W / g_fondo_w, (double)H / g_fondo_h);   // cover-fit
        int dw = (int)(g_fondo_w * s), dh = (int)(g_fondo_h * s);
        SDL_Rect d{(W - dw) / 2, (H - dh) / 2, dw, dh};
        SDL_SetTextureBlendMode(g_fondo, SDL_BLENDMODE_NONE);
        SDL_RenderCopy(ren, g_fondo, nullptr, &d);
        // velo oscuro para legibilidad (mas oscuro hacia abajo, donde van las listas)
        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
        for (int y = 0; y < H; y++) {
            int a = 120 + (int)(110.0 * y / H);           // 120 (arriba) -> 230 (abajo)
            SDL_SetRenderDrawColor(ren, 0x0a, 0x06, 0x08, a);
            SDL_RenderDrawLine(ren, 0, y, W, y);
        }
    }
    if (glow) {
        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
        // glow rojo arriba-centro (halo suave)
        for (int i = 0; i < 3; i++)
            filledEllipseRGBA(ren, W / 2, (int)(H * 0.02), (int)(W * 0.44), (int)(H * 0.32), 0xe0, 0x2a, 0x24, 20);
    }
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
}

// ------------------------------------------------------------------ changelog
static vector<string> g_cl_lineas;   // notas del release (o mensaje) ya envueltas
static bool g_cl_solo_leer = false;  // true = pantalla de solo lectura (no instala)
// progreso de descarga/instalacion
static bool g_dl_activo = false;
static double g_dl_frac = 0, g_dl_ult = -1;
static int g_dl_fase = 0;             // 0 descargando, 1 instalando
static void prog_cb(double f) {       // lo llama curl via cb_xfer
    if (f - g_dl_ult < 0.01 && f < 0.999) return;   // throttle de render
    g_dl_ult = f; g_dl_frac = f; g_dirty = true; render();
}
static void dibujar_progreso() {
    if (!g_dl_activo) return;
    int w = 580, h = 160, x = (W - w) / 2, y = (H - h) / 2;
    sombra(x, y, w, h, 0); rbox(x, y, w, h, 14, C_PANEL2); rborde(x, y, w, h, 14, C_ORO);
    string t = (g_dl_fase == 0) ? (g_idioma == L_ES ? "Descargando actualizacion..." : "Downloading update...")
                                : (g_idioma == L_ES ? "Instalando..." : "Installing...");
    texto(f_med, t, x + w / 2, y + 26, C_TXT, 1);
    int bx = x + 30, by = y + 76, bw = w - 60, bh = 28;
    rbox(bx, by, bw, bh, 8, C_PANEL);
    int fill = (g_dl_fase == 1) ? bw : (int)(bw * g_dl_frac);
    if (fill > 2) roundedBoxRGBA(ren, bx, by, bx + fill, by + bh, 8, C_VERDE.r, C_VERDE.g, C_VERDE.b, 255);
    rborde(bx, by, bw, bh, 8, C_BORDE);
    char pct[16]; snprintf(pct, sizeof pct, "%d%%", g_dl_fase == 1 ? 100 : (int)(g_dl_frac * 100));
    texto(f_sml, pct, x + w / 2, by + bh + 12, C_SUAVE, 1);
}
static vector<string> envolver(TTF_Font* f, const string& s, int maxw) {
    vector<string> out;
    size_t ini = 0;
    for (size_t i = 0; i <= s.size(); i++) {
        if (i == s.size() || s[i] == '\n') {
            string linea = s.substr(ini, i - ini);
            ini = i + 1;
            string cur, word;
            auto flush = [&]() {
                if (word.empty()) return;
                string t = cur.empty() ? word : cur + " " + word;
                if (ancho_texto(f, t) <= maxw) cur = t;
                else { if (!cur.empty()) out.push_back(cur); cur = word; }
                word.clear();
            };
            for (char c : linea) { if (c == ' ' || c == '\t') flush(); else word += c; }
            flush();
            out.push_back(cur);   // puede ser "" (linea en blanco) -> separador
        }
    }
    return out;
}
static void pant_gb() {
    string mn = (g_gb_mod >= 0 && g_gb_mod < (int)mods.size()) ? mods[g_gb_mod].nombre : "";
    texto(f_sml, (g_idioma == L_ES ? "Foto desde GameBanana para:" : "GameBanana image for:"), 40, Y_LISTA + 2, C_SUAVE, 0);
    texto(f_med, recorta(f_med, mn, W - 80), 40, Y_LISTA + 26, C_TXT, 0);
    int base = Y_LISTA + 70;
    if (!g_gb_estado.empty()) {
        texto(f_med, recorta(f_med, g_gb_estado, W - 80), 40, base, C_ORO, 0);
        base += 38;
    }
    if (g_gb_buscando) {   // spinner dorado girando mientras el hilo busca
        int cx = W / 2, cy = (base + (Y_FOOT - 70)) / 2, rad = 30;
        double a0 = fmod(SDL_GetTicks() * 0.36, 360.0);
        for (int r = rad - 2; r <= rad + 2; r++) {         // anillo tenue de fondo
            aacircleRGBA(ren, cx, cy, r, C_ORO.r, C_ORO.g, C_ORO.b, 36);
        }
        for (int r = rad - 2; r <= rad + 2; r++) {         // arco brillante que rota
            arcRGBA(ren, cx, cy, r, (int)a0, (int)a0 + 110, C_ORO.r, C_ORO.g, C_ORO.b, 255);
        }
        // la lista esta vacia durante la busqueda; el footer se sigue dibujando abajo
    }
    int fv = (Y_FOOT - 70 - base) / FILA; if (fv < 1) fv = 1;
    if (g_sel < g_scroll) g_scroll = g_sel;
    if (g_sel >= g_scroll + fv) g_scroll = g_sel - fv + 1;
    if (g_scroll < 0) g_scroll = 0;
    SDL_Rect cl{0, base, W, Y_FOOT - 70 - base}; SDL_RenderSetClipRect(ren, &cl);
    for (int i = 0; i <= fv && g_scroll + i < (int)g_gb.size(); i++) {
        int idx = g_scroll + i; bool sel = idx == g_sel;
        int y = base + i * FILA - g_scroll_off;
        if (sel) { para_grad(16, y, W - 60, FILA - 4, 9, C_SEL_A, C_SEL_B); para(16, y, marca_w(), FILA - 4, 6, C_ORO); }
        else { para(16, y, W - 60, FILA - 4, 9, C_PANEL); para_borde(16, y, W - 60, FILA - 4, 9, C_BORDE); }
        texto(f_med, recorta(f_med, g_gb[idx].nombre, W - 130), 40, y + dy_fila(f_med), sel ? C_TXT : C_SUAVE, 0);
        hit(16, y, W - 60, FILA - 4, HK_ROW, idx);
    }
    SDL_RenderSetClipRect(ren, nullptr);
    if (!g_gb_autor.empty()) {
        texto(f_sml, (g_idioma == L_ES ? "Autor: " : "Author: ") + g_gb_autor, 40, Y_FOOT - 62, C_VERDE, 0);
        if (!g_gb_desc.empty()) texto(f_sml, recorta(f_sml, g_gb_desc, W - 80), 40, Y_FOOT - 40, C_SUAVE, 0);
    }
    dibujar_footer(g_idioma == L_ES ? "A  usar esta foto      B  volver      R3  buscar otro nombre"
                                    : "A  use this image      B  back      R3  search another name");
}
static void pant_changelog() {
    string tit = g_cl_solo_leer ? (g_idioma == L_ES ? "AVISO" : "NOTICE")
                                : (g_idioma == L_ES ? "NOVEDADES " : "WHAT'S NEW ") + g_upd.tag;
    texto(f_tab, tit, 30, Y_LISTA - 6, C_ORO, 0);
    int base = Y_LISTA + 34, lh = 26;
    int vis = (Y_FOOT - 8 - base) / lh;
    for (int i = 0; i < vis && g_scroll + i < (int)g_cl_lineas.size(); i++)
        texto(f_med, recorta(f_med, g_cl_lineas[g_scroll + i], W - 80), 32, base + i * lh, C_TXT, 0);
    int total = (int)g_cl_lineas.size();
    if (total > vis) {
        int tx = W - 22, th = std::max(24, vis * lh * vis / total);
        int ty = base + (vis * lh - th) * g_scroll / std::max(1, total - vis);
        box(tx, base, 5, vis * lh, C_PANEL2); rbox(tx, ty, 5, th, 2, C_BORDE);
    }
    if (g_cl_solo_leer)
        dibujar_footer(g_idioma == L_ES ? "B  volver      (flechas: desplazar)" : "B  back      (arrows: scroll)");
    else
        dibujar_footer(g_idioma == L_ES ? "A  descargar e instalar      B  cancelar      (flechas: desplazar)"
                                        : "A  download & install      B  cancel      (arrows: scroll)");
}

// Overlay modal para elegir el slot destino al cambiar una skin de slot.
static void dibujar_pick_slot() {
    bool es = (g_idioma == L_ES);
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(ren, 0, 0, 0, 175);
    SDL_Rect full{0, 0, W, H}; SDL_RenderFillRect(ren, &full);
    int pw = 824, ph = 320, px = (W - pw) / 2, py = (H - ph) / 2;
    sombra(px, py, pw, ph, 16);
    para_grad(px, py, pw, ph, 16, C_PANEL, C_PAR);
    para_borde(px, py, pw, ph, 16, C_ORO);
    string nom = (g_pick_mi >= 0 && g_pick_mi < (int)mods.size()) ? mods[g_pick_mi].nombre : string();
    texto(f_med, es ? "Mover la skin a que slot:" : "Move the skin to which slot:", px + 30, py + 24, C_ORO, 0);
    texto(f_sml, recorta(f_sml, nom, pw - 60), px + 30, py + 62, C_SUAVE, 0);
    auto occ = ocupacion();
    int cw = 182, ch = 72, gap = 16, gx = px + 30, gy = py + 104;
    for (int s = 0; s < 8; s++) {
        int col = s % 4, row = s / 4;
        int x = gx + col * (cw + gap), y = gy + row * (ch + gap);
        bool sel = s == g_pick_slot, actual = s == g_slot_actual, ocupado = !occ[{g_pj_actual, s}].empty();
        if (sel) { sombra(x, y, cw, ch, 10); para_grad(x, y, cw, ch, 10, C_SEL_A, C_SEL_B); para_borde(x, y, cw, ch, 10, C_ORO); }
        else para(x, y, cw, ch, 10, ocupado ? C_PAR : C_PANEL);
        char cc[8]; snprintf(cc, sizeof cc, "C%02d", s);
        texto(f_med, cc, x + cw / 2, y + 12, C_TXT, 1);
        const char* et = actual ? (es ? "actual" : "current") : (ocupado ? (es ? "ocupado" : "taken") : (es ? "libre" : "free"));
        texto(f_sml, et, x + cw / 2, y + 44, actual ? C_ORO : (ocupado ? C_SUAVE : C_VERDE), 1);
    }
    texto(f_sml, es ? "A  elegir       B  cancelar       (flechas / stick para moverte)"
                    : "A  choose       B  cancel       (d-pad / stick to move)", px + 30, py + ph - 34, C_SUAVE, 0);
}

// Overlay con spinner mientras se copia la skin (cambiar de slot / dejar 1 slot).
static void dibujar_cargando() {
    bool es = (g_idioma == L_ES);
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(ren, 0, 0, 0, 175);
    SDL_Rect full{0, 0, W, H}; SDL_RenderFillRect(ren, &full);
    int pw = 620, ph = 210, px = (W - pw) / 2, py = (H - ph) / 2;
    sombra(px, py, pw, ph, 16);
    para_grad(px, py, pw, ph, 16, C_PANEL, C_PAR);
    para_borde(px, py, pw, ph, 16, C_ORO);
    const char* t = (g_op_tipo == 1) ? (es ? "Cambiando la skin de slot..." : "Changing the skin's slot...")
                                      : (es ? "Dejando la skin en 1 slot..." : "Keeping the skin on 1 slot...");
    texto(f_med, t, W / 2, py + 44, C_TXT, 1);
    // barra de progreso en tiempo real
    int bx = px + 40, by = py + 104, bw = pw - 80, bh = 30;
    para(bx, by, bw, bh, 8, {0x0d, 0x08, 0x0a, 255});
    double f = (g_carga_total > 0) ? (double)g_carga_hechos / g_carga_total : 0.0;
    if (f < 0) f = 0; if (f > 1) f = 1;
    int fill = (int)(bw * f);
    if (fill > 0) para(bx, by, fill, bh, 8, C_ORO);
    para_borde(bx, by, bw, bh, 8, C_BORDE);
    char pct[80];
    if (g_carga_total > 0) snprintf(pct, sizeof pct, "%d%%   (%d / %d %s)", (int)(f * 100 + 0.5), g_carga_hechos, g_carga_total, es ? "archivos" : "files");
    else snprintf(pct, sizeof pct, "%s", es ? "preparando..." : "preparing...");
    texto(f_sml, pct, W / 2, by + bh + 14, C_SUAVE, 1);
}

// Callback de progreso: pinta un frame liviano (fondo + barra) tras cada archivo copiado.
// Es sincrono (mismo hilo que la copia), asi que no hay acceso concurrente a la SD.
static void prog_carga(int done, int total) {
    g_carga_hechos = done; g_carga_total = total;
    Uint32 now = SDL_GetTicks();
    if (done < total && now - g_carga_ult < 33) return;   // ~30 fps (pero el ultimo archivo siempre pinta)
    g_carga_ult = now;
    fondo_pantalla();
    dibujar_header();
    dibujar_cargando();
    SDL_RenderPresent(ren);
}

static void render() {
    g_hits.clear();
    fondo_pantalla();
    dibujar_header();
    dibujar_status();
    dibujar_tabs();
    // transicion al cambiar de pantalla: el contenido entra deslizandose desde la derecha
    Uint32 te = SDL_GetTicks() - g_trans_t;
    int sldx = 0;
    if (te < 210) { double p = te / 210.0; p = 1.0 - (1.0 - p) * (1.0 - p); sldx = (int)(32 * (1.0 - p) + 0.5); }
    SDL_Rect vp{sldx, 0, W, H};
    if (sldx) SDL_RenderSetViewport(ren, &vp);
    if (g_pant != P_PLUGINS && g_pant != P_PERSONAJES) panel_lista();
    switch (g_pant) {
        case P_PERSONAJES: pant_personajes(); break;
        case P_STAGES: pant_stages(); break;
        case P_HUD: pant_hud(); break;
        case P_MODS: pant_mods(); break;
        case P_PERFILES: pant_perfiles(); break;
        case P_PLUGINS: pant_plugins(); break;
        case P_CHAR: pant_char(); break;
        case P_SLOT: pant_slot(); break;
        case P_EFECTOS: pant_efectos(); break;
        case P_CHANGELOG: pant_changelog(); break;
        case P_GB: pant_gb(); break;
    }
    if (sldx) SDL_RenderSetViewport(ren, nullptr);
    dibujar_progreso();   // overlay de descarga/instalacion (si esta activo)
    Uint32 dt = SDL_GetTicks() - g_trans_t;   // fundido rapido al cambiar de pantalla
    if (dt < 180) {
        int a = (int)(150 * (1.0 - dt / 180.0));
        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(ren, 0, 0, 0, a);
        SDL_Rect full{0, 0, W, H};
        SDL_RenderFillRect(ren, &full);
    }
    if (g_pick_dest) dibujar_pick_slot();   // selector de slot destino (encima de todo)
    if (g_cargando) dibujar_cargando();     // pantalla de carga mientras copia
    SDL_RenderPresent(ren);
}

// Busca/instala actualizaciones. Primer toque: consulta. Segundo toque (si hay): instala.
// Consulta GitHub; si hay version nueva abre la pantalla de novedades (changelog).
// muestra un texto largo en la pantalla de solo lectura (para errores/diagnostico)
static void mostrar_aviso_largo(const string& titulo_ignorado, const string& cuerpo) {
    g_cl_solo_leer = true;
    g_cl_lineas = envolver(f_med, cuerpo, W - 80);
    g_pant = P_CHANGELOG; g_sel = 0; g_scroll = 0;
}
static void flujo_update() {
    bool es = (g_idioma == L_ES);
    avisar(es ? "Buscando actualizacion..." : "Checking for updates...");
    render();       // mostrar el aviso antes de bloquear por la consulta
    g_upd = buscar_update(REPO_API, VER_APP);
    if (!g_upd.ok) {
        mostrar_aviso_largo("", (es ? "No pude consultar GitHub.\n\nDetalle:\n" : "Couldn't reach GitHub.\n\nDetails:\n") + g_red_err);
        return;
    }
    if (!g_upd.hay) { avisar(es ? ("Estas en la ultima version (" + string(VER_APP) + ").")
                                : ("You're on the latest version (" + string(VER_APP) + ").")); return; }
    if (g_upd.url.empty()) { avisar(es ? ("Hay " + g_upd.tag + " pero no encontre el .nro.")
                                       : ("There's " + g_upd.tag + " but I couldn't find the .nro.")); return; }
    // hay actualizacion -> mostrar changelog
    string notas = g_upd.body;
    if (notas.empty()) notas = es ? "(el release no trae notas)" : "(the release has no notes)";
    g_cl_solo_leer = false;
    g_cl_lineas = envolver(f_med, notas, W - 80);
    g_upd_pend = true;
    g_pant = P_CHANGELOG; g_sel = 0; g_scroll = 0;
}
// Descarga e instala la actualizacion, con barra de progreso.
static void instalar_update_ui() {
    bool es = (g_idioma == L_ES);
    g_prog_cb = prog_cb;
    g_dl_activo = true; g_dl_frac = 0; g_dl_ult = -1; g_dl_fase = 0;
    render();   // mostrar la barra antes de bloquear
    int res = instalar_update(g_upd.url, RUTA_NRO);   // cb_xfer -> prog_cb -> render (actualiza la barra)
    g_dl_fase = 1; g_dl_frac = 1; render();            // fase "instalando"
    g_dl_activo = false; g_prog_cb = nullptr;
    g_upd_pend = false;
    if (res == UPD_OK) {
        g_pant = P_PLUGINS; g_sel = 0; g_scroll = 0;
        mostrar_aviso_largo("", (es ? ("Listo: " + g_upd.tag + ". Cierra y reabre la app.\n\nActualizado en:\n")
                                     : ("Done: " + g_upd.tag + ". Close and reopen the app.\n\nUpdated at:\n")) + RUTA_NRO);
    } else if (res == UPD_PENDIENTE) {
        g_pant = P_PLUGINS; g_sel = 0; g_scroll = 0;
        mostrar_aviso_largo("", es
            ? ("Descargada: " + g_upd.tag + ".\n\nCierra la app y vuelve a abrirla: se\ntermina de instalar sola al arrancar.")
            : ("Downloaded: " + g_upd.tag + ".\n\nClose the app and open it again: it\nfinishes installing on the next launch."));
    } else {
        mostrar_aviso_largo("", (es ? "No pude instalar la actualizacion.\n\nDetalle:\n" : "Couldn't install the update.\n\nDetails:\n") + g_red_err);
    }
}

int main(int argc, char** argv) {
    // Usa la ruta REAL desde la que el loader lanzo este .nro (no una fija), para
    // actualizar el archivo que el usuario realmente abre, este donde este.
    if (argc >= 1 && argv && argv[0]) {
        string a = argv[0];
        if (a.find(".nro") != string::npos) {
            if (a.rfind("sdmc:/", 0) != 0 && !a.empty() && a[0] == '/') a = "sdmc:" + a;  // "/switch/.." -> "sdmc:/switch/.."
            struct stat st;
            if (stat(a.c_str(), &st) == 0 && (long)st.st_size > 500000) RUTA_NRO = a;
        }
    }
    if (aplicar_update_pendiente(RUTA_NRO)) return 0;   // habia update descargada: la aplica y relanza la nueva
    romfsInit();
    SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO);
    TTF_Init();
    SDL_Window* win = SDL_CreateWindow("UMC", 0, 0, W, H, 0);
    ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
    IMG_Init(IMG_INIT_JPG | IMG_INIT_PNG | IMG_INIT_WEBP);
    { SDL_AudioSpec want; SDL_zero(want); want.freq = 32000; want.format = AUDIO_S16SYS; want.channels = 1; want.samples = 512;
      g_audio = SDL_OpenAudioDevice(nullptr, 0, &want, nullptr, 0); if (g_audio) SDL_PauseAudioDevice(g_audio, 0); }
    g_sonido = leer_sonido();
    f_big = TTF_OpenFont("romfs:/bebas.ttf", 42);   // Bebas Neue (condensada, estilo Smash)
    f_tab = TTF_OpenFont("romfs:/bebas.ttf", 27);
    f_med = TTF_OpenFont("romfs:/saira.ttf", 24);   // Saira Condensed (cuerpo)
    f_sml = TTF_OpenFont("romfs:/saira.ttf", 19);
    if (!f_big) f_big = TTF_OpenFont("romfs:/font_bold.ttf", 30);   // respaldo
    if (!f_tab) f_tab = TTF_OpenFont("romfs:/font_bold.ttf", 24);
    if (!f_med) f_med = TTF_OpenFont("romfs:/font_bold.ttf", 21);
    if (!f_sml) f_sml = TTF_OpenFont("romfs:/font.ttf", 18);
    for (TTF_Font* f : {f_big, f_tab, f_med, f_sml}) if (f) {
        TTF_SetFontHinting(f, TTF_HINTING_LIGHT);
        TTF_SetFontKerning(f, 1);
    }
    g_fondo = cargar_img("romfs:/fondo.jpg", &g_fondo_w, &g_fondo_h);
    g_logo = cargar_img("romfs:/logo.png", &g_logo_w, &g_logo_h);

    padConfigureInput(1, HidNpadStyleSet_NpadStandard);
    PadState pad; padInitializeDefault(&pad);
    hidInitializeTouchScreen();
    srand((unsigned)time(nullptr));
    cargar_idioma();
    cargar_favs();

    bool datos_ok = false;
    cargar_usuarios();
    if (!usuarios.empty()) {
        cargar_mods(nullptr);
        cargar_usuario(0);
        // recordar el ultimo usuario que se uso (sin IDs fijos)
        string guard = leer(string(ROOT) + "switch/UltimateModChanger/usuario.txt");
        if (!guard.empty())
            for (size_t i = 0; i < usuarios.size(); i++)
                if (usuarios[i].carpeta.find(guard) != string::npos) { cargar_usuario((int)i); break; }
        recalcular_pjs();
        datos_ok = true;
        if (!revisar_plugins().empty()) avisar(g_idioma == L_ES ? "OJO: hay archivos raros en Plugins que pueden botar el juego." : "Heads up: odd files in Plugins may crash the game.");
    }

    int tx0 = 0, ty0 = 0, cy_prev = 0; long pos0 = 0; bool drag = false, touching = false;
    int sel_ant = g_sel, pant_ant = g_pant;   // para el tick de navegacion
    bool frenado = false;                      // true si el toque actual sirvio para frenar una inercia
    static int rep = 0;

    // ---- pantalla de inicio "toca para empezar" ----
    {
        bool es = (g_idioma == L_ES);
        Uint32 t0 = SDL_GetTicks();
        bool primero = true;   // ignora un toque/boton que venga arrastrado del arranque
        while (appletMainLoop()) {
            padUpdate(&pad);
            u64 kd = padGetButtonsDown(&pad);
            HidTouchScreenState ts;
            bool toque = (hidGetTouchScreenStates(&ts, 1) && ts.count > 0);
            Uint32 el = SDL_GetTicks() - t0;
            if (!primero && el > 250 && (kd || toque)) { son_ok(); break; }   // cualquier boton o toque entra
            primero = false;
            double fade = el < 450 ? (double)el / 450.0 : 1.0;
            fondo_pantalla(false);   // sin el halo rojo superior (chocaba con el logo)
            int lsz = 240;
            if (g_logo) {
                SDL_SetTextureAlphaMod(g_logo, (Uint8)(255 * fade));
                SDL_Rect d{ (W - lsz) / 2, 120, lsz, lsz };
                SDL_RenderCopy(ren, g_logo, nullptr, &d);
                SDL_SetTextureAlphaMod(g_logo, 255);
            }
            Col fondo = { 0x12, 0x0b, 0x0e, 255 };
            texto(f_big, "ULTIMATE MOD CHANGER", W / 2, 388, mezcla(fondo, C_ORO, fade), 1);
            texto(f_med, es ? "Gestor de mods  -  Smash Ultimate" : "Mod manager  -  Smash Ultimate",
                  W / 2, 438, mezcla(fondo, C_SUAVE, fade), 1);
            double pulse = 0.35 + 0.65 * (0.5 + 0.5 * sin(SDL_GetTicks() / 360.0));   // latido suave
            texto(f_tab, es ? "Pulsa A o toca la pantalla para empezar" : "Press A or tap the screen to start",
                  W / 2, 566, mezcla(fondo, C_TXT, pulse * fade), 1);
            SDL_RenderPresent(ren);
            svcSleepThread(16000000ULL);
        }
        g_last_ms = 0;   // reinicia el reloj de la fisica del touch
    }

    while (appletMainLoop()) {
        padUpdate(&pad);
        u64 kd = padGetButtonsDown(&pad);
        u64 kh = padGetButtons(&pad);
        if (kd) g_rest = false;    // cualquier boton fisico retoma el encuadre normal tras un scroll tactil

        // consumir el resultado de la busqueda asincrona de GameBanana (si el hilo termino)
        if (g_gb_listo.exchange(false)) {
            string q;
            { std::lock_guard<std::mutex> lk(g_gb_mtx); g_gb = std::move(g_gb_tmp); g_red_err = g_gb_err_tmp; q = g_gb_q; }
            if (!g_gb.empty()) g_gb_estado = "";
            else if (!g_red_err.empty()) g_gb_estado = (g_idioma == L_ES ? "Error de red: " : "Network error: ") + g_red_err;
            else g_gb_estado = (g_idioma == L_ES ? "Sin resultados para \"" + q + "\". R3 para editar el nombre."
                                                 : "No results for \"" + q + "\". R3 to edit the name.");
            g_sel = 0; g_scroll = 0; g_dirty = true;
        }

        if (g_pick_dest) {   // selector de slot destino abierto: consume la entrada aqui
            bool es = (g_idioma == L_ES);
            if (kd & HidNpadButton_AnyLeft)  { g_pick_slot = (g_pick_slot + 7) % 8; g_dirty = true; }
            if (kd & HidNpadButton_AnyRight) { g_pick_slot = (g_pick_slot + 1) % 8; g_dirty = true; }
            if (kd & HidNpadButton_AnyUp)    { g_pick_slot = (g_pick_slot + 4) % 8; g_dirty = true; }
            if (kd & HidNpadButton_AnyDown)  { g_pick_slot = (g_pick_slot + 4) % 8; g_dirty = true; }
            if (kd & HidNpadButton_B) { g_pick_dest = false; g_dirty = true; }
            if (kd & HidNpadButton_A) {
                if (g_pick_slot == g_slot_actual) avisar(es ? "La skin ya esta en ese slot." : "The skin is already on that slot.");
                else {
                    int to = g_pick_slot; g_pick_dest = false;
                    if (g_pick_mi >= 0 && g_pick_mi < (int)mods.size())
                        ejecutar_op_slot(1, mods[g_pick_mi].nombre, g_slot_actual, to);
                }
                g_dirty = true;
            }
            if (g_dirty) { render(); g_dirty = false; }
            svcSleepThread(16000000ULL);
            continue;
        }

        if (g_gb_buscando) g_dirty = true;   // anima el spinner mientras busca

        if (!datos_ok) {
            fondo_pantalla(); dibujar_header();
            texto(f_med, T(S_NOCONFIG1), 40, 200, C_TXT, 0);
            texto(f_med, T(S_NOCONFIG2), 40, 244, C_SUAVE, 0);
            texto(f_med, T(S_QUIT), 40, 300, C_ORO, 0);
            SDL_RenderPresent(ren);
            if (kd & HidNpadButton_Plus) break;
            svcSleepThread(60000000ULL);
            continue;
        }

        int total = lista_total();
        u64 dirs = HidNpadButton_AnyUp | HidNpadButton_AnyDown;
        u64 kdir = kd;
        if (kh & dirs) { rep++; if (rep > 18 && rep % 3 == 0) kdir |= (kh & dirs); } else rep = 0;

        // transicion touch -> flechas: congela el scroll en fila entera y pone la seleccion en lo visible,
        // asi la flecha mueve la SELECCION y no arrastra toda la lista (salvo en los extremos)
        if ((kdir & dirs) && (g_touch_scroll || g_rest || g_scroll_off != 0)) {
            g_touch_scroll = false; g_rest = false; g_fling = 0;
            if (g_pant == P_PERSONAJES) {
                if (g_scroll_off > (TILE_H + GAPY) / 2) g_scroll++;
                g_scroll_off = 0;
                int selrow = g_sel / GCOLS;
                if (selrow < g_scroll)              g_sel = g_scroll * GCOLS + (g_sel % GCOLS);
                else if (selrow >= g_scroll + GROWS) g_sel = (g_scroll + GROWS - 1) * GCOLS + (g_sel % GCOLS);
            } else {
                if (g_scroll_off > FILA / 2) g_scroll++;
                g_scroll_off = 0;
                int fv = filas_visibles();
                if (g_sel < g_scroll)            g_sel = g_scroll;
                else if (g_sel >= g_scroll + fv) g_sel = g_scroll + fv - 1;
            }
            if (total) { if (g_sel < 0) g_sel = 0; if (g_sel >= total) g_sel = total - 1; }
        }

        if (g_pant == P_CHANGELOG) {    // desplazar las notas
            int lh = 26, base = Y_LISTA + 34, vis = (Y_FOOT - 8 - base) / lh;
            int maxs = std::max(0, (int)g_cl_lineas.size() - vis);
            if (kdir & HidNpadButton_AnyDown) { if (g_scroll < maxs) g_scroll++; g_dirty = true; }
            if (kdir & HidNpadButton_AnyUp) { if (g_scroll > 0) g_scroll--; g_dirty = true; }
        } else if (g_pant == P_PERSONAJES) {   // navegacion 2D en la grilla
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
        if (kd & HidNpadButton_A) {
            son_ok();
            if (g_pant == P_CHANGELOG) { if (!g_cl_solo_leer) instalar_update_ui(); }
            else if (g_pant == P_GB) { gb_usar(g_sel); }
            else if (total) activar_fila(g_sel);
            g_dirty = true;
        }
        if (kd & HidNpadButton_B) {
            son_back();
            if (g_pant == P_CHANGELOG) { g_pant = P_PLUGINS; g_upd_pend = false; g_cl_solo_leer = false; g_sel = 0; g_scroll = 0; }
            else if (g_pant == P_GB) { g_pant = P_MODS; g_sel = 0; g_scroll = 0; }
            else if (!g_busca.empty() && (g_pant == P_PERSONAJES || g_pant == P_MODS || g_pant == P_STAGES || g_pant == P_HUD)) { g_busca.clear(); g_sel = 0; g_scroll = 0; }
            else if (g_pant == P_SLOT) { g_pant = P_CHAR; g_sel = g_slot_actual; g_scroll = 0; }
            else if (g_pant == P_CHAR) { g_pant = P_PERSONAJES; g_tab = 0; g_sel = g_pj_idx; g_scroll = 0; }
            else if (g_pant == P_EFECTOS) { g_pant = P_CHAR; g_sel = 8; g_scroll = 0; }
            g_dirty = true;
        }
        if (kd & HidNpadButton_X) {
            if (g_pant == P_MODS || g_pant == P_STAGES || g_pant == P_HUD) { g_solo_activos = !g_solo_activos; g_sel = 0; g_scroll = 0; }
            else if (g_pant == P_PERSONAJES) { g_filtro = (g_filtro + 1) % 4; g_sel = 0; g_scroll = 0; }
            else if (g_pant == P_PERFILES && g_sel < (int)workspaces.size()) {   // restaurar respaldo del perfil seleccionado
                string nom = workspaces[g_sel].first;
                string fecha = restaurar_ultimo_respaldo(nom);
                if (fecha.empty()) avisar(g_idioma == L_ES ? ("Sin respaldos de '" + nom + "'.") : ("No backups for '" + nom + "'."));
                else avisar(g_idioma == L_ES ? ("Restaure '" + nom + "' del respaldo " + fecha + ".") : ("Restored '" + nom + "' from backup " + fecha + "."));
            }
            else if (g_pant == P_PLUGINS) {   // dock: cambiar modo online sin tocar
                bool next = modo_actual().find("NEXTENDO") == string::npos;
                avisar(cambiar_modo(next, g_idioma == L_EN));
            } else if (g_pant == P_CHAR && g_sel < 8) {   // resolver choque en 1 toque
                auto occ = ocupacion();
                auto& v = occ[{g_pj_actual, g_sel}];
                if (v.size() > 1) {
                    for (size_t k = 1; k < v.size(); k++) marcados.erase(v[k]);
                    cambios = true;
                    avisar(g_idioma == L_ES ? "Choque resuelto: dejé 1 skin." : "Clash resolved: kept 1 skin.");
                }
            } else if (g_pant == P_SLOT) {   // mover esta skin a otro slot
                cambiar_slot_abrir();
            }
            g_dirty = true;
        }
        if (kd & HidNpadButton_Y) {
            if (g_pant == P_PERSONAJES) {
                random_loadout();
            } else if (g_pant == P_MODS) {
                int n = resolver_todos_choques();
                avisar(g_idioma == L_ES ? (n ? "Choques resueltos: deje 1 skin en " + std::to_string(n) + " caso(s)." : "No habia choques.")
                                        : (n ? "Clashes resolved: kept 1 skin in " + std::to_string(n) + " case(s)." : "No clashes found."));
            } else if (g_pant == P_PERFILES && total) {
                cargar_ws(workspaces[g_sel].first);
                avisar(g_idioma == L_ES ? (activar_ws(ws_editando) ? "Smash cargara '" + ws_editando + "'." : "No pude activar.") : (activar_ws(ws_editando) ? "Smash will load '" + ws_editando + "'." : "Could not activate."));
            } else if (g_pant == P_CHAR) {
                for (size_t i = 0; i < mods.size(); i++)
                    if (mods[i].slots.count({g_pj_actual, g_sel})) marcados.erase((int)i);
                cambios = true;
            } else if (g_pant == P_SLOT) {
                dejar_un_slot_ui();
            } else if (g_pant == P_PLUGINS) {   // dock: sacar los problemas sin tocar
                if (!g_plug.empty()) {
                    int n = sacar_plugins(g_plug);
                    avisar(std::to_string(n) + (g_idioma == L_ES ? " archivo(s) a _REVISAR_Y_BORRAR." : " file(s) moved to _REVISAR_Y_BORRAR."));
                    g_plug = revisar_plugins(); g_plugs = listar_plugins_todos();
                }
            }
            g_dirty = true;
        }
        if (kd & HidNpadButton_StickL) {   // grilla: favorito  /  listas: cambiar orden
            if (g_pant == P_PERSONAJES && g_sel < (int)g_pjs_f.size()) {
                string pj = g_pjs_f[g_sel];
                if (g_favs.count(pj)) g_favs.erase(pj); else g_favs.insert(pj);
                guardar_favs(); g_sel = 0; g_scroll = 0;
            } else if (g_pant == P_MODS || g_pant == P_STAGES || g_pant == P_HUD) {
                g_orden = (g_orden + 1) % 3;
                const char* es[] = {"Orden: original", "Orden: nombre A-Z", "Orden: nombre Z-A"};
                const char* en[] = {"Order: original", "Order: name A-Z", "Order: name Z-A"};
                avisar(g_idioma == L_ES ? es[g_orden] : en[g_orden]);
                g_sel = 0; g_scroll = 0;
            }
            g_dirty = true;
        }
        if (kd & HidNpadButton_StickR) {   // buscar por nombre (grilla o lista de mods)
            if (g_pant == P_PERSONAJES || g_pant == P_MODS || g_pant == P_STAGES || g_pant == P_HUD) {
                g_busca = minus(pedir_texto(g_idioma == L_ES ? "Buscar por nombre" : "Search by name", g_busca));
                g_sel = 0; g_scroll = 0;
            } else if (g_pant == P_PLUGINS) {
                flujo_update();   // buscar / instalar actualizacion
            } else if (g_pant == P_GB && !g_gb_buscando) {
                string q = pedir_texto(g_idioma == L_ES ? "Buscar en GameBanana" : "Search GameBanana",
                                       g_gb_mod >= 0 ? gb_limpiar_nombre(mods[g_gb_mod].nombre) : string());
                if (!q.empty()) { g_sel = 0; g_scroll = 0; gb_lanzar_busqueda(q); }   // busca en hilo (spinner)
            }
            g_dirty = true;
        }
        if ((kd & HidNpadButton_L) || (kd & HidNpadButton_R)) {
            if (usuarios.size() > 1) accion_boton((kd & HidNpadButton_R) ? BTN_USER_NEXT : BTN_USER_PREV);
            g_dirty = true;
        }
        if (kd & HidNpadButton_Minus) { g_idioma = g_idioma == L_ES ? L_EN : L_ES; guardar_idioma(); g_dirty = true; }
        if (kd & HidNpadButton_Plus) { if (cambios) guardar_ui(); break; }

        // ---- touch con posicion continua + inercia ----
        int rowH = (g_pant == P_PERSONAJES) ? (TILE_H + GAPY) : FILA;
        int fvv  = (g_pant == P_PERSONAJES) ? GROWS
                 : (g_pant == P_SLOT || g_pant == P_EFECTOS) ? (filas_visibles() - 1) : filas_visibles();
        int spann = (g_pant == P_PERSONAJES) ? ((total + GCOLS - 1) / GCOLS) : total;
        long maxpos = (long)std::max(0, spann - fvv) * rowH;
        const double LO = 0, HI = (double)maxpos;
        // dt real del frame -> fisica independiente de los fps (misma fluidez aunque baje a 30/45)
        Uint32 now_ms = SDL_GetTicks();
        double dt = g_last_ms ? (double)(now_ms - g_last_ms) : 16.6667;
        if (dt < 1) dt = 1; if (dt > 50) dt = 50;      // acota saltos (teclado, descargas)
        g_last_ms = now_ms;
        double fr = dt / 16.6667;                       // 1.0 = un frame ideal de 60fps
        // deriva g_scroll + g_scroll_off desde la posicion sub-pixel; el sobre-scroll se pliega en el offset
        auto derivar = [&]() {
            double cpos = g_posf < LO ? LO : (g_posf > HI ? HI : g_posf);
            double over = g_posf - cpos;                         // <0 arriba, >0 abajo (rebote)
            int sc = (int)(cpos / rowH);
            g_scroll = sc;
            g_scroll_off = (int)llround(cpos - (double)sc * rowH + over);
        };
        HidTouchScreenState ts;
        if (hidGetTouchScreenStates(&ts, 1) && ts.count > 0) {
            int cx = ts.touches[0].x, cy = ts.touches[0].y;
            if (!touching) { touching = true; tx0 = cx; ty0 = cy; cy_prev = cy; drag = false; g_rest = false;
                             pos0 = (long)g_scroll * rowH + g_scroll_off;   // base del arrastre (incluye reposo sub-pixel)
                             g_posf = (double)pos0;
                             frenado = (g_touch_scroll && std::abs(g_fling) >= 1.0);   // tocar durante inercia = frenar
                             g_fling = 0; }
            else {
                if (!drag && abs(cy - ty0) > 4) drag = true;   // arranca a seguir el dedo casi al instante
                if (drag) {
                    g_touch_scroll = true; g_rest = false;
                    g_fling_pant = g_pant;                       // la inercia pertenece a esta pantalla
                    double objetivo = (double)pos0 + (double)(ty0 - cy);   // 1:1 con el dedo
                    // resistencia tipo goma al pasarse de los bordes (se mueve ~40% afuera)
                    if (objetivo < LO)      g_posf = LO - (LO - objetivo) * 0.40;
                    else if (objetivo > HI) g_posf = HI + (objetivo - HI) * 0.40;
                    else                    g_posf = objetivo;
                    double d = (double)(cy_prev - cy) / fr;      // px por frame-ideal (normalizado al tiempo real)
                    g_fling = 0.30 * g_fling + 0.70 * d;         // velocidad: responde directo al tiron (flick mas fiel)
                    if (g_fling > 190) g_fling = 190; if (g_fling < -190) g_fling = -190;
                    cy_prev = cy;
                    derivar();
                    g_dirty = true;
                }
            }
        } else {
            if (touching) {                                      // se acaba de soltar
                touching = false;
                if (!drag) {                                     // fue un tap, no un arrastre
                    if (!frenado) {                              // tap normal (si venia frenando inercia, NO abre nada)
                        int tb = hit_en(tx0, ty0, HK_TAB), bt = hit_en(tx0, ty0, HK_BTN), rw = hit_en(tx0, ty0, HK_ROW);
                        if (tb >= 0 && g_pant <= P_PLUGINS) entrar_tab(tb);
                        else if (bt >= 0) accion_boton(bt);
                        else if (rw >= 0) { g_sel = rw; activar_fila(rw); }
                    }
                    g_scroll_off = 0;
                    g_touch_scroll = false; frenado = false; g_dirty = true;
                } else {
                    // fue arrastre: casi sin "tiron". El scroll sigue al dedo 1:1 y al soltar
                    // se detiene casi donde lo dejaste (solo un hilo de inercia para que no corte seco).
                    g_fling *= 0.18;
                    if (std::abs(g_fling) < 0.6) g_fling = 0;   // levantar lento/normal = se queda quieto
                }
            }
            if (!touching && g_touch_scroll && g_pant != g_fling_pant) {
                g_touch_scroll = false; g_fling = 0; g_scroll_off = 0;   // no colar inercia a otra pantalla
            } else if (!touching && g_touch_scroll) {            // inercia + rebote (estilo iOS)
                bool fuera = (g_posf < LO || g_posf > HI);
                if (fuera) {                                     // rebote elastico hacia el borde
                    double edge = (g_posf < LO) ? LO : HI;
                    g_fling += (edge - g_posf) * 0.17 * fr;      // resorte
                    g_fling *= pow(0.68, fr);                    // amortiguacion (por tiempo real)
                    g_posf  += g_fling * fr;
                    if (std::abs(g_posf - edge) < 0.5 && std::abs(g_fling) < 0.6) { g_posf = edge; g_fling = 0; }
                    derivar(); g_dirty = true;
                } else if (std::abs(g_fling) >= 0.03) {          // resto de inercia: se asienta rapido (sin tiron largo)
                    g_posf  += g_fling * fr;
                    g_fling *= pow(0.90, fr);                    // friccion fuerte -> se detiene casi donde soltaste
                    if (g_posf < LO - 100) g_posf = LO - 100;    // tope del sobre-scroll al lanzar fuerte
                    if (g_posf > HI + 100) g_posf = HI + 100;
                    derivar(); g_dirty = true;
                } else {                                         // se detuvo: reposa sub-pixel (SIN encajar a fila)
                    g_fling = 0;
                    if (g_posf < LO) g_posf = LO; if (g_posf > HI) g_posf = HI;
                    derivar();
                    if (g_pant == P_PERSONAJES) {
                        int top = g_scroll * GCOLS, bot = (g_scroll + GROWS) * GCOLS - 1;
                        if (g_sel < top) g_sel = std::min(total - 1, top);
                        if (g_sel > bot) g_sel = std::min(total - 1, bot);
                    } else {
                        if (g_sel < g_scroll) g_sel = g_scroll;
                        if (g_sel >= g_scroll + fvv) g_sel = g_scroll + fvv - 1;
                    }
                    g_touch_scroll = false; g_rest = true; drag = false; g_dirty = true;
                }
            }
        }

        if (g_sel != sel_ant || g_pant != pant_ant) {        // tick al cambiar de opcion/pantalla
            tick(g_pant != pant_ant ? 1150 : 1500, 12);
            g_sel_t = SDL_GetTicks();                             // anima el marcador de seleccion
            if (g_pant != pant_ant) {                             // dispara el fundido y corta la inercia
                g_trans_t = SDL_GetTicks();
                g_touch_scroll = false; g_rest = false; g_fling = 0; g_scroll_off = 0;
                total = lista_total();   // la pantalla cambio: recalcula el total del NUEVO destino
                                         // (antes se recortaba g_sel con el total viejo -> al salir de un slot volvia al C00)
            }
            sel_ant = g_sel; pant_ant = g_pant;
        }
        if (SDL_GetTicks() - g_trans_t < 230 || SDL_GetTicks() - g_sel_t < 200) g_dirty = true;  // redibuja durante transicion/seleccion
        if (g_pant != P_PERSONAJES) asegurar_visible(total);   // la grilla maneja su propio scroll por filas (no mezclar con el indice lineal)
        else { if (g_sel < 0) g_sel = 0; if (total && g_sel >= total) g_sel = total - 1; }  // solo acota la seleccion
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
