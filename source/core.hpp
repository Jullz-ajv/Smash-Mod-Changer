#pragma once
// Logica de datos del Ultimate Mod Changer (sin interfaz). Reusada por la GUI SDL2.
// Ultimate Mod Changer para Switch (by Jullz)
// Port homebrew (.nro) del gestor de PC. Edita los perfiles de mods de ARCropolis directo en la consola.
//
// Reglas (iguales al programa del PC):
//  - Nunca borra nada: lo que sobra se mueve a sdmc:/ultimate/_REVISAR_Y_BORRAR
//  - Antes de escribir un perfil deja respaldo en _respaldos_gestor (compatible con el PC)

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <cctype>
#include <strings.h>
#include <ctime>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <algorithm>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>

#ifdef MOCK
#include "mock_switch.h"
#else
#include <switch.h>
#endif

#include "nombres.h"

#ifndef ROOT
#define ROOT "sdmc:/"
#endif

using std::string;
using std::vector;

static const string RUTA_MODS = string(ROOT) + "ultimate/mods";
static const string RUTA_CONFIG = string(ROOT) + "ultimate/arcropolis/config";
static const string RUTA_REVISAR = string(ROOT) + "ultimate/_REVISAR_Y_BORRAR";
static const string RUTA_SKYLINE = string(ROOT) + "atmosphere/contents/01006A800016E000/romfs/skyline";
static const u64 ID_SMASH = 0x01006A800016E000ULL;

static const char* PLUGINS_NEXTENDO[] = {"libssbu_online_deluxe.nro", "libssbu_pia_manager.nro", "libssbusync.nro",
                                         "libnx_over.nro", "libimgui_smash.nro", "libarc_network.nro", nullptr};

// ------------------------------------------------------------------ utilidades
static u32 crc32_calc(const string& s) {
    static u32 tabla[256];
    static bool lista = false;
    if (!lista) {
        for (u32 i = 0; i < 256; i++) {
            u32 c = i;
            for (int k = 0; k < 8; k++) c = (c & 1) ? (0xEDB88320u ^ (c >> 1)) : (c >> 1);
            tabla[i] = c;
        }
        lista = true;
    }
    u32 c = 0xFFFFFFFFu;
    for (unsigned char ch : s) c = tabla[(c ^ ch) & 0xFF] ^ (c >> 8);
    return c ^ 0xFFFFFFFFu;
}

// Hash40 que usa ARCropolis para guardar los mods activos de un perfil
static u64 hash_mod(const string& carpeta) {
    string ruta = "sd:/ultimate/mods/" + carpeta;
    return ((u64)ruta.size() << 32) | (u64)crc32_calc(ruta);
}

