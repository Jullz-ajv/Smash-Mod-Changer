#pragma once
// Red / auto-actualizador del Ultimate Mod Changer (Switch).
// Consulta el ultimo release en GitHub por HTTPS (curl + mbedtls, CA en romfs),
// compara la version y descarga el .nro nuevo de forma segura (temporal + swap).
#include <string>
#include <cstdio>
#include <cstring>
#include <cctype>
#include <cerrno>
#include <unistd.h>
#include <sys/stat.h>
#include <switch.h>
#include <curl/curl.h>

using std::string;

static bool g_red_ok = false;
static void red_init() {
    if (g_red_ok) return;
    socketInitializeDefault();
    curl_global_init(CURL_GLOBAL_DEFAULT);
    g_red_ok = true;
}

// diagnostico del ultimo intento de red (para mostrar en pantalla si algo falla)
static string g_red_err;
// callback de progreso que pone la UI (fraccion 0..1 de la descarga)
static void (*g_prog_cb)(double frac) = nullptr;

static size_t cb_mem(char* ptr, size_t sz, size_t nm, void* ud) {
    ((string*)ud)->append(ptr, sz * nm);
    return sz * nm;
}
static size_t cb_file(char* ptr, size_t sz, size_t nm, void* ud) {
    return fwrite(ptr, sz, nm, (FILE*)ud) * sz;
}
static int cb_xfer(void*, curl_off_t dltotal, curl_off_t dlnow, curl_off_t, curl_off_t) {
    if (g_prog_cb && dltotal > 0) g_prog_cb((double)dlnow / (double)dltotal);
    return 0;
}

static char g_errbuf[CURL_ERROR_SIZE];
static void curl_comun(CURL* c, const string& url) {
    g_errbuf[0] = 0;
    curl_easy_setopt(c, CURLOPT_URL, url.c_str());
    curl_easy_setopt(c, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(c, CURLOPT_MAXREDIRS, 10L);
    curl_easy_setopt(c, CURLOPT_USERAGENT, "UltimateModChanger");
    curl_easy_setopt(c, CURLOPT_CAINFO, "romfs:/cacert.pem");
    curl_easy_setopt(c, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(c, CURLOPT_CONNECTTIMEOUT, 25L);
    curl_easy_setopt(c, CURLOPT_ERRORBUFFER, g_errbuf);
    curl_easy_setopt(c, CURLOPT_ACCEPT_ENCODING, "");   // deja que el server elija (gzip/identity)
    curl_easy_setopt(c, CURLOPT_HTTP_VERSION, CURL_HTTP_VERSION_1_1);  // evita problemas de HTTP/2 en homebrew
}

static void guardar_err(const char* fase, CURLcode r, long code, long bytes) {
    char b[640];
    snprintf(b, sizeof b, "%s: curl %d (%s) HTTP %ld, %ld bytes",
             fase, (int)r, (g_errbuf[0] ? g_errbuf : curl_easy_strerror(r)), code, bytes);
    g_red_err = b;
}

static bool http_get(const string& url, string& out, long timeout = 25) {
    for (int intento = 0; intento < 2; intento++) {
        CURL* c = curl_easy_init();
        if (!c) { g_red_err = "no pude iniciar curl"; return false; }
        out.clear();
        curl_comun(c, url);
        curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, cb_mem);
        curl_easy_setopt(c, CURLOPT_WRITEDATA, &out);
        curl_easy_setopt(c, CURLOPT_TIMEOUT, timeout);
        CURLcode r = curl_easy_perform(c);
        long code = 0;
        curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &code);
        curl_easy_cleanup(c);
        if (r == CURLE_OK && code >= 200 && code < 300) return true;
        guardar_err("consulta", r, code, (long)out.size());
    }
    return false;
}

