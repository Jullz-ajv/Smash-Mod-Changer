#pragma once
// Red / auto-actualizador del Ultimate Mod Changer (Switch).
// Consulta el ultimo release en GitHub por HTTPS (curl + mbedtls, CA en romfs),
// compara la version y descarga el .nro nuevo de forma segura (temporal + swap).
#include <string>
#include <cstdio>
#include <cstring>
#include <cctype>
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

static size_t cb_mem(char* ptr, size_t sz, size_t nm, void* ud) {
    ((string*)ud)->append(ptr, sz * nm);
    return sz * nm;
}
static size_t cb_file(char* ptr, size_t sz, size_t nm, void* ud) {
    return fwrite(ptr, sz, nm, (FILE*)ud) * sz;
}

static void curl_comun(CURL* c, const string& url) {
    curl_easy_setopt(c, CURLOPT_URL, url.c_str());
    curl_easy_setopt(c, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(c, CURLOPT_MAXREDIRS, 8L);
    curl_easy_setopt(c, CURLOPT_USERAGENT, "UltimateModChanger");
    curl_easy_setopt(c, CURLOPT_CAINFO, "romfs:/cacert.pem");
    curl_easy_setopt(c, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(c, CURLOPT_CONNECTTIMEOUT, 12L);
}

static bool http_get(const string& url, string& out, long timeout = 20) {
    CURL* c = curl_easy_init();
    if (!c) return false;
    out.clear();
    curl_comun(c, url);
    curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, cb_mem);
    curl_easy_setopt(c, CURLOPT_WRITEDATA, &out);
    curl_easy_setopt(c, CURLOPT_TIMEOUT, timeout);
    CURLcode r = curl_easy_perform(c);
    long code = 0;
    curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &code);
    curl_easy_cleanup(c);
    return r == CURLE_OK && code >= 200 && code < 300;
}

static bool http_descargar(const string& url, const string& path) {
    FILE* f = fopen(path.c_str(), "wb");
    if (!f) return false;
    CURL* c = curl_easy_init();
    if (!c) { fclose(f); return false; }
    curl_comun(c, url);
    curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, cb_file);
    curl_easy_setopt(c, CURLOPT_WRITEDATA, f);
    curl_easy_setopt(c, CURLOPT_TIMEOUT, 180L);
    CURLcode r = curl_easy_perform(c);
    long code = 0;
    curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &code);
    curl_easy_cleanup(c);
    fclose(f);
    return r == CURLE_OK && code >= 200 && code < 300;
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
    red_init();
    string body;
    if (!http_get(api, body)) return r;      // ok=false -> sin conexion
    string tag = json_str(body, "tag_name");
    if (tag.empty()) return r;
    r.ok = true;
    r.tag = tag;
    r.url = asset_nro_url(body);
    r.body = json_str_esc(body, "body");
    r.hay = cmp_ver(ver_actual, tag) < 0;
    return r;
}

// Descarga a <destino>.new, valida tamano y reemplaza dejando <destino>.bak.
static bool instalar_update(const string& url, const string& destino) {
    if (url.empty()) return false;
    red_init();
    string tmp = destino + ".new";
    remove(tmp.c_str());
    if (!http_descargar(url, tmp)) { remove(tmp.c_str()); return false; }
    struct stat st;
    if (stat(tmp.c_str(), &st) != 0 || st.st_size < 500000) { remove(tmp.c_str()); return false; }
    string bak = destino + ".bak";
    remove(bak.c_str());
    rename(destino.c_str(), bak.c_str());                 // respaldo del actual
    if (rename(tmp.c_str(), destino.c_str()) != 0) {      // intenta reemplazar
        rename(bak.c_str(), destino.c_str());             // si falla, restaura
        return false;
    }
    return true;
}