static bool existe(const string& p) {
    struct stat st;
    return stat(p.c_str(), &st) == 0;
}
static bool es_dir(const string& p) {
    struct stat st;
    return stat(p.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
}
static vector<string> listar(const string& d, bool solo_dirs) {
    vector<string> out;
    DIR* dir = opendir(d.c_str());
    if (!dir) return out;
    struct dirent* e;
    while ((e = readdir(dir))) {
        string n = e->d_name;
        if (n == "." || n == "..") continue;
        if (solo_dirs) {
#ifdef DT_DIR
            if (e->d_type == DT_DIR) { out.push_back(n); continue; }
            if (e->d_type != DT_UNKNOWN) continue;
#endif
            if (!es_dir(d + "/" + n)) continue;
        }
        out.push_back(n);
    }
    closedir(dir);
    std::sort(out.begin(), out.end(), [](const string& a, const string& b) {
        return strcasecmp(a.c_str(), b.c_str()) < 0;
    });
    return out;
}
static string leer(const string& p) {
    FILE* f = fopen(p.c_str(), "rb");
    if (!f) return "";
    string s;
    char buf[4096];
    size_t n;
    while ((n = fread(buf, 1, sizeof buf, f)) > 0) s.append(buf, n);
    fclose(f);
    return s;
}
static bool escribir(const string& p, const string& s) {
    FILE* f = fopen(p.c_str(), "wb");
    if (!f) return false;
    bool ok = fwrite(s.data(), 1, s.size(), f) == s.size();
    fflush(f);
    fclose(f);
    return ok;
}
static bool copiar(const string& a, const string& b) {
    if (!existe(a)) return false;
    return escribir(b, leer(a));
}
static void mkdirs(const string& p) {
    string acc;
    for (size_t i = 0; i < p.size(); i++) {
        acc += p[i];
        if (p[i] == '/' && acc.size() > strlen(ROOT)) mkdir(acc.c_str(), 0777);
    }
    mkdir(p.c_str(), 0777);
}
static string ahora(const char* fmt) {
    time_t t = time(nullptr);
    struct tm* lt = localtime(&t);
    char b[64];
    strftime(b, sizeof b, fmt, lt);
    return b;
}
static string minus(string s) {
    for (auto& c : s) c = (char)tolower((unsigned char)c);
    return s;
}
static string nombre_pj(const string& pj) {
    for (int i = 0; NOMBRES_PJ[i][0]; i++)
        if (pj == NOMBRES_PJ[i][0]) return NOMBRES_PJ[i][1];
    return pj;
}
static string nombre_stage(const string& id) {
    for (int i = 0; NOMBRES_STAGE[i][0]; i++)
        if (id == NOMBRES_STAGE[i][0]) return NOMBRES_STAGE[i][1];
    return id;
}
// Agrupa luchadores que comparten slots en un solo "personaje":
//   popo / nana  -> ice_climber  (Ice Climbers)
//   eflame / elight -> element   (Pyra / Mythra, la entrada combinada)
static string canon_pj(const string& p) {
    if (p == "popo" || p == "nana") return "ice_climber";
    if (p == "eflame" || p == "elight") return "element";
    return p;
}
static string corta(const string& s, size_t n) {
    if (s.size() <= n) return s;
    return s.substr(0, n - 1) + "~";
}

// JSON mínimo: lista de números  [1,2,3]
static vector<u64> json_numeros(const string& s) {
    vector<u64> out;
    u64 v = 0;
    bool en = false;
    for (char c : s) {
        if (c >= '0' && c <= '9') {
            v = v * 10 + (u64)(c - '0');
            en = true;
        } else if (en) {
            out.push_back(v);
            v = 0;
            en = false;
        }
    }
    if (en) out.push_back(v);
    return out;
}
// JSON mínimo: objeto de strings  {"a":"b","c":"d"}  (mantiene el orden)
static vector<std::pair<string, string>> json_pares(const string& s) {
    vector<std::pair<string, string>> out;
    vector<string> strs;
    string cur;
    bool en = false, esc = false;
    for (char c : s) {
        if (!en) {
            if (c == '"') { en = true; cur.clear(); }
            continue;
        }
        if (esc) { cur += c; esc = false; continue; }
        if (c == '\\') { esc = true; continue; }
        if (c == '"') { en = false; strs.push_back(cur); continue; }
        cur += c;
    }
    for (size_t i = 0; i + 1 < strs.size(); i += 2) out.push_back({strs[i], strs[i + 1]});
    return out;
}

// ------------------------------------------------------------------ datos
// categorias de HUD (bitmask en Mod::hud)
enum {
    HUD_FUENTE   = 1 << 0,   // prebuilt;/ui/font  (la letra del juego)
    HUD_OPENING  = 1 << 1,   // stream;/movie      (video de intro/opening)
    HUD_TITULO   = 1 << 2,   // ui/layout/menu/title (pantalla de inicio / press to start)
    HUD_MENUS    = 1 << 3,   // ui/layout/menu/... (CSS, online, eShop, rule select...)
    HUD_CARGA    = 1 << 4,   // ui/layout/system/... (pantallas de carga, fade)
    HUD_PARTIDA  = 1 << 5,   // ui/layout/info/... (HUD de la pelea: GAME!, daño, stocks)
    HUD_ANUNCIOS = 1 << 6,   // sound/bank/narration (voz del narrador: GAME!, K.O.)
    HUD_EFECTOS  = 1 << 7,   // effect/system (efectos de sistema: K.O. screen, etc.)
    HUD_MENSAJES = 1 << 8,   // ui/message (textos de menus)
    HUD_AJUSTE   = 1 << 9,   // flags/*.flag (ajustes tipo album selector)
    HUD_OTRO     = 1 << 10,  // ui/ no clasificado
};

struct Mod {
    string nombre;
    u64 hash = 0;
    std::set<std::pair<string, int>> slots;  // (luchador, slot)
    // efectos por luchador -> slots que afecta. -1 = global (todos los slots)
    std::map<string, std::set<int>> efectos;
    bool tiene_plugin = false;
    std::set<string> stages;   // ids de stage que reemplaza (stage/<id>)
    unsigned hud = 0;          // bitmask de categorias HUD_*
    string preview;            // nombre del archivo de preview en la raiz del mod ("" si no tiene)
};

struct Usuario {
    string carpeta;  // ruta completa de la config
    string nombre;
};

static vector<Mod> mods;
static std::map<u64, int> por_hash;
static vector<Usuario> usuarios;
static int u_sel = 0;
static vector<std::pair<string, string>> workspaces;  // nombre -> archivo
static string ws_activo, ws_editando;
static std::set<int> marcados;
static vector<u64> huerfanos;  // ids del perfil que no corresponden a ninguna carpeta (se conservan)
static bool cambios = false;
static string aviso;

static void escanear_mod(Mod& m) {
    string base = RUTA_MODS + "/" + m.nombre;
    m.tiene_plugin = existe(base + "/plugin.nro");
    // efectos: effect/fighter/<luchador>/...  distingue one-slot (cXX) de global
    string ef = base + "/effect/fighter";
    if (es_dir(ef)) for (auto& pj : listar(ef, true)) {
        string d = ef + "/" + pj;
        std::set<int> slots;
        bool global = false;
        for (auto& e : listar(d, false)) {   // archivos y carpetas
            string el = minus(e);
            bool esSlot = (el.size() == 3 || el.size() == 4) && el[0] == 'c' &&
                          isdigit((unsigned char)el[1]) && isdigit((unsigned char)el[2]) &&
                          (el.size() == 3 || isdigit((unsigned char)el[3])) && es_dir(d + "/" + e);
            if (esSlot) slots.insert(atoi(el.c_str() + 1));
            else global = true;             // ef_*.eff suelto u otra carpeta -> afecta a todos
        }
        if (global || slots.empty()) slots.insert(-1);
        for (int s : slots) m.efectos[canon_pj(minus(pj))].insert(s);
    }
    string f = base + "/fighter";
    if (es_dir(f)) {
        // igual que el PC: cualquier carpeta cNN dentro de fighter/<luchador>/ (model, motion, ...)
        for (auto& pj : listar(f, true)) {
            vector<std::pair<string, int>> pila = {{f + "/" + pj, 0}};
            while (!pila.empty()) {
                auto [dir, prof] = pila.back();
                pila.pop_back();
                if (prof > 4) continue;
                for (auto& c : listar(dir, true)) {
                    string cl = minus(c);
                    // ignorar gorros de copia de Kirby (copy_*): son el aspecto de Kirby copiando
                    // a OTRO personaje, no un skin de Kirby. Si no, un skin de Hero (con su gorro)
                    // aparecia como si ocupara un slot de Kirby.
                    if (cl.rfind("copy_", 0) == 0) continue;
                    bool slot = (cl.size() == 3 || cl.size() == 4) && cl[0] == 'c' && isdigit((unsigned char)cl[1]) &&
                                isdigit((unsigned char)cl[2]) && (cl.size() == 3 || isdigit((unsigned char)cl[3]));
                    if (slot) m.slots.insert({canon_pj(minus(pj)), atoi(cl.c_str() + 1)});
                    else pila.push_back({dir + "/" + c, prof + 1});
                }
            }
        }
    }
    // íconos de selección: ui/replace(_patch)/chara/chara_N/chara_N_<pj>_NN.bntx
    for (const char* sub : {"/ui/replace/chara", "/ui/replace_patch/chara"}) {
        string ch = base + sub;
        if (!es_dir(ch)) continue;
        for (auto& d : listar(ch, true)) {
            for (auto& a : listar(ch + "/" + d, false)) {
                string l = minus(a);
                size_t p = l.rfind(".bntx");
                if (p == string::npos || p < 4) continue;
                size_t us = l.rfind('_', p - 1);
                size_t us2 = (us == string::npos || us == 0) ? string::npos : l.rfind('_', us - 1);
                if (us == string::npos || us2 == string::npos) continue;
                string pj = l.substr(us2 + 1, us - us2 - 1);
                string num = l.substr(us + 1, p - us - 1);
                if (pj.empty() || num.empty() || !isdigit((unsigned char)num[0])) continue;
                if (nombre_pj(pj) == pj) continue;  // solo luchadores conocidos (evita eflame_first, climber, ...)
                m.slots.insert({canon_pj(pj), atoi(num.c_str())});
            }
        }
    }
    // --- STAGES: carpetas dentro de stage/<id>
    if (es_dir(base + "/stage"))
        for (auto& id : listar(base + "/stage", true)) m.stages.insert(minus(id));
    // --- HUD / UI: todo lo que no es skin de personaje (fuente, opening, menus, etc.)
    if (es_dir(base + "/prebuilt;/ui/font") || es_dir(base + "/ui/font")) m.hud |= HUD_FUENTE;
    if (es_dir(base + "/stream;/movie") || es_dir(base + "/movie"))        m.hud |= HUD_OPENING;
    string lay = base + "/ui/layout";
    if (es_dir(lay)) {
        if (es_dir(lay + "/menu")) {
            bool title = es_dir(lay + "/menu/title");
            bool otros = false;
            for (auto& s : listar(lay + "/menu", true)) if (minus(s) != "title") { otros = true; break; }
            if (title) m.hud |= HUD_TITULO;
            if (otros || !title) m.hud |= HUD_MENUS;
        }
        if (es_dir(lay + "/system")) m.hud |= HUD_CARGA;
        if (es_dir(lay + "/info"))   m.hud |= HUD_PARTIDA;
    }
    if (es_dir(base + "/sound/bank/narration")) m.hud |= HUD_ANUNCIOS;
    if (es_dir(base + "/effect/system"))        m.hud |= HUD_EFECTOS;
    if (es_dir(base + "/ui/message"))           m.hud |= HUD_MENSAJES;
    if (es_dir(base + "/flags"))                m.hud |= HUD_AJUSTE;
    // ui/ presente, sin clasificar, sin skins y sin stage -> UI varios
    if (!m.hud && m.slots.empty() && m.stages.empty() && es_dir(base + "/ui")) m.hud |= HUD_OTRO;
    // imagen de preview en la raiz del mod (la que trae el mod de GameBanana)
    for (const char* ext : {".webp", ".png", ".jpg", ".jpeg", ".gif"})
        if (existe(base + "/preview" + ext)) { m.preview = string("preview") + ext; break; }
}

static void cargar_mods(void (*progreso)(size_t, size_t)) {
    mods.clear();
    por_hash.clear();
    vector<string> ns;
    for (auto& n : listar(RUTA_MODS, true))
        if (!n.empty() && n[0] != '.') ns.push_back(n);
    for (size_t i = 0; i < ns.size(); i++) {
        Mod m;
        m.nombre = ns[i];
        m.hash = hash_mod(ns[i]);
        escanear_mod(m);
        por_hash[m.hash] = (int)mods.size();
        mods.push_back(m);
        if (progreso && (i % 8 == 0 || i + 1 == ns.size())) progreso(i + 1, ns.size());
    }
}

// ------------------------------------------------------------------ "dejar 1 solo slot"
// ¿la ruta menciona algún slot cNN y NINGUNO es 'keep'? -> pertenece a otro slot
static bool ruta_otro_slot(const string& rel, int keep) {
    bool algun = false, tiene = false;
    auto marca = [&](int val) { algun = true; if (val == keep) tiene = true; };
    // 1) tokens cNN / cNNN (carpetas de slot, ef_x_cNN, vc_x_cNN, se_x_cNN, etc.)
    for (size_t i = 0; i < rel.size(); i++) {
        char c = rel[i];
        if ((c == 'c' || c == 'C') && (i == 0 || !isalnum((unsigned char)rel[i - 1]))) {
            size_t j = i + 1; int d = 0, val = 0;
            while (j < rel.size() && rel[j] >= '0' && rel[j] <= '9' && d < 3) { val = val * 10 + (rel[j] - '0'); j++; d++; }
            if (d >= 2 && (j >= rel.size() || !(rel[j] >= '0' && rel[j] <= '9'))) marca(val);
        }
    }
    // 2) retratos de UI tipo chara_0_<fighter>_NN.bntx (el slot va como _NN antes de la extension)
    size_t bar = rel.rfind('/');
    string base = (bar == string::npos) ? rel : rel.substr(bar + 1);
    for (size_t i = 0; i < base.size(); i++) base[i] = (char)tolower((unsigned char)base[i]);
    if (base.compare(0, 6, "chara_") == 0) {
        size_t punto = base.rfind('.');
        if (punto != string::npos && punto >= 3 && base[punto - 3] == '_' &&
            isdigit((unsigned char)base[punto - 2]) && isdigit((unsigned char)base[punto - 1]))
            marca((base[punto - 2] - '0') * 10 + (base[punto - 1] - '0'));
    }
    return algun && !tiene;
}

// --- progreso de copia (lo pinta la UI en tiempo real) ---
static void (*g_copia_cb)(int done, int total) = nullptr;   // callback opcional (lo setea la UI)
static int g_copia_total = 0, g_copia_hechos = 0;
static void prog_tick() { g_copia_hechos++; if (g_copia_cb) g_copia_cb(g_copia_hechos, g_copia_total); }
// Cuenta cuantos archivos se van a copiar quedandose SOLO con el slot 'keep' (mismo filtro que la copia).
static int contar_slot_rec(const string& o, const string& rel, int keep) {
    int n = 0;
    DIR* dir = opendir(o.c_str());
    if (!dir) return 0;
    struct dirent* e;
    while ((e = readdir(dir))) {
        string nm = e->d_name;
        if (nm == "." || nm == "..") continue;
        string rr = rel.empty() ? nm : rel + "/" + nm;
        if (ruta_otro_slot(rr, keep)) continue;
        string oo = o + "/" + nm;
        if (es_dir(oo)) n += contar_slot_rec(oo, rr, keep);
        else n++;
    }
    closedir(dir);
    return n;
}

static int copiar_un_slot_rec(const string& o, const string& d, const string& rel, int keep) {
    int n = 0;
    DIR* dir = opendir(o.c_str());
    if (!dir) return 0;
    struct dirent* e;
    while ((e = readdir(dir))) {
        string nm = e->d_name;
        if (nm == "." || nm == "..") continue;
        string oo = o + "/" + nm, dd = d + "/" + nm;
        string rr = rel.empty() ? nm : rel + "/" + nm;
        if (ruta_otro_slot(rr, keep)) continue;         // carpeta/archivo de otro slot: se salta
        if (es_dir(oo)) {
            n += copiar_un_slot_rec(oo, dd, rr, keep);
        } else {
            mkdirs(d);
            if (copiar(oo, dd)) { n++; prog_tick(); }
        }
    }
    closedir(dir);
    return n;
}

// --- filtro de config.json: deja solo entradas del slot 'keep' (borra claves/valores de otros slots) ---
struct FiltroConfig {
    const string& s; size_t i = 0; int keep;
    FiltroConfig(const string& str, int k) : s(str), keep(k) {}
    void ws() { while (i < s.size() && (s[i] == ' ' || s[i] == '\t' || s[i] == '\n' || s[i] == '\r')) i++; }
    string rawstring(string* content = nullptr) {
        string out; out += s[i]; i++; string c;
        while (i < s.size()) { char ch = s[i]; out += ch; i++;
            if (ch == '\\') { if (i < s.size()) { out += s[i]; c += s[i]; i++; } continue; }
            if (ch == '"') break; c += ch; }
        if (content) *content = c; return out;
    }
    bool otro(const string& t) {
        bool algun = false, tiene = false;
        for (size_t k = 0; k < t.size(); k++) { char c = t[k];
            if ((c == 'c' || c == 'C') && (k == 0 || !isalnum((unsigned char)t[k - 1]))) {
                size_t j = k + 1; int d = 0, val = 0;
                while (j < t.size() && isdigit((unsigned char)t[j]) && d < 3) { val = val * 10 + (t[j] - '0'); j++; d++; }
                if (d >= 2 && (j >= t.size() || !isdigit((unsigned char)t[j]))) { algun = true; if (val == keep) tiene = true; }
            } }
        return algun && !tiene;
    }
    string value() { ws(); if (i >= s.size()) return ""; char c = s[i];
        if (c == '{') return object(); if (c == '[') return array(); if (c == '"') return rawstring();
        string out; while (i < s.size() && s[i] != ',' && s[i] != '}' && s[i] != ']') { out += s[i]; i++; } return out; }
    string object() { string out = "{"; i++; ws(); bool first = true;
        if (i < s.size() && s[i] == '}') { i++; return "{}"; }
        while (i < s.size()) { ws(); if (i >= s.size() || s[i] != '"') break;
            string kc; string kr = rawstring(&kc); ws(); if (i < s.size() && s[i] == ':') i++; ws();
            string val = value(); bool drop = otro(kc);
            if (!drop) { if (!first) out += ","; out += "\n  " + kr + ": " + val; first = false; }
            ws(); if (i < s.size() && s[i] == ',') { i++; continue; } if (i < s.size() && s[i] == '}') { i++; break; } break; }
        out += first ? "}" : "\n}"; return out; }
    string array() { string out = "["; i++; ws(); bool first = true;
        if (i < s.size() && s[i] == ']') { i++; return "[]"; }
        while (i < s.size()) { ws(); char c = s[i]; bool drop = false; string val;
            if (c == '"') { string ct; val = rawstring(&ct); drop = otro(ct); } else val = value();
            if (!drop) { if (!first) out += ","; out += "\n  " + val; first = false; }
            ws(); if (i < s.size() && s[i] == ',') { i++; continue; } if (i < s.size() && s[i] == ']') { i++; break; } break; }
        out += first ? "]" : "\n]"; return out; }
};
static string filtrar_config_slot(const string& s, int keep) { FiltroConfig f(s, keep); return f.value(); }

// Crea una COPIA del mod dejando solo 'keep'. Devuelve el nombre de la copia, o "" si falla.
static string crear_mod_un_slot(const string& mod, int keep) {
    char suf[8]; snprintf(suf, sizeof suf, "C%02d", keep);
    string nombre = mod + " (solo " + string(suf) + ")";
    if (existe(RUTA_MODS + "/" + nombre)) nombre += " " + ahora("%H%M%S");
    g_copia_total = contar_slot_rec(RUTA_MODS + "/" + mod, "", keep); g_copia_hechos = 0;
    int n = copiar_un_slot_rec(RUTA_MODS + "/" + mod, RUTA_MODS + "/" + nombre, "", keep);
    if (n > 0) {   // limpia config.json para que no queden referencias a otros slots
        string cfg = RUTA_MODS + "/" + nombre + "/config.json";
        if (existe(cfg)) {
            string filt = filtrar_config_slot(leer(cfg), keep);
            if (!filt.empty()) escribir(cfg, filt);
        }
    }
    return n > 0 ? nombre : string();
}

// ------------------------------------------------------------------ "cambiar de slot"
// Reemplaza los tokens de slot (cNN == from) por 'to' en un texto (ruta/nombre o blob de config).
static string reemplaza_cNN(const string& t, int from, int to) {
    char rep[8]; snprintf(rep, sizeof rep, "%02d", to);
    string out; out.reserve(t.size());
    for (size_t i = 0; i < t.size(); ) {
        char c = t[i];
        if ((c == 'c' || c == 'C') && (i == 0 || !isalnum((unsigned char)t[i - 1]))) {
            size_t j = i + 1; int d = 0, val = 0;
            while (j < t.size() && isdigit((unsigned char)t[j]) && d < 3) { val = val * 10 + (t[j] - '0'); j++; d++; }
            if (d >= 2 && (j >= t.size() || !isdigit((unsigned char)t[j])) && val == from) { out += c; out += rep; i = j; continue; }
        }
        out += t[i]; i++;
    }
    return out;
}
// Renombra el slot en UN componente de ruta (carpeta/archivo): cNN y retratos chara_..._NN.ext
static string renombra_slot_componente(const string& nm, int from, int to) {
    string out = reemplaza_cNN(nm, from, to);
    string low = minus(out);
    if (low.compare(0, 6, "chara_") == 0) {
        char rep[8]; snprintf(rep, sizeof rep, "%02d", to);
        size_t punto = out.rfind('.');
        if (punto != string::npos && punto >= 3 && out[punto - 3] == '_' &&
            isdigit((unsigned char)out[punto - 2]) && isdigit((unsigned char)out[punto - 1])) {
            int val = (out[punto - 2] - '0') * 10 + (out[punto - 1] - '0');
            if (val == from) { out[punto - 2] = rep[0]; out[punto - 1] = rep[1]; }
        }
    }
    return out;
}
// Copia recursiva dejando SOLO el slot 'from' y renombrando cada componente from->to.
static int copiar_cambia_slot_rec(const string& o, const string& d, const string& rel, int from, int to) {
    int n = 0;
    DIR* dir = opendir(o.c_str());
    if (!dir) return 0;
    struct dirent* e;
    while ((e = readdir(dir))) {
        string nm = e->d_name;
        if (nm == "." || nm == "..") continue;
        string rr = rel.empty() ? nm : rel + "/" + nm;
        if (ruta_otro_slot(rr, from)) continue;                    // de otro slot: se salta
        string nmd = renombra_slot_componente(nm, from, to);       // renombra este componente
        string oo = o + "/" + nm, dd = d + "/" + nmd;
        if (es_dir(oo)) n += copiar_cambia_slot_rec(oo, dd, rr, from, to);
        else { mkdirs(d); if (copiar(oo, dd)) { n++; prog_tick(); } }
    }
    closedir(dir);
    return n;
}
// Crea una COPIA del mod con la skin del slot 'from' movida al slot 'to'. Devuelve el nombre o "".
static string crear_mod_cambia_slot(const string& mod, int from, int to) {
    char a[8], b[8]; snprintf(a, sizeof a, "C%02d", from); snprintf(b, sizeof b, "C%02d", to);
    string nombre = mod + " (" + a + " a " + b + ")";   // sin '>' : es ilegal en exFAT/FAT de la SD
    if (existe(RUTA_MODS + "/" + nombre)) nombre += " " + ahora("%H%M%S");
    g_copia_total = contar_slot_rec(RUTA_MODS + "/" + mod, "", from); g_copia_hechos = 0;
    int n = copiar_cambia_slot_rec(RUTA_MODS + "/" + mod, RUTA_MODS + "/" + nombre, "", from, to);
    if (n > 0) {   // config.json: deja solo 'from' y renombra sus tokens a 'to'
        string cfg = RUTA_MODS + "/" + nombre + "/config.json";
        if (existe(cfg)) {
            string filt = filtrar_config_slot(leer(cfg), from);
            if (!filt.empty()) { filt = reemplaza_cNN(filt, from, to); escribir(cfg, filt); }
        }
    }
    return n > 0 ? nombre : string();
}

static string nombre_usuario(const string& id) {
    // Sin nombres fijos: se muestra la consola por sus últimos dígitos.
    return "Consola " + id.substr(id.size() > 5 ? id.size() - 5 : 0);
}

static void cargar_usuarios() {
    usuarios.clear();
    for (auto& u : listar(RUTA_CONFIG, true)) {
        for (auto& p : listar(RUTA_CONFIG + "/" + u, true)) {
            string rp = RUTA_CONFIG + "/" + u + "/" + p;
            if (existe(rp + "/workspace_list") || existe(rp + "/presets")) usuarios.push_back({rp, nombre_usuario(u)});
        }
    }
}

static string archivo_ws(const string& nombre) {
    for (auto& w : workspaces)
        if (w.first == nombre) return w.second;
    return nombre == "Default" ? "presets" : nombre;
}

static void cargar_ws(const string& nombre) {
    ws_editando = nombre;
    marcados.clear();
    huerfanos.clear();
    string rp = usuarios[u_sel].carpeta;
    for (u64 id : json_numeros(leer(rp + "/" + archivo_ws(nombre)))) {
        auto it = por_hash.find(id);
        if (it != por_hash.end()) marcados.insert(it->second);
        else huerfanos.push_back(id);
    }
    cambios = false;
}

static void cargar_usuario(int i) {
    u_sel = i;
    string rp = usuarios[i].carpeta;
    workspaces = json_pares(leer(rp + "/workspace_list"));
    if (workspaces.empty()) workspaces.push_back({"Default", "presets"});
    ws_activo = leer(rp + "/workspace");
    while (!ws_activo.empty() && (ws_activo.back() == '\n' || ws_activo.back() == '\r' || ws_activo.back() == ' '))
        ws_activo.pop_back();
    if (ws_activo.empty()) ws_activo = "Default";
    bool hay = false;
    for (auto& w : workspaces)
        if (w.first == ws_activo) hay = true;
    cargar_ws(hay ? ws_activo : workspaces[0].first);
}

static void respaldar(const string& carpeta, const string& archivo) {
    string src = carpeta + "/" + archivo;
    if (!existe(src)) return;
    string d = carpeta + "/_respaldos_gestor";
    mkdirs(d);
    copiar(src, d + "/" + archivo + "__" + ahora("%Y%m%d_%H%M%S"));
}

static bool guardar() {
    string rp = usuarios[u_sel].carpeta;
    string arch = archivo_ws(ws_editando);
    respaldar(rp, arch);
    string s = "[";
    bool primero = true;
    vector<int> ord(marcados.begin(), marcados.end());
    std::sort(ord.begin(), ord.end(), [](int a, int b) { return strcasecmp(mods[a].nombre.c_str(), mods[b].nombre.c_str()) < 0; });
    for (int i : ord) {
        if (!primero) s += ",";
        s += std::to_string(mods[i].hash);
        primero = false;
    }
    for (u64 h : huerfanos) {
        if (!primero) s += ",";
        s += std::to_string(h);
        primero = false;
    }
    s += "]";
    bool ok = escribir(rp + "/" + arch, s);
    // verificar releyendo
    if (ok) ok = json_numeros(leer(rp + "/" + arch)).size() == marcados.size() + huerfanos.size();
    if (ok) cambios = false;
    return ok;
}

static bool activar_ws(const string& nombre) {
    string rp = usuarios[u_sel].carpeta;
    respaldar(rp, "workspace");
    if (!escribir(rp + "/workspace", nombre)) return false;
    ws_activo = nombre;
    return true;
}

// respaldos de un perfil (archivo__YYYYmmdd_HHMMSS), mas reciente primero
static vector<string> listar_respaldos(const string& archivo) {
    string d = usuarios[u_sel].carpeta + "/_respaldos_gestor";
    vector<string> out;
    string pref = archivo + "__";
    for (auto& f : listar(d, false))
        if (f.rfind(pref, 0) == 0) out.push_back(f);
    std::sort(out.rbegin(), out.rend());   // el timestamp hace que el mas nuevo quede primero
    return out;
}
// restaura el respaldo mas reciente de 'nombre', respaldando antes el estado actual.
// devuelve "" si no hay respaldos o fallo; si no, la fecha del respaldo restaurado.
static string restaurar_ultimo_respaldo(const string& nombre) {
    string rp = usuarios[u_sel].carpeta;
    string arch = archivo_ws(nombre);
    auto bks = listar_respaldos(arch);
    if (bks.empty()) return "";
    string src = rp + "/_respaldos_gestor/" + bks[0];   // capturar ANTES de respaldar
    respaldar(rp, arch);                                 // respalda el estado actual
    if (!copiar(src, rp + "/" + arch)) return "";
    string fecha = bks[0].substr(bks[0].rfind("__") + 2);
    if (nombre == ws_editando) cargar_ws(ws_editando);   // recargar en memoria
    return fecha;
}

// ocupación (luchador, slot) -> mods activos
static std::map<std::pair<string, int>, vector<int>> ocupacion() {
    std::map<std::pair<string, int>, vector<int>> occ;
    for (int i : marcados)
        for (auto& s : mods[i].slots) occ[s].push_back(i);
    return occ;
}
static bool en_choque(int i) {
    if (!marcados.count(i)) return false;
    auto occ = ocupacion();
    for (auto& s : mods[i].slots)
        if (occ[s].size() > 1) return true;
    return false;
}

// ------------------------------------------------------------------ plugins
static string modo_actual() {
    int on = 0, n = 0;
    for (int i = 0; PLUGINS_NEXTENDO[i]; i++, n++)
        if (existe(RUTA_SKYLINE + "/plugins/" + PLUGINS_NEXTENDO[i])) on++;
    if (on == 0) return "NINTENDO";
    if (on == n) return "NEXTENDO";
    return "MEZCLADO (" + std::to_string(on) + "/" + std::to_string(n) + ")";
}

static string cambiar_modo(bool nextendo, bool en = false) {
    string on = RUTA_SKYLINE + "/plugins", off = RUTA_SKYLINE + "/OFF_plugins";
    mkdirs(off);
    int movidos = 0, faltan = 0;
    for (int i = 0; PLUGINS_NEXTENDO[i]; i++) {
        string a = on + "/" + PLUGINS_NEXTENDO[i], b = off + "/" + PLUGINS_NEXTENDO[i];
        if (nextendo) {
            if (!existe(a) && existe(b)) { if (rename(b.c_str(), a.c_str()) == 0) movidos++; }
            else if (!existe(a)) faltan++;
        } else {
            if (existe(a)) {
                if (existe(b)) { string bb = b + "_" + ahora("%H%M%S"); rename(b.c_str(), bb.c_str()); }
                if (rename(a.c_str(), b.c_str()) == 0) movidos++;
            }
        }
    }
    if (en) {
        string r = string(nextendo ? "NEXTENDO mode" : "OFFICIAL ONLINE mode") + ": " + std::to_string(movidos) + " plugin(s) moved";
        if (faltan) r += ", " + std::to_string(faltan) + " not found";
        return r + ". Restart Smash to apply.";
    }
    string r = string(nextendo ? "Modo NEXTENDO" : "Modo NINTENDO") + ": " + std::to_string(movidos) + " plugin(s) movidos";
    if (faltan) r += ", " + std::to_string(faltan) + " no encontrados";
    return r + ". Reinicia Smash para aplicar.";
}

struct Problema { string archivo, motivo; };

static vector<Problema> revisar_plugins() {
    vector<Problema> out;
    string d = RUTA_SKYLINE + "/plugins";
    vector<string> arcs;
    for (auto& f : listar(d, false)) {
        string l = minus(f);
        if (es_dir(d + "/" + f)) { out.push_back({f, "es una carpeta"}); continue; }
        bool nro = l.size() > 4 && l.compare(l.size() - 4, 4, ".nro") == 0;
        if (!nro) {
            out.push_back({f, l.find("arcropolis") != string::npos ? "respaldo de ARCropolis: queda DOBLE -> crash"
                                                                   : "no es .nro: Skyline igual lo intenta cargar"});
            continue;
        }
        if (l.find("(1)") != string::npos || l.find("copy") != string::npos || l.find("copia") != string::npos) {
            out.push_back({f, "parece una copia duplicada"});
            continue;
        }
        if (l.find("arcropolis") != string::npos) arcs.push_back(f);
    }
    if (arcs.size() > 1)
        for (auto& f : arcs)
            if (minus(f) != "libarcropolis.nro") out.push_back({f, "segundo ARCropolis -> crash"});
    return out;
}

static int sacar_plugins(const vector<Problema>& ps) {
    string dst = RUTA_REVISAR + "/plugins sacados/" + ahora("%Y-%m-%d");
    mkdirs(dst);
    int n = 0;
    for (auto& p : ps) {
        string a = RUTA_SKYLINE + "/plugins/" + p.archivo, b = dst + "/" + p.archivo;
        if (existe(b)) b += "_" + ahora("%H%M%S");
        if (rename(a.c_str(), b.c_str()) == 0) n++;
    }
    return n;
}

// --- lista y toggle de plugins (activos en /plugins, desactivados en /OFF_plugins) ---
struct Plug2 { string nombre; bool activo; };
static bool es_nro(const string& f) {
    string l = minus(f);
    return l.size() > 4 && l.compare(l.size() - 4, 4, ".nro") == 0;
}
static vector<Plug2> listar_plugins_todos() {
    vector<Plug2> v;
    for (auto& f : listar(RUTA_SKYLINE + "/plugins", false)) if (es_nro(f)) v.push_back({f, true});
    for (auto& f : listar(RUTA_SKYLINE + "/OFF_plugins", false)) if (es_nro(f)) v.push_back({f, false});
    std::sort(v.begin(), v.end(), [](const Plug2& a, const Plug2& b) {
        return strcasecmp(a.nombre.c_str(), b.nombre.c_str()) < 0;
    });
    return v;
}
static bool toggle_plugin(const Plug2& p) {
    mkdirs(RUTA_SKYLINE + "/plugins");
    mkdirs(RUTA_SKYLINE + "/OFF_plugins");
    string a = RUTA_SKYLINE + "/plugins/" + p.nombre;
    string b = RUTA_SKYLINE + "/OFF_plugins/" + p.nombre;
    if (p.activo) return rename(a.c_str(), b.c_str()) == 0;   // desactivar
    return rename(b.c_str(), a.c_str()) == 0;                 // activar
}

