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
struct Mod {
    string nombre;
    u64 hash = 0;
    std::set<std::pair<string, int>> slots;  // (luchador, slot)
    bool tiene_plugin = false;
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
                    bool slot = (cl.size() == 3 || cl.size() == 4) && cl[0] == 'c' && isdigit((unsigned char)cl[1]) &&
                                isdigit((unsigned char)cl[2]) && (cl.size() == 3 || isdigit((unsigned char)cl[3]));
                    if (slot) m.slots.insert({minus(pj), atoi(cl.c_str() + 1)});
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
                m.slots.insert({pj, atoi(num.c_str())});
            }
        }
    }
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

static string nombre_usuario(const string& id) {
    if (id == "1154384528486163014") return "Perfil Link (Nintendo)";
    if (id == "1152921504611340241") return "Perfil Mario (Nextendo/offline)";
    return "Usuario ..." + id.substr(id.size() > 5 ? id.size() - 5 : 0);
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

static string cambiar_modo(bool nextendo) {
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

// ------------------------------------------------------------------ interfaz (consola de texto)
#define CLR "\x1b[2J\x1b[1;1H"
#define RST "\x1b[0m"
#define ROJO "\x1b[31;1m"
#define VERDE "\x1b[32;1m"
#define ORO "\x1b[33;1m"
#define CIAN "\x1b[36;1m"
#define GRIS "\x1b[37m"
#define BLANCO "\x1b[37;1m"

static const int FILAS_LISTA = 33;
static PadState pad;

struct Entrada { u64 down; };

// Repetición al mantener arriba/abajo
static u64 leer_botones() {
    static int cont = 0;
    padUpdate(&pad);
    u64 down = padGetButtonsDown(&pad);
    u64 held = padGetButtons(&pad);
    u64 dirs = HidNpadButton_AnyUp | HidNpadButton_AnyDown | HidNpadButton_AnyLeft | HidNpadButton_AnyRight;
    if (held & dirs) {
        cont++;
        if (cont > 20 && cont % 4 == 0) down |= (held & dirs);
    } else cont = 0;
    return down;
}

static void cabecera(const char* titulo) {
    printf(CLR ORO " ULTIMATE MOD CHANGER" GRIS "  Switch  " ORO "by Jullz" RST "\n");
    printf(GRIS "%s" RST "\n", string(79, '-').c_str());
    if (!usuarios.empty())
        printf(" " CIAN "%s" RST "  |  editando: " BLANCO "%s" RST "%s  |  Smash carga: " VERDE "%s" RST "\n",
               corta(usuarios[u_sel].nombre, 30).c_str(), corta(ws_editando, 14).c_str(),
               cambios ? ROJO " *sin guardar*" RST : "", corta(ws_activo, 14).c_str());
    printf(" " ORO "%s" RST "\n", titulo);
    printf(GRIS "%s" RST "\n", string(79, '-').c_str());
}
static void pie(const char* ayuda) {
    printf("\x1b[44;1H" GRIS "%s" RST, string(79, '-').c_str());
    printf("\x1b[45;1H %s", ayuda);
    if (!aviso.empty()) printf("\x1b[43;1H " ORO "%s" RST, corta(aviso, 78).c_str());
}

static bool confirmar(const string& txt) {
    while (appletMainLoop()) {
        printf(CLR "\n\n " ORO "%s" RST "\n\n  A = Si      B = No\n", txt.c_str());
        consoleUpdate(NULL);
        u64 k = leer_botones();
        if (k & HidNpadButton_A) return true;
        if (k & HidNpadButton_B) return false;
    }
    return false;
}

static void mensaje(const string& txt) {
    while (appletMainLoop()) {
        printf(CLR "\n\n %s\n\n  A = OK\n", txt.c_str());
        consoleUpdate(NULL);
        if (leer_botones() & (HidNpadButton_A | HidNpadButton_B)) return;
    }
}

static void mover_cursor(u64 k, int& sel, int n) {
    if (n <= 0) { sel = 0; return; }
    if (k & HidNpadButton_AnyUp) sel--;
    if (k & HidNpadButton_AnyDown) sel++;
    if (k & HidNpadButton_AnyLeft) sel -= FILAS_LISTA;
    if (k & HidNpadButton_AnyRight) sel += FILAS_LISTA;
    if (sel < 0) sel = (k & HidNpadButton_AnyLeft) ? 0 : n - 1;
    if (sel >= n) sel = (k & HidNpadButton_AnyRight) ? n - 1 : 0;
}

static string slots_txt(const Mod& m, const string& solo_pj = "") {
    std::map<string, vector<int>> por;
    for (auto& s : m.slots)
        if (solo_pj.empty() || s.first == solo_pj) por[s.first].push_back(s.second);
    string r;
    for (auto& p : por) {
        if (!r.empty()) r += " ";
        if (solo_pj.empty()) r += nombre_pj(p.first) + ":";
        for (size_t i = 0; i < p.second.size(); i++) {
            char b[8];
            snprintf(b, sizeof b, "%sC%02d", i ? "," : "", p.second[i]);
            r += b;
        }
    }
    return r.empty() ? "-" : r;
}

// --- elegir mod para un slot
static void pantalla_slot(const string& pj, int slot) {
    vector<int> cands;
    for (size_t i = 0; i < mods.size(); i++)
        if (mods[i].slots.count({pj, slot})) cands.push_back((int)i);
    int sel = 0;
    for (size_t i = 0; i < cands.size(); i++)
        if (marcados.count(cands[i])) { sel = (int)i + 1; break; }
    while (appletMainLoop()) {
        char t[96];
        snprintf(t, sizeof t, "%s  C%02d  -  elige un mod (uno solo por slot)", nombre_pj(pj).c_str(), slot);
        cabecera(t);
        int n = (int)cands.size() + 1;
        int ini = std::max(0, std::min(sel - FILAS_LISTA / 2, n - FILAS_LISTA));
        for (int r = ini; r < std::min(n, ini + FILAS_LISTA); r++) {
            bool cur = r == sel;
            printf("%s", cur ? "\x1b[7m" : "");
            if (r == 0) printf(" (original del juego)");
            else {
                const Mod& m = mods[cands[r - 1]];
                printf(" %s %-48s %s", marcados.count(cands[r - 1]) ? VERDE "[x]" : GRIS "[ ]",
                       corta(m.nombre, 48).c_str(), corta(slots_txt(m, pj), 22).c_str());
            }
            printf(RST "\n");
        }
        pie("A elegir   B volver   (si el mod ocupa varios slots, se asigna en todos)");
        consoleUpdate(NULL);
        u64 k = leer_botones();
        mover_cursor(k, sel, n);
        if (k & HidNpadButton_B) return;
        if (k & HidNpadButton_A) {
            // apagar lo que esté en este slot
            for (int c : cands) marcados.erase(c);
            if (sel > 0) {
                int m = cands[sel - 1];
                // apagar lo que choque con cualquier slot del elegido (mismo luchador)
                for (auto& s : mods[m].slots) {
                    if (s.first != pj) continue;
                    for (size_t i = 0; i < mods.size(); i++)
                        if ((int)i != m && mods[i].slots.count(s)) marcados.erase((int)i);
                }
                marcados.insert(m);
            }
            cambios = true;
            return;
        }
    }
}

// --- grilla C00-C07 de un personaje
static void pantalla_personaje(const string& pj) {
    int sel = 0;
    while (appletMainLoop()) {
        auto occ = ocupacion();
        cabecera((nombre_pj(pj) + " (" + pj + ")  -  un mod por slot").c_str());
        for (int s = 0; s < 8; s++) {
            auto& v = occ[{pj, s}];
            printf("%s C%02d  ", s == sel ? "\x1b[7m" : "", s);
            if (v.empty()) printf(GRIS "(original del juego)");
            else if (v.size() == 1) printf(VERDE "%s", corta(mods[v[0]].nombre, 66).c_str());
            else {
                string j;
                for (int i : v) j += (j.empty() ? "" : " | ") + mods[i].nombre;
                printf(ROJO "CHOQUE: %s", corta(j, 62).c_str());
            }
            printf(RST "\n\n");
        }
        pie("A elegir mod   Y dejar original   B volver");
        consoleUpdate(NULL);
        u64 k = leer_botones();
        if (k & HidNpadButton_AnyUp) sel = (sel + 7) % 8;
        if (k & HidNpadButton_AnyDown) sel = (sel + 1) % 8;
        if (k & HidNpadButton_B) return;
        if (k & HidNpadButton_A) pantalla_slot(pj, sel);
        if (k & HidNpadButton_Y) {
            for (size_t i = 0; i < mods.size(); i++)
                if (mods[i].slots.count({pj, sel})) marcados.erase((int)i);
            cambios = true;
        }
    }
}

static void pantalla_personajes() {
    int sel = 0;
    while (appletMainLoop()) {
        std::set<string> pjs_set;
        for (auto& m : mods)
            for (auto& s : m.slots) pjs_set.insert(s.first);
        vector<string> pjs(pjs_set.begin(), pjs_set.end());
        std::sort(pjs.begin(), pjs.end(), [](const string& a, const string& b) {
            return strcasecmp(nombre_pj(a).c_str(), nombre_pj(b).c_str()) < 0;
        });
        auto occ = ocupacion();
        cabecera("Personajes  (rojo = choque en algun slot)");
        int n = (int)pjs.size();
        int ini = std::max(0, std::min(sel - FILAS_LISTA / 2, n - FILAS_LISTA));
        for (int r = ini; r < std::min(n, ini + FILAS_LISTA); r++) {
            const string& pj = pjs[r];
            int activos = 0;
            bool choque = false;
            for (int s = 0; s < 8; s++) {
                auto it = occ.find({pj, s});
                if (it != occ.end() && !it->second.empty()) activos++;
                if (it != occ.end() && it->second.size() > 1) choque = true;
            }
            printf("%s %s%-30s" RST "%s  %d/8 slots con mod" RST "\n", r == sel ? "\x1b[7m" : "",
                   choque ? ROJO : BLANCO, corta(nombre_pj(pj) + " (" + pj + ")", 30).c_str(), r == sel ? "\x1b[7m" : "",
                   activos);
        }
        pie("A abrir   B volver");
        consoleUpdate(NULL);
        u64 k = leer_botones();
        mover_cursor(k, sel, n);
        if (k & HidNpadButton_B) return;
        if ((k & HidNpadButton_A) && n) pantalla_personaje(pjs[sel]);
    }
}

static void pantalla_todos() {
    int sel = 0;
    bool solo_activos = false;
    while (appletMainLoop()) {
        vector<int> lista;
        for (size_t i = 0; i < mods.size(); i++)
            if (!solo_activos || marcados.count((int)i)) lista.push_back((int)i);
        cabecera(solo_activos ? "Mods ACTIVOS del perfil" : "Todos los mods de la SD");
        int n = (int)lista.size();
        if (sel >= n) sel = std::max(0, n - 1);
        int ini = std::max(0, std::min(sel - FILAS_LISTA / 2, n - FILAS_LISTA));
        for (int r = ini; r < std::min(n, ini + FILAS_LISTA); r++) {
            int i = lista[r];
            bool on = marcados.count(i);
            const char* col = on ? (en_choque(i) ? ROJO : VERDE) : GRIS;
            printf("%s%s[%c] %-46s %s" RST "\n", r == sel ? "\x1b[7m" : "", col, on ? 'x' : ' ',
                   corta(mods[i].nombre + (mods[i].tiene_plugin ? " [plugin]" : ""), 46).c_str(),
                   corta(slots_txt(mods[i]), 28).c_str());
        }
        printf(GRIS " %zu activos de %zu" RST "\n", marcados.size(), mods.size());
        pie("A prender/apagar   X solo activos/todos   B volver   (rojo = choca)");
        consoleUpdate(NULL);
        u64 k = leer_botones();
        mover_cursor(k, sel, n);
        if (k & HidNpadButton_B) return;
        if (k & HidNpadButton_X) { solo_activos = !solo_activos; sel = 0; }
        if ((k & HidNpadButton_A) && n) {
            int i = lista[sel];
            if (marcados.count(i)) marcados.erase(i);
            else marcados.insert(i);
            cambios = true;
        }
    }
}

static void pantalla_perfiles() {
    int sel = 0;
    for (size_t i = 0; i < workspaces.size(); i++)
        if (workspaces[i].first == ws_editando) sel = (int)i;
    while (appletMainLoop()) {
        cabecera("Perfiles de mods de este usuario");
        for (size_t i = 0; i < workspaces.size(); i++) {
            const auto& w = workspaces[i];
            int cnt = (int)json_numeros(leer(usuarios[u_sel].carpeta + "/" + w.second)).size();
            printf("%s %-28s %4d mods  %s%s" RST "\n", (int)i == sel ? "\x1b[7m" : "", corta(w.first, 28).c_str(), cnt,
                   w.first == ws_activo ? VERDE "<- lo carga Smash " : "", w.first == ws_editando ? ORO "<- editando" : "");
        }
        pie("A editar este   Y editar + que Smash lo cargue   B volver");
        consoleUpdate(NULL);
        u64 k = leer_botones();
        mover_cursor(k, sel, (int)workspaces.size());
        if (k & HidNpadButton_B) return;
        if (k & (HidNpadButton_A | HidNpadButton_Y)) {
            if (cambios && !confirmar("Tienes cambios sin guardar en '" + ws_editando + "'. Descartarlos?")) continue;
            cargar_ws(workspaces[sel].first);
            if (k & HidNpadButton_Y) aviso = activar_ws(ws_editando) ? "Smash cargara '" + ws_editando + "'."
                                                                       : "No pude escribir el perfil activo.";
            else aviso = "Editando '" + ws_editando + "'.";
            return;
        }
    }
}

static void pantalla_plugins() {
    while (appletMainLoop()) {
        auto ps = revisar_plugins();
        cabecera("Revision de plugins (skyline/plugins)");
        printf(" Modo online actual: " CIAN "%s" RST "\n\n", modo_actual().c_str());
        if (ps.empty()) printf(VERDE " Carpeta de plugins limpia." RST "\n");
        else {
            printf(ROJO " Archivos que pueden botar el juego:" RST "\n\n");
            for (auto& p : ps) printf("  " BLANCO "%s" RST "\n     " GRIS "%s" RST "\n", corta(p.archivo, 70).c_str(), p.motivo.c_str());
        }
        printf("\n\n" GRIS " Plugins cargados:" RST "\n");
        for (auto& f : listar(RUTA_SKYLINE + "/plugins", false)) printf("   %s\n", corta(f, 74).c_str());
        pie(ps.empty() ? "L modo NINTENDO   R modo NEXTENDO   B volver"
                       : "A sacar los problemas   L modo NINTENDO   R modo NEXTENDO   B volver");
        consoleUpdate(NULL);
        u64 k = leer_botones();
        if (k & HidNpadButton_B) return;
        if ((k & HidNpadButton_A) && !ps.empty()) {
            int n = sacar_plugins(ps);
            aviso = std::to_string(n) + " archivo(s) movidos a ultimate/_REVISAR_Y_BORRAR/plugins sacados";
        }
        if ((k & HidNpadButton_L) && confirmar("Modo NINTENDO: apagar plugins de Nextendo (para el online oficial)?"))
            aviso = cambiar_modo(false);
        if ((k & HidNpadButton_R) && confirmar("Modo NEXTENDO: prender plugins de Nextendo?")) aviso = cambiar_modo(true);
    }
}

static void progreso(size_t i, size_t n) {
    printf("\x1b[10;3H" ORO "Leyendo mods de la SD... %zu / %zu   " RST, i, n);
    consoleUpdate(NULL);
}

static bool guardar_ui() {
    bool ok = guardar();
    aviso = ok ? "Guardado '" + ws_editando + "' (" + std::to_string(marcados.size()) + " mods activos)."
               : "ERROR: no pude guardar el perfil.";
    return ok;
}

int main(int argc, char* argv[]) {
    consoleInit(NULL);
    padConfigureInput(1, HidNpadStyleSet_NpadStandard);
    padInitializeDefault(&pad);

    printf(CLR);
    cargar_usuarios();
    if (usuarios.empty()) {
        mensaje("No encontre la configuracion de ARCropolis en la SD.\n Abre Smash una vez con mods para que se cree.");
        consoleExit(NULL);
        return 0;
    }
    cargar_mods(progreso);
    cargar_usuario(0);
    { // arrancar en el usuario Mario (Nextendo) si existe
        for (size_t i = 0; i < usuarios.size(); i++)
            if (usuarios[i].carpeta.find("1152921504611340241") != string::npos) { cargar_usuario((int)i); break; }
    }
    if (!revisar_plugins().empty()) aviso = "OJO: hay archivos raros en plugins (opcion 5) que pueden botar el juego.";

    int sel = 0;
    const char* items[] = {"Personajes (elegir mod por slot)", "Todos los mods (prender / apagar)",
                           "Cambiar perfil de mods", "Guardar cambios", "Plugins y modo Nintendo / Nextendo",
                           "Guardar y abrir Smash", "Salir"};
    const int N = 7;
    while (appletMainLoop()) {
        cabecera("Menu principal");
        printf("\n");
        for (int i = 0; i < N; i++)
            printf("%s   %d. %-40s" RST "\n\n", i == sel ? "\x1b[7m" : "", i + 1, items[i]);
        printf("\n" GRIS "   L / R : cambiar de usuario de la Switch (Link / Mario)\n"
               "   Ojo: los cambios se aplican la proxima vez que abras Smash." RST "\n");
        pie("A elegir   L/R usuario   + salir");
        consoleUpdate(NULL);
        u64 k = leer_botones();
        if (k & HidNpadButton_AnyUp) sel = (sel + N - 1) % N;
        if (k & HidNpadButton_AnyDown) sel = (sel + 1) % N;
        if ((k & (HidNpadButton_L | HidNpadButton_R)) && usuarios.size() > 1) {
            if (cambios && !confirmar("Tienes cambios sin guardar. Descartarlos y cambiar de usuario?")) continue;
            int nu = (u_sel + ((k & HidNpadButton_R) ? 1 : (int)usuarios.size() - 1)) % (int)usuarios.size();
            cargar_usuario(nu);
            aviso = "Usuario: " + usuarios[u_sel].nombre;
        }
        bool salir = (k & HidNpadButton_Plus);
        if (k & HidNpadButton_A) {
            aviso.clear();
            switch (sel) {
                case 0: pantalla_personajes(); break;
                case 1: pantalla_todos(); break;
                case 2: pantalla_perfiles(); break;
                case 3: guardar_ui(); break;
                case 4: pantalla_plugins(); break;
                case 5:
                    if (cambios && !guardar_ui()) break;
                    if (ws_activo != ws_editando &&
                        confirmar("Smash carga '" + ws_activo + "', no '" + ws_editando + "'. Hacer que cargue '" +
                                  ws_editando + "'?"))
                        activar_ws(ws_editando);
                    {
                        Result rc = appletRequestLaunchApplication(ID_SMASH, NULL);
                        if (R_FAILED(rc))
                            aviso = "Guardado. No puedo abrir Smash desde aqui (abre el homebrew con R + Smash para eso).";
                        else { consoleExit(NULL); return 0; }
                    }
                    break;
                case 6: salir = true; break;
            }
        }
        if (salir) {
            if (cambios) {
                if (confirmar("Guardar los cambios antes de salir?")) guardar_ui();
            }
            break;
        }
    }
    consoleExit(NULL);
    return 0;
}