static bool http_descargar(const string& url, const string& path) {
    for (int intento = 0; intento < 2; intento++) {
        FILE* f = fopen(path.c_str(), "wb");
        if (!f) { g_red_err = "no pude crear el archivo temporal"; return false; }
        CURL* c = curl_easy_init();
        if (!c) { fclose(f); g_red_err = "no pude iniciar curl"; return false; }
        curl_comun(c, url);
        curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, cb_file);
        curl_easy_setopt(c, CURLOPT_WRITEDATA, f);
        curl_easy_setopt(c, CURLOPT_TIMEOUT, 300L);
        curl_easy_setopt(c, CURLOPT_NOPROGRESS, 0L);
        curl_easy_setopt(c, CURLOPT_XFERINFOFUNCTION, cb_xfer);
        CURLcode r = curl_easy_perform(c);
        long code = 0;
        curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &code);
        curl_easy_cleanup(c);
        long bytes = ftell(f);
        fclose(f);
        if (r == CURLE_OK && code >= 200 && code < 300) return true;
        guardar_err("descarga", r, code, bytes);
    }
    return false;
}

// --- parseo minimo del JSON del release ---
static string json_str(const string& j, const string& clave) {
    string pat = "\"" + clave + "\"";
    size_t p = j.find(pat);
    if (p == string::npos) return "";
    p = j.find(':', p + pat.size());
    if (p == string::npos) return "";
    size_t a = j.find('"', p);
    if (a == string::npos) return "";
    size_t b = j.find('"', a + 1);
    if (b == string::npos) return "";
    return j.substr(a + 1, b - a - 1);
}
// extrae un string JSON respetando escapes (\n, \", \\, \uXXXX...) y lo desescapa
static string json_str_esc(const string& j, const string& clave) {
    string pat = "\"" + clave + "\"";
    size_t p = j.find(pat);
    if (p == string::npos) return "";
    p = j.find(':', p + pat.size());
    if (p == string::npos) return "";
    size_t a = j.find('"', p);
    if (a == string::npos) return "";
    string out;
    for (size_t i = a + 1; i < j.size(); i++) {
        char c = j[i];
        if (c == '\\' && i + 1 < j.size()) {
            char n = j[++i];
            switch (n) {
                case 'n': out += '\n'; break;
                case 't': out += ' '; break;
                case 'r': break;
                case '"': out += '"'; break;
                case '\\': out += '\\'; break;
                case '/': out += '/'; break;
                case 'u': i += 4; out += ' '; break;   // ignora escapes unicode
                default: out += n;
            }
        } else if (c == '"') break;
        else out += c;
    }
    return out;
}
// URL del asset .nro: busca el nombre y luego su browser_download_url
static string asset_nro_url(const string& j) {
    size_t p = j.find("UltimateModChanger.nro");
    if (p == string::npos) return "";
    size_t b = j.find("browser_download_url", p);
    if (b == string::npos) return "";
    size_t c = j.find(':', b);
    size_t a = j.find('"', c);
    size_t e = (a == string::npos) ? string::npos : j.find('"', a + 1);
    if (a == string::npos || e == string::npos) return "";
    return j.substr(a + 1, e - a - 1);
}

static void parse_ver(const string& s, int v[3]) {
    v[0] = v[1] = v[2] = 0;
    size_t k = 0;
    while (k < s.size() && !isdigit((unsigned char)s[k])) k++;
    for (int i = 0; i < 3 && k < s.size();) {
        int n = 0; bool any = false;
        while (k < s.size() && isdigit((unsigned char)s[k])) { n = n * 10 + (s[k] - '0'); k++; any = true; }
        if (any) v[i++] = n;
        if (k < s.size() && s[k] == '.') k++; else break;
    }
}
static int cmp_ver(const string& a, const string& b) {
    int x[3], y[3]; parse_ver(a, x); parse_ver(b, y);
    for (int i = 0; i < 3; i++) if (x[i] != y[i]) return x[i] < y[i] ? -1 : 1;
    return 0;
}

struct InfoUpd {
    bool ok = false;     // la consulta funciono
    bool hay = false;    // hay una version mas nueva
    string tag;          // ultima version (ej. v2.2.0)
    string url;          // url del .nro nuevo
    string body;         // notas del release (changelog)
};

static InfoUpd buscar_update(const string& api, const string& ver_actual) {
    InfoUpd r;
    g_red_err.clear();
    red_init();
    string body;
    if (!http_get(api, body)) return r;      // ok=false -> sin conexion (g_red_err tiene el detalle)
    string tag = json_str(body, "tag_name");
    if (tag.empty()) { g_red_err = "GitHub respondio pero sin 'tag_name' (HTTP ok, " + std::to_string(body.size()) + " bytes)"; return r; }
    r.ok = true;
    r.tag = tag;
    r.url = asset_nro_url(body);
    r.body = json_str_esc(body, "body");
    r.hay = cmp_ver(ver_actual, tag) < 0;
    return r;
}

// Resultado de instalar_update
enum { UPD_ERROR = 0, UPD_OK = 1, UPD_PENDIENTE = 2 };

// Reemplaza el .nro en caliente. true si quedo aplicado; si falla, SIEMPRE deja
// g_red_err con el detalle (nunca en blanco) y conserva el .new para reintentar.
static bool swap_nro(const string& tmp, const string& destino) {
    // Sobrescribe el CONTENIDO del .nro en su sitio. El loader ya leyo el .nro a RAM
    // al lanzarlo, asi que reescribir el archivo es seguro y funciona aunque el
    // 'rename' del archivo en uso falle en ciertos loaders (causa de updates que
    // "se descargan" pero no cambian la version al reiniciar).
    FILE* in = fopen(tmp.c_str(), "rb");
    if (!in) { g_red_err = string("no pude abrir la descarga: ") + strerror(errno); return false; }
    FILE* out = fopen(destino.c_str(), "wb");   // O_TRUNC: sobrescribe lo que haya
    if (!out) { fclose(in); g_red_err = string("no pude escribir el .nro (") + destino + "): " + strerror(errno); return false; }
    char buf[65536]; size_t n; bool ok = true;
    while ((n = fread(buf, 1, sizeof buf, in)) > 0) {
        if (fwrite(buf, 1, n, out) != n) { ok = false; g_red_err = string("error escribiendo el .nro: ") + strerror(errno); break; }
    }
    if (ferror(in) && ok) { ok = false; g_red_err = string("error leyendo la descarga: ") + strerror(errno); }
    fclose(in);
    if (fclose(out) != 0 && ok) { ok = false; g_red_err = string("error al cerrar el .nro: ") + strerror(errno); }
    if (ok) remove(tmp.c_str());                // ya aplicado: limpia el .new
    return ok;
}

// Descarga a <destino>.new, valida tamano y lo intenta aplicar en caliente.
// UPD_OK: aplicado ya. UPD_PENDIENTE: descargado, se aplica al reabrir. UPD_ERROR: fallo (g_red_err).
static int instalar_update(const string& url, const string& destino) {
    g_red_err.clear();
    if (url.empty()) { g_red_err = "no tengo la URL del .nro"; return UPD_ERROR; }
    red_init();
    string tmp = destino + ".new";
    remove(tmp.c_str());
    if (!http_descargar(url, tmp)) { remove(tmp.c_str()); return UPD_ERROR; }   // g_red_err tiene el detalle
    struct stat st;
    long tam = (stat(tmp.c_str(), &st) == 0) ? (long)st.st_size : -1;
    if (tam < 500000) {
        g_red_err = "descarga incompleta (" + std::to_string(tam) + " bytes). Puede ser SD llena o corte de red.";
        remove(tmp.c_str());
        return UPD_ERROR;
    }
    if (swap_nro(tmp, destino)) return UPD_OK;   // se pudo reemplazar en caliente
    g_red_err.clear();                           // no es error: el .new queda listo para el proximo arranque
    return UPD_PENDIENTE;
}

// Al arrancar: si quedo una actualizacion descargada (.new), la aplica ahora que el
// .nro ya esta cargado en RAM (el archivo no esta tomado) y relanza la version nueva.
// Devuelve true si relanzo (el caller debe salir con return 0).
static bool aplicar_update_pendiente(const string& destino) {
    string tmp = destino + ".new";
    struct stat st;
    if (stat(tmp.c_str(), &st) != 0) return false;             // no hay nada pendiente
    if ((long)st.st_size < 500000) { remove(tmp.c_str()); return false; }  // .new corrupto, descartar
    if (!swap_nro(tmp, destino)) return false;                 // no se pudo; se reintenta el proximo arranque
    envSetNextLoad(destino.c_str(), destino.c_str());          // relanza el .nro nuevo al salir
    return true;
}
