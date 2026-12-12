# -*- coding: utf-8 -*-
"""
Ultimate Mod Changer - gestor de mods de Smash Ultimate (ARCropolis) para PC.

Pestañas:
  - Perfiles:   activar/desactivar mods por perfil, peso, chequeo online, vista previa,
                cambiar de slot, modo Nintendo/Nextendo, restaurar respaldos.
  - Personajes: grilla de slots C00-C07 por luchador del perfil abierto.
  - Copiar del PC: pasar mods desde tus carpetas del PC a la SD avisando choques.
  - Limpieza:   duplicados, carpetas vacías, archivos basura y entradas huérfanas.

Regla de oro: no borra nada. Lo que sobra se mueve a _REVISAR_Y_BORRAR y cada
perfil se respalda antes de guardarlo.
"""
import csv
import hashlib
import json
import os
import re
import shutil
import string
import threading
import time
import zlib
import sys
import tkinter as tk
import tkinter.font as tkfont
from tkinter import ttk, messagebox, simpledialog, filedialog

# ---------------------------------------------------------------- constantes
# Los nombres de los perfiles ya NO son fijos: cada usuario pone los suyos
# (se guardan en umc_config.json). Por defecto se muestran como "Consola XXXXX".
PLUGINS_NEXTENDO = ("libssbu_online_deluxe.nro", "libssbu_pia_manager.nro", "libssbusync.nro",
                    "libnx_over.nro", "libimgui_smash.nro", "libarc_network.nro")
PLUGINS_ULTS = ("libarcropolis.nro", "libsmashline_plugin.nro", "libnro_hook.nro", "libparam_config.nro",
                "libthe_csk_collection.nro", "libone_slot_eff.nro", "libstage_config.nro")
WS_ULTS = "Ultimate S"
CARPETA_PLUGINS_ULTS = "plugins_ultimate_s"     # dentro del pack en el PC: plugins que SOLO usa Ultimate S
MARCA_PLUGINS_ULTS = "_umc_plugins_ultimate_s.txt"
RUTA_SKYLINE = os.path.join("atmosphere", "contents", "01006A800016E000", "romfs", "skyline")
CARPETAS_MOD = {"fighter", "ui", "effect", "sound", "stage", "stream;", "camera", "item", "assist",
                "boss", "enemy", "spirits", "param", "prebuilt;", "standard", "common", "pokemon", "finding", "append"}
COMBINABLES = ("config.json", "info.toml", "victory.toml", "plugin.nro")
COMBINABLES_EXT = (".xmsbt", ".prcxml", ".prcx", ".stprm", ".stdat", ".txt", ".md", ".toml",
                   ".png", ".jpg", ".jpeg", ".webp", ".gif")
BASURA_EXT = (".png", ".psd", ".blend", ".blend1", ".fbx", ".dae", ".smd", ".tga", ".dds",
              ".xcf", ".kra", ".zip", ".rar", ".7z", ".bak", ".tmp", ".db")
IMAGENES_PREVIEW = ("preview.png", "preview.jpg", "preview.jpeg", "preview.webp", "render.png",
                    "render.jpg", "thumbnail.png", "image.png")
# Grupos de HUD/UI: (patrón en la ruta del archivo, nombre del grupo). Dentro de un grupo conviene uno solo activo.
GRUPOS_UI = (
    (r'(^|/)ui/font/|^prebuilt;/ui/font/', "Fuentes"),
    (r'^ui/layout/menu/main_menu', "Menú principal (tema)"),
    (r'^ui/layout/menu/title', "Pantalla de título"),
    (r'^ui/layout/menu/chara_select', "Selección de personaje"),
    (r'^ui/layout/menu/online', "Arena / menú online"),
    (r'^ui/layout/menu/rule_', "Reglas"),
    (r'^ui/layout/menu/com_', "Marcos y fondos de menú"),
    (r'^ui/layout/system/loading', "Ícono de carga"),
    (r'^ui/layout/system/fade', "Transiciones"),
    (r'^ui/layout/info', "Centro de información"),
    (r'^(stream;/)?movie/', "Intro / videos"),
    (r'^sound/bank/narration', "Voz del narrador"),
    (r'^flags/', "Opciones del juego"),
    (r'^effect/system/', "Efectos del sistema (golpes, KO)"),
)
NOMBRES_STAGE = {
    "end": "Destino Final", "battlefield": "Campo de Batalla", "battlefield_s": "Campo de Batalla pequeño",
    "battlefield_l": "Gran Campo de Batalla", "animal_village": "Smashville", "animal_city": "Ciudad Smash",
    "poke_stadium": "Estadio Pokémon", "poke_stadium2": "Estadio Pokémon 2", "trail_castle": "Hollow Bastion",
    "fox_lylatcruise": "Crucero Lylat", "dk_jungle": "Jungla Kongo", "mario_castle64": "Castillo de Peach (64)",
    "zelda_skyward": "Skyloft", "kirby_pupupu64": "Dream Land (64)", "yoshi_story": "Yoshi's Story",
    "wario_gamer": "Gamer", "mario_galaxy": "Mario Galaxy", "spirits_roulette": "Ruleta de espíritus",
    "dracula_castle": "Castillo de Drácula", "jack_mementoes": "Mementos", "brave_altar": "Yggdrasil",
    "dolly_stadium": "King of Fighters Stadium", "fe_shrine": "Monasterio Garreg Mach", "tantan_spring": "Spring Stadium",
    "pickel_world": "Minecraft World", "ff_midgar": "Midgar", "xeno_alst": "Alrest", "demon_dojo": "Mishima Dojo",
    "streetfighter": "Suzaku Castle", "pac_land": "Pac-Land", "wily_castle": "Castillo del Dr. Wily",
}
TIPOS = {"skin": "Skin", "efecto": "Efecto", "ui": "HUD / UI", "escenario": "Escenario", "otro": "Otro"}

# Animaciones que solo son visuales (burlas, victoria/derrota, entrada, cara/ojos, poses de espera de menú)
ANIM_COSMETICA = re.compile(r'(appeal|win|lose|entry|eyelid|face|blink|mouth|result|clap|default)')
PESO_PERFIL_AVISO_MB = 1200      # aviso suave: perfil muy cargado para online
PESO_MOD_AVISO_MB = 120          # aviso suave: mod individual pesado

PC_MODS_DEFECTO = os.path.join(os.path.expanduser("~"), "Desktop", "mods")
PC_CARPETAS = ("mods skins TOTAL", "mods effects", "Mods stages", "mods hud, fuentes y varios",
               "mods moveset", "Mods animaciones NOTWIFISAFE", "Mods pendientes a meter")

# Nombres por defecto de las subcarpetas de la base del PC (editables en Configuracion)
CARPETAS_DEFECTO = {
    "skins":       "mods skins TOTAL",
    "effects":     "mods effects",
    "stages":      "Mods stages",
    "hud":         "mods hud, fuentes y varios",
    "movesets":    "mods moveset",
    "notwifisafe": "Mods animaciones NOTWIFISAFE",
    "pendientes":  "Mods pendientes a meter",
}
ETIQUETA_CARPETA = {
    "skins":       "Skins (por personaje)",
    "effects":     "Efectos",
    "stages":      "Escenarios",
    "hud":         "HUD / fuentes / varios",
    "movesets":    "Movesets",
    "notwifisafe": "Animaciones NOT wifi-safe",
    "pendientes":  "Pendientes por meter",
}


# ---------------------------------------------------------------- tema visual (estilo Smash)
# Paleta v3.0.0 (identidad compartida con Switch): oscuro cálido + rojo Smash + dorado refinado
C_FONDO = "#0f0a0c"
C_PANEL = "#1b1016"
C_CAMPO = "#241820"
C_BORDE = "#3a2730"
C_HOVER = "#2c1f28"
C_FILA_PAR = "#1e141b"
C_SEL = "#e2392b"
C_TEXTO = "#f4ebee"
C_SUAVE = "#a8929c"
C_ROJO = "#e2392b"
C_ORO = "#ecc063"
C_VERDE_FILA = "#1d3a2a"
C_ROJO_FILA = "#4b1f24"
C_AMARILLO_FILA = "#4a3f16"
C_HEADER = "#9e201b"
FUENTE = "Segoe UI"
FUENTE_TITULO = "Bebas Neue"   # se registra en runtime; si falla, cae a Segoe UI
TAM = 10
VERSION_APP = "3.1.4"
REPO_API = "https://api.github.com/repos/Jullz-ajv/Ultimate-Mod-Changer/releases/latest"


# ---------------------------------------------------------------- utilidades
NOMBRES_PJ = {
    "mario": "Mario", "donkey": "Donkey Kong", "link": "Link", "samus": "Samus", "samusd": "Dark Samus",
    "yoshi": "Yoshi", "kirby": "Kirby", "fox": "Fox", "pikachu": "Pikachu", "luigi": "Luigi", "ness": "Ness",
    "captain": "Captain Falcon", "purin": "Jigglypuff", "peach": "Peach", "daisy": "Daisy", "koopa": "Bowser",
    "koopag": "Giga Bowser", "ice_climber": "Ice Climbers", "popo": "Ice Climbers - Popo",
    "nana": "Ice Climbers - Nana", "sheik": "Sheik", "zelda": "Zelda", "mariod": "Dr. Mario", "pichu": "Pichu",
    "falco": "Falco", "marth": "Marth", "lucina": "Lucina", "younglink": "Young Link", "ganon": "Ganondorf",
    "mewtwo": "Mewtwo", "roy": "Roy", "chrom": "Chrom", "gamewatch": "Mr. Game & Watch",
    "metaknight": "Meta Knight", "pit": "Pit", "pitb": "Dark Pit", "szerosuit": "Zero Suit Samus",
    "wario": "Wario", "snake": "Snake", "ike": "Ike", "ptrainer": "Pokémon Trainer",
    "ptrainer_low": "Pokémon Trainer", "pzenigame": "Squirtle", "pfushigisou": "Ivysaur",
    "plizardon": "Charizard", "diddy": "Diddy Kong", "lucas": "Lucas", "sonic": "Sonic",
    "dedede": "King Dedede", "pikmin": "Olimar", "lucario": "Lucario", "robot": "R.O.B.",
    "toonlink": "Toon Link", "wolf": "Wolf", "murabito": "Villager", "rockman": "Mega Man",
    "wiifit": "Wii Fit Trainer", "rosetta": "Rosalina & Luma", "littlemac": "Little Mac",
    "gekkouga": "Greninja", "miifighter": "Mii Brawler", "miiswordsman": "Mii Swordfighter",
    "miigunner": "Mii Gunner", "palutena": "Palutena", "pacman": "Pac-Man", "reflet": "Robin",
    "shulk": "Shulk", "koopajr": "Bowser Jr.", "duckhunt": "Duck Hunt", "ryu": "Ryu", "ken": "Ken",
    "cloud": "Cloud", "kamui": "Corrin", "bayonetta": "Bayonetta", "inkling": "Inkling", "ridley": "Ridley",
    "simon": "Simon", "richter": "Richter", "krool": "King K. Rool", "shizue": "Isabelle",
    "gaogaen": "Incineroar", "packun": "Piranha Plant", "jack": "Joker", "brave": "Hero",
    "buddy": "Banjo & Kazooie", "dolly": "Terry", "master": "Byleth", "tantan": "Min Min",
    "pickel": "Steve", "edge": "Sephiroth", "eflame": "Pyra", "elight": "Mythra", "element": "Pyra / Mythra",
    "demon": "Kazuya", "trail": "Sora",
}


def _mezcla(c1, c2, t):
    a = [int(c1[i:i + 2], 16) for i in (1, 3, 5)]
    b = [int(c2[i:i + 2], 16) for i in (1, 3, 5)]
    return "#%02x%02x%02x" % tuple(int(round(a[k] + (b[k] - a[k]) * t)) for k in range(3))


def imagen_redondeada(maestro, ancho, alto, radio, relleno, borde, fondo, grosor=1):
    """Rectángulo con esquinas redondeadas y suavizado (antialias) mezclado contra el fondo."""
    def cobertura(x, y, inset):
        r = max(0.5, radio - inset)
        x0, y0, x1, y1 = inset, inset, ancho - inset, alto - inset
        cx = min(max(x, x0 + r), x1 - r)
        cy = min(max(y, y0 + r), y1 - r)
        d = ((x - cx) ** 2 + (y - cy) ** 2) ** 0.5 - r
        return min(1.0, max(0.0, 0.5 - d))
    filas = []
    for j in range(alto):
        fila = []
        for i in range(ancho):
            x, y = i + 0.5, j + 0.5
            afuera = cobertura(x, y, 0)
            adentro = cobertura(x, y, grosor) if borde != relleno else afuera
            col = _mezcla(fondo, borde, afuera)
            col = _mezcla(col, relleno, adentro)
            fila.append(col)
        filas.append("{" + " ".join(fila) + "}")
    img = tk.PhotoImage(master=maestro, width=ancho, height=alto)
    img.put(" ".join(filas))
    return img


def nombre_pj(pj):
    """'brave' -> 'Hero (brave)'. Si el nombre interno es igual al inglés, solo 'Cloud'."""
    ing = NOMBRES_PJ.get(pj, pj.replace("_", " ").title())
    if re.sub(r"[^a-z]", "", ing.lower()) == re.sub(r"[^a-z]", "", pj.lower()):
        return ing
    return f"{ing} ({pj})"


def fmt_slot(n):
    return f"{n:02d}"


def mb(b):
    return b / (1024 * 1024)


def hash_mod(nombre):
    ruta = ("sd:/ultimate/mods/" + nombre).encode("utf-8")
    return (len(ruta) << 32) | zlib.crc32(ruta)


def buscar_sd():
    out = []
    for letra in string.ascii_uppercase:
        raiz = letra + ":\\"
        if os.path.isdir(os.path.join(raiz, "ultimate", "arcropolis", "config")):
            out.append(raiz)
    return out


def leer_json(ruta, defecto):
    try:
        with open(ruta, "r", encoding="utf-8") as f:
            return json.load(f)
    except Exception:
        return defecto


def leer_texto(ruta):
    try:
        with open(ruta, "r", encoding="utf-8") as f:
            return f.read().strip()
    except Exception:
        return ""


def cambiar_slot_texto(texto, src, dst):
    S, D = fmt_slot(src), fmt_slot(dst)
    t = re.sub(r'(?<![A-Za-z0-9])c' + S + r'(?=$|[/"\\])', 'c' + D, texto)
    t = re.sub(r'_c' + S + r'(?=$|[._/"\\])', '_c' + D, t)
    t = re.sub(r'(chara_\d+_[a-z0-9_]+?)_' + S + r'(?=\.bntx)', r'\1_' + D, t)
    t = re.sub(r'(nam_chr\d_)' + S + r'(_)', r'\g<1>' + D + r'\2', t)
    return t


def es_mod(ruta):
    try:
        hijos = {h.lower() for h in os.listdir(ruta)}
    except Exception:
        return False
    return bool(hijos & CARPETAS_MOD)


def mover_a_revisar(raiz_revisar, ruta, subcarpeta):
    destino_dir = os.path.join(raiz_revisar, subcarpeta)
    os.makedirs(destino_dir, exist_ok=True)
    destino = os.path.join(destino_dir, os.path.basename(ruta))
    if os.path.exists(destino):
        destino += "_" + time.strftime("%H%M%S")
    shutil.move(ruta, destino)
    return destino


def analizar_mod(base):
    """Lee un mod y devuelve info: archivos, peso, slots, luchadores, riesgos online, basura, preview."""
    info = {"files": [], "bytes": 0, "slots": set(), "fighters": set(), "riesgos": set(), "revisar": set(),
            "basura": [], "preview": None, "firma": None, "slot_fighter": set(), "vacio": True,
            "ef": {}, "tipo": "otro", "grupos": set(), "contenido": set()}
    firma = hashlib.md5()
    for raiz, dirs, archivos in os.walk(base):
        dirs.sort()
        rel_dir = os.path.relpath(raiz, base).replace("\\", "/")
        partes = [] if rel_dir == "." else rel_dir.lower().split("/")
        for d in dirs:
            m = re.fullmatch(r'c(\d{2,3})', d.lower())
            # ignorar gorros de copia de Kirby (copy_*): es Kirby copiando a otro, no un skin de Kirby
            if m and partes[:1] == ["fighter"] and len(partes) >= 2 and not any(s.startswith("copy_") for s in partes):
                info["slots"].add(int(m.group(1)))
                info["slot_fighter"].add((partes[1], int(m.group(1))))
        for a in sorted(archivos):
            p = os.path.join(raiz, a)
            try:
                tam = os.path.getsize(p)
            except OSError:
                tam = 0
            al = a.lower()
            rel = al if not partes else "/".join(partes) + "/" + al
            info["bytes"] += tam
            info["vacio"] = False
            firma.update(f"{rel}:{tam};".encode("utf-8", "ignore"))
            if not partes:
                if al in IMAGENES_PREVIEW:
                    if info["preview"] is None or al.startswith("preview.png"):
                        info["preview"] = p
                elif al.endswith((".png", ".jpg", ".jpeg", ".webp", ".gif")) and info["preview"] is None:
                    info["preview"] = p
                continue
            if es_archivo_sistema(al):
                info["basura"].append(p)
                continue
            info["files"].append(rel)
            info["contenido"].add(f"{rel}:{tam}")
            # luchador
            if partes[0] == "fighter" and len(partes) >= 2:
                info["fighters"].add(partes[1])
            m = re.fullmatch(r'chara_\d+_([a-z0-9_]+?)_(\d{2})\.bntx', al)
            if m:
                info["fighters"].add(m.group(1))
                info["slots"].add(int(m.group(2)))
                info["slot_fighter"].add((m.group(1), int(m.group(2))))
            m = re.search(r'(?:vc|se)_([a-z0-9_]+?)_c(\d{2,3})\.', al)
            if m:
                info["slots"].add(int(m.group(2)))
                info["slot_fighter"].add((m.group(1), int(m.group(2))))
            m = re.search(r'ef_([a-z0-9_]+?)_c(\d{2,3})\.eff$', al)
            if m:
                info["slots"].add(int(m.group(2)))
            # efectos de luchador: por slot (ef_pj_c05.eff, carpetas cXX/trail_cXX) o GLOBAL (ef_pj.eff)
            if partes[0] == "effect" and len(partes) >= 3 and partes[1] == "fighter":
                pj = partes[2]
                ms = re.search(r'(?:^|_)c(\d{2,3})(?:\.|$)', al) or next(
                    (re.search(r'(?:^|_)c(\d{2,3})$', x) for x in partes[3:] if re.search(r'(?:^|_)c(\d{2,3})$', x)), None)
                info["ef"].setdefault(pj, set()).add(int(ms.group(1)) if ms else "G")
            # riesgos para online
            if al.endswith(".nro"):
                info["riesgos"].add("plugin propio")
            if partes[0] == "fighter" and "motion" in partes:
                if al == "motion_list.bin":
                    info["riesgos"].add("cambia lista de animaciones")
                elif al.endswith(".nuanmb") and not ANIM_COSMETICA.search(al):
                    info["revisar"].add("animaciones de ataque/movimiento")
            if partes[0] == "fighter" and "param" in partes:
                info["riesgos"].add("cambia parámetros")
            if al.endswith(".prc") and al != "swing.prc" and partes[0] in ("fighter", "param"):
                info["riesgos"].add("cambia parámetros")
            if partes[0] == "stage" and (al.endswith(".lvd") or "param" in partes):
                info["riesgos"].add("cambia forma/colisión del escenario")
            if partes[0] == "fighter" and al.endswith((".lua", ".lc")):
                info["riesgos"].add("cambia scripts")
            # basura dentro del mod
            if al.endswith(BASURA_EXT) and not (partes[0] == "ui" and al.endswith(".png")):
                info["basura"].append(p)
    # tipo de mod y grupos de HUD/UI
    fs = info["files"]
    if any(f.startswith("fighter/") and "/model/" in f for f in fs):
        info["tipo"] = "skin"
    elif any(f.startswith("stage/") for f in fs):
        info["tipo"] = "escenario"
    elif info["ef"] or any(f.startswith("effect/") for f in fs):
        info["tipo"] = "efecto"
    elif any(f.startswith(("ui/", "prebuilt;/ui/", "stream;/", "movie/", "flags/", "sound/")) for f in fs):
        info["tipo"] = "ui"
    for f in fs:
        hit = False
        for patron, grupo in GRUPOS_UI:
            if re.search(patron, f):
                info["grupos"].add(grupo)
                hit = True
                break
        if not hit and f.startswith("ui/layout/"):
            info["grupos"].add("Otros menús")
    nombre_original = os.path.basename(os.path.normpath(base))
    nombre_carpeta = nombre_original.lower()
    if re.search(r'no\s*-?\s*wifi|nowifi|no wifisafe', nombre_carpeta):
        info["riesgos"].add("el nombre dice que NO es wifi-safe")
    aplicar_veredicto(nombre_original, info)
    if tam_total_util(info) == 0:
        info["vacio"] = True
    info["firma"] = firma.hexdigest() if not info["vacio"] else None
    return info


def es_archivo_sistema(nombre):
    """Archivos que crea Mac/Windows al copiar (.DS_Store, ._algo, Thumbs.db): el juego no los usa."""
    n = nombre.lower()
    return n.startswith("._") or n in (".ds_store", "thumbs.db", "desktop.ini", ".localized")


if getattr(sys, "frozen", False):
    AQUI = os.path.dirname(sys.executable)          # carpeta del .exe: escribible, persiste la config
    RES = getattr(sys, "_MEIPASS", AQUI)            # recursos empaquetados (imagenes): solo lectura
else:
    AQUI = os.path.dirname(os.path.abspath(__file__))
    RES = AQUI


def _registrar_fuente_titulo():
    """Registra Bebas Neue (empaquetada) para el titulo/pestanas, estilo Smash. Si falla, se usa Segoe UI."""
    try:
        ruta = os.path.join(RES, "bebas.ttf")
        if sys.platform.startswith("win") and os.path.exists(ruta):
            import ctypes
            ctypes.windll.gdi32.AddFontResourceExW(ctypes.c_wchar_p(ruta), 0x10, 0)  # FR_PRIVATE
    except Exception:
        pass


_registrar_fuente_titulo()
RUTA_VEREDICTOS = os.path.join(AQUI, "online_veredictos.json")
VEREDICTOS = {}

RUTA_CONFIG_APP = os.path.join(AQUI, "umc_config.json")


def cargar_config():
    cfg = {"pc_mods": PC_MODS_DEFECTO, "carpetas": dict(CARPETAS_DEFECTO),
           "sd_preferida": "", "configurado": False,
           "perfiles": {}, "id_online": "", "id_party": "", "idioma": "es"}
    try:
        with open(RUTA_CONFIG_APP, "r", encoding="utf-8") as f:
            d = json.load(f)
        cfg["idioma"] = "en" if d.get("idioma") == "en" else "es"
        if isinstance(d.get("pc_mods"), str) and d["pc_mods"]:
            cfg["pc_mods"] = d["pc_mods"]
        cfg["sd_preferida"] = d.get("sd_preferida", "") or ""
        cfg["configurado"] = bool(d.get("configurado", False))
        if isinstance(d.get("perfiles"), dict):
            cfg["perfiles"] = {str(k): str(v) for k, v in d["perfiles"].items() if str(v).strip()}
        cfg["id_online"] = str(d.get("id_online", "") or "")
        cfg["id_party"] = str(d.get("id_party", "") or "")
        c = d.get("carpetas", {})
        for k in CARPETAS_DEFECTO:
            v = c.get(k)
            if isinstance(v, str) and v.strip():
                cfg["carpetas"][k] = v.strip()
    except Exception:
        pass
    return cfg


def guardar_config(cfg):
    try:
        with open(RUTA_CONFIG_APP, "w", encoding="utf-8") as f:
            json.dump(cfg, f, ensure_ascii=False, indent=2)
        return True
    except Exception:
        return False


# ================================================================ idioma ES / EN
def _cargar_idioma():
    try:
        with open(RUTA_CONFIG_APP, "r", encoding="utf-8") as f:
            return "en" if json.load(f).get("idioma") == "en" else "es"
    except Exception:
        return "es"


IDIOMA = _cargar_idioma()

# Diccionario español -> inglés. La traducción se aplica sola al texto de los
# widgets (ver abajo); si una cadena no está acá se deja tal cual (nombres de
# mods, rutas, etc. no se tocan).
TR = {
    "Abrir carpeta del mod": "Open mod folder",
    "Abrir en GameBanana": "Open in GameBanana",
    "Abrir imagen": "Open image",
    "Activarlos en el perfil que estoy editando": "Enable them in the profile I'm editing",
    "Actualizar": "Update",
    "Actualización disponible": "Update available",
    "Actualización descargada": "Update downloaded",
    "Agregar imagen...": "Add image...",
    "Apagar el mod culpable": "Disable the culprit mod",
    "Archivo": "File",
    "Así quedarían tus mods nuevos": "This is how your new mods would look",
    "Bienvenido a Ultimate Mod Changer": "Welcome to Ultimate Mod Changer",
    "Busca y elige un resultado": "Search and pick a result",
    "Buscando...": "Searching...",
    "Buscar": "Search",
    "Buscar duplicados y basura en la SD": "Find duplicates and junk on the SD",
    "Buscar o pegar link:": "Search or paste link:",
    "Buscar SD": "Find SD",
    "Buscar:": "Search:",
    "Cambiar de slot": "Change slot",
    "Cambios sin guardar": "Unsaved changes",
    "Cancelar": "Cancel",
    "Captura": "Screenshot",
    "Cargando imagen...": "Loading image...",
    "Cargar": "Load",
    "Carpeta": "Folder",
    "Carpeta base de mods en el PC:": "Base mods folder on the PC:",
    "Carpeta base de tus mods en el PC:": "Base folder of your mods on the PC:",
    "Carpeta del PC:": "PC folder:",
    "Causa probable": "Likely cause",
    "Celda vacía = slot libre (se ve el skin original del juego).": "Empty cell = free slot (the game's original skin shows).",
    "Cerrar": "Close",
    "Chequeo online": "Online check",
    "Choques": "Clashes",
    "Choques encontrados": "Clashes found",
    "Comparando SD con PC...": "Comparing SD with PC...",
    "Configuracion": "Settings",
    "Configuracion rapida (solo esta vez)": "Quick setup (this time only)",
    "Consola": "Console",
    "Copiar": "Copy",
    "Copiar del PC": "Copy from PC",
    "Copiar seleccionados a la SD": "Copy selected to the SD",
    "Crashes": "Crashes",
    "Crashes de Smash (atmosphere/crash_reports)": "Smash crashes (atmosphere/crash_reports)",
    "Crear copia": "Create copy",
    "Culpable": "Culprit",
    "Cuándo": "When",
    "Dejar 1 solo slot": "Keep only 1 slot",
    "Descargas": "Downloads",
    "Desmarcar visibles": "Deselect visible",
    "Detalle": "Detail",
    "Diagnóstico": "Diagnosis",
    "Doble clic o espacio = activar/desactivar. Clic derecho = marcar apto / no apto online.": "Double click or space = enable/disable. Right click = mark online OK / not OK.",
    "Donde esta la SD de la Switch:": "Where the Switch SD is:",
    "Dos slots del mod quedarían en el mismo destino.": "Two slots of the mod would end up in the same destination.",
    "El mismo perfil no puede ser el de online oficial y el de Nextendo.": "The same profile can't be both the official online one and the Nextendo one.",
    "Elegir...": "Choose...",
    "Elige el slot destino (C00 ... C07).": "Pick the target slot (C00 ... C07).",
    "Elige un nombre nuevo que no exista en la carpeta de mods.": "Pick a new name that doesn't exist in the mods folder.",
    "Elige un personaje": "Pick a character",
    "En el perfil que estoy editando: activar la copia y apagar el original": "In the profile I'm editing: enable the copy and disable the original",
    "En ese crash no identifiqué un mod específico.": "I couldn't identify a specific mod in that crash.",
    "Entradas huérfanas quitadas y perfil guardado.": "Orphan entries removed and profile saved.",
    "Error": "Error",
    "Escribe los slots como C00, C01 ... C07.": "Write the slots as C00, C01 ... C07.",
    "Ese crash no tiene captura de pantalla.": "That crash has no screenshot.",
    "Ese mod no tiene imágenes": "That mod has no images",
    "Espera": "Wait",
    "Este mod no trae imagen de vista previa.": "This mod has no preview image.",
    "Esto solo funciona en Windows.": "This only works on Windows.",
    "Falta Pillow": "Pillow missing",
    "Faltan plugins": "Missing plugins",
    "GameBanana": "GameBanana",
    "Gestor de mods para Smash Ultimate · ARCropolis": "Mod manager for Smash Ultimate · ARCropolis",
    "Guardar": "Save",
    "Guardé los cambios en memoria, pero no pude escribir": "I saved the changes in memory, but couldn't write",
    "Imagen": "Image",
    "La guardé, pero para verla dentro del gestor usa una imagen .png": "I saved it, but to see it inside the manager use a .png image",
    "La SD se detecta sola; elige una letra solo si tienes varias conectadas.": "The SD is detected automatically; pick a letter only if you have several connected.",
    "Limpiar entradas huérfanas del perfil": "Clean orphan entries from the profile",
    "Limpieza": "Cleanup",
    "Listo": "Done",
    "Listo. El estado que tenías antes de restaurar también quedó respaldado.": "Done. The state you had before restoring was also backed up.",
    "Lo que dicen los autores en GameBanana": "What the authors say on GameBanana",
    "Marcar visibles": "Select visible",
    "Mas opciones...": "More options...",
    "Mod en el PC": "Mod on the PC",
    "Modo NEXTENDO (enciende plugins)": "NEXTENDO mode (turns plugins on)",
    "Modo ONLINE OFICIAL (apaga Nextendo)": "OFFICIAL ONLINE mode (turns Nextendo off)",
    "Mods de la SD que no están en el PC": "SD mods that aren't on the PC",
    "Mostrar:": "Show:",
    "Mover": "Move",
    "Mover seleccionados a _REVISAR_Y_BORRAR": "Move selected to _REVISAR_Y_BORRAR",
    "NEXTENDO: plugins de Nextendo activos": "NEXTENDO: Nextendo plugins active",
    "NINTENDO: plugins de Nextendo apagados": "NINTENDO: Nextendo plugins off",
    "No cambiaste ningún slot.": "You didn't change any slot.",
    "No encontré la carpeta de plugins de Smash en esta SD.": "I couldn't find Smash's plugins folder on this SD.",
    "No encontré slots (cXX) en este mod. Puede ser un escenario, UI o efecto global.": "I didn't find slots (cXX) in this mod. It may be a stage, UI or global effect.",
    "No encuentro la carpeta de mods del PC.": "I can't find the PC mods folder.",
    "No encuentro tu carpeta Descargas o la carpeta de mods del PC.": "I can't find your Downloads folder or the PC mods folder.",
    "No hay carpeta de reportes de crash en esta SD.": "There's no crash reports folder on this SD.",
    "No hay ninguna SD cargada.": "No SD loaded.",
    "No hay mods activos en este perfil. Selecciona algunos (Ctrl+clic).": "No active mods in this profile. Select some (Ctrl+click).",
    "No pude bajar la imagen": "I couldn't download the image",
    "No pude leer la última versión.": "I couldn't read the latest version.",
    "Nombre": "Name",
    "Nombre de la copia:": "Copy name:",
    "Nombres de las subcarpetas (dentro de la carpeta base):": "Subfolder names (inside the base folder):",
    "Ojo": "Heads up",
    "Online:": "Online:",
    "Organizar Descargas": "Organize Downloads",
    "Otros slots": "Other slots",
    "Para esto necesitas Pillow. Usa 'INSTALAR PILLOW (mejor calidad).bat'.": "You need Pillow for this. Use 'INSTALAR PILLOW (mejor calidad).bat'.",
    "PC": "PC",
    "Perfil de la Switch:": "Switch profile:",
    "Perfil de mods:": "Mods profile:",
    "Perfiles": "Profiles",
    "Perfiles de la consola": "Console profiles",
    "Personaje": "Character",
    "Personajes": "Characters",
    "Plugins de Smash (skyline/plugins)": "Smash plugins (skyline/plugins)",
    "Plugins: ojo": "Plugins: heads up",
    "Ponerlo en el slot:": "Put it in slot:",
    "Primero aprieta 'Revisar plugins' y selecciona lo que quieres sacar.": "First press 'Check plugins' and select what you want to remove.",
    "Primero carga la SD para ver tus perfiles.": "First load the SD to see your profiles.",
    "Primero carga la SD.": "First load the SD.",
    "Problema": "Problem",
    "Qué": "What",
    "Renombrar": "Rename",
    "Restaurado": "Restored",
    "Restaurar": "Restore",
    "Restaurar nombres por defecto": "Restore default names",
    "Restaurar respaldo": "Restore backup",
    "Revisa los nombres (doble clic en una fila para cambiarlo) y aprieta 'Mover a mi base'.": "Check the names (double click a row to change it) and press 'Move to my base'.",
    "Rojo = dos o más mods en el mismo slot": "Red = two or more mods in the same slot",
    "Sacar de plugins": "Remove from plugins",
    "Sacar los marcados de plugins": "Remove the marked ones from plugins",
    "Salir de Ultimate S": "Exit Ultimate S",
    "SD": "SD",
    "SD expulsada. Puedes salir del modo USB en Hekate.": "SD ejected. You can exit USB mode in Hekate.",
    "SD:": "SD:",
    "Selecciona": "Select",
    "Selecciona con clic (Ctrl o Shift para varios). Antes de copiar te avisa si choca con lo que tienes activo.": "Select with a click (Ctrl or Shift for several). Before copying it warns you if it clashes with what you have active.",
    "Selecciona filas de duplicados, carpetas vacías o archivos basura.": "Select rows of duplicates, empty folders or junk files.",
    "Selecciona un mod de la lista (un clic) primero.": "Select a mod from the list (one click) first.",
    "Selecciona un personaje en la lista y vuelve a apretar el botón.": "Select a character from the list and press the button again.",
    "Selecciona un solo mod de la lista (un clic) y vuelve a apretar el botón.": "Select a single mod from the list (one click) and press the button again.",
    "Selecciona uno o más mods de la lista (Ctrl o Shift para varios).": "Select one or more mods from the list (Ctrl or Shift for several).",
    "Selecciona uno o más mods de la lista.": "Select one or more mods from the list.",
    "Si un mod ocupa varios slots (ej. C01-C04) se asigna en todos de una vez.": "If a mod uses several slots (e.g. C01-C04) it's assigned to all at once.",
    "Sin cambios": "No changes",
    "Slot inválido": "Invalid slot",
    "Slot que quiero dejar:": "Slot I want to keep:",
    "Slots repetidos": "Repeated slots",
    "Solo los que faltan en la SD": "Only the ones missing on the SD",
    "Solo mods activos del perfil": "Only active mods of the profile",
    "Tienes cambios sin guardar en este perfil. ¿Descartarlos?": "You have unsaved changes in this profile. Discard them?",
    "Tienes cambios sin guardar. ¿Guardarlos primero?": "You have unsaved changes. Save them first?",
    "Tienes cambios sin guardar. ¿Los guardo antes de renombrar?": "You have unsaved changes. Should I save them before renaming?",
    "Tipo": "Type",
    "Todavía estoy analizando los mods. Prueba en unos segundos.": "I'm still analyzing the mods. Try again in a few seconds.",
    "Todo al día": "All up to date",
    "Todos los mods de la SD": "All SD mods",
    "Todos los seleccionados ya están en la SD con ese nombre.": "All selected are already on the SD with that name.",
    "Ultimate S": "Ultimate S",
    "Ultimate S no está en la SD y tampoco encontré el pack en tu carpeta de mods del PC.": "Ultimate S isn't on the SD and I didn't find the pack in your PC mods folder either.",
    "Ver captura": "View screenshot",
    "Vista previa": "Preview",
    "Voy a mover estos archivos fuera de skyline/plugins": "I'm going to move these files out of skyline/plugins",
    "Ya existe": "Already exists",
    "Ya hay un mod con ese nombre en la SD.": "There's already a mod with that name on the SD.",
    "Ya hay un perfil con ese nombre.": "There's already a profile with that name.",
    "¿En la SD?": "On the SD?",
    "↺ Quitar mi marca (volver a lo automático)": "↺ Remove my mark (back to automatic)",
    "⏏ Expulsar SD": "⏏ Eject SD",
    "⚙ Configuracion": "⚙ Settings",
    "⚙ Perfiles": "⚙ Profiles",
    "⚡ Modo ULTIMATE S": "⚡ ULTIMATE S mode",
    "✔ Aplicar al perfil": "✔ Apply to profile",
    "✔ Aplicar seleccionados": "✔ Apply selected",
    "✔ Carpeta de plugins limpia": "✔ Plugins folder is clean",
    "✔ Usar esta imagen": "✔ Use this image",
    "⟳ Buscar actualización": "⟳ Check for updates",
    "🎯 Elegir slots del personaje": "🎯 Pick character slots",
    "📥 Copiar seleccionados al PC": "📥 Copy selected to PC",
    "📥 Mover a mi base": "📥 Move to my base",
    "📦 Descomprimir y ordenar": "📦 Unzip and sort",
    "📦 Organizar Descargas": "📦 Organize Downloads",
    "🔄 Traer de la SD lo que falta en el PC": "🔄 Bring from SD what's missing on PC",
    "🔎 Buscar imagen en GameBanana": "🔎 Find image on GameBanana",
    "🔎 Leer crashes": "🔎 Read crashes",
    "🧹 Revisar plugins": "🧹 Check plugins",
}
TR.update({
    "Efectos": "Effects",
    "Escenarios": "Stages",
    "HUD / UI": "HUD / UI",
    "Activos": "Active",
    "Apagados": "Off",
    "Todos": "All",
    "Con choque": "With clash",
    "Con riesgo online": "Online risk",
    "Activar seleccionados": "Enable selected",
    "Apagar seleccionados": "Disable selected",
    "Cambiar slot...": "Change slot...",
    "Revisar choques": "Check clashes",
    "Exportar CSV": "Export CSV",
    "Nuevo perfil": "New profile",
    "Renombrar...": "Rename...",
    "Restaurar...": "Restore...",
    "💾 Guardar cambios": "💾 Save changes",
    "▶ Usar al abrir el juego": "▶ Use when opening the game",
    "🌐 Online según GameBanana": "🌐 Online per GameBanana",
    "🎯 Dejar 1 solo slot...": "🎯 Keep only 1 slot...",
    "🛡 Perfil seguro online": "🛡 Online-safe profile",
    "(elige un mod)\n\nTip: agrega una captura\ncon 'Agregar imagen'": "(pick a mod)\n\nTip: add a screenshot\nwith 'Add image'",
    "Celda vacía = slot libre (se ve el skin original del juego). Doble clic en un personaje = elegir un mod por slot.": "Empty cell = free slot (the game's original skin shows). Double click a character = pick a mod per slot.",
    "No encontré la SD con ARCropolis. Monta la SD (Hekate > USB Tools > SD Card) y aprieta 'Buscar SD'.": "I couldn't find the SD with ARCropolis. Mount the SD (Hekate > USB Tools > SD Card) and press 'Find SD'.",
    "Nada se borra: lo que saques queda en la SD en ultimate/_REVISAR_Y_BORRAR/plugins sacados (ahí Smash no lo carga).": "Nothing is deleted: what you remove stays on the SD in ultimate/_REVISAR_Y_BORRAR/plugins sacados (Smash won't load it there).",
    "Nada se borra: lo seleccionado se mueve a ultimate/_REVISAR_Y_BORRAR en la SD (fuera de mods, el juego no lo carga).": "Nothing is deleted: the selection is moved to ultimate/_REVISAR_Y_BORRAR on the SD (outside mods, the game won't load it).",
    "Doble clic o espacio = activar/desactivar. Clic derecho = marcar apto / no apto online. Clic en el título de una columna = ordenar.\nNada se escribe en la SD hasta 'Guardar cambios'.": "Double click or space = enable/disable. Right click = mark online OK / not OK. Click a column title = sort.\nNothing is written to the SD until 'Save changes'.",
    "Agrupado por el escenario que reemplazan: en cada uno deja UNO activo (si dos chocan, salen en rojo).\nOjo online: los que cambian la forma o colisión del escenario NO son aptos. Doble clic o espacio = activar/apagar. Nada se escribe hasta 'Guardar cambios'.": "Grouped by the stage they replace: in each one keep ONE active (if two clash, they show in red).\nOnline note: the ones that change the stage's shape or collision are NOT allowed. Double click or space = enable/disable. Nothing is written until 'Save changes'.",
    "Agrupado por lo que cambia (fuentes, menú, arenas online, carga...). En cada grupo deja UNO activo: si hay dos que tocan los mismos archivos, la fila sale en rojo.\nDoble clic o espacio = activar/apagar. Nada se escribe hasta 'Guardar cambios'.": "Grouped by what they change (fonts, menu, online arenas, loading...). In each group keep ONE active: if two touch the same files, the row shows in red.\nDouble click or space = enable/disable. Nothing is written until 'Save changes'.",
    "Doble clic o espacio = activar/apagar. GLOBAL = cambia los efectos de TODOS los slots del personaje: dos globales del mismo personaje chocan.\nTambién salen las skins que traen efectos globales, porque pisan los efectos de los otros slots. Nada se escribe hasta 'Guardar cambios'.": "Double click or space = enable/disable. GLOBAL = changes the effects of ALL the character's slots: two globals of the same character clash.\nSkins that carry global effects also show up, because they override the other slots' effects. Nothing is written until 'Save changes'.",
})
TR.update({
    "(déjalo igual si no quieres moverlo)": "(leave it as is if you don't want to move it)",
    "(elige un mod)": "(pick a mod)",
    "Expulsar": "Eject",
    "Sin imagen de vista previa.\nUsa 'Agregar imagen...'": "No preview image.\nUse 'Add image...'",
    "No encontré duplicados, carpetas vacías ni archivos basura. 👌": "No duplicates, empty folders or junk files found. 👌",
    "No hay choques entre los mods activos de este perfil. 👍": "No clashes between the active mods of this profile. 👍",
    "No hay comprimidos nuevos en Descargas. 👌": "No new archives in Downloads. 👌",
    "Todos los mods de la SD (activos y apagados) ya están en tu base del PC. 👌": "All SD mods (active and off) are already in your PC base. 👌",
    "Ponle nombre a cada perfil de tu Switch y marca cuál usas para el online": "Name each profile of your Switch and mark which you use for online",
    "Esta app edita los mods de tu Switch (ARCropolis).": "This app edits your Switch mods (ARCropolis).",
    "Guardé el perfil, pero al leerlo de vuelta de la SD no coincide.": "I saved the profile, but reading it back from the SD it doesn't match.",
    "Falló la descarga.": "Download failed.",
    "No pude comprobar actualizaciones.": "I couldn't check for updates.",
    "Para usar una foto de fondo necesitas Pillow.": "To use a background photo you need Pillow.",
    "Comprimidos en Descargas que todavía no ordené. Marqué los de los últimos 3 días; elige cuáles": "Archives in Downloads I haven't sorted yet. I marked the ones from the last 3 days; choose which",
    "Encontré archivos en skyline/plugins que pueden botar el juego:": "I found files in skyline/plugins that may crash the game:",
    "Saqué de plugins:": "Removed from plugins:",
    "Se COPIA (en la SD no se toca nada). Si ya existe una carpeta con ese nombre, la copia queda como": "It is COPIED (nothing on the SD is touched). If a folder with that name already exists, the copy is kept as",
    "Ultimate S necesita estos plugins y NO están en la SD:": "Ultimate S needs these plugins and they are NOT on the SD:",
    "Tienes cambios sin guardar en este perfil.": "You have unsaved changes in this profile.",
    "Algunos no se pudieron ordenar:": "Some could not be sorted:",
    ("(Si no tienes una coleccion en el PC todavia, deja esto como esta: se usa solo en la "
     "pestana 'Copiar del PC'.)"):
    ("(If you don't have a collection on the PC yet, leave this as is: it's only used in the "
     "'Copy from PC' tab.)"),
    ("Esta app edita los mods de tu Switch (ARCropolis).\n\n"
     "1) La SD se detecta sola cuando la conectas por USB (Hekate > USB Tools > SD Card).\n"
     "2) Solo necesito saber donde guardas tu coleccion de mods en el PC (la carpeta base que "
     "contiene subcarpetas como las de skins, efectos y escenarios).\n\n"
     "Puedes elegirla ahora o dejarla para despues. Siempre podras cambiar todo en el boton "
     "⚙ Configuracion."):
    ("This app edits your Switch mods (ARCropolis).\n\n"
     "1) The SD is detected automatically when you connect it via USB (Hekate > USB Tools > SD Card).\n"
     "2) I just need to know where you keep your mod collection on the PC (the base folder that "
     "contains subfolders like skins, effects and stages).\n\n"
     "You can pick it now or leave it for later. You can always change everything with the "
     "⚙ Settings button."),
})
TR.update({
    "📥 Instalar mod (.zip)": "📥 Install mod (.zip)",
    "Elige uno o más mods (.zip/.rar/.7z)": "Pick one or more mods (.zip/.rar/.7z)",
    "Comprimidos": "Archives",
    "Instalados": "Installed",
    "Ya estaban": "Already there",
    "No pude": "Couldn't",
    "No hice nada.": "Nothing done.",
    "Instalar mod": "Install mod",
    "Quedaron en tu base del PC. Usa 'Copiar del PC' para pasarlos a la SD.":
        "They're now in your PC base. Use 'Copy from PC' to send them to the SD.",
    # exportar / importar perfil
    "📤 Exportar perfil": "📤 Export profile",
    "📥 Importar perfil": "📥 Import profile",
    "Exportar perfil": "Export profile",
    "Importar perfil": "Import profile",
    "Guardar perfil como...": "Save profile as...",
    "Elige un perfil exportado": "Pick an exported profile",
    "Primero carga la SD y abre un perfil.": "First load the SD and open a profile.",
    "Este perfil no tiene mods activos.": "This profile has no active mods.",
    "Perfil exportado": "Profile exported",
    "Guardé el perfil con {n} mod(s) en:\n{p}": "Saved the profile with {n} mod(s) in:\n{p}",
    "No pude leer ese archivo de perfil.": "I couldn't read that profile file.",
    "Importar a este perfil": "Import into this profile",
    "Activé {n} mod(s) de tu SD.": "Enabled {n} mod(s) from your SD.",
    "No encontré estos mods en tu SD (instálalos primero):": "I didn't find these mods on your SD (install them first):",
    "Nada que importar.": "Nothing to import.",
    "Buscando actualización...": "Checking for updates...",
    "La descarga quedó incompleta (el tamaño no coincide). Intenta de nuevo.":
        "The download is incomplete (size mismatch). Try again.",
})


def L(s):
    if IDIOMA == "es" or not isinstance(s, str):
        return s
    if s in TR:
        return TR[s]
    core = s.strip()
    if core and core in TR:   # preserva la indentación/espacios alrededor
        lead = s[:len(s) - len(s.lstrip())]
        trail = s[len(s.rstrip()):]
        return lead + TR[core] + trail
    return s


# --- traducción automática del texto de los widgets, sin tocar cada llamada ---
def _tr_kw(kw):
    if IDIOMA == "en":
        for k in ("text", "label"):
            if k in kw and isinstance(kw[k], str):
                kw[k] = L(kw[k])
    return kw


def _wrap_widget(cls):
    class _W(cls):
        def __init__(self, *a, **k):
            super().__init__(*a, **_tr_kw(k))

        def configure(self, cnf=None, **k):
            return super().configure(cnf, **_tr_kw(k))
        config = configure
    _W.__name__ = cls.__name__
    _W.__qualname__ = cls.__name__
    return _W


for _m, _n in [(ttk, "Label"), (ttk, "Button"), (ttk, "Checkbutton"), (ttk, "Radiobutton"),
               (ttk, "Labelframe"), (tk, "Label"), (tk, "Button"), (tk, "Checkbutton"), (tk, "Radiobutton")]:
    setattr(_m, _n, _wrap_widget(getattr(_m, _n)))
ttk.LabelFrame = ttk.Labelframe

if IDIOMA == "en":
    _o_title = tk.Wm.title
    def _w_title(self, string=None):
        return _o_title(self, L(string) if isinstance(string, str) else string)
    tk.Wm.title = _w_title

    _o_madd = tk.Menu.add
    def _w_madd(self, itemType, cnf={}, **kw):
        if isinstance(kw.get("label"), str):
            kw["label"] = L(kw["label"])
        return _o_madd(self, itemType, cnf, **kw)
    tk.Menu.add = _w_madd

    _o_nb = ttk.Notebook.add
    def _w_nb(self, child, **kw):
        if isinstance(kw.get("text"), str):
            kw["text"] = L(kw["text"])
        return _o_nb(self, child, **kw)
    ttk.Notebook.add = _w_nb

    _o_hd = ttk.Treeview.heading
    def _w_hd(self, column, option=None, **kw):
        if isinstance(kw.get("text"), str):
            kw["text"] = L(kw["text"])
        return _o_hd(self, column, option, **kw)
    ttk.Treeview.heading = _w_hd

    for _fn in ("showinfo", "showerror", "showwarning", "askyesno", "askokcancel", "askquestion"):
        def _mk(_orig):
            def _w(title=None, message=None, **k):
                return _orig(L(title) if isinstance(title, str) else title,
                             L(message) if isinstance(message, str) else message, **k)
            return _w
        setattr(messagebox, _fn, _mk(getattr(messagebox, _fn)))


def cargar_veredictos():
    global VEREDICTOS
    try:
        with open(RUTA_VEREDICTOS, "r", encoding="utf-8") as f:
            VEREDICTOS = json.load(f) or {}
    except Exception:
        VEREDICTOS = {}


def guardar_veredictos():
    try:
        with open(RUTA_VEREDICTOS, "w", encoding="utf-8") as f:
            json.dump(VEREDICTOS, f, ensure_ascii=False, indent=1)
    except Exception:
        pass


def aplicar_veredicto(nombre, info):
    """Prioridad: tu marca > lo que dice el autor (GameBanana) > revisión automática de archivos."""
    if "auto" not in info:
        info["auto"] = (set(info["riesgos"]), set(info["revisar"]))
    info["riesgos"], info["revisar"] = set(info["auto"][0]), set(info["auto"][1])
    info["fuente"], info["frase"] = None, ""
    v = VEREDICTOS.get(nombre)
    if not v:
        return
    info["fuente"] = v.get("fuente", "tú")
    info["frase"] = v.get("frase", "")
    if v.get("estado") == "apto":
        info["riesgos"], info["revisar"] = set(), set()
    elif v.get("estado") == "no":
        info["riesgos"].add("NO apto según " + ("tú" if info["fuente"] == "tú" else "el autor"))


NO_WIFI_RE = re.compile(r"(?:not|isn'?t|is\s+not|non|aren'?t|no)[\s\-]*(?:wi[\s\-]?fi|online|wireless)[\s\-]*(?:safe|compatible|friendly)"
                        r"|(?:wi[\s\-]?fi|online)[\s\-]*(?:unsafe|incompatible)|\bdesyncs?\b|will\s+desync"
                        r"|wi[\s\-]?fi[\s\-]*safe\s*[:=?\-]*\s*(?:no\b|❌|✗)", re.I)
SI_WIFI_RE = re.compile(r"(?:wi[\s\-]?fi|online)[\s\-]*(?:safe|compatible|friendly)|works\s+(?:fine\s+|perfectly\s+)?online", re.I)


def detectar_wifi(texto):
    """('no'|'apto'|None, frase) según lo que escribió el autor."""
    t = re.sub(r"<[^>]+>", " ", texto or "")
    t = re.sub(r"&nbsp;|&#160;", " ", t)
    t = re.sub(r"\s+", " ", t)
    for estado, rx in (("no", NO_WIFI_RE), ("apto", SI_WIFI_RE)):
        m = rx.search(t)
        if m:
            a, b = max(0, m.start() - 45), min(len(t), m.end() + 45)
            return estado, ("..." if a else "") + t[a:b].strip() + ("..." if b < len(t) else "")
    return None, ""


EXT_COMPRIMIDOS = (".zip", ".rar", ".7z")
RUTA_PROCESADAS = os.path.join(AQUI, "descargas_procesadas.json")

# ---- GameBanana: descarga de mods por link/ID (Smash Ultimate = game 6498) ----
GB_UA = {"User-Agent": "UltimateModChanger/1.0"}
GB_GAME_SSBU = 6498
def gb_http(url, timeout=25):
    import urllib.request
    req = urllib.request.Request(url, headers=GB_UA)
    with urllib.request.urlopen(req, timeout=timeout) as r:
        return r.read()
def gb_json(url, timeout=25):
    return json.loads(gb_http(url, timeout).decode("utf-8", "replace"))
def gb_id_de(texto):
    texto = (texto or "").strip()
    m = re.search(r'gamebanana\.com/mods/(\d+)', texto)
    if m:
        return int(m.group(1))
    return int(texto) if texto.isdigit() else None
def gb_buscar(nombre, maxn=20):
    import urllib.parse
    u = ("https://gamebanana.com/apiv11/Util/Search/Results?_sModelName=Mod&_sOrder=best_match&_idGameRow=%d"
         "&_nPage=1&_nPerpage=%d&_sSearchString=%s" % (GB_GAME_SSBU, maxn, urllib.parse.quote(nombre)))
    j = gb_json(u)
    out = []
    for x in j.get("_aRecords", []):
        if x.get("_sModelName") == "Mod":
            out.append({"id": x["_idRow"], "n": x.get("_sName", ""),
                        "c": (x.get("_aRootCategory") or {}).get("_sName", "")})
    return out
def gb_archivos(mid):
    """Archivos descargables de un mod: [{'nombre','url','bytes'}]."""
    j = gb_json("https://gamebanana.com/apiv11/Mod/%d/DownloadPage" % int(mid))
    out = []
    for f in (j.get("_aFiles") or []):
        url = f.get("_sDownloadUrl") or ""
        nom = f.get("_sFile") or ""
        if url and nom:
            out.append({"nombre": nom, "url": url, "bytes": f.get("_nFilesize", 0)})
    return out


def descomprimir(archivo, destino):
    """zip con Python; rar/7z con 7-Zip, WinRAR o el tar de Windows (el que exista)."""
    import subprocess
    os.makedirs(destino, exist_ok=True)
    if archivo.lower().endswith(".zip"):
        import zipfile
        with zipfile.ZipFile(archivo) as z:
            for n in z.namelist():
                final = os.path.normpath(os.path.join(destino, n))
                if not final.startswith(os.path.normpath(destino)):
                    raise ValueError("ruta peligrosa dentro del zip: " + n)
            z.extractall(destino)
        return
    flags = getattr(subprocess, "CREATE_NO_WINDOW", 0)
    pf = [os.environ.get("ProgramFiles", r"C:\Program Files"), os.environ.get("ProgramFiles(x86)", r"C:\Program Files (x86)")]
    candidatos = []
    for base in pf:
        candidatos.append([os.path.join(base, "7-Zip", "7z.exe"), "x", "-y", "-o" + destino, archivo])
        candidatos.append([os.path.join(base, "WinRAR", "UnRAR.exe"), "x", "-y", "-o+", archivo, destino + os.sep])
    candidatos.append(["tar", "-xf", archivo, "-C", destino])
    ultimo = ""
    for cmd in candidatos:
        if cmd[0] != "tar" and not os.path.isfile(cmd[0]):
            continue
        try:
            r = subprocess.run(cmd, capture_output=True, timeout=1800, creationflags=flags)
            if r.returncode == 0 and os.listdir(destino):
                return
            ultimo = (r.stderr or r.stdout or b"").decode(errors="ignore")[-200:]
        except Exception as e:
            ultimo = str(e)
    raise RuntimeError("no pude descomprimir (instala 7-Zip para .rar/.7z). " + ultimo)


def mods_dentro(raiz):
    """Carpetas de mod dentro de lo descomprimido (la de más arriba de cada rama)."""
    if es_mod(raiz):
        return [raiz]
    out = []
    for dirpath, dirs, _ in os.walk(raiz):
        if dirpath != raiz and es_mod(dirpath):
            out.append(dirpath)
            dirs[:] = []
    return out


def nombre_limpio(txt):
    t = os.path.splitext(txt)[0] if txt.lower().endswith(EXT_COMPRIMIDOS) else txt
    t = re.sub(r"\s*\(\d+\)$", "", t)
    t = re.sub(r"[_\-][0-9a-f]{5,}$", "", t, flags=re.I)
    t = re.sub(r"[_]+", " ", t)
    t = re.sub(r"\s+", " ", t).strip(" -")
    if t == t.lower():
        t = t.title()
    return t


def nombre_ordenado(base, inf):
    """'Mihawk C00 - Cloud' (mismo formato de tu base)."""
    n = nombre_limpio(base)
    if inf["tipo"] == "skin" and inf["fighters"]:
        pj = NOMBRES_PJ.get(sorted(inf["fighters"])[0], "")
        n = re.sub(r"(?i)\b(over|sobre)\b.*$", "", n).strip(" -") or n
        if not re.search(r"(?i)\bc\d{2}", n) and inf["slots"]:
            n += " " + "_".join("C" + fmt_slot(x) for x in sorted(inf["slots"]))
        if pj and pj.lower() not in n.lower():
            n += " - " + pj
    return re.sub(r'[\\/:*?"<>|]', "", n).strip() or "mod"


def parecido(a, b):
    """0..1: cuánto contenido comparten dos mods (mismos archivos con el mismo tamaño)."""
    if not a or not b:
        return 0.0
    return len(a & b) / max(1, min(len(a), len(b)))


def carpetas_apagadas(sd):
    """Carpetas tipo '.disable.OFF_mods.disable' dentro de ultimate (mods guardados pero apagados)."""
    base = os.path.join(sd, "ultimate")
    try:
        return [os.path.join(base, d) for d in os.listdir(base)
                if os.path.isdir(os.path.join(base, d)) and (d.lower().startswith(".disable") or "off_mods" in d.lower())]
    except Exception:
        return []


def tam_total_util(info):
    return info["bytes"]


# ---------------------------------------------------------------- Windows: nitidez y barra oscura
def activar_dpi():
    """Evita que Windows estire la ventana (eso la hace verse borrosa/tosca)."""
    if sys.platform != "win32":
        return
    try:
        import ctypes
        try:
            ctypes.windll.shcore.SetProcessDpiAwareness(2)
        except Exception:
            ctypes.windll.user32.SetProcessDPIAware()
    except Exception:
        pass


def barra_oscura(ventana):
    """Barra de título oscura y esquinas redondeadas (Windows 10/11)."""
    if sys.platform != "win32":
        return
    try:
        import ctypes
        ventana.update_idletasks()
        hwnd = ctypes.windll.user32.GetParent(ventana.winfo_id())
        dwm = ctypes.windll.dwmapi
        uno = ctypes.c_int(1)
        for attr in (20, 19):   # modo oscuro (Win11 / Win10 antiguo)
            if dwm.DwmSetWindowAttribute(hwnd, attr, ctypes.byref(uno), ctypes.sizeof(uno)) == 0:
                break
        redondo = ctypes.c_int(2)  # DWMWCP_ROUND (solo Win11, en Win10 se ignora)
        dwm.DwmSetWindowAttribute(hwnd, 33, ctypes.byref(redondo), ctypes.sizeof(redondo))
        color = ctypes.c_int(0x001a1311)  # COLORREF 0x00BBGGRR = #11131a
        dwm.DwmSetWindowAttribute(hwnd, 35, ctypes.byref(color), ctypes.sizeof(color))
    except Exception:
        pass


# ---------------------------------------------------------------- app
import contextlib

ESCRITURAS_SD = {"n": 0}


@contextlib.contextmanager
def abrir_sd(ruta):
    """Abre para escribir y, al cerrar, obliga a Windows a mandar el archivo a la SD (fsync).
    Así lo guardado queda físicamente en la tarjeta y no en la caché de Windows."""
    f = open(ruta, "w", encoding="utf-8")
    try:
        yield f
        f.flush()
        try:
            os.fsync(f.fileno())
        except OSError:
            pass
    finally:
        f.close()
    ESCRITURAS_SD["n"] += 1


def consola_que_cargo(sd, perfiles):
    """Mira conflicts.json (lo escribe ARCropolis cada vez que abre Smash) y deduce qué consola/perfil se cargó.
    Devuelve (ruta_config, mtime) o (None, 0)."""
    ruta = os.path.join(sd, "ultimate", "arcropolis", "conflicts.json")
    datos = leer_json(ruta, None)
    if not isinstance(datos, dict) or not datos:
        return None, 0
    usados = set()
    for v in datos.values():
        for m in v:
            nombre = m.rstrip("/").split("/")[-1]
            usados.add(hash_mod(nombre))
    candidatos = []
    for _, rp, _ in perfiles:
        wl = leer_json(os.path.join(rp, "workspace_list"), {}) or {"Default": "presets"}
        act = leer_texto(os.path.join(rp, "workspace")) or "Default"
        ids = set(leer_json(os.path.join(rp, wl.get(act, act)), []) or [])
        if usados <= ids:
            candidatos.append(rp)
    if len(candidatos) == 1:
        return candidatos[0], os.path.getmtime(ruta)
    return None, 0


# ============================================================ diagnóstico: plugins y crashes
NUCLEO_SWITCH = {"nnrtld", "cross2_Release.nss", "multimedia", "Skyline", "nnSdk", "[00000000]", "rtld", "sdk"}
PLUGINS_CONOCIDOS = {"arcropolis", "smashline", "nro_hook", "arc-network", "ssbu-pia-manager", "training_modpack",
                     "ssbu_online_deluxe", "ssbu-online-deluxe", "ssbusync", "nx_over", "imgui_smash", "css_controls",
                     "one_slot_eff", "param_config", "param_hook", "the_csk_collection", "stage_config", "latency_slider_de"}


def revisar_plugins(sd):
    """Devuelve [(archivo, motivo)] con lo que no debería estar en skyline/plugins.
    Skyline intenta cargar TODO lo que hay en esa carpeta, aunque no termine en .nro."""
    d = os.path.join(sd, RUTA_SKYLINE, "plugins")
    if not os.path.isdir(d):
        return []
    problemas = []
    archivos = sorted(os.listdir(d), key=str.lower)
    arcs = []
    for f in archivos:
        ruta = os.path.join(d, f)
        low = f.lower()
        if os.path.isdir(ruta):
            problemas.append((f, "es una carpeta: no debería estar dentro de plugins"))
            continue
        if not low.endswith(".nro"):
            if "arcropolis" in low:
                problemas.append((f, "respaldo de ARCropolis: Skyline lo carga y ARCropolis queda DOBLE → crash"))
            else:
                problemas.append((f, "no es un .nro (respaldo/basura): Skyline igual intenta cargarlo"))
            continue
        if re.search(r"(\(\d+\)|copy|copia|- copia)\.nro$", low):
            problemas.append((f, "parece una copia duplicada de otro plugin"))
            continue
        if "arcropolis" in low:
            arcs.append(f)
    if len(arcs) > 1:
        for f in arcs:
            if f.lower() != "libarcropolis.nro":
                problemas.append((f, "segundo ARCropolis: con dos cargados el juego se cae"))
    return problemas


def _modulos_de_pila(lineas):
    out = []
    for l in lineas:
        m = re.search(r"(?:ReturnAddress\[\d+\]|PC|LR):\s+[0-9a-fA-F]+ \(([^ )]+) \+ 0x[0-9a-fA-F]+\)(?: \((.*)\))?", l)
        if m:
            out.append((m.group(1), m.group(2) or ""))
    return out


def leer_crash(ruta):
    """Lee un reporte de Atmosphère y devuelve lo importante."""
    try:
        texto = open(ruta, encoding="utf-8", errors="ignore").read()
    except OSError:
        return None
    r = {"ruta": ruta, "texto": texto, "modulos": [], "pila": [], "pila_main": [], "tipo": "", "resultado": ""}
    try:
        r["fecha"] = int(os.path.basename(ruta).split("_")[0])
    except ValueError:
        r["fecha"] = int(os.path.getmtime(ruta))
    m = re.search(r"Result:\s+(.*)", texto)
    r["resultado"] = m.group(1).strip() if m else ""
    m = re.search(r"Exception Info:\s*\n\s+Type:\s+(.*)", texto)
    r["tipo"] = m.group(1).strip() if m else ""
    bloques = re.split(r"\n\s*Thread Name:", texto)
    # hilo que se cayó = el primero ("Crashed Thread Info")
    ci = texto.find("Crashed Thread Info:")
    if ci >= 0:
        fin = texto.find("Stack Dump:", ci)
        r["pila"] = _modulos_de_pila(texto[ci:fin if fin > 0 else ci + 6000].splitlines())
    for b in bloques[1:]:
        if b.strip().startswith("MainThread"):
            fin = b.find("Stack Dump:")
            r["pila_main"] = _modulos_de_pila(b[:fin if fin > 0 else 6000].splitlines())
            break
    mi = texto.find("Module Info:")
    if mi >= 0:
        for l in texto[mi:].splitlines()[1:]:
            if "Thread" in l:
                break
            mm = re.match(r"\s+Name:\s+(.+)", l)
            if mm:
                r["modulos"].append(mm.group(1).strip())
    jpg = os.path.splitext(ruta)[0] + ".jpg"
    r["captura"] = jpg if os.path.isfile(jpg) else None
    return r


def _tokens(txt):
    return {t for t in re.split(r"[^a-z0-9]+", txt.lower()) if len(t) > 2 and not re.fullmatch(r"c\d\d", t)}


def diagnosticar_crash(r, mods_con_plugin=()):
    """Devuelve (causa_corta, explicacion, culpable_mod_o_None)."""
    if not r:
        return "No pude leer el reporte", "", None
    cuenta = {}
    for n in r["modulos"]:
        if n not in ("[00000000]",):
            cuenta[n] = cuenta.get(n, 0) + 1
    dobles = sorted(n for n, c in cuenta.items() if c > 1)
    if dobles:
        return (f"{', '.join(dobles)} cargado dos veces",
                f"El juego cargó {', '.join(dobles)} DOS veces. Casi siempre es un archivo extra en "
                "skyline/plugins (por ejemplo un .prelude-backup o una copia). Usa 'Revisar plugins' para sacarlo.",
                None)
    raros = [mod for mod, _ in r["pila"] if mod not in NUCLEO_SWITCH]
    raros_main = [mod for mod, _ in r["pila_main"] if mod not in NUCLEO_SWITCH]
    simbolos = " ".join(sym for _, sym in r["pila"])
    externo = next((x for x in raros if x.lower().replace("lib", "", 1) not in PLUGINS_CONOCIDOS
                    and x.lower() not in PLUGINS_CONOCIDOS), None)
    if externo:
        mejor, pts = None, 0
        tk = _tokens(externo)
        for m in mods_con_plugin:
            p_ = len(tk & _tokens(m))
            if p_ > pts:
                mejor, pts = m, p_
        if mejor and pts >= 1:
            return (f"Plugin del mod '{mejor}'",
                    f"Se cayó dentro de '{externo}', que es el plugin.nro que trae el mod '{mejor}'. "
                    "Suele ser un plugin viejo que no es compatible con tu Smashline/ARCropolis. "
                    "Apaga ese mod o saca su plugin.nro (la skin sigue funcionando sin él).", mejor)
        return (f"Plugin desconocido: {externo}",
                f"Se cayó dentro de '{externo}'. No es uno de los plugins conocidos: probablemente es el plugin.nro "
                "de algún mod activo. Revisa los mods con plugin que activaste último.", None)
    if "LoadModule" in simbolos:
        return ("Falló al cargar un plugin",
                "El juego se cayó mientras cargaba un plugin (nn::ro::LoadModule). Suele ser un plugin duplicado "
                "o incompatible con tu versión. Usa 'Revisar plugins'.", None)
    if "arcropolis" in raros or ("arcropolis" in raros_main and "ShowApplicationError" in " ".join(s for _, s in r["pila_main"])):
        return ("Error de ARCropolis",
                "ARCropolis falló (o mostró su error en pantalla). Suele ser un mod mal armado, un archivo que no "
                "calza con la versión del juego, o dos ARCropolis distintos. Prueba con el perfil sin mods y ve "
                "activando de a poco los últimos que agregaste.", None)
    if raros:
        return (f"Falla en {raros[0]}", f"El hilo que se cayó pasaba por: {', '.join(dict.fromkeys(raros))}.", None)
    return ("Causa no clara", "La pila solo muestra partes del juego/sistema. Puede ser un mod de archivos "
                              "(modelo/textura dañado) o falta de memoria. Revisa los mods activados último.", None)


def _ultima_escritura_gestor(carpeta, nombre):
    """Fecha (epoch) de la última vez que el Mod Changer escribió 'nombre' (según sus respaldos)."""
    r = os.path.join(carpeta, "_respaldos_gestor")
    mejor = 0
    try:
        for f in os.listdir(r):
            if f.startswith(nombre + "__"):
                try:
                    t = time.mktime(time.strptime(f[len(nombre) + 2:], "%Y%m%d_%H%M%S"))
                    mejor = max(mejor, t)
                except Exception:
                    pass
    except Exception:
        pass
    return mejor


def cambios_desde_switch(carpeta, archivos):
    """Devuelve [(archivo, mtime)] de los archivos que se cambiaron después de la última escritura del gestor
    (o sea, desde el menú de ARCropolis en la Switch)."""
    out = []
    for a in archivos:
        ruta = os.path.join(carpeta, a)
        if not os.path.isfile(ruta):
            continue
        mt = os.path.getmtime(ruta)
        ult = _ultima_escritura_gestor(carpeta, a)
        if ult and mt > ult + 90:
            out.append((a, mt))
    return out


def ultimo_uso_switch(carpeta):
    """Última vez que algo distinto al gestor tocó la config de esta consola (aprox. último arranque)."""
    mejor = 0
    try:
        for f in os.listdir(carpeta):
            ruta = os.path.join(carpeta, f)
            if not os.path.isfile(ruta) or f.endswith(".bak"):
                continue
            mt = os.path.getmtime(ruta)
            if f == "mod_cache" or mt > _ultima_escritura_gestor(carpeta, f) + 90:
                mejor = max(mejor, mt)
    except Exception:
        pass
    return mejor


class Gestor(tk.Tk):
    def __init__(self):
        super().__init__()
        global FUENTE_TITULO
        try:
            fams = set(tkfont.families(self))
            if FUENTE_TITULO not in fams:
                FUENTE_TITULO = "Segoe UI Semibold" if "Segoe UI Semibold" in fams else FUENTE
        except Exception:
            FUENTE_TITULO = FUENTE
        self.cfg = cargar_config()
        # Perfiles configurables por usuario (no hay nombres fijos)
        self.nombres_perfil = dict(self.cfg.get("perfiles", {}))
        self.id_online = self.cfg.get("id_online", "") or ""   # perfil de online oficial
        self.id_party = self.cfg.get("id_party", "") or ""     # perfil de Nextendo / fiesta offline
        self.title("Ultimate Mod Changer (portable)")
        aqui = RES
        # En Windows: ID propio para que la barra de tareas use NUESTRO icono
        # (si no, agrupa bajo Python y muestra la pluma de Tk)
        if sys.platform.startswith("win"):
            try:
                import ctypes
                ctypes.windll.shell32.SetCurrentProcessExplicitAppUserModelID(
                    "Jullz.UltimateModChanger")
            except Exception:
                pass
        # Aplico el icono por las dos vias (ventana + barra de tareas)
        try:
            self.iconbitmap(default=os.path.join(aqui, "logo.ico"))
        except Exception:
            try:
                self.iconbitmap(os.path.join(aqui, "logo.ico"))
            except Exception:
                pass
        try:
            self._icono = tk.PhotoImage(file=os.path.join(aqui, "logo.png"))
            self.iconphoto(True, self._icono)
        except Exception:
            pass
        try:
            self.F = max(1.0, self.winfo_fpixels("1i") / 96.0)
        except Exception:
            self.F = 1.0
        ancho, alto = self.px(1320), self.px(880)
        ancho = min(ancho, self.winfo_screenwidth() - 40)
        alto = min(alto, self.winfo_screenheight() - 80)
        self.geometry(f"{ancho}x{alto}")
        self.minsize(min(self.px(1080), ancho), min(self.px(680), alto))
        self._hover = {}
        self.sd = None
        self.perfiles = []
        self.carpeta_perfil = None
        self.workspaces = {}
        self.activo = ""
        self.ws_actual = ""
        self.mods = []
        self.marcados = set()
        self.ids_huerfanos = []
        self.cambios = False
        self.info = {}              # mod -> analizar_mod()
        self.escaneando = False
        self.img_preview = None
        self.pc_items = {}          # iid -> ruta en PC
        self._armar_ui()
        self.protocol("WM_DELETE_WINDOW", self.cerrar)
        barra_oscura(self)
        self.after(100, self.cargar_sd)
        self.after(2500, lambda: self.buscar_actualizacion(True))   # chequeo silencioso de updates
        # arrastrar un .zip/.rar/.7z a la ventana para instalarlo (si windnd esta disponible)
        try:
            import windnd

            def _soltar(files):
                rutas = [f.decode("utf-8", "ignore") if isinstance(f, (bytes, bytearray)) else str(f) for f in files]
                self.instalar_desde_zip(rutas)
            windnd.hook_dropfiles(self, func=_soltar)
        except Exception:
            pass
        if not self.cfg.get("configurado"):
            self.after(500, self.wizard_primera_vez)

    def px(self, n):
        return int(round(n * getattr(self, "F", 1.0)))

    # ============================================================ UI
    def _aplicar_tema(self):
        self.configure(bg=C_FONDO)
        st = ttk.Style(self)
        try:
            st.theme_use("clam")
        except Exception:
            pass
        base = (FUENTE, TAM)
        negrita = (FUENTE, TAM, "bold")
        alto_linea = tkfont.Font(self, font=base).metrics("linespace")
        self.option_add("*Font", base)
        self.option_add("*TCombobox*Listbox.background", C_CAMPO)
        self.option_add("*TCombobox*Listbox.foreground", C_TEXTO)
        self.option_add("*TCombobox*Listbox.selectBackground", C_SEL)
        self.option_add("*TCombobox*Listbox.selectForeground", "#ffffff")
        self.option_add("*TCombobox*Listbox.font", base)
        self.option_add("*TCombobox*Listbox.borderWidth", 0)
        self.option_add("*TCombobox*Listbox.highlightThickness", 0)
        self.option_add("*TCombobox*Listbox.relief", "flat")
        # todo plano: bordes del mismo color que el relleno = sin efecto 3D
        st.configure(".", background=C_FONDO, foreground=C_TEXTO, font=base, fieldbackground=C_CAMPO,
                     bordercolor=C_FONDO, lightcolor=C_FONDO, darkcolor=C_FONDO, troughcolor=C_FONDO,
                     selectbackground=C_SEL, selectforeground="#ffffff", insertcolor=C_TEXTO,
                     focuscolor=C_FONDO, relief="flat", borderwidth=0)
        st.configure("TFrame", background=C_FONDO)
        st.configure("Panel.TFrame", background=C_PANEL)
        st.configure("TLabel", background=C_FONDO, foreground=C_TEXTO, font=base)
        st.configure("Suave.TLabel", foreground=C_SUAVE)
        st.configure("Panel.TLabel", background=C_PANEL)
        st.configure("Titulo.TLabel", font=(FUENTE, TAM + 1, "bold"), foreground=C_ORO)
        st.configure("Imagen.TLabel", background=C_PANEL, foreground=C_SUAVE)

        # botones redondeados: imagen de 9 partes (las esquinas no se estiran)
        self._imgs_boton = []
        r = self.px(9)
        lado_img = 2 * r + self.px(6)
        for estilo, fondo, hover, presion, texto, borde, borde_h in (
                ("TButton", C_CAMPO, C_HOVER, "#171017", C_TEXTO, C_BORDE, C_ORO),
                ("Rojo.TButton", C_ROJO, "#f0463f", "#a4221e", "#ffffff", C_ROJO, "#ff7a73"),
                ("Oro.TButton", C_ORO, "#f6d079", "#cf9f43", "#1a120f", C_ORO, "#ffe6a6")):
            nombre = estilo.replace(".TButton", "").replace("TButton", "Base")
            normal = imagen_redondeada(self, lado_img, lado_img, r, fondo, borde, C_FONDO)
            activo = imagen_redondeada(self, lado_img, lado_img, r, hover, borde_h, C_FONDO)
            apretado = imagen_redondeada(self, lado_img, lado_img, r, presion, presion, C_FONDO)
            gris = imagen_redondeada(self, lado_img, lado_img, r, "#262a3b", "#262a3b", C_FONDO)
            self._imgs_boton += [normal, activo, apretado, gris]
            elem = f"{nombre}.redondo"
            try:
                st.element_create(elem, "image", normal, ("disabled", gris), ("pressed", apretado),
                                  ("active", activo), border=r, padding=(self.px(4), self.px(2)), sticky="nsew")
            except tk.TclError:
                pass
            st.layout(estilo, [(elem, {"sticky": "nswe", "children": [
                ("Button.padding", {"sticky": "nswe", "children": [("Button.label", {"sticky": "nswe"})]})]})])
            st.configure(estilo, foreground=texto, background=fondo, padding=(self.px(12), self.px(4)),
                         font=negrita if estilo != "TButton" else base, anchor="center")
            st.map(estilo, foreground=[("disabled", C_SUAVE)], background=[("active", hover)])

        # campos de texto y listas desplegables
        for estilo in ("TEntry", "TCombobox"):
            st.configure(estilo, fieldbackground=C_CAMPO, background=C_CAMPO, foreground=C_TEXTO,
                         bordercolor=C_CAMPO, lightcolor=C_CAMPO, darkcolor=C_CAMPO,
                         arrowcolor=C_ORO, padding=(self.px(8), self.px(5)), insertwidth=1)
            st.map(estilo, bordercolor=[("focus", C_ROJO), ("hover", C_BORDE)],
                   lightcolor=[("focus", C_ROJO), ("hover", C_BORDE)],
                   darkcolor=[("focus", C_ROJO), ("hover", C_BORDE)])
        st.map("TCombobox", fieldbackground=[("readonly", C_CAMPO)], foreground=[("readonly", C_TEXTO)],
               selectbackground=[("readonly", C_CAMPO)], selectforeground=[("readonly", C_TEXTO)],
               background=[("active", C_HOVER), ("readonly", C_CAMPO)],
               arrowcolor=[("active", "#ffd36a")])

        for estilo in ("TRadiobutton", "TCheckbutton"):
            st.configure(estilo, background=C_FONDO, foreground=C_TEXTO, indicatorcolor=C_CAMPO,
                         indicatorbackground=C_CAMPO, indicatorforeground=C_TEXTO,
                         upperbordercolor=C_BORDE, lowerbordercolor=C_BORDE, padding=(self.px(4), self.px(2)))
            st.map(estilo, indicatorcolor=[("selected", C_ROJO), ("active", C_HOVER)],
                   background=[("active", C_FONDO)], foreground=[("active", "#ffffff")])

        # pestañas planas, sin borde ni foco
        st.layout("TNotebook.Tab", [("Notebook.tab", {"sticky": "nswe", "children": [
            ("Notebook.padding", {"side": "top", "sticky": "nswe", "children": [
                ("Notebook.label", {"side": "top", "sticky": ""})]})]})])
        st.configure("TNotebook", background=C_FONDO, bordercolor=C_FONDO, lightcolor=C_FONDO,
                     darkcolor=C_FONDO, tabmargins=(0, self.px(4), 0, 0), padding=0)
        fuente_tab = (FUENTE_TITULO, TAM + 5) if FUENTE_TITULO != FUENTE else negrita
        st.configure("TNotebook.Tab", background=C_FONDO, foreground=C_SUAVE,
                     padding=(self.px(22), self.px(7) if FUENTE_TITULO != FUENTE else self.px(9)), font=fuente_tab,
                     bordercolor=C_FONDO, lightcolor=C_FONDO, darkcolor=C_FONDO)
        st.map("TNotebook.Tab",
               background=[("selected", C_SEL), ("active", C_PANEL)],
               foreground=[("selected", "#ffffff"), ("active", C_TEXTO)],
               lightcolor=[("selected", C_SEL), ("active", C_PANEL)],
               darkcolor=[("selected", C_SEL), ("active", C_PANEL)],
               bordercolor=[("selected", C_SEL), ("active", C_PANEL)])

        # listas: sin marco, filas más aireadas
        st.layout("Treeview", [("Treeview.treearea", {"sticky": "nswe"})])
        st.configure("Treeview", background=C_PANEL, fieldbackground=C_PANEL, foreground=C_TEXTO,
                     rowheight=alto_linea + self.px(12), font=base, bordercolor=C_PANEL,
                     lightcolor=C_PANEL, darkcolor=C_PANEL, borderwidth=0)
        st.map("Treeview", background=[("selected", C_SEL)], foreground=[("selected", "#ffffff")])
        st.configure("Treeview.Heading", background=C_CAMPO, foreground=C_ORO, font=negrita,
                     relief="flat", padding=(self.px(8), self.px(8)), bordercolor=C_CAMPO,
                     lightcolor=C_CAMPO, darkcolor=C_CAMPO, borderwidth=0)
        st.map("Treeview.Heading", background=[("active", C_HOVER)],
               lightcolor=[("active", C_HOVER)], darkcolor=[("active", C_HOVER)])

        # barra de scroll delgada, sin flechas
        st.layout("Vertical.TScrollbar", [("Vertical.Scrollbar.trough", {"sticky": "ns", "children": [
            ("Vertical.Scrollbar.thumb", {"expand": "1", "sticky": "nswe"})]})])
        st.configure("Vertical.TScrollbar", background="#4a3844", troughcolor=C_PANEL,
                     bordercolor=C_PANEL, lightcolor="#4a3844", darkcolor="#4a3844",
                     arrowsize=self.px(10), width=self.px(10), gripcount=0, relief="flat")
        st.map("Vertical.TScrollbar", background=[("pressed", C_ORO), ("active", "#6a5260")],
               lightcolor=[("pressed", C_ORO), ("active", "#6a5260")],
               darkcolor=[("pressed", C_ORO), ("active", "#6a5260")])
        st.configure("TSeparator", background=C_BORDE)

    def _suavizar_tree(self, tree, zebra=True):
        """Escala columnas a la pantalla, agrega resaltado al pasar el mouse y filas alternadas."""
        if self.F != 1.0:
            for c in tree["columns"]:
                tree.column(c, width=self.px(int(tree.column(c, "width"))))

        def mover(e):
            fila = tree.identify_row(e.y)
            ant = self._hover.get(tree)
            if fila == ant:
                return
            if ant and tree.exists(ant):
                tree.item(ant, tags=tuple(t for t in tree.item(ant, "tags") if t != "hover"))
            if fila:
                tree.item(fila, tags=tuple(tree.item(fila, "tags")) + ("hover",))
            self._hover[tree] = fila

        def salir(e):
            ant = self._hover.pop(tree, None)
            if ant and tree.exists(ant):
                tree.item(ant, tags=tuple(t for t in tree.item(ant, "tags") if t != "hover"))
        tree.bind("<Motion>", mover, add="+")
        tree.bind("<Leave>", salir, add="+")
        tree._zebra = zebra

    def _rayar(self, tree):
        """Filas alternadas (solo afecta filas sin otro color)."""
        if not getattr(tree, "_zebra", False):
            return
        self._hover.pop(tree, None)
        for i, iid in enumerate(tree.get_children()):
            tags = tuple(t for t in tree.item(iid, "tags") if t not in ("par", "hover"))
            if i % 2:
                tags += ("par",)
            tree.item(iid, tags=tags)

    def _contenedor_lista(self, padre):
        """Marco con margen interno del color del panel (efecto 'tarjeta')."""
        marco = ttk.Frame(padre, style="Panel.TFrame", padding=self.px(1))
        return marco

    def _cabecera(self):
        alto = self.px(84)
        cv = tk.Canvas(self, height=alto, highlightthickness=0, bg=C_FONDO)
        cv.pack(fill="x")
        self._cab = cv
        aqui = RES
        # logo escalado para que se vea el hexagono COMPLETO (sin bordes laterales por recorte)
        lado = self.px(68)
        self._logo_cab = None
        try:
            from PIL import Image as _IM, ImageTk as _ITK
            im = _IM.open(os.path.join(aqui, "logo_blanco.png")).convert("RGBA")
            im = im.resize((lado, lado), _IM.LANCZOS)
            self._logo_cab = _ITK.PhotoImage(im)
        except Exception:
            try:
                base = tk.PhotoImage(file=os.path.join(aqui, "logo_blanco.png"))
                fac = max(1, round(base.width() / max(1, lado)))
                self._logo_cab = base.subsample(fac, fac)
            except Exception:
                self._logo_cab = None

        self._fondo_cache = None

        def dibujar(event=None):
            cv.delete("all")
            w = cv.winfo_width() or 1200
            foto = self._fondo_cabecera(w, alto)
            if foto is not None:
                cv.create_image(0, 0, image=foto, anchor="nw")
                self._dibujar_textos_cabecera(cv, w, alto)
                return
            # degradado rojo -> fondo
            r1, g1, b1 = 0xb3, 0x1f, 0x1b
            r2, g2, b2 = 0x12, 0x14, 0x1c
            pasos = 140
            for i in range(pasos):
                t = i / (pasos - 1)
                col = f"#{int(r1 + (r2 - r1) * t):02x}{int(g1 + (g2 - g1) * t):02x}{int(b1 + (b2 - b1) * t):02x}"
                x0 = int(w * 0.62 * t)
                cv.create_rectangle(x0, 0, int(w * 0.62 * (i + 1) / (pasos - 1)) + 1, alto, outline="", fill=col)
            cv.create_rectangle(int(w * 0.62), 0, w, alto, outline="", fill=C_FONDO)
            # cruz estilo "Smash" decorativa a la derecha (lineas suaves)
            for k in range(6):
                x = w - 70 - k * 46
                cv.create_line(x, 0, x - 40, alto, fill="#171a25", width=self.px(14))
            self._dibujar_textos_cabecera(cv, w, alto)
        self._redibujar_cab = dibujar
        cv.bind("<Configure>", dibujar)

    def _dibujar_textos_cabecera(self, cv, w, alto):
        cv.create_line(0, alto - 1, w, alto - 1, fill=C_ORO, width=1)
        x = 18
        if self._logo_cab:
            cv.create_image(x, alto // 2, image=self._logo_cab, anchor="w")
            x += self._logo_cab.width() + 14
        bebas = FUENTE_TITULO != FUENTE
        tfont = (FUENTE_TITULO, 30) if bebas else (FUENTE, 22, "bold italic")
        ty = alto // 2 - (16 if bebas else 9)
        cv.create_text(x + 2, ty + 2, text="ULTIMATE MOD CHANGER", anchor="w", font=tfont, fill="#000000")
        tit = cv.create_text(x, ty, text="ULTIMATE MOD CHANGER", anchor="w", font=tfont, fill="#ffffff")
        fin = cv.bbox(tit)[2]
        cv.create_text(fin + 12, alto // 2 - 3, text="by Jullz", anchor="w",
                       font=(FUENTE, 12, "bold italic"), fill=C_ORO)
        cv.create_text(x + 2, alto // 2 + 20, text="Gestor de mods para Smash Ultimate · ARCropolis", anchor="w",
                       font=(FUENTE, 10), fill=C_ORO)

    def _ruta_fondo(self):
        aqui = RES
        for ext in (".jpg", ".jpeg", ".png", ".webp"):
            r = os.path.join(aqui, "fondo" + ext)
            if os.path.isfile(r):
                return r
        return None

    def _fondo_cabecera(self, w, alto):
        """Foto 'fondo.jpg/png' de la carpeta del programa, recortada, oscurecida y con degradado rojo."""
        ruta = self._ruta_fondo()
        if not ruta:
            return None
        clave = (ruta, os.path.getmtime(ruta), w, alto)
        if self._fondo_cache and self._fondo_cache[0] == clave:
            return self._fondo_cache[1]
        try:
            from PIL import Image, ImageTk, ImageEnhance
        except Exception:
            # sin Pillow: usar la franja ya preparada (fondo_cab_<alto>.png)
            aqui = os.path.dirname(ruta)
            altos = []
            for n in os.listdir(aqui):
                mm = re.fullmatch(r"fondo_cab_(\d+)\.png", n)
                if mm:
                    altos.append(int(mm.group(1)))
            if not altos:
                return None
            mejor = min(altos, key=lambda a: (a < alto, abs(a - alto)))
            try:
                foto = tk.PhotoImage(master=self, file=os.path.join(aqui, f"fondo_cab_{mejor}.png"))
            except Exception:
                return None
            self._fondo_cache = (clave, foto)
            return foto
        try:
            im = Image.open(ruta).convert("RGB")
            iw, ih = im.size
            esc = max(w / iw, alto / ih)
            im = im.resize((max(w, int(iw * esc)), max(alto, int(ih * esc))),
                           getattr(Image, "Resampling", Image).LANCZOS)
            x0 = (im.width - w) // 2
            # franja centrada a ~25% de alto: ahí suelen estar las caras en los artes de Smash
            y0 = min(max(0, int(im.height * 0.25) - alto // 2), im.height - alto)
            im = im.crop((x0, y0, x0 + w, y0 + alto))
            im = ImageEnhance.Brightness(im).enhance(0.30)
            # degradado rojo a la izquierda para que el título se lea siempre
            capa = Image.new("RGB", (w, alto), (0xb3, 0x1f, 0x1b))
            mascara = Image.linear_gradient("L").rotate(-90).resize((w, alto))
            mascara = mascara.point(lambda v: int(v * 0.75))
            im = Image.composite(capa, im, mascara)
            foto = ImageTk.PhotoImage(im)
        except Exception:
            return None
        self._fondo_cache = (clave, foto)
        return foto

    def elegir_fondo(self):
        ruta = filedialog.askopenfilename(title="Elige una foto para el fondo de la cabecera",
                                          filetypes=[("Imágenes", "*.jpg *.jpeg *.png *.webp")])
        if not ruta:
            return
        try:
            import PIL  # noqa
        except Exception:
            messagebox.showwarning("Falta Pillow", "Para usar una foto de fondo necesitas Pillow.\n\n"
                                   "Abre una terminal (cmd) y escribe:\n   py -m pip install pillow\n\n"
                                   "Después vuelve a elegir la foto.")
            return
        aqui = RES
        viejo = self._ruta_fondo()
        if viejo:
            mover_a_revisar(os.path.join(aqui, "_REVISAR_Y_BORRAR"), viejo, "fondos reemplazados")
        ext = os.path.splitext(ruta)[1].lower()
        shutil.copy2(ruta, os.path.join(aqui, "fondo" + ext))
        self._fondo_cache = None
        self._redibujar_cab()

    def _armar_ui(self):
        self._aplicar_tema()
        self._cabecera()
        arriba = ttk.Frame(self, padding=(self.px(14), self.px(10), self.px(14), self.px(4)))
        arriba.pack(fill="x")
        ttk.Label(arriba, text="SD:").pack(side="left")
        self.cb_sd = ttk.Combobox(arriba, width=6, state="readonly")
        self.cb_sd.pack(side="left", padx=4)
        self.cb_sd.bind("<<ComboboxSelected>>", lambda e: self.elegir_sd(self.cb_sd.get()))
        ttk.Button(arriba, text="Buscar SD", command=self.cargar_sd).pack(side="left", padx=self.px(6))
        ttk.Button(arriba, text="⚙ Config", command=self.abrir_config).pack(side="left", padx=self.px(2))
        ttk.Button(arriba, text="⟳ Actualizar", command=lambda: self.buscar_actualizacion(False)).pack(side="right", padx=self.px(2))
        ttk.Button(arriba, text=("EN" if IDIOMA == "es" else "ES"), width=4,
                   command=self._cambiar_idioma).pack(side="right", padx=self.px(2))
        ttk.Label(arriba, text="Switch:").pack(side="left", padx=(16, 0))
        self.cb_perfil = ttk.Combobox(arriba, width=18, state="readonly")
        self.cb_perfil.pack(side="left", padx=4)
        self.cb_perfil.bind("<<ComboboxSelected>>", lambda e: self.elegir_perfil(self.cb_perfil.current()))
        ttk.Label(arriba, text="Mods:").pack(side="left", padx=(16, 0))
        self.cb_ws = ttk.Combobox(arriba, width=14, state="readonly")
        self.cb_ws.pack(side="left", padx=4)
        self.cb_ws.bind("<<ComboboxSelected>>", lambda e: self.elegir_ws(self.cb_ws.get()))
        ttk.Button(arriba, text="⏏ Expulsar SD", command=self.expulsar_sd, style="Rojo.TButton").pack(side="right", padx=self.px(4))
        self.barra = ttk.Progressbar(arriba, length=self.px(170), mode="determinate", maximum=100)
        self.lbl_escaneo = ttk.Label(arriba, text="", foreground=C_SUAVE)
        self.lbl_escaneo.pack(side="right")

        info = ttk.Frame(self, padding=(self.px(14), 0))
        info.pack(fill="x")
        self.lbl_activo = ttk.Label(info, text="", foreground="#5fd38d")
        self.lbl_activo.pack(side="left")
        modo = ttk.Frame(self, padding=(self.px(14), self.px(4)))
        modo.pack(fill="x")
        ttk.Label(modo, text="Online:").pack(side="left")
        self.lbl_modo = ttk.Label(modo, text="-", width=40)
        self.lbl_modo.pack(side="left", padx=4)
        ttk.Button(modo, text="Modo ONLINE OFICIAL (apaga Nextendo)", command=lambda: self.cambiar_modo("nintendo")).pack(side="left", padx=self.px(4))
        ttk.Button(modo, text="Modo NEXTENDO (enciende plugins)", command=lambda: self.cambiar_modo("nextendo")).pack(side="left", padx=self.px(4))
        ttk.Button(modo, text="⚙ Perfiles", command=self.dialogo_asignar_modos).pack(side="right", padx=self.px(4))

        self.nb = ttk.Notebook(self)
        self.nb.pack(fill="both", expand=True, padx=self.px(14), pady=(self.px(6), self.px(12)))
        self._tab_perfiles()
        self._tab_personajes()
        self._tab_efectos()
        self._tab_hud()
        self._tab_stages()
        self._tab_pc()
        self._tab_limpieza()
        self._tab_diagnostico()
        self.nb.bind("<<NotebookTabChanged>>", lambda e: self._al_cambiar_tab())

    # ---------------- pestaña Perfiles
    def _tab_perfiles(self):
        tab = ttk.Frame(self.nb, padding=(self.px(12), self.px(10)))
        self.nb.add(tab, text="Perfiles")
        filtro = ttk.Frame(tab, padding=(0, 0, 0, self.px(8)))
        filtro.pack(fill="x")
        ttk.Label(filtro, text="Buscar:").pack(side="left")
        self.var_filtro = tk.StringVar()
        self.var_filtro.trace_add("write", lambda *a: self.refrescar_lista())
        ttk.Entry(filtro, textvariable=self.var_filtro, width=26).pack(side="left", padx=4)
        self.var_solo = tk.StringVar(value="todos")
        for txt, val in (("Todos", "todos"), ("Activos", "on"), ("Apagados", "off"), ("Con riesgo online", "riesgo")):
            ttk.Radiobutton(filtro, text=txt, value=val, variable=self.var_solo,
                            command=self.refrescar_lista).pack(side="left", padx=3)
        ttk.Button(filtro, text="Desmarcar visibles", command=lambda: self.marcar_visibles(False)).pack(side="right", padx=self.px(4))
        ttk.Button(filtro, text="Marcar visibles", command=lambda: self.marcar_visibles(True)).pack(side="right", padx=self.px(4))
        ttk.Button(filtro, text="📤 Exportar perfil", command=self.exportar_perfil).pack(side="right", padx=self.px(12))
        ttk.Button(filtro, text="📥 Importar perfil", command=self.importar_perfil).pack(side="right", padx=self.px(4))

        zona = ttk.Frame(tab)
        zona.pack(fill="both", expand=True)
        izq = ttk.Frame(zona)
        izq.pack(side="left", fill="both", expand=True)
        cuerpo = ttk.Frame(izq)
        cuerpo.pack(fill="both", expand=True)
        cols = ("estado", "mod", "pj", "slots", "peso", "online")
        self.tree = ttk.Treeview(cuerpo, columns=cols, show="headings", selectmode="extended")
        for c, t, w, a in (("estado", "Activo", 75, "center"), ("mod", "Mod (carpeta)", 340, "w"),
                           ("pj", "Personaje", 190, "w"), ("slots", "Slots", 110, "w"),
                           ("peso", "MB", 60, "e"), ("online", "Online", 230, "w")):
            self.tree.heading(c, text=t, anchor=a, command=lambda c=c: self.ordenar(c))
            self.tree.column(c, width=w, anchor=a, stretch=(c == "mod"))
        self.tree.tag_configure("hover", background=C_HOVER)
        self.tree.tag_configure("on", background=C_VERDE_FILA)
        self.tree.tag_configure("on_riesgo", background=C_ROJO_FILA)
        self.tree.tag_configure("on_revisar", background=C_AMARILLO_FILA)
        self.tree.tag_configure("par", background=C_FILA_PAR)
        self.tree.tag_configure("off", background=C_PANEL)
        self._suavizar_tree(self.tree)
        sb = ttk.Scrollbar(cuerpo, orient="vertical", command=self.tree.yview)
        self.tree.configure(yscrollcommand=sb.set)
        self.tree.pack(side="left", fill="both", expand=True)
        sb.pack(side="left", fill="y")
        self.tree.bind("<Double-1>", self.alternar_click)
        self.tree.bind("<space>", lambda e: self._alternar(list(self.tree.selection())))
        self.tree.bind("<<TreeviewSelect>>", lambda e: self.mostrar_preview())
        self.tree.bind("<Button-3>", lambda e: self._menu_online(e, self.tree))
        self.orden = ("mod", False)

        lado = ttk.Frame(zona, padding=(self.px(12), 0, self.px(2), 0), width=self.px(300))
        lado.pack(side="right", fill="y", before=izq)
        lado.pack_propagate(False)
        ttk.Label(lado, text="Vista previa", style="Titulo.TLabel").pack(side="top", anchor="w")
        # lo de abajo se empaca primero para que nunca quede cortado en pantallas bajas
        ttk.Button(lado, text="Agregar imagen...", command=self.agregar_imagen).pack(
            side="bottom", fill="x", pady=(self.px(3), self.px(2)))
        ttk.Button(lado, text="🔎 Buscar imagen en GameBanana", command=self.buscar_imagen_gb).pack(
            side="bottom", fill="x", pady=self.px(3))
        ttk.Button(lado, text="Abrir imagen", command=self.abrir_imagen).pack(side="bottom", fill="x", pady=self.px(3))
        ttk.Button(lado, text="Abrir carpeta del mod", command=self.abrir_carpeta_mod).pack(
            side="bottom", fill="x", pady=(self.px(8), self.px(3)))
        self.lbl_det = ttk.Label(lado, text="", wraplength=self.px(270), justify="left")
        self.lbl_det.pack(side="bottom", anchor="w", fill="x")
        self.lbl_img = ttk.Label(lado, text="(elige un mod)\n\nTip: agrega una captura\ncon 'Agregar imagen'",
                                 anchor="center", style="Imagen.TLabel",
                                 wraplength=self.px(250), justify="center", padding=self.px(8))
        self.lbl_img.pack(side="top", fill="both", expand=True, pady=self.px(6))
        self.lbl_img.bind("<Configure>", self._al_redimensionar_preview)

        abajo = ttk.Frame(izq, padding=(0, self.px(10), 0, self.px(3)))
        abajo.pack(fill="x")
        for txt, cmd, estilo in (("💾 Guardar cambios", self.guardar, "Rojo.TButton"),
                         ("Revisar choques", self.revisar_choques, "TButton"),
                         ("Chequeo online", self.chequeo_online, "Oro.TButton"),
                         ("🌐 Online según GameBanana", self.revisar_gamebanana_boton, "TButton"),
                         ("▶ Usar al abrir el juego", self.activar_ws, "TButton")):
            ttk.Button(abajo, text=txt, command=cmd, style=estilo).pack(side="left", padx=self.px(4))
        abajo2 = ttk.Frame(izq, padding=(0, self.px(3), 0, self.px(6)))
        abajo2.pack(fill="x")
        for txt, cmd in (("🛡 Perfil seguro online", self.perfil_seguro),
                         ("Nuevo perfil", self.nuevo_ws),
                         ("Renombrar...", self.renombrar_mod),
                         ("Cambiar slot...", self.dialogo_slot),
                         ("🎯 Dejar 1 solo slot...", self.dialogo_slot_unico),
                         ("Restaurar...", self.restaurar_respaldo),
                         ("Exportar CSV", self.exportar_lista)):
            ttk.Button(abajo2, text=txt, command=cmd).pack(side="left", padx=self.px(4))
        self.lbl_estado = ttk.Label(izq, text="", padding=(0, 0, 0, 4))
        tip = ttk.Label(izq, foreground=C_SUAVE,
                        text="Doble clic o espacio = activar/desactivar. Clic derecho = marcar apto / no apto online. "
                             "Clic en el título de una columna = ordenar.\nNada se escribe en la SD hasta 'Guardar cambios'.")
        for w in (abajo, abajo2):
            w.pack_forget()
        for w in (tip, self.lbl_estado, abajo2, abajo):
            w.pack(side="bottom", fill="x", before=cuerpo)

    # ---------------- pestaña Personajes
    def _tab_personajes(self):
        tab = ttk.Frame(self.nb, padding=(self.px(12), self.px(10)))
        self.nb.add(tab, text="Personajes")
        top = ttk.Frame(tab, padding=(0, 0, 0, self.px(8)))
        top.pack(fill="x")
        self.var_pj_modo = tk.StringVar(value="activos")
        ttk.Label(top, text="Mostrar:").pack(side="left")
        ttk.Radiobutton(top, text="Solo mods activos del perfil", value="activos", variable=self.var_pj_modo,
                        command=self.refrescar_personajes).pack(side="left", padx=4)
        ttk.Radiobutton(top, text="Todos los mods de la SD", value="todos", variable=self.var_pj_modo,
                        command=self.refrescar_personajes).pack(side="left", padx=4)
        ttk.Label(top, text="   Rojo = dos o más mods en el mismo slot", foreground="#ff6b63").pack(side="left")
        ttk.Button(top, text="🎯 Elegir slots del personaje", style="Oro.TButton",
                   command=self.elegir_slots).pack(side="right", padx=self.px(4))
        cols = ["pj"] + [f"c{i:02d}" for i in range(8)] + ["extra"]
        cuerpo = ttk.Frame(tab)
        cuerpo.pack(fill="both", expand=True)
        self.tree_pj = ttk.Treeview(cuerpo, columns=cols, show="headings")
        self.tree_pj.heading("pj", text="Personaje", anchor="w")
        self.tree_pj.column("pj", width=190, stretch=False)
        for i in range(8):
            self.tree_pj.heading(f"c{i:02d}", text=f"C{i:02d}")
            self.tree_pj.column(f"c{i:02d}", width=118)
        self.tree_pj.heading("extra", text="Otros slots")
        self.tree_pj.column("extra", width=90)
        self.tree_pj.tag_configure("hover", background=C_HOVER)
        self.tree_pj.tag_configure("choque", background=C_ROJO_FILA)
        self.tree_pj.tag_configure("par", background=C_FILA_PAR)
        self._suavizar_tree(self.tree_pj)
        sb = ttk.Scrollbar(cuerpo, orient="vertical", command=self.tree_pj.yview)
        self.tree_pj.configure(yscrollcommand=sb.set)
        self.tree_pj.pack(side="left", fill="both", expand=True)
        sb.pack(side="left", fill="y")
        self.tree_pj.bind("<Double-1>", lambda e: self.tree_pj.identify_row(e.y) and self.elegir_slots(self.tree_pj.identify_row(e.y)))
        ttk.Label(tab, foreground=C_SUAVE, text="Celda vacía = slot libre (se ve el skin original del juego). "
                                               "Doble clic en un personaje = elegir un mod por slot.").pack(fill="x")

    # ---------------- pestañas Efectos y HUD/UI (comparten la misma lógica)
    def _tab_categoria(self, titulo, columnas, ayuda):
        tab = ttk.Frame(self.nb, padding=(self.px(12), self.px(10)))
        self.nb.add(tab, text=titulo)
        top = ttk.Frame(tab, padding=(0, 0, 0, self.px(8)))
        top.pack(fill="x")
        var = tk.StringVar(value="todos")
        ttk.Label(top, text="Mostrar:").pack(side="left")
        for txt, val in (("Todos", "todos"), ("Activos", "on"), ("Apagados", "off"), ("Con choque", "choque")):
            ttk.Radiobutton(top, text=txt, value=val, variable=var,
                            command=lambda: self._refrescar_cat(titulo)).pack(side="left", padx=self.px(3))
        abajo = ttk.Frame(tab, padding=(0, self.px(10), 0, self.px(3)))
        lbl = ttk.Label(tab, text="", padding=(0, 0, 0, 4))
        tip = ttk.Label(tab, foreground=C_SUAVE, text=ayuda, justify="left")
        cuerpo = ttk.Frame(tab)
        cuerpo.pack(fill="both", expand=True)
        for w in (tip, lbl, abajo):
            w.pack(side="bottom", fill="x", before=cuerpo)
        cols = tuple(c for c, *_ in columnas)
        tree = ttk.Treeview(cuerpo, columns=cols, show="headings", selectmode="extended")
        for c, t, w, a in columnas:
            tree.heading(c, text=t, anchor=a)
            tree.column(c, width=w, anchor=a, stretch=(c == "mod"))
        tree.tag_configure("hover", background=C_HOVER)
        tree.tag_configure("choque", background="#6b1d22")
        tree.tag_configure("on_riesgo", background=C_ROJO_FILA)
        tree.tag_configure("on", background=C_VERDE_FILA)
        tree.tag_configure("grupo", background=C_CAMPO, foreground=C_ORO, font=(FUENTE, TAM, "bold"))
        tree.tag_configure("par", background=C_FILA_PAR)
        tree.tag_configure("off", background=C_PANEL)
        self._suavizar_tree(tree)
        sb = ttk.Scrollbar(cuerpo, orient="vertical", command=tree.yview)
        tree.configure(yscrollcommand=sb.set)
        tree.pack(side="left", fill="both", expand=True)
        sb.pack(side="left", fill="y")
        def alternar(event=None):
            if event is not None and event.type == tk.EventType.ButtonPress:
                fila = tree.identify_row(event.y)
                sel = [fila] if fila else []
            else:
                sel = list(tree.selection())
            sel = [m for m in sel if m in self.info]
            if sel:
                self._alternar_varios(sel)
        tree.bind("<Double-1>", alternar)
        tree.bind("<space>", alternar)
        tree.bind("<Button-3>", lambda e: self._menu_online(e, tree))
        for txt, cmd, estilo in (("💾 Guardar cambios", self.guardar, "Rojo.TButton"),
                                 ("Activar seleccionados", lambda: self._fijar(tree, True), "TButton"),
                                 ("Apagar seleccionados", lambda: self._fijar(tree, False), "TButton"),
                                 ("Revisar choques", self.revisar_choques, "TButton")):
            ttk.Button(abajo, text=txt, command=cmd, style=estilo).pack(side="left", padx=self.px(4))
        if not hasattr(self, "_cats"):
            self._cats = {}
        self._cats[titulo] = {"tree": tree, "var": var, "lbl": lbl}
        return tree

    def _tab_efectos(self):
        self._tab_categoria("Efectos", (("estado", "Activo", 70, "center"), ("mod", "Mod (carpeta)", 330, "w"),
                                        ("tipo", "Tipo", 80, "w"), ("pj", "Personaje", 170, "w"),
                                        ("alcance", "Alcance", 230, "w"), ("peso", "MB", 55, "e"),
                                        ("online", "Online", 150, "w")),
                            "Doble clic o espacio = activar/apagar. GLOBAL = cambia los efectos de TODOS los slots del personaje: "
                            "dos globales del mismo personaje chocan.\nTambién salen las skins que traen efectos globales, "
                            "porque pisan los efectos de los otros slots. Nada se escribe hasta 'Guardar cambios'.")

    def _tab_hud(self):
        self._tab_categoria("HUD / UI", (("estado", "Activo", 70, "center"), ("mod", "Mod (carpeta)", 360, "w"),
                                         ("grupo", "Qué cambia", 300, "w"), ("peso", "MB", 55, "e"),
                                         ("online", "Online", 220, "w")),
                            "Agrupado por lo que cambia (fuentes, menú, arenas online, carga...). En cada grupo deja UNO activo: "
                            "si hay dos que tocan los mismos archivos, la fila sale en rojo.\n"
                            "Doble clic o espacio = activar/apagar. Nada se escribe hasta 'Guardar cambios'.")

    def _tab_stages(self):
        self._tab_categoria("Escenarios", (("estado", "Activo", 70, "center"), ("mod", "Mod (carpeta)", 380, "w"),
                                           ("stage", "Escenario que reemplaza", 280, "w"), ("peso", "MB", 55, "e"),
                                           ("online", "Online", 230, "w")),
                            "Agrupado por el escenario que reemplazan: en cada uno deja UNO activo (si dos chocan, salen en rojo).\n"
                            "Ojo online: los que cambian la forma o colisión del escenario NO son aptos. "
                            "Doble clic o espacio = activar/apagar. Nada se escribe hasta 'Guardar cambios'.")

    def _stages_de(self, inf):
        st = sorted({f.split("/")[1] for f in inf["files"] if f.startswith("stage/") and f.count("/") >= 2})
        return st or ["(otro)"]

    def refrescar_stages(self):
        c = getattr(self, "_cats", {}).get("Escenarios")
        if not c:
            return
        tree, var = c["tree"], c["var"]
        tree.delete(*tree.get_children())
        malos = self._con_choque()
        por = {}
        for m in self.mods:
            inf = self.info.get(m)
            if not inf or inf["tipo"] != "escenario":
                continue
            sts = self._stages_de(inf)
            nombre = NOMBRES_STAGE.get(sts[0], sts[0])
            por.setdefault(nombre, []).append((m, ", ".join(NOMBRES_STAGE.get(x, x) for x in sts)))
        total = activos = 0
        avisos = []
        for g in sorted(por):
            on_g = [m for m, _ in por[g] if m in self.marcados]
            if len(on_g) > 1 and any(m in malos for m in on_g):
                avisos.append(g)
            items = [(m, t) for m, t in sorted(por[g], key=lambda x: x[0].lower()) if self._filtro_ok(var, m, malos)]
            if not items:
                continue
            tree.insert("", "end", iid="__s_" + g, values=("", f"▸ {g}  ({len(on_g)} activo{'s' if len(on_g) != 1 else ''})",
                                                            "", "", ""), tags=("grupo",))
            for m, t in items:
                inf = self.info[m]
                tree.insert("", "end", iid=m, values=("✔" if m in self.marcados else "", "    " + m, t,
                                                     f"{mb(inf['bytes']):.0f}", self._online_txt(inf)),
                            tags=(self._tag(m, malos),))
                total += 1
                activos += m in self.marcados
        self._rayar(tree)
        txt = f"{total} escenarios  •  {activos} activos"
        if avisos:
            txt += "  •  ⚠ dos mods activos en: " + ", ".join(avisos)
        if self.cambios:
            txt += "  •  CAMBIOS SIN GUARDAR"
        c["lbl"].config(text=txt)

    def _menu_online(self, event, tree):
        fila = tree.identify_row(event.y)
        if fila and fila not in tree.selection():
            tree.selection_set(fila)
        sel = [m for m in tree.selection() if m in self.info]
        if not sel:
            return
        menu = tk.Menu(self, tearoff=0, bg=C_CAMPO, fg=C_TEXTO, activebackground=C_SEL, activeforeground="#ffffff",
                       bd=0, font=(FUENTE, TAM))
        n = f" ({len(sel)})" if len(sel) > 1 else ""
        menu.add_command(label=f"✔ Marcar como APTO online (lo probé){n}", command=lambda: self.marcar_online(sel, "apto"))
        menu.add_command(label=f"⛔ Marcar como NO apto online{n}", command=lambda: self.marcar_online(sel, "no"))
        menu.add_command(label="↺ Quitar mi marca (volver a lo automático)", command=lambda: self.marcar_online(sel, None))
        menu.add_separator()
        menu.add_command(label=f"🌐 Revisar en GameBanana{n}", command=lambda: self.revisar_gamebanana(sel))
        try:
            menu.tk_popup(event.x_root, event.y_root)
        finally:
            menu.grab_release()

    def marcar_online(self, mods, estado):
        for m in mods:
            if estado is None:
                VEREDICTOS.pop(m, None)
            else:
                VEREDICTOS[m] = {"estado": estado, "fuente": "tú"}
            if m in self.info:
                aplicar_veredicto(m, self.info[m])
        guardar_veredictos()
        self._post_cambio()
        self.mostrar_preview()

    def _alternar_varios(self, mods):
        for m in mods:
            (self.marcados.discard if m in self.marcados else self.marcados.add)(m)
        self.cambios = True
        self._post_cambio()

    def _fijar(self, tree, valor):
        sel = [m for m in tree.selection() if m in self.info]
        if not sel:
            messagebox.showinfo("Selecciona", "Selecciona uno o más mods de la lista (Ctrl o Shift para varios).")
            return
        for m in sel:
            (self.marcados.add if valor else self.marcados.discard)(m)
        self.cambios = True
        self._post_cambio()

    def exportar_perfil(self):
        if not self.mods or not self.activo:
            messagebox.showinfo("Exportar perfil", "Primero carga la SD y abre un perfil.")
            return
        activos = sorted(self.marcados)
        if not activos:
            messagebox.showinfo("Exportar perfil", "Este perfil no tiene mods activos.")
            return
        nom = re.sub(r'[\\/:*?"<>|]', "", self.activo) or "perfil"
        f = filedialog.asksaveasfilename(
            title=L("Guardar perfil como..."), defaultextension=".umcprofile",
            initialfile=f"{nom}.umcprofile",
            filetypes=[("Ultimate Mod Changer", "*.umcprofile"), (L("Todos"), "*.*")])
        if not f:
            return
        try:
            with open(f, "w", encoding="utf-8") as fh:
                json.dump({"app": "UltimateModChanger", "perfil": self.activo, "mods": activos},
                          fh, ensure_ascii=False, indent=2)
        except Exception as e:
            messagebox.showerror("Error", str(e))
            return
        messagebox.showinfo("Perfil exportado", L("Guardé el perfil con {n} mod(s) en:\n{p}").format(n=len(activos), p=f))

    def importar_perfil(self):
        if not self.mods or not self.activo:
            messagebox.showinfo("Importar perfil", "Primero carga la SD y abre un perfil.")
            return
        f = filedialog.askopenfilename(
            title=L("Elige un perfil exportado"),
            filetypes=[("Ultimate Mod Changer", "*.umcprofile"), (L("Todos"), "*.*")])
        if not f:
            return
        try:
            with open(f, encoding="utf-8") as fh:
                d = json.load(fh)
            nombres = d.get("mods") if isinstance(d, dict) else d
            nombres = [str(x) for x in nombres]
        except Exception:
            messagebox.showerror("Importar perfil", "No pude leer ese archivo de perfil.")
            return
        if not nombres:
            messagebox.showinfo("Importar perfil", "Nada que importar.")
            return
        tengo = set(self.mods)
        activar = [n for n in nombres if n in tengo]
        faltan = [n for n in nombres if n not in tengo]
        for n in activar:
            self.marcados.add(n)
        if activar:
            self.cambios = True
            self._post_cambio()
        msg = L("Activé {n} mod(s) de tu SD.").format(n=len(activar))
        if faltan:
            msg += "\n\n" + L("No encontré estos mods en tu SD (instálalos primero):") + "\n  • " + "\n  • ".join(faltan[:40])
            if len(faltan) > 40:
                msg += f"\n  … (+{len(faltan) - 40})"
        messagebox.showinfo("Importar a este perfil", msg)

    def _post_cambio(self):
        self.refrescar_lista()
        self.refrescar_efectos()
        self.refrescar_hud()
        self.refrescar_stages()

    def _online_txt(self, inf):
        if inf["riesgos"]:
            return "⛔ " + ", ".join(sorted(inf["riesgos"]))
        if inf["revisar"]:
            return "◐ revisar"
        return "✔ apto" + {"tú": " (tú)", "autor": " (autor)"}.get(inf.get("fuente"), "")

    def _con_choque(self):
        """Mods activos que pisan archivos de otro mod activo."""
        malos = set()
        for ms in self.calcular_choques().keys():
            malos.update(ms)
        return malos

    def _refrescar_cat(self, titulo):
        {"Efectos": self.refrescar_efectos, "HUD / UI": self.refrescar_hud, "Escenarios": self.refrescar_stages}[titulo]()

    def _filtro_ok(self, var, m, malos):
        v = var.get()
        on = m in self.marcados
        return not ((v == "on" and not on) or (v == "off" and on) or (v == "choque" and m not in malos))

    def _tag(self, m, malos):
        inf = self.info[m]
        if m not in self.marcados:
            return "off"
        if m in malos:
            return "choque"
        return "on_riesgo" if inf["riesgos"] else "on"

    def refrescar_efectos(self):
        c = getattr(self, "_cats", {}).get("Efectos")
        if not c:
            return
        tree, var = c["tree"], c["var"]
        tree.delete(*tree.get_children())
        malos = self._con_choque()
        filas = []
        for m in self.mods:
            inf = self.info.get(m)
            if not inf:
                continue
            globales = sorted(pj for pj, sl in inf["ef"].items() if "G" in sl)
            sistema = any(f.startswith("effect/system/") for f in inf["files"])
            if inf["tipo"] == "efecto" or (inf["tipo"] == "skin" and globales):
                if not self._filtro_ok(var, m, malos):
                    continue
                pjs = sorted(inf["ef"]) or sorted(inf["fighters"])
                alc = []
                for pj in pjs:
                    sl = inf["ef"].get(pj, set())
                    if "G" in sl:
                        alc.append(f"GLOBAL {NOMBRES_PJ.get(pj, pj)}")
                    nums = sorted(x for x in sl if x != "G")
                    if nums:
                        alc.append(" ".join("C" + fmt_slot(x) for x in nums))
                if sistema:
                    alc.append("Sistema (todos los combates)")
                pj_txt = ", ".join(nombre_pj(pj) for pj in pjs) or ("Sistema" if sistema else "-")
                filas.append((pj_txt.lower(), m, ("✔" if m in self.marcados else "", m, TIPOS[inf["tipo"]], pj_txt,
                                                   " · ".join(alc) or "-", f"{mb(inf['bytes']):.0f}", self._online_txt(inf))))
        for _, m, vals in sorted(filas):
            tree.insert("", "end", iid=m, values=vals, tags=(self._tag(m, malos),))
        self._rayar(tree)

        n_on = sum(1 for _, m, _ in filas if m in self.marcados)
        txt = f"{len(filas)} mods con efectos  •  {n_on} activos"
        ch = [m for _, m, _ in filas if m in malos and m in self.marcados]
        if ch:
            txt += f"  •  ⚠ {len(ch)} chocan con otro mod activo (filas en rojo)"
        if self.cambios:
            txt += "  •  CAMBIOS SIN GUARDAR"
        c["lbl"].config(text=txt)

    def refrescar_hud(self):
        c = getattr(self, "_cats", {}).get("HUD / UI")
        if not c:
            return
        tree, var = c["tree"], c["var"]
        tree.delete(*tree.get_children())
        malos = self._con_choque()
        por_grupo = {}
        for m in self.mods:
            inf = self.info.get(m)
            if not inf or inf["tipo"] != "ui":
                continue
            gs = sorted(inf["grupos"]) or ["Otros"]
            por_grupo.setdefault(gs[0], []).append((m, gs))
        total = activos = 0
        avisos = []
        for g in sorted(por_grupo):
            items = [(m, gs) for m, gs in sorted(por_grupo[g], key=lambda x: x[0].lower()) if self._filtro_ok(var, m, malos)]
            on_g = [m for m, _ in por_grupo[g] if m in self.marcados]
            if len(on_g) > 1 and any(m in malos for m in on_g):
                avisos.append(g)
            if not items:
                continue
            gid = "__g_" + g
            tree.insert("", "end", iid=gid, values=("", f"▸ {g}  ({len(on_g)} activo{'s' if len(on_g) != 1 else ''})", "", "", ""),
                        tags=("grupo",))
            for m, gs in items:
                inf = self.info[m]
                tree.insert("", "end", iid=m, values=("✔" if m in self.marcados else "", "    " + m, ", ".join(gs),
                                                     f"{mb(inf['bytes']):.0f}", self._online_txt(inf)),
                            tags=(self._tag(m, malos),))
                total += 1
                activos += m in self.marcados
        self._rayar(tree)
        txt = f"{total} mods de HUD/UI  •  {activos} activos"
        if avisos:
            txt += "  •  ⚠ grupos con dos mods que chocan: " + ", ".join(avisos)
        if self.cambios:
            txt += "  •  CAMBIOS SIN GUARDAR"
        c["lbl"].config(text=txt)

    # ---------------- pestaña Copiar del PC
    def _tab_pc(self):
        tab = ttk.Frame(self.nb, padding=(self.px(12), self.px(10)))
        self.nb.add(tab, text="Copiar del PC")
        top = ttk.Frame(tab, padding=(0, 0, 0, self.px(8)))
        top.pack(fill="x")
        herr = ttk.Frame(tab, padding=(0, 0, 0, self.px(8)))
        herr.pack(fill="x")
        ttk.Button(herr, text="🍌 Bajar mod de GameBanana (link)", command=self.descargar_gamebanana,
                   style="Oro.TButton").pack(side="left", padx=self.px(4))
        ttk.Button(herr, text="🧹 Buscar duplicados en la base", command=self.dedupe_base_pc).pack(side="left", padx=self.px(4))
        ttk.Button(herr, text="📊 Reporte por personaje", command=self.reporte_personajes).pack(side="left", padx=self.px(4))
        ttk.Label(top, text="Carpeta del PC:").pack(side="left")
        self.var_pc = tk.StringVar(value=self.cfg.get("pc_mods", PC_MODS_DEFECTO))
        ttk.Entry(top, textvariable=self.var_pc, width=38).pack(side="left", padx=4)
        ttk.Button(top, text="Elegir...", command=self.elegir_carpeta_pc).pack(side="left", padx=self.px(4))
        ttk.Button(top, text="Cargar", command=self.cargar_pc).pack(side="left", padx=self.px(4))
        ttk.Button(top, text="🔄 Traer de la SD lo que falta en el PC", command=self.sd_a_pc,
                   style="Oro.TButton").pack(side="right", padx=self.px(4))
        self.var_faltan = tk.BooleanVar(value=False)
        ttk.Checkbutton(top, text="Solo los que faltan en la SD", variable=self.var_faltan,
                        command=lambda: self.refrescar_pc()).pack(side="left", padx=(12, 0))
        ttk.Button(top, text="📦 Organizar Descargas", command=self.organizar_descargas).pack(side="right", padx=self.px(4))
        ttk.Button(top, text="📥 Instalar mod (.zip)", command=self.instalar_desde_zip).pack(side="right", padx=self.px(4))
        ttk.Label(top, text="Buscar:").pack(side="left", padx=(16, 0))
        self.var_filtro_pc = tk.StringVar()
        self.var_filtro_pc.trace_add("write", lambda *a: self.refrescar_pc())
        ttk.Entry(top, textvariable=self.var_filtro_pc, width=20).pack(side="left", padx=4)
        cuerpo = ttk.Frame(tab)
        self.tree_pc = ttk.Treeview(cuerpo, columns=("mod", "grupo", "sd"), show="headings", selectmode="extended")
        self.tree_pc.heading("mod", text="Mod en el PC")
        self.tree_pc.heading("grupo", text="Carpeta")
        self.tree_pc.heading("sd", text="¿En la SD?")
        self.tree_pc.column("mod", width=480)
        self.tree_pc.column("grupo", width=260)
        self.tree_pc.column("sd", width=120, anchor="center")
        self.tree_pc.tag_configure("hover", background=C_HOVER)
        self.tree_pc.tag_configure("ensd", foreground=C_SUAVE)
        self.tree_pc.tag_configure("par", background=C_FILA_PAR)
        self._suavizar_tree(self.tree_pc)
        sb = ttk.Scrollbar(cuerpo, orient="vertical", command=self.tree_pc.yview)
        self.tree_pc.configure(yscrollcommand=sb.set)
        self.tree_pc.pack(side="left", fill="both", expand=True)
        sb.pack(side="left", fill="y")
        # Los controles de abajo se reservan con side="bottom" ANTES de expandir la lista,
        # asi nunca quedan cortados aunque la ventana sea baja.
        ttk.Label(tab, foreground=C_SUAVE,
                  text="Selecciona con clic (Ctrl o Shift para varios). Antes de copiar te avisa si choca con lo que tienes activo."
                  ).pack(side="bottom", fill="x")
        abajo = ttk.Frame(tab, padding=(0, 6))
        abajo.pack(side="bottom", fill="x")
        self.var_pc_activar = tk.BooleanVar(value=True)
        ttk.Checkbutton(abajo, text="Activarlos en el perfil que estoy editando", variable=self.var_pc_activar).pack(side="left")
        ttk.Button(abajo, text="Copiar seleccionados a la SD", command=self.copiar_pc, style="Oro.TButton").pack(side="right")
        cuerpo.pack(fill="both", expand=True)   # la lista toma el espacio del medio, al final
        self.pc_lista = []

    # ---------------- pestaña Limpieza
    def _tab_limpieza(self):
        tab = ttk.Frame(self.nb, padding=(self.px(12), self.px(10)))
        self.nb.add(tab, text="Limpieza")
        top = ttk.Frame(tab, padding=(0, 0, 0, self.px(8)))
        top.pack(fill="x")
        ttk.Button(top, text="Buscar duplicados y basura en la SD", command=self.buscar_basura).pack(side="left", padx=self.px(4))
        ttk.Button(top, text="Mover seleccionados a _REVISAR_Y_BORRAR", command=self.mover_basura).pack(side="left", padx=self.px(4))
        ttk.Button(top, text="Limpiar entradas huérfanas del perfil", command=self.limpiar_huerfanos).pack(side="left", padx=(20, 2))
        cuerpo = ttk.Frame(tab)
        cuerpo.pack(fill="both", expand=True)
        self.tree_bas = ttk.Treeview(cuerpo, columns=("tipo", "que", "detalle"), show="headings", selectmode="extended")
        self.tree_bas.heading("tipo", text="Tipo")
        self.tree_bas.heading("que", text="Qué")
        self.tree_bas.heading("detalle", text="Detalle")
        self.tree_bas.column("tipo", width=150)
        self.tree_bas.column("que", width=520)
        self.tree_bas.column("detalle", width=330)
        self.tree_bas.tag_configure("hover", background=C_HOVER)
        self.tree_bas.tag_configure("par", background=C_FILA_PAR)
        self._suavizar_tree(self.tree_bas)
        sb = ttk.Scrollbar(cuerpo, orient="vertical", command=self.tree_bas.yview)
        self.tree_bas.configure(yscrollcommand=sb.set)
        self.tree_bas.pack(side="left", fill="both", expand=True)
        sb.pack(side="left", fill="y")
        ttk.Label(tab, foreground=C_SUAVE,
                  text="Nada se borra: lo seleccionado se mueve a ultimate/_REVISAR_Y_BORRAR en la SD (fuera de mods, el juego no lo carga).").pack(fill="x")
        self.basura = {}

    # ============================================================ carga
    def expulsar_sd(self):
        """Expulsa la SD de forma segura (Windows), para que se escriba todo antes de salir de Hekate."""
        if not self.sd:
            messagebox.showinfo("Expulsar", "No hay ninguna SD cargada.")
            return
        if self.cambios:
            r = messagebox.askyesnocancel("Cambios sin guardar", "Tienes cambios sin guardar. ¿Los guardo antes de expulsar?")
            if r is None:
                return
            if r:
                self.guardar()
        if sys.platform != "win32":
            messagebox.showinfo("Expulsar", "Esto solo funciona en Windows.")
            return
        letra = os.path.splitdrive(self.sd)[0] or self.sd[:2]
        # soltar todo lo que pueda tener la SD abierta
        self._cache_img = {}
        self.img_preview = None
        try:
            self.lbl_img.config(image="")
        except Exception:
            pass
        try:
            os.chdir(os.path.expanduser("~"))
        except Exception:
            pass
        self._barra_mostrar("Expulsando la SD... Windows está terminando de escribir")
        import subprocess
        ps = ("$d=(New-Object -ComObject Shell.Application).Namespace(17).ParseName('%s'); "
              "if($d){$d.InvokeVerb('Eject')}" % letra)
        try:
            subprocess.run(["powershell", "-NoProfile", "-Command", ps], timeout=20,
                           creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0))
        except Exception:
            pass
        inicio = time.time()
        reintento = False
        while time.time() - inicio < 30 and os.path.exists(letra + os.sep):
            self.update()
            time.sleep(0.4)
            self._barra_mostrar(f"Expulsando la SD... {int(time.time() - inicio)} s (máx. 30)")
            if not reintento and time.time() - inicio > 12:
                reintento = True
                try:
                    subprocess.run(["powershell", "-NoProfile", "-Command", ps], timeout=20,
                                   creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0))
                except Exception:
                    pass
        if os.path.exists(letra + os.sep):
            self._barra_ocultar()
            messagebox.showwarning("No se pudo expulsar",
                                   f"Windows no pudo expulsar {letra}: algo la está usando.\n\n"
                                   "Cierra las ventanas del Explorador abiertas en la SD y vuelve a intentar, "
                                   "o usa el ícono 'Quitar hardware de forma segura' de la barra de tareas.")
            return
        self.sd = None
        self.mods, self.info, self.marcados = [], {}, set()
        self.cambios = False
        self.cb_sd.set("")
        self.cb_sd["values"] = []
        self._post_cambio()
        self._barra_mostrar("✔ SD expulsada", 100)
        self._barra_ocultar("✔ SD expulsada: ya puedes salir del modo USB en Hekate", ms=8000)
        self.lbl_estado.config(text="SD expulsada. Puedes salir del modo USB en Hekate.")
        messagebox.showinfo("Expulsar SD", f"✔ SD ({letra}) expulsada de forma segura.\n\nYa puedes salir del modo USB en Hekate.")

    # ============================================================ configuracion / portable
    def _aplicar_pc(self, carpeta):
        self.var_pc.set(carpeta)
        self.cfg["pc_mods"] = carpeta
        guardar_config(self.cfg)
        try:
            self.cargar_pc()
        except Exception:
            pass

    def wizard_primera_vez(self):
        win = tk.Toplevel(self)
        win.title("Bienvenido a Ultimate Mod Changer")
        win.configure(bg=C_FONDO)
        win.transient(self)
        win.after(10, lambda: barra_oscura(win))
        ttk.Label(win, text="Configuracion rapida (solo esta vez)", font=("Segoe UI", TAM + 4, "bold"),
                  foreground=C_ORO, background=C_FONDO).pack(anchor="w", padx=self.px(16), pady=(self.px(14), self.px(4)))
        ttk.Label(win, wraplength=self.px(640), justify="left", foreground="#e8e8ee", background=C_FONDO,
                  text="Esta app edita los mods de tu Switch (ARCropolis).\n\n"
                       "1) La SD se detecta sola cuando la conectas por USB (Hekate > USB Tools > SD Card).\n"
                       "2) Solo necesito saber donde guardas tu coleccion de mods en el PC (la carpeta base que "
                       "contiene subcarpetas como las de skins, efectos y escenarios).\n\n"
                       "Puedes elegirla ahora o dejarla para despues. Siempre podras cambiar todo en el boton "
                       "⚙ Configuracion.").pack(anchor="w", padx=self.px(16), pady=(0, self.px(10)))
        marco = ttk.Frame(win, padding=(self.px(16), 0))
        marco.pack(fill="x")
        ttk.Label(marco, text="Carpeta base de tus mods en el PC:").pack(anchor="w")
        fila = ttk.Frame(marco)
        fila.pack(fill="x", pady=self.px(4))
        var = tk.StringVar(value=self.var_pc.get())
        ttk.Entry(fila, textvariable=var, width=58).pack(side="left", fill="x", expand=True)

        def buscar():
            d = filedialog.askdirectory(initialdir=var.get() if os.path.isdir(var.get()) else None)
            if d:
                var.set(d)
        ttk.Button(fila, text="Elegir...", command=buscar).pack(side="left", padx=self.px(4))
        ttk.Label(marco, foreground=C_SUAVE,
                  text="(Si no tienes una coleccion en el PC todavia, deja esto como esta: se usa solo en la "
                       "pestana 'Copiar del PC'.)").pack(anchor="w", pady=(self.px(2), 0))
        bot = ttk.Frame(win, padding=self.px(14))
        bot.pack(fill="x")

        def guardar_y_cerrar(abrir_cfg=False):
            if var.get().strip():
                self._aplicar_pc(var.get().strip())
            self.cfg["configurado"] = True
            guardar_config(self.cfg)
            win.destroy()
            if abrir_cfg:
                self.abrir_config()
        ttk.Button(bot, text="Mas opciones...", command=lambda: guardar_y_cerrar(True)).pack(side="left")
        ttk.Button(bot, text="Listo", style="Oro.TButton", command=lambda: guardar_y_cerrar(False)).pack(side="right")
        win.grab_set()

    def _ver_tuple(self, s):
        n = [int(x) for x in re.findall(r'\d+', s or '')[:3]]
        while len(n) < 3:
            n.append(0)
        return tuple(n)

    def _cambiar_idioma(self):
        nuevo = "en" if IDIOMA == "es" else "es"
        self.cfg["idioma"] = nuevo
        guardar_config(self.cfg)
        if IDIOMA == "es":
            messagebox.showinfo("Idioma", "Idioma cambiado a Inglés. Cierra y vuelve a abrir la app para aplicarlo.")
        else:
            messagebox.showinfo("Language", "Language changed to Spanish. Close and reopen the app to apply it.")

    def buscar_actualizacion(self, silencioso=True):
        import threading
        if not silencioso:
            self._barra_mostrar(L("Buscando actualización..."))   # indicador animado, no intrusivo
        def tarea():
            import urllib.request, json, ssl
            try:
                ctx = ssl.create_default_context()
                req = urllib.request.Request(REPO_API, headers={"User-Agent": "UltimateModChanger"})
                with urllib.request.urlopen(req, timeout=10, context=ctx) as r:
                    d = json.load(r)
                tag = (d.get("tag_name") or "").lstrip("vV")
                url, size = None, 0
                for a in d.get("assets", []):
                    if a.get("name", "").lower().endswith(".exe"):
                        url = a.get("browser_download_url"); size = int(a.get("size") or 0); break
                self.after(0, lambda: self._resultado_update(tag, url, size, silencioso))
            except Exception as e:
                self.after(0, lambda: (self._barra_ocultar(),
                                       messagebox.showwarning("Actualizar", "No pude comprobar actualizaciones.\n" + str(e)) if not silencioso else None))
        threading.Thread(target=tarea, daemon=True).start()

    def _resultado_update(self, tag, url, size, silencioso):
        self._barra_ocultar()
        if not tag:
            if not silencioso:
                messagebox.showinfo("Actualizar", "No pude leer la última versión.")
            return
        if self._ver_tuple(tag) <= self._ver_tuple(VERSION_APP):
            if not silencioso:
                messagebox.showinfo("Actualizar", f"Ya tienes la última versión (v{VERSION_APP}).")
            return
        if not messagebox.askyesno("Actualización disponible",
                                   f"Hay una versión nueva: v{tag}\nTienes la v{VERSION_APP}.\n\n¿Descargar el nuevo .exe ahora?"):
            return
        if not url:
            import webbrowser
            webbrowser.open("https://github.com/Jullz-ajv/Ultimate-Mod-Changer/releases/latest")
            return
        self._descargar_update(tag, url, size)

    def _descargar_update(self, tag, url, size=0):
        import threading
        destino = os.path.join(AQUI, f"UltimateModChanger_v{tag}.exe")
        self._barra_mostrar(f"Descargando v{tag}...", 0)
        def tarea():
            import urllib.request, ssl
            try:
                ctx = ssl.create_default_context()
                req = urllib.request.Request(url, headers={"User-Agent": "UltimateModChanger"})
                with urllib.request.urlopen(req, timeout=120, context=ctx) as r, open(destino, "wb") as f:
                    total = int(r.headers.get("Content-Length", 0)); leido = 0
                    while True:
                        chunk = r.read(65536)
                        if not chunk:
                            break
                        f.write(chunk); leido += len(chunk)
                        if total:
                            self.after(0, lambda v=leido * 100 // total: self._barra_mostrar(f"Descargando v{tag}...", v))
                self.after(0, lambda: self._fin_update(destino, size))
            except Exception as e:
                self.after(0, lambda: (self._barra_ocultar(), messagebox.showerror("Actualizar", "Falló la descarga.\n" + str(e))))
        threading.Thread(target=tarea, daemon=True).start()

    def _fin_update(self, destino, size=0):
        self._barra_ocultar("Descarga lista")
        # verificar que la descarga esté completa (tamaño vs el del release)
        real = os.path.getsize(destino) if os.path.isfile(destino) else 0
        if (size and abs(real - size) > 4096) or real < 500000:
            try:
                os.remove(destino)
            except Exception:
                pass
            messagebox.showerror("Actualizar", "La descarga quedó incompleta (el tamaño no coincide). Intenta de nuevo.")
            return
        if messagebox.askyesno("Actualización descargada",
                               f"Se descargó la nueva versión en:\n{destino}\n\n¿Abrir la carpeta? "
                               "(cierra esta app y ejecuta el nuevo .exe)"):
            try:
                import subprocess
                subprocess.Popen(f'explorer /select,"{destino}"')
            except Exception:
                pass

    def abrir_config(self):
        win = tk.Toplevel(self)
        win.title("Configuracion")
        win.configure(bg=C_FONDO)
        win.transient(self)
        win.after(10, lambda: barra_oscura(win))
        ttk.Label(win, text="Configuracion", font=("Segoe UI", TAM + 3, "bold"), foreground=C_ORO,
                  background=C_FONDO).grid(row=0, column=0, columnspan=3, sticky="w", padx=self.px(14), pady=(self.px(12), self.px(6)))

        # --- SD
        ttk.Label(win, text="Donde esta la SD de la Switch:").grid(row=1, column=0, sticky="w", padx=self.px(14))
        unidades = buscar_sd()
        var_sd = tk.StringVar(value=self.cfg.get("sd_preferida", "") or "(detectar sola)")
        opciones = ["(detectar sola)"] + unidades
        cb = ttk.Combobox(win, values=opciones, textvariable=var_sd, state="readonly", width=20)
        cb.grid(row=1, column=1, sticky="w", pady=self.px(4))
        ttk.Label(win, foreground=C_SUAVE, text="La SD se detecta sola; elige una letra solo si tienes varias conectadas.").grid(
            row=2, column=0, columnspan=3, sticky="w", padx=self.px(14))

        # --- carpeta base del PC
        ttk.Label(win, text="Carpeta base de mods en el PC:").grid(row=3, column=0, sticky="w", padx=self.px(14), pady=(self.px(10), 0))
        var_base = tk.StringVar(value=self.var_pc.get())
        ttk.Entry(win, textvariable=var_base, width=48).grid(row=3, column=1, sticky="we", pady=(self.px(10), 0))

        def buscar_base():
            d = filedialog.askdirectory(initialdir=var_base.get() if os.path.isdir(var_base.get()) else None)
            if d:
                var_base.set(d)
        ttk.Button(win, text="Elegir...", command=buscar_base).grid(row=3, column=2, padx=self.px(6), pady=(self.px(10), 0))

        # --- subcarpetas
        ttk.Label(win, text="Nombres de las subcarpetas (dentro de la carpeta base):", foreground=C_SUAVE).grid(
            row=4, column=0, columnspan=3, sticky="w", padx=self.px(14), pady=(self.px(10), self.px(2)))
        vars_carp = {}
        r = 5
        for k in ("skins", "effects", "stages", "hud", "movesets", "notwifisafe", "pendientes"):
            ttk.Label(win, text=ETIQUETA_CARPETA[k] + ":").grid(row=r, column=0, sticky="w", padx=(self.px(24), 0), pady=2)
            v = tk.StringVar(value=self.cfg["carpetas"].get(k, CARPETAS_DEFECTO[k]))
            vars_carp[k] = v
            ttk.Entry(win, textvariable=v, width=40).grid(row=r, column=1, sticky="we", pady=2)

            def abrir_sub(kk=k, vv=v):
                base = var_base.get()
                d = filedialog.askdirectory(initialdir=base if os.path.isdir(base) else None)
                if d:
                    try:
                        rel = os.path.relpath(d, base)
                        vv.set(rel if not rel.startswith("..") else os.path.basename(d))
                    except Exception:
                        vv.set(os.path.basename(d))
            ttk.Button(win, text="Elegir...", command=abrir_sub).grid(row=r, column=2, padx=self.px(6), pady=2)
            r += 1

        def restaurar():
            for k, v in vars_carp.items():
                v.set(CARPETAS_DEFECTO[k])
        ttk.Button(win, text="Restaurar nombres por defecto", command=restaurar).grid(
            row=r, column=0, columnspan=2, sticky="w", padx=self.px(14), pady=(self.px(8), 0))

        def guardar():
            sd = var_sd.get()
            self.cfg["sd_preferida"] = "" if sd.startswith("(") else sd
            self.cfg["pc_mods"] = var_base.get().strip() or self.cfg["pc_mods"]
            for k, v in vars_carp.items():
                nombre = v.get().strip()
                self.cfg["carpetas"][k] = nombre or CARPETAS_DEFECTO[k]
            self.cfg["configurado"] = True
            ok = guardar_config(self.cfg)
            self.var_pc.set(self.cfg["pc_mods"])
            win.destroy()
            try:
                self.cargar_pc()
            except Exception:
                pass
            if not ok:
                messagebox.showwarning("Configuracion", "Guardé los cambios en memoria, pero no pude escribir "
                                       "umc_config.json (¿carpeta de solo lectura?). Se perderán al cerrar la app.")
        botf = ttk.Frame(win)
        botf.grid(row=r + 1, column=0, columnspan=3, sticky="e", padx=self.px(14), pady=self.px(12))
        ttk.Button(botf, text="Cancelar", command=win.destroy).pack(side="right", padx=self.px(4))
        ttk.Button(botf, text="Guardar", style="Oro.TButton", command=guardar).pack(side="right", padx=self.px(4))
        win.columnconfigure(1, weight=1)
        win.grab_set()

    def cargar_sd(self):
        if not self._confirmar_descartar():
            return
        unidades = buscar_sd()
        self.cb_sd["values"] = unidades
        if not unidades:
            self.lbl_estado.config(text="No encontré la SD con ARCropolis. Monta la SD (Hekate > USB Tools > SD Card) y aprieta 'Buscar SD'.")
            return
        pref = self.cfg.get("sd_preferida", "")
        elegida = pref if pref in unidades else unidades[0]
        self.cb_sd.set(elegida)
        self.elegir_sd(elegida)

    def elegir_sd(self, raiz):
        self.sd = raiz
        self.info = {}
        base = os.path.join(raiz, "ultimate", "arcropolis", "config")
        self.perfiles = []
        for usuario in sorted(os.listdir(base)):
            ru = os.path.join(base, usuario)
            if not os.path.isdir(ru):
                continue
            for prof in sorted(os.listdir(ru)):
                rp = os.path.join(ru, prof)
                if os.path.isfile(os.path.join(rp, "workspace_list")) or os.path.isfile(os.path.join(rp, "presets")):
                    self.perfiles.append((usuario + "/" + prof, rp, self.nombre_perfil(usuario)))
        def _etq(p):
            t = ultimo_uso_switch(p[1])
            return p[2] + (time.strftime("  · uso %d-%m %H:%M", time.localtime(t)) if t else "")
        self.cb_perfil["values"] = [_etq(p) for p in self.perfiles]
        self._leer_mods()
        self.actualizar_modo()
        self.after(800, lambda: self.revisar_plugins_ui(avisar=True))
        if self.perfiles:
            idx = 0
            rp, _ = consola_que_cargo(self.sd, self.perfiles)
            if rp:
                idx = next((i for i, p in enumerate(self.perfiles) if p[1] == rp), 0)
            self.cb_perfil.current(idx)
            self.elegir_perfil(idx, preguntar=False)
        self.escanear()

    def _leer_mods(self):
        d = os.path.join(self.sd, "ultimate", "mods")
        self.mods = sorted([x for x in os.listdir(d) if os.path.isdir(os.path.join(d, x)) and not x.startswith(".")],
                           key=str.lower) if os.path.isdir(d) else []

    def escanear(self, solo=None):
        """Analiza los mods en segundo plano (peso, slots, riesgos)."""
        if self.escaneando:
            self._reescanear = True
            return
        self._reescanear = False
        pendientes = [m for m in (solo or self.mods) if m not in self.info]
        if not pendientes:
            return
        self.escaneando = True
        self._progreso = (0, len(pendientes))
        self._listo = False
        sd = self.sd
        destino = self.info

        def trabajo():
            for i, m in enumerate(pendientes):
                if destino is not self.info:
                    break
                try:
                    destino[m] = analizar_mod(os.path.join(sd, "ultimate", "mods", m))
                except Exception:
                    destino[m] = analizar_mod(os.path.join(sd, "ultimate", "mods", "___no_existe___"))
                self._progreso = (i + 1, len(pendientes))
            self._listo = True

        threading.Thread(target=trabajo, daemon=True).start()
        self.after(200, self._vigilar_escaneo)

    def _vigilar_escaneo(self):
        if self._listo:
            self._fin_escaneo()
            return
        i, n = self._progreso
        self.lbl_escaneo.config(text=f"Analizando mods {i}/{n}...")
        self.after(200, self._vigilar_escaneo)

    def _fin_escaneo(self):
        self.escaneando = False
        self.lbl_escaneo.config(text="")
        if getattr(self, "_reescanear", False) or any(m not in self.info for m in self.mods):
            self._reescanear = False
            self.escanear()
            return
        self.refrescar_lista()
        self.refrescar_personajes()
        self.refrescar_efectos()
        self.refrescar_hud()
        self.refrescar_stages()

    def elegir_perfil(self, idx, preguntar=True):
        if idx < 0 or (preguntar and not self._confirmar_descartar()):
            return
        self.carpeta_perfil = self.perfiles[idx][1]
        wl = leer_json(os.path.join(self.carpeta_perfil, "workspace_list"), {}) or {"Default": "presets"}
        self.workspaces = wl
        self.activo = leer_texto(os.path.join(self.carpeta_perfil, "workspace")) or "Default"
        nombres = list(wl.keys())
        self.cb_ws["values"] = nombres
        inicial = self.activo if self.activo in nombres else nombres[0]
        self.cb_ws.set(inicial)
        self.elegir_ws(inicial, preguntar=False)

    def elegir_ws(self, nombre, preguntar=True):
        if preguntar and not self._confirmar_descartar():
            self.cb_ws.set(self.ws_actual)
            return
        self.ws_actual = nombre
        ids = leer_json(self._archivo_ws(nombre), [])
        por_hash = {hash_mod(m): m for m in self.mods}
        self.marcados = {por_hash[i] for i in ids if i in por_hash}
        self.marcados_inicio = set(self.marcados)
        self.ids_huerfanos = [i for i in ids if i not in por_hash]
        self.cambios = False
        self._actualizar_activo()
        self.refrescar_lista()
        self.refrescar_personajes()

    def _archivo_ws(self, nombre):
        return os.path.join(self.carpeta_perfil, self.workspaces.get(nombre, nombre))

    def _actualizar_activo(self):
        txt = f"Perfil de mods que carga Smash con este perfil de la Switch: {self.activo}"
        if self.ws_actual == self.activo:
            txt += "   (es el que estás editando)"
        color = None
        try:
            arch = ["workspace", self.workspaces.get(self.ws_actual, self.ws_actual)]
            sw = cambios_desde_switch(self.carpeta_perfil, arch)
            if sw:
                cuando = time.strftime("%d-%m %H:%M", time.localtime(max(t for _, t in sw)))
                txt += f"   ⚠ cambiado desde la Switch ({cuando})"
                color = "#ff6b63"
        except Exception:
            pass
        try:
            rp, t = consola_que_cargo(self.sd, self.perfiles)
            if rp and rp != self.carpeta_perfil:
                nom = next((p[2] for p in self.perfiles if p[1] == rp), "el otro perfil de la Switch")
                txt += f"   ⚠ OJO: la última vez Smash cargó {nom} ({time.strftime('%d-%m %H:%M', time.localtime(t))})"
                color = "#ff6b63"
        except Exception:
            pass
        self.lbl_activo.config(text=txt)
        if color:
            self.lbl_activo.config(foreground=color)
        else:
            try:
                self.lbl_activo.config(foreground="#5fd38d")
            except Exception:
                pass
        self._estado()

    def _estado(self):
        total = sum(self.info[m]["bytes"] for m in self.marcados if m in self.info)
        riesgo = sum(1 for m in self.marcados if m in self.info and self.info[m]["riesgos"])
        rev = sum(1 for m in self.marcados if m in self.info and self.info[m]["revisar"] and not self.info[m]["riesgos"])
        txt = f"{len(self.marcados)} activos de {len(self.mods)} mods  •  Peso del perfil: {mb(total):,.0f} MB"
        if riesgo:
            txt += f"  •  {riesgo} NO aptos online"
        if rev:
            txt += f"  •  {rev} para revisar"
        if mb(total) > PESO_PERFIL_AVISO_MB:
            txt += "  •  ⚠ perfil muy cargado para online"
        if self.ids_huerfanos:
            txt += f"  •  {len(self.ids_huerfanos)} entradas huérfanas"
        if self.cambios:
            txt += "  •  CAMBIOS SIN GUARDAR"
        self.lbl_estado.config(text=txt)

    def _al_cambiar_tab(self):
        t = self.nb.tab(self.nb.select(), "text")
        if t == "Personajes":
            self.refrescar_personajes()
        elif t == "Efectos":
            self.refrescar_efectos()
        elif t == "HUD / UI":
            self.refrescar_hud()
        elif t == "Escenarios":
            self.refrescar_stages()
        elif t == "Diagnóstico" and self.sd:
            self.revisar_plugins_ui()
            if not self.crashes:
                self.leer_crashes_ui()
        elif t == "Copiar del PC" and not self.pc_lista:
            self.cargar_pc()

    # ============================================================ lista perfiles
    def _fila(self, m):
        on = m in self.marcados
        inf = self.info.get(m)
        if inf is None:
            pj, slots, peso, online = "...", "...", "", "analizando..."
        else:
            pj = ", ".join(sorted(nombre_pj(f) for f in inf["fighters"]))[:60] or "-"
            slots = " ".join(f"C{fmt_slot(s)}" for s in sorted(inf["slots"])) or "-"
            peso = f"{mb(inf['bytes']):.0f}"
            if inf["riesgos"]:
                online = "⛔ " + ", ".join(sorted(inf["riesgos"]))
            elif inf["revisar"]:
                online = "◐ revisar: " + ", ".join(sorted(inf["revisar"]))
            else:
                online = "✔ apto" + {"tú": " (marcado por ti)", "autor": " (según el autor)"}.get(inf.get("fuente"), "")
            if mb(inf["bytes"]) > PESO_MOD_AVISO_MB:
                online += "  (pesado)"
        if not on:
            tag = "off"
        elif inf and inf["riesgos"]:
            tag = "on_riesgo"
        elif inf and inf["revisar"]:
            tag = "on_revisar"
        else:
            tag = "on"
        return ("✔" if on else "", m, pj, slots, peso, online), tag

    def refrescar_lista(self):
        self.tree.delete(*self.tree.get_children())
        f = self.var_filtro.get().lower().strip()
        solo = self.var_solo.get()
        col, rev = self.orden
        mods = list(self.mods)
        if col == "peso":
            mods.sort(key=lambda m: self.info.get(m, {"bytes": 0})["bytes"], reverse=not rev)
        elif col == "estado":
            mods.sort(key=lambda m: (m not in self.marcados, m.lower()), reverse=rev)
        elif col in ("pj", "slots", "online"):
            idx = {"pj": 2, "slots": 3, "online": 5}[col]
            mods.sort(key=lambda m: str(self._fila(m)[0][idx]).lower(), reverse=rev)
        else:
            mods.sort(key=str.lower, reverse=rev)
        for m in mods:
            on = m in self.marcados
            if f and f not in m.lower():
                inf = self.info.get(m)
                if not inf or not any(f in x for x in inf["fighters"]):
                    continue
            if solo == "on" and not on:
                continue
            if solo == "off" and on:
                continue
            if solo == "riesgo" and not (self.info.get(m) and (self.info[m]["riesgos"] or self.info[m]["revisar"])):
                continue
            vals, tag = self._fila(m)
            self.tree.insert("", "end", iid=m, values=vals, tags=(tag,))
        self._rayar(self.tree)
        self._estado()

    def ordenar(self, col):
        c, rev = self.orden
        self.orden = (col, not rev if c == col else False)
        self.refrescar_lista()

    def _alternar(self, mods):
        for m in mods:
            if m in self.marcados:
                self.marcados.discard(m)
            else:
                self.marcados.add(m)
            if self.tree.exists(m):
                vals, tag = self._fila(m)
                viejos = [t for t in self.tree.item(m, "tags") if t in ("par", "hover")]
                self.tree.item(m, values=vals, tags=(tag, *viejos))
        self.cambios = True
        self._estado()

    def alternar_click(self, event):
        fila = self.tree.identify_row(event.y)
        if fila:
            self._alternar([fila])

    def marcar_visibles(self, valor):
        for m in self.tree.get_children():
            (self.marcados.add if valor else self.marcados.discard)(m)
        self.cambios = True
        self.refrescar_lista()

    # ---------------- vista previa
    def _mod_sel(self):
        sel = self.tree.selection()
        return sel[0] if len(sel) == 1 else None

    def mostrar_preview(self):
        m = self._mod_sel()
        self.img_preview = None
        if not m:
            self.lbl_img.config(image="", text="(elige un mod)")
            self.lbl_det.config(text="")
            return
        inf = self.info.get(m)
        img = None
        if inf and inf["preview"]:
            self._caja_ult = self._caja_preview()
            img = self._cargar_imagen(inf["preview"], *self._caja_ult)
        if img:
            self.img_preview = img
            self.lbl_img.config(image=img, text="")
        else:
            self.lbl_img.config(image="", text="Sin imagen de vista previa.\nUsa 'Agregar imagen...'")
        if inf:
            det = [f"Personaje: {', '.join(sorted(nombre_pj(f) for f in inf['fighters'])) or '-'}",
                   f"Slots: {' '.join('C' + fmt_slot(s) for s in sorted(inf['slots'])) or '-'}",
                   f"Peso: {mb(inf['bytes']):.1f} MB  •  {len(inf['files'])} archivos",
                   "Online: " + ("NO apto: " + ", ".join(sorted(inf["riesgos"])) if inf["riesgos"] else
                                 "revisar: " + ", ".join(sorted(inf["revisar"])) + " (si el autor dice wifi-safe, está ok)"
                                 if inf["revisar"] else "apto (solo cosmético)")]
            if inf.get("fuente") == "autor" and inf.get("frase"):
                det.append(f"El autor dice: “{inf['frase'][:140]}”")
            elif inf.get("fuente") == "tú":
                det.append("Online: lo marcaste tú (clic derecho para cambiarlo).")
            if inf["basura"]:
                det.append(f"Trae {len(inf['basura'])} archivo(s) que el juego no usa (ver Limpieza).")
            self.lbl_det.config(text="\n".join(det))

    def _caja_preview(self):
        self.lbl_img.update_idletasks()
        w = self.lbl_img.winfo_width() - self.px(20)
        h = self.lbl_img.winfo_height() - self.px(20)
        if w < 60 or h < 60:
            w, h = self.px(260), self.px(220)
        return w, h

    def _cargar_imagen(self, ruta, maxw=None, maxh=None):
        if maxw is None:
            maxw, maxh = self._caja_preview()
        if not hasattr(self, "_cache_img"):
            self._cache_img = {}
        try:
            mt = os.path.getmtime(ruta)
        except OSError:
            return None
        guardada = self._cache_img.get(ruta)
        if not guardada or guardada[0] != mt:
            guardada = None
            try:
                from PIL import Image  # opcional: mejor calidad + JPG/WEBP
                im = Image.open(ruta)
                im.load()
                guardada = (mt, "pil", im)
            except Exception:
                if ruta.lower().endswith((".png", ".gif")):
                    try:
                        guardada = (mt, "tk", tk.PhotoImage(file=ruta))
                    except Exception:
                        guardada = None
            if not guardada:
                return None
            self._cache_img = {ruta: guardada}   # solo la última, para no llenar la RAM
        _, tipo, im = guardada
        if tipo == "pil":
            from PIL import Image, ImageTk
            w, h = im.size
            esc = min(maxw / w, maxh / h, 2.0)
            nuevo = (max(1, int(w * esc)), max(1, int(h * esc)))
            filtro = getattr(Image, "Resampling", Image).LANCZOS
            return ImageTk.PhotoImage(im.resize(nuevo, filtro))
        # sin Pillow: escala por fracciones (a/b) con las funciones de Tk
        w, h = im.width(), im.height()
        r = min(maxw / w, maxh / h)
        if r >= 1:
            z = max(1, min(3, int(r)))
            return im.zoom(z, z) if z > 1 else im
        pre = max(1, int(1 / r) // 2)          # reducción gruesa primero (rápida)
        base = im.subsample(pre, pre) if pre > 1 else im
        r2 = min(maxw / base.width(), maxh / base.height())
        mejor = (1, max(1, int(1 / r2) + 1))
        for b in range(1, 7):
            a = int(r2 * b)
            if 1 <= a <= b and a / b > mejor[0] / mejor[1]:
                mejor = (a, b)
        a, b = mejor
        out = base.subsample(b, b) if b > 1 else base
        return out.zoom(a, a) if a > 1 else out

    def _al_redimensionar_preview(self, event=None):
        if getattr(self, "_job_prev", None):
            self.after_cancel(self._job_prev)
        self._job_prev = self.after(180, self._repintar_preview)

    def _repintar_preview(self):
        self._job_prev = None
        caja = self._caja_preview()
        if self.img_preview is None or caja == getattr(self, "_caja_ult", None):
            return
        self.mostrar_preview()

    def abrir_carpeta_mod(self):
        m = self._mod_sel()
        if m:
            self._abrir(os.path.join(self.sd, "ultimate", "mods", m))

    def abrir_imagen(self):
        m = self._mod_sel()
        inf = self.info.get(m) if m else None
        if inf and inf["preview"]:
            self._abrir(inf["preview"])
        else:
            messagebox.showinfo("Imagen", "Este mod no trae imagen de vista previa.")

    def agregar_imagen(self):
        m = self._mod_sel()
        if not m:
            messagebox.showinfo("Imagen", "Selecciona un mod de la lista (un clic) primero.")
            return
        origen = filedialog.askopenfilename(title=f"Imagen para {m}",
                                            filetypes=[("Imágenes", "*.png *.jpg *.jpeg *.webp *.gif *.bmp"), ("Todos", "*.*")])
        if not origen:
            return
        base = os.path.join(self.sd, "ultimate", "mods", m)
        destino = os.path.join(base, "preview.png")
        # respalda una imagen anterior en vez de pisarla
        for vieja in IMAGENES_PREVIEW:
            rv = os.path.join(base, vieja)
            if os.path.isfile(rv):
                mover_a_revisar(os.path.join(self.sd, "ultimate", "_REVISAR_Y_BORRAR"), rv, os.path.join("imagenes reemplazadas", m))
        ok = False
        try:
            from PIL import Image
            im = Image.open(origen)
            im.thumbnail((1024, 1024))
            im.save(destino, "PNG")
            ok = True
        except Exception:
            pass
        if not ok:
            if origen.lower().endswith(".png"):
                shutil.copy2(origen, destino)
            else:
                ext = os.path.splitext(origen)[1].lower() or ".jpg"
                destino = os.path.join(base, "preview" + ext)
                shutil.copy2(origen, destino)
                messagebox.showinfo("Imagen", "La guardé, pero para verla dentro del gestor usa una imagen .png "
                                              "o instala Pillow (pip install pillow). Igual puedes verla con 'Abrir imagen'.")
        if m in self.info:
            self.info[m]["preview"] = destino
        self.mostrar_preview()

    def _abrir(self, ruta):
        try:
            os.startfile(ruta)  # Windows
        except Exception as e:
            messagebox.showerror("No pude abrir", str(e))

    # ============================================================ choques / online
    def _archivos_choque(self, m):
        inf = self.info.get(m) or analizar_mod(os.path.join(self.sd, "ultimate", "mods", m))
        self.info[m] = inf
        out = []
        for rel in inf["files"]:
            nombre = rel.rsplit("/", 1)[-1]
            if nombre in COMBINABLES or nombre.endswith(COMBINABLES_EXT):
                continue
            out.append(rel)
        return out

    def calcular_choques(self, conjunto=None):
        dueno = {}
        for m in sorted(conjunto if conjunto is not None else self.marcados, key=str.lower):
            for f in self._archivos_choque(m):
                dueno.setdefault(f, []).append(m)
        choques = {}
        for f, ms in dueno.items():
            if len(ms) > 1:
                choques.setdefault(tuple(ms), []).append(f)
        return choques

    def _texto_choques(self, choques, maximo=25):
        lineas = []
        for ms, fs in sorted(choques.items()):
            ej = fs[0] + (f"  (+{len(fs) - 1} archivos más)" if len(fs) > 1 else "")
            lineas.append(" vs ".join(ms) + "\n     " + ej)
        t = "\n\n".join(lineas[:maximo])
        if len(lineas) > maximo:
            t += f"\n\n...y {len(lineas) - maximo} choques más."
        return t

    def revisar_choques(self, al_guardar=False):
        self.config(cursor="watch")
        self.update()
        try:
            choques = self.calcular_choques()
        finally:
            self.config(cursor="")
        if not choques:
            if not al_guardar:
                messagebox.showinfo("Choques", "No hay choques entre los mods activos de este perfil. 👍")
            return True
        texto = "Estos mods activos pisan los mismos archivos:\n\n" + self._texto_choques(choques)
        if al_guardar:
            return messagebox.askyesno("Choques encontrados", texto + "\n\n¿Guardar igual?")
        messagebox.showwarning("Choques encontrados", texto)
        return True

    def chequeo_online(self):
        if self.escaneando:
            messagebox.showinfo("Espera", "Todavía estoy analizando los mods. Prueba en unos segundos.")
            return
        riesgosos = [(m, self.info[m]["riesgos"]) for m in sorted(self.marcados, key=str.lower)
                     if m in self.info and self.info[m]["riesgos"]]
        pesados = sorted([m for m in self.marcados if m in self.info], key=lambda m: -self.info[m]["bytes"])[:5]
        total = sum(self.info[m]["bytes"] for m in self.marcados if m in self.info)
        partes = [f"Perfil '{self.ws_actual}': {len(self.marcados)} mods, {mb(total):,.0f} MB en total."]
        revisar = [(m, self.info[m]["revisar"]) for m in sorted(self.marcados, key=str.lower)
                   if m in self.info and self.info[m]["revisar"] and not self.info[m]["riesgos"]]
        if riesgosos:
            partes.append("\n⛔ NO aptos para online (sácalos de este perfil):")
            partes += [f"  • {m}: {', '.join(sorted(r))}" for m, r in riesgosos]
        else:
            partes.append("\n✔ Ningún mod activo trae plugin, cambia parámetros, scripts ni la forma de un escenario.")
        if revisar:
            partes.append("\n◐ Para revisar (cambian animaciones de ataque; si el autor dice wifi-safe y te ha andado bien, déjalos):")
            partes += [f"  • {m}" for m, r in revisar]
        if mb(total) > PESO_PERFIL_AVISO_MB:
            partes.append(f"\n⚠ El perfil pesa más de {PESO_PERFIL_AVISO_MB} MB: online el juego tiene menos memoria y puede colgarse.")
        partes.append("\nLos 5 más pesados:")
        partes += [f"  • {m}: {mb(self.info[m]['bytes']):.0f} MB" for m in pesados]
        partes.append("\nNota: es un chequeo automático por tipo de archivo; un mod puede verse 'apto' y aun así fallar si viene mal hecho.")
        messagebox.showinfo("Chequeo online", "\n".join(partes))

    # ============================================================ guardar / perfiles
    def _respaldar(self, ruta):
        if not os.path.isfile(ruta):
            return
        carpeta = os.path.join(self.carpeta_perfil, "_respaldos_gestor")
        os.makedirs(carpeta, exist_ok=True)
        destino = os.path.join(carpeta, f"{os.path.basename(ruta)}__{time.strftime('%Y%m%d_%H%M%S')}")
        shutil.copy2(ruta, destino)

    def _escribir_ws(self, archivo, marcados, huerfanos):
        ids = [hash_mod(m) for m in sorted(marcados, key=str.lower)] + list(huerfanos)
        with abrir_sd(archivo) as f:
            f.write(json.dumps(ids, separators=(",", ":")))

    def _barra_mostrar(self, texto, valor=None):
        """Muestra la barra de progreso arriba a la derecha. valor=None -> barra animada (sin %)."""
        try:
            if not self.barra.winfo_ismapped():
                self.barra.pack(side="right", padx=self.px(6), before=self.lbl_escaneo)
            if valor is None:
                if str(self.barra["mode"]) != "indeterminate":
                    self.barra.config(mode="indeterminate")
                    self.barra.start(12)
            else:
                if str(self.barra["mode"]) != "determinate":
                    self.barra.stop()
                    self.barra.config(mode="determinate")
                self.barra["value"] = valor
            self.lbl_escaneo.config(text=texto, foreground=C_ORO)
            self.update_idletasks()
            self.update()
        except Exception:
            pass

    def _barra_ocultar(self, texto="", ms=0):
        def _fin():
            try:
                self.barra.stop()
                self.barra.pack_forget()
                self.lbl_escaneo.config(text="", foreground=C_SUAVE)
            except Exception:
                pass
        if texto:
            try:
                self.lbl_escaneo.config(text=texto, foreground="#5fd38d")
            except Exception:
                pass
        if ms:
            self.after(ms, _fin)
        else:
            _fin()

    def _pausa_visible(self, seg):
        fin = time.time() + seg
        while time.time() < fin:
            self.update()
            time.sleep(0.03)

    def _propagar_a_consola_usada(self):
        """Si Smash en realidad está cargando la OTRA consola, ofrece aplicar ahí los mismos cambios
        (solo los mods que prendiste/apagaste ahora, sin tocar el resto de ese perfil)."""
        try:
            rp, t = consola_que_cargo(self.sd, self.perfiles)
        except Exception:
            return
        if not rp or rp == self.carpeta_perfil:
            return
        inicio = getattr(self, "marcados_inicio", set(self.marcados))
        prender, apagar = self.marcados - inicio, inicio - self.marcados
        if not prender and not apagar:
            return
        nom = next((p[2] for p in self.perfiles if p[1] == rp), "el otro perfil de la Switch")
        wl = leer_json(os.path.join(rp, "workspace_list"), {}) or {"Default": "presets"}
        act = leer_texto(os.path.join(rp, "workspace")) or "Default"
        archivo = os.path.join(rp, wl.get(act, act))
        if not messagebox.askyesno(
                "Smash está cargando el otro perfil de la Switch",
                f"La última vez que abriste Smash ({time.strftime('%d-%m %H:%M', time.localtime(t))}) "
                f"se cargó {nom}, perfil '{act}', no el que estás editando.\n\n"
                f"¿Aplico también ahí estos cambios?\n  • {len(prender)} mods a prender\n  • {len(apagar)} mods a apagar\n\n"
                "(El resto de ese perfil no se toca y queda respaldo.)"):
            return
        ids = list(leer_json(archivo, []) or [])
        for m in prender:
            if hash_mod(m) not in ids:
                ids.append(hash_mod(m))
        quitar = {hash_mod(m) for m in apagar}
        ids = [i for i in ids if i not in quitar]
        carpeta_bak = os.path.join(rp, "_respaldos_gestor")
        os.makedirs(carpeta_bak, exist_ok=True)
        if os.path.isfile(archivo):
            shutil.copy2(archivo, os.path.join(carpeta_bak, f"{os.path.basename(archivo)}__{time.strftime('%Y%m%d_%H%M%S')}"))
        with abrir_sd(archivo) as f:
            f.write(json.dumps(ids, separators=(",", ":")))
        self.marcados_inicio = set(self.marcados)

    def guardar(self):
        if not self.carpeta_perfil:
            return
        if not self.revisar_choques(al_guardar=True):
            return
        archivo = self._archivo_ws(self.ws_actual)
        self._barra_mostrar("Guardando: respaldo del perfil anterior...", 15)
        self._respaldar(archivo)
        self._pausa_visible(0.25)
        self._barra_mostrar(f"Guardando: escribiendo {len(self.marcados)} mods en la SD...", 55)
        self._escribir_ws(archivo, self.marcados, self.ids_huerfanos)
        self._pausa_visible(0.25)
        self._barra_mostrar("Guardando: verificando lo escrito...", 85)
        ok = True
        try:
            ids = leer_json(archivo, [])
            ok = isinstance(ids, list) and len(ids) == len(self.marcados) + len(self.ids_huerfanos)
        except Exception:
            ok = False
        self._pausa_visible(0.2)
        self.cambios = False
        self._estado()
        if ok:
            self._propagar_a_consola_usada()
            self._barra_mostrar("✔ Guardado en la SD", 100)
            self._barra_ocultar("✔ Guardado en la SD: ya puedes expulsar", ms=6000)
            messagebox.showinfo("Guardado", f"Perfil '{self.ws_actual}' guardado con {len(self.marcados)} mods activos.\n"
                                            "Ya quedó escrito en la SD: puedes expulsar.\n\n"
                                            "El anterior quedó respaldado (botón 'Restaurar respaldo').")
        else:
            self._barra_ocultar()
            messagebox.showerror("Ojo", "Guardé el perfil, pero al leerlo de vuelta de la SD no coincide.\n"
                                        "Vuelve a apretar Guardar. Si se repite, la SD puede estar fallando.")

    def activar_ws(self):
        if not self.carpeta_perfil:
            return
        if self.cambios and messagebox.askyesno("Cambios sin guardar", "Tienes cambios sin guardar. ¿Guardarlos primero?"):
            self.guardar()
        aqui = self.carpeta_perfil
        otras = [(rp, nom) for _, rp, nom in self.perfiles if rp != aqui]
        nom_aqui = next((nom for _, rp, nom in self.perfiles if rp == aqui), "este perfil de la Switch")
        t_aqui = ultimo_uso_switch(aqui)
        for rp, nom in otras:
            t = ultimo_uso_switch(rp)
            if t > t_aqui + 60:
                cuando = time.strftime("%d-%m %H:%M", time.localtime(t))
                if not messagebox.askyesno(
                        "¿Seguro que es este perfil de la Switch?",
                        f"Estás activando '{self.ws_actual}' en {nom_aqui}.\n\n"
                        f"Pero la última vez que abriste Smash fue en {nom} ({cuando}).\n"
                        f"Si vas a jugar con {nom}, cambia el perfil de la Switch arriba antes de activar.\n\n"
                        f"¿Activar igual en {nom_aqui}?"):
                    return
                break
        ruta = os.path.join(self.carpeta_perfil, "workspace")
        self._barra_mostrar("Activando perfil en la SD...", 50)
        self._respaldar(ruta)
        with abrir_sd(ruta) as f:
            f.write(self.ws_actual)
        self._pausa_visible(0.3)
        self._barra_mostrar("✔ Perfil activado y escrito en la SD", 100)
        self._barra_ocultar("✔ Escrito en la SD: ya puedes expulsar", ms=6000)
        self.activo = self.ws_actual
        self._actualizar_activo()
        messagebox.showinfo("Listo", f"La próxima vez que abras Smash en {nom_aqui} cargará '{self.ws_actual}'.\n\n"
                                     "Expulsa la SD con el botón ⏏ antes de desconectar.")

    def _guardar_ws_como(self, nombre, marcados):
        """Crea el perfil 'nombre' o lo reemplaza (con respaldo) con estos mods."""
        if nombre in self.workspaces:
            archivo = self._archivo_ws(nombre)
            self._respaldar(archivo)
            self._escribir_ws(archivo, marcados, [])
            return
        archivo = "".join(c for c in nombre if c.isalnum() or c in " -_") or "perfil"
        if os.path.exists(os.path.join(self.carpeta_perfil, archivo)):
            archivo += "_" + time.strftime("%H%M%S")
        self._escribir_ws(os.path.join(self.carpeta_perfil, archivo), marcados, [])
        ruta_wl = os.path.join(self.carpeta_perfil, "workspace_list")
        self._respaldar(ruta_wl)
        wl = dict(self.workspaces)
        wl[nombre] = archivo
        with abrir_sd(ruta_wl) as f:
            f.write(json.dumps(wl, separators=(",", ":")))
        self.workspaces = wl
        self.cb_ws["values"] = list(wl.keys())

    def perfil_seguro(self):
        if not self.carpeta_perfil:
            return
        if any(m not in self.info for m in self.marcados):
            messagebox.showinfo("Espera", "Todavía estoy analizando los mods. Prueba en unos segundos.")
            return
        if self.cambios:
            if not messagebox.askyesno("Cambios sin guardar", "Tienes cambios sin guardar en este perfil.\n"
                                       "¿Guardarlos antes de crear el perfil seguro?"):
                return
            self.guardar()
        base = sorted(self.marcados, key=str.lower)
        fuera_r = [m for m in base if self.info[m]["riesgos"]]
        fuera_v = [m for m in base if not self.info[m]["riesgos"] and self.info[m]["revisar"]]
        aptos = [m for m in base if m not in fuera_r and m not in fuera_v]
        nombre = "Online seguro"
        lista = lambda xs: "\n".join("  • " + x for x in xs[:12]) + (f"\n  ...y {len(xs) - 12} más" if len(xs) > 12 else "")
        msg = (f"Voy a crear el perfil '{nombre}' a partir de '{self.ws_actual}':\n\n"
               f"✔ Quedan {len(aptos)} mods aptos.\n")
        if fuera_r:
            msg += f"\n⛔ Saco {len(fuera_r)} NO aptos:\n{lista(fuera_r)}\n"
        if fuera_v:
            msg += (f"\n◐ Saco {len(fuera_v)} 'para revisar' (si el autor dice wifi-safe, actívalos a mano):\n{lista(fuera_v)}\n")
        if nombre in self.workspaces:
            msg += f"\nYa existe '{nombre}': lo reemplazo (queda respaldo).\n"
        msg += f"\nOjo: hazlo en {self.nombre_online()}, que es el del online oficial. ¿Sigo?"
        if not messagebox.askyesno("Perfil seguro para online", msg):
            return
        self._guardar_ws_como(nombre, set(aptos))
        ruta = os.path.join(self.carpeta_perfil, "workspace")
        self._respaldar(ruta)
        with abrir_sd(ruta) as f:
            f.write(nombre)
        self.activo = nombre
        self.cb_ws.set(nombre)
        self.elegir_ws(nombre, preguntar=False)
        self._actualizar_activo()
        if messagebox.askyesno("Modo Nintendo", f"Perfil '{nombre}' creado y activado.\n\n"
                                                "¿Paso también la SD a MODO NINTENDO (apaga los plugins de Nextendo)?"):
            self.cambiar_modo("nintendo")

    # ---------------- buscar imagen en GameBanana
    def buscar_imagen_gb(self):
        m = self._mod_sel()
        if not m:
            messagebox.showinfo("Imagen", "Selecciona un mod de la lista (un clic) primero.")
            return
        try:
            from PIL import Image, ImageTk  # noqa
        except Exception:
            messagebox.showwarning("Falta Pillow", "Para esto necesitas Pillow. Usa 'INSTALAR PILLOW (mejor calidad).bat'.")
            return
        inf = self.info.get(m, {})
        q = re.sub(r'(?i)\bc\d{2,3}\b|c\d{2,3}[-_]c?\d{2,3}|[\(\)\[\]_~]|\s-\s', " ", m)
        q = re.sub(r"\s+", " ", q).strip()
        win = tk.Toplevel(self)
        win.configure(bg=C_FONDO)
        win.title(f"Buscar imagen en GameBanana — {m}")
        win.geometry(f"{self.px(820)}x{self.px(520)}")
        win.transient(self)
        win.after(10, lambda: barra_oscura(win))
        fila = ttk.Frame(win, padding=self.px(10))
        fila.pack(fill="x")
        ttk.Label(fila, text="Buscar o pegar link:").pack(side="left")
        var_q = tk.StringVar(value=q)
        ent = ttk.Entry(fila, textvariable=var_q)
        ent.pack(side="left", fill="x", expand=True, padx=self.px(6))
        cuerpo = ttk.Frame(win, padding=(self.px(10), 0))
        cuerpo.pack(fill="both", expand=True)
        lb = tk.Listbox(cuerpo, bg=C_CAMPO, fg=C_TEXTO, selectbackground=C_SEL, borderwidth=0,
                        highlightthickness=0, activestyle="none", font=(FUENTE, TAM), width=38)
        lb.pack(side="left", fill="y")
        der = ttk.Frame(cuerpo, padding=(self.px(10), 0, 0, 0))
        der.pack(side="left", fill="both", expand=True)
        lbl_img = ttk.Label(der, text="Busca y elige un resultado", style="Imagen.TLabel", anchor="center")
        lbl_img.pack(fill="both", expand=True)
        nav = ttk.Frame(der)
        nav.pack(fill="x", pady=self.px(4))
        lbl_info = ttk.Label(win, text="", foreground=C_SUAVE, padding=(self.px(10), self.px(4)))
        lbl_info.pack(fill="x")
        estado = {"res": [], "imgs": [], "k": 0, "tk": None, "pil": None, "cola": [], "cerrada": False}
        win.protocol("WM_DELETE_WINDOW", lambda: (estado.update(cerrada=True), win.destroy()))
        cache = {}

        def red(url):
            import urllib.request
            req = urllib.request.Request(url, headers={"User-Agent": "UltimateModChanger/1.0"})
            with urllib.request.urlopen(req, timeout=20) as r:
                return r.read()

        def en_hilo(fn, despues):
            def t():
                try:
                    estado["cola"].append((despues, fn(), None))
                except Exception as e:
                    estado["cola"].append((despues, None, e))
            threading.Thread(target=t, daemon=True).start()

        def vigilar():
            if estado["cerrada"]:
                return
            while estado["cola"]:
                despues, res, err = estado["cola"].pop(0)
                despues(res, err)
            win.after(120, vigilar)

        def buscar(*_):
            texto = var_q.get().strip()
            mid = re.search(r'gamebanana\.com/mods/(\d+)', texto)
            lb.delete(0, "end")
            lbl_info.config(text="Buscando...")
            if mid:
                def fn():
                    j = json.loads(red(f"https://gamebanana.com/apiv11/Mod/{mid.group(1)}?_csvProperties=_idRow,_sName,_aCategory,_aPreviewMedia"))
                    return [{"id": j["_idRow"], "n": j["_sName"], "c": (j.get("_aCategory") or {}).get("_sName", "")}]
            else:
                def fn():
                    u = ("https://gamebanana.com/apiv11/Util/Search/Results?_sModelName=Mod&_sOrder=best_match&_idGameRow=6498"
                         "&_nPage=1&_nPerpage=20&_sSearchString=" + __import__("urllib.parse").parse.quote(texto))
                    j = json.loads(red(u))
                    return [{"id": x["_idRow"], "n": x["_sName"], "c": (x.get("_aRootCategory") or {}).get("_sName", "")}
                            for x in j.get("_aRecords", []) if x.get("_sModelName") == "Mod"]

            def listo(res, err):
                if err:
                    lbl_info.config(text=f"No pude conectar con GameBanana: {err}")
                    return
                estado["res"] = res or []
                for r in estado["res"]:
                    lb.insert("end", f"{r['n']}  [{r['c']}]")
                lbl_info.config(text=f"{len(estado['res'])} resultados. Elige uno para ver su imagen." if res
                                else "Sin resultados. Prueba con otras palabras o pega el link del mod.")
                if res:
                    lb.selection_set(0)
                    elegir()
            en_hilo(fn, listo)

        def mostrar():
            if not estado["imgs"]:
                return
            url = estado["imgs"][estado["k"]]
            def fn():
                if url not in cache:
                    cache[url] = red(url)
                return cache[url]

            def listo(datos, err):
                if err or datos is None:
                    lbl_img.config(image="", text="No pude bajar la imagen")
                    return
                import io
                from PIL import Image, ImageTk
                im = Image.open(io.BytesIO(datos)).convert("RGB")
                estado["pil"] = im
                lbl_img.update_idletasks()
                w, h = max(200, lbl_img.winfo_width() - 10), max(150, lbl_img.winfo_height() - 10)
                vista = im.copy()
                vista.thumbnail((w, h))
                estado["tk"] = ImageTk.PhotoImage(vista)
                lbl_img.config(image=estado["tk"], text="")
                lbl_info.config(text=f"Imagen {estado['k'] + 1} de {len(estado['imgs'])}  •  {im.width}x{im.height}")
            lbl_img.config(image="", text="Cargando imagen...")
            en_hilo(fn, listo)

        def elegir(*_):
            sel = lb.curselection()
            if not sel:
                return
            r = estado["res"][sel[0]]
            def fn():
                j = json.loads(red(f"https://gamebanana.com/apiv11/Mod/{r['id']}?_csvProperties=_aPreviewMedia,_aCategory"))
                ims = (j.get("_aPreviewMedia") or {}).get("_aImages") or []
                return [im["_sBaseUrl"] + "/" + im["_sFile"] for im in ims], (j.get("_aCategory") or {}).get("_sName", "")

            def listo(res, err):
                if err or not res or not res[0]:
                    lbl_img.config(image="", text="Ese mod no tiene imágenes")
                    estado["imgs"] = []
                    return
                estado["imgs"], cat = res
                estado["k"] = 0
                pj = ", ".join(nombre_pj(x) for x in sorted(inf.get("fighters", []))) if inf else ""
                aviso = "" if not pj or not cat or cat.lower()[:4] in pj.lower() else f"   ⚠ ojo: es de {cat}, tu mod es de {pj}"
                lbl_info.config(text=f"Categoría: {cat}{aviso}")
                mostrar()
            en_hilo(fn, listo)

        def mover(d):
            if estado["imgs"]:
                estado["k"] = (estado["k"] + d) % len(estado["imgs"])
                mostrar()

        def usar():
            if estado["pil"] is None:
                return
            base = os.path.join(self.sd, "ultimate", "mods", m)
            for vieja in os.listdir(base):
                if vieja.lower().endswith((".png", ".jpg", ".jpeg", ".webp", ".gif")) and os.path.isfile(os.path.join(base, vieja)):
                    mover_a_revisar(os.path.join(self.sd, "ultimate", "_REVISAR_Y_BORRAR"), os.path.join(base, vieja),
                                    os.path.join("imagenes reemplazadas", m))
            im = estado["pil"].copy()
            im.thumbnail((1280, 1280))
            destino = os.path.join(base, "preview.jpg")
            im.save(destino, "JPEG", quality=90)
            if m in self.info:
                self.info[m]["preview"] = destino
            estado["cerrada"] = True
            win.destroy()
            self.mostrar_preview()

        ttk.Button(fila, text="Buscar", command=buscar, style="Oro.TButton").pack(side="left")
        ttk.Button(nav, text="◀", command=lambda: mover(-1), width=3).pack(side="left")
        ttk.Button(nav, text="▶", command=lambda: mover(1), width=3).pack(side="left", padx=self.px(4))
        ttk.Button(nav, text="Abrir en GameBanana", command=lambda: (
            lb.curselection() and __import__("webbrowser").open(
                f"https://gamebanana.com/mods/{estado['res'][lb.curselection()[0]]['id']}"))).pack(side="left")
        ttk.Button(nav, text="✔ Usar esta imagen", command=usar, style="Rojo.TButton").pack(side="right")
        lb.bind("<<ListboxSelect>>", elegir)
        ent.bind("<Return>", buscar)
        vigilar()
        buscar()

    def revisar_gamebanana_boton(self):
        sel = [m for m in self.tree.selection() if m in self.info]
        if len(sel) >= 2:
            mods = sel
        else:
            mods = sorted(self.marcados, key=str.lower)
            if not mods:
                messagebox.showinfo("GameBanana", "No hay mods activos en este perfil. Selecciona algunos (Ctrl+clic).")
                return
            if not messagebox.askyesno("Revisar en GameBanana",
                                       f"Voy a buscar en GameBanana los {len(mods)} mods ACTIVOS de '{self.ws_actual}' y leer si "
                                       "el autor dice 'wifi safe' o 'not wifi safe'.\n\n"
                                       "(Para revisar solo algunos, selecciónalos con Ctrl+clic antes.)\n\n"
                                       f"Puede tardar ~{max(1, len(mods) // 20)} min. ¿Sigo?"):
                return
        self.revisar_gamebanana(mods)

    def revisar_gamebanana(self, mods):
        import urllib.request, urllib.parse
        info = {m: self.info.get(m) for m in mods}
        mods_dir = os.path.join(self.sd, "ultimate", "mods") if self.sd else ""
        estado = {"fin": None, "prog": ""}
        STOP = set("c00 c01 c02 c03 c04 c05 c06 c07 over by the and y de mod skin skins con version v1 v2 ver".split())

        def red(url):
            req = urllib.request.Request(url, headers={"User-Agent": "UltimateModChanger/1.0"})
            with urllib.request.urlopen(req, timeout=20) as r:
                return json.loads(r.read())

        def tokens(x):
            return {w for w in re.split(r"[^a-z0-9]+", x.lower()) if len(w) > 1 and w not in STOP
                    and not re.fullmatch(r"c?\d{1,3}", w)}

        def uno(m):
            inf = info.get(m) or {}
            pjs = [NOMBRES_PJ.get(f, f) for f in sorted(inf.get("fighters", []))]
            pj_tok = set()
            for x in pjs:
                pj_tok |= tokens(x)
            # 1) info.toml local (a veces trae la descripción del autor)
            loc = ""
            try:
                with open(os.path.join(mods_dir, m, "info.toml"), "r", encoding="utf-8", errors="ignore") as fh:
                    loc = fh.read()
            except Exception:
                pass
            q_tok = tokens(m) - pj_tok or tokens(m)
            q = " ".join(sorted(q_tok, key=m.lower().find)) + (" " + pjs[0] if pjs else "")
            j = red("https://gamebanana.com/apiv11/Util/Search/Results?_sModelName=Mod&_sOrder=best_match&_idGameRow=6498"
                    "&_nPage=1&_nPerpage=8&_sSearchString=" + urllib.parse.quote(q.strip()))
            mejor, ms = None, 0.0
            for x in [r for r in j.get("_aRecords", []) if r.get("_sModelName") == "Mod"][:6]:
                d = red(f"https://gamebanana.com/apiv11/Mod/{x['_idRow']}?_csvProperties=_sName,_aCategory,_sText,_sDescription")
                cat = (d.get("_aCategory") or {}).get("_sName", "")
                sc = len(q_tok & tokens(d.get("_sName", ""))) / max(1, len(q_tok))
                cat_ok = not pjs or any(cat.lower()[:5] in p.lower() or p.lower()[:5] in cat.lower() for p in pjs)
                sc += 0.4 if cat_ok else -0.5
                if sc > ms:
                    ms, mejor = sc, (x["_idRow"], d.get("_sName", ""), cat, (d.get("_sName", "") + " " + (d.get("_sDescription") or "")
                                                                                + " " + (d.get("_sText") or "")))
            est, frase = None, ""
            gb_id = gb_n = cat = ""
            if mejor and ms >= 0.7:
                gb_id, gb_n, cat, texto = mejor
                est, frase = detectar_wifi(texto)
            if est is None and loc:
                est, frase = detectar_wifi(loc)
                if est:
                    frase = "(info.toml) " + frase
            return {"m": m, "id": gb_id, "gb": gb_n, "cat": cat, "estado": est, "frase": frase,
                    "encontrado": bool(gb_id) or bool(est)}

        def trabajo():
            res = []
            for i, m in enumerate(mods):
                estado["prog"] = f"GameBanana {i + 1}/{len(mods)}: {m[:40]}"
                try:
                    res.append(uno(m))
                except Exception as e:
                    res.append({"m": m, "id": "", "gb": "", "cat": "", "estado": None, "frase": f"error: {e}", "encontrado": False})
            estado["fin"] = res

        def vigilar():
            if estado["fin"] is None:
                self.lbl_escaneo.config(text=estado["prog"])
                self.after(300, vigilar)
                return
            self.lbl_escaneo.config(text="")
            self._dialogo_gb(estado["fin"])
        threading.Thread(target=trabajo, daemon=True).start()
        vigilar()

    def _dialogo_gb(self, res):
        win = tk.Toplevel(self)
        win.configure(bg=C_FONDO)
        win.title("Lo que dicen los autores en GameBanana")
        win.geometry(f"{self.px(1100)}x{self.px(540)}")
        win.transient(self)
        win.after(10, lambda: barra_oscura(win))
        n_si = sum(r["estado"] == "apto" for r in res)
        n_no = sum(r["estado"] == "no" for r in res)
        ttk.Label(win, padding=self.px(10), wraplength=self.px(1060), justify="left",
                  text=f"Revisé {len(res)} mods: {n_si} dicen wifi safe, {n_no} dicen NO wifi safe, "
                       f"{len(res) - n_si - n_no} no dicen nada o no los encontré. Revisa que el mod de GameBanana sea el tuyo "
                       "(doble clic lo abre) y aplica los que estén bien. Tus marcas a mano no se pisan.").pack(fill="x")
        cuerpo = ttk.Frame(win, padding=(self.px(10), 0))
        cuerpo.pack(fill="both", expand=True)
        tree = ttk.Treeview(cuerpo, columns=("mod", "gb", "dice", "frase"), show="headings", selectmode="extended")
        for c, t, w in (("mod", "Tu mod", 260), ("gb", "Mod en GameBanana", 260), ("dice", "Dice", 120), ("frase", "Frase del autor", 460)):
            tree.heading(c, text=t, anchor="w")
            tree.column(c, width=self.px(w), anchor="w", stretch=(c == "frase"))
        tree.tag_configure("hover", background=C_HOVER)
        tree.tag_configure("si", background=C_VERDE_FILA)
        tree.tag_configure("no", background=C_ROJO_FILA)
        tree.tag_configure("par", background=C_FILA_PAR)
        self._suavizar_tree(tree)
        sb = ttk.Scrollbar(cuerpo, orient="vertical", command=tree.yview)
        tree.configure(yscrollcommand=sb.set)
        tree.pack(side="left", fill="both", expand=True)
        sb.pack(side="left", fill="y")
        datos = {}
        orden = sorted(res, key=lambda r: ({"no": 0, "apto": 1}.get(r["estado"], 2), r["m"].lower()))
        for i, r in enumerate(orden):
            iid = f"g{i}"
            datos[iid] = r
            dice = {"apto": "✔ wifi safe", "no": "⛔ NO wifi safe"}.get(r["estado"], "—" if r["encontrado"] else "no encontrado")
            gb = f"{r['gb']} [{r['cat']}]" if r["gb"] else ""
            tree.insert("", "end", iid=iid, values=(r["m"], gb, dice, r["frase"]),
                        tags=({"apto": "si", "no": "no"}.get(r["estado"], ""),))
        self._rayar(tree)
        tree.selection_set([i for i, r in datos.items() if r["estado"]])
        tree.bind("<Double-1>", lambda e: (tree.identify_row(e.y) and datos[tree.identify_row(e.y)]["id"] and
                                          __import__("webbrowser").open(
                                              f"https://gamebanana.com/mods/{datos[tree.identify_row(e.y)]['id']}")))
        b = ttk.Frame(win, padding=self.px(10))
        b.pack(fill="x")

        def aplicar():
            hechos = 0
            for iid in tree.selection():
                r = datos[iid]
                if not r["estado"] or VEREDICTOS.get(r["m"], {}).get("fuente") == "tú":
                    continue
                VEREDICTOS[r["m"]] = {"estado": r["estado"], "fuente": "autor", "frase": r["frase"], "gb": r["id"]}
                if r["m"] in self.info:
                    aplicar_veredicto(r["m"], self.info[r["m"]])
                hechos += 1
            guardar_veredictos()
            win.destroy()
            self._post_cambio()
            self.mostrar_preview()
            messagebox.showinfo("GameBanana", f"Apliqué {hechos} resultados. La columna Online ahora dice '(según el autor)'.")

        ttk.Button(b, text="✔ Aplicar seleccionados", command=aplicar, style="Rojo.TButton").pack(side="right")
        ttk.Button(b, text="Cerrar", command=win.destroy).pack(side="right", padx=self.px(6))

    def renombrar_mod(self):
        """Cambia el nombre de la carpeta del mod en la SD y actualiza TODOS los perfiles de TODAS las consolas."""
        m = self._mod_sel()
        if not m:
            messagebox.showinfo("Renombrar", "Selecciona un mod de la lista (un clic) primero.")
            return
        if self.cambios:
            if not messagebox.askyesno("Cambios sin guardar", "Tienes cambios sin guardar. ¿Los guardo antes de renombrar?"):
                return
            self.guardar()
        nuevo = simpledialog.askstring("Renombrar mod", f"Nuevo nombre para:\n{m}", initialvalue=m, parent=self)
        if not nuevo:
            return
        nuevo = nuevo.strip().rstrip(". ")
        if nuevo == m:
            return
        if not nuevo or re.search(r'[\\/:*?"<>|]', nuevo):
            messagebox.showerror("Nombre no válido", 'El nombre no puede tener \\ / : * ? " < > |')
            return
        mods_dir = os.path.join(self.sd, "ultimate", "mods")
        if os.path.exists(os.path.join(mods_dir, nuevo)):
            messagebox.showerror("Ya existe", "Ya hay un mod con ese nombre en la SD.")
            return
        try:
            os.rename(os.path.join(mods_dir, m), os.path.join(mods_dir, nuevo))
        except Exception as e:
            messagebox.showerror("Error", f"No pude renombrar la carpeta: {e}")
            return
        viejo_h, nuevo_h = hash_mod(m), hash_mod(nuevo)
        tocados = 0
        for _, rp, _ in self.perfiles:
            archivos = set(leer_json(os.path.join(rp, "workspace_list"), {}).values()) | {"presets"}
            for a in archivos:
                ruta = os.path.join(rp, a)
                ids = leer_json(ruta, None)
                if isinstance(ids, list) and viejo_h in ids:
                    self._respaldar(ruta)
                    with abrir_sd(ruta) as f:
                        f.write(json.dumps([nuevo_h if i == viejo_h else i for i in ids], separators=(",", ":")))
                    tocados += 1
        # memoria del programa
        self.mods = sorted([nuevo if x == m else x for x in self.mods], key=str.lower)
        if m in self.info:
            self.info[nuevo] = analizar_mod(os.path.join(mods_dir, nuevo))
            del self.info[m]
        if m in self.marcados:
            self.marcados.discard(m)
            self.marcados.add(nuevo)
        msg = f"Listo: '{m}' ahora se llama '{nuevo}'.\nActualicé {tocados} perfil(es) donde estaba activo."
        # copia en el PC con el mismo nombre
        copias = [r for n, _, r in self.pc_lista if n == m] if self.pc_lista else []
        if copias and messagebox.askyesno("Copia en el PC", f"En tu PC hay una copia con el mismo nombre:\n"
                                          f"{copias[0]}\n\n¿Le cambio el nombre también?"):
            try:
                os.rename(copias[0], os.path.join(os.path.dirname(copias[0]), nuevo))
                msg += "\nTambién renombré la copia del PC."
                self.cargar_pc()
            except Exception as e:
                msg += f"\nNo pude renombrar la copia del PC: {e}"
        self._post_cambio()
        self.refrescar_personajes()
        if self.tree.exists(nuevo):
            self.tree.selection_set(nuevo)
            self.tree.see(nuevo)
        messagebox.showinfo("Renombrar", msg)

    def nuevo_ws(self):
        if not self.carpeta_perfil:
            return
        nombre = simpledialog.askstring("Nuevo perfil", "Nombre del nuevo perfil (copia del que estás viendo):", parent=self)
        if not nombre:
            return
        nombre = nombre.strip()
        if nombre in self.workspaces:
            messagebox.showerror("Ya existe", "Ya hay un perfil con ese nombre.")
            return
        archivo = "".join(c for c in nombre if c.isalnum() or c in " -_") or "perfil"
        if os.path.exists(os.path.join(self.carpeta_perfil, archivo)):
            archivo += "_" + time.strftime("%H%M%S")
        self._escribir_ws(os.path.join(self.carpeta_perfil, archivo), self.marcados, self.ids_huerfanos)
        ruta_wl = os.path.join(self.carpeta_perfil, "workspace_list")
        self._respaldar(ruta_wl)
        wl = dict(self.workspaces)
        wl[nombre] = archivo
        with abrir_sd(ruta_wl) as f:
            f.write(json.dumps(wl, separators=(",", ":")))
        self.workspaces = wl
        self.cb_ws["values"] = list(wl.keys())
        self.cb_ws.set(nombre)
        self.elegir_ws(nombre, preguntar=False)
        messagebox.showinfo("Creado", f"Perfil '{nombre}' creado.")

    def restaurar_respaldo(self):
        if not self.carpeta_perfil:
            return
        carpeta = os.path.join(self.carpeta_perfil, "_respaldos_gestor")
        base = os.path.basename(self._archivo_ws(self.ws_actual))
        resp = sorted([f for f in os.listdir(carpeta) if f.startswith(base + "__")], reverse=True) if os.path.isdir(carpeta) else []
        if not resp:
            messagebox.showinfo("Restaurar", f"No hay respaldos del perfil '{self.ws_actual}' todavía.")
            return
        win = tk.Toplevel(self)
        win.configure(bg=C_FONDO)
        win.after(10, lambda: barra_oscura(win))
        win.title("Restaurar respaldo")
        win.configure(bg=C_FONDO)
        win.transient(self)
        win.grab_set()
        ttk.Label(win, padding=8, text=f"Respaldos del perfil '{self.ws_actual}' (el más nuevo arriba):").pack(anchor="w")
        lb = tk.Listbox(win, width=60, height=min(15, len(resp)), bg=C_CAMPO, fg=C_TEXTO,
                        selectbackground=C_ROJO, highlightthickness=0, font=(FUENTE, TAM))
        por_hash = {hash_mod(m): m for m in self.mods}
        for r in resp:
            fecha = r.split("__", 1)[1]
            ids = leer_json(os.path.join(carpeta, r), [])
            n = sum(1 for i in ids if i in por_hash)
            lb.insert("end", f"{fecha[6:8]}/{fecha[4:6]}/{fecha[:4]} {fecha[9:11]}:{fecha[11:13]}:{fecha[13:15]}  —  {n} mods")
        lb.pack(padx=8)
        lb.selection_set(0)

        def ok():
            sel = lb.curselection()
            if not sel:
                return
            archivo = self._archivo_ws(self.ws_actual)
            self._respaldar(archivo)
            shutil.copy2(os.path.join(carpeta, resp[sel[0]]), archivo)
            win.destroy()
            self.elegir_ws(self.ws_actual, preguntar=False)
            messagebox.showinfo("Restaurado", "Listo. El estado que tenías antes de restaurar también quedó respaldado.")

        b = ttk.Frame(win, padding=8)
        b.pack(fill="x")
        ttk.Button(b, text="Restaurar", command=ok).pack(side="right", padx=4)
        ttk.Button(b, text="Cancelar", command=win.destroy).pack(side="right")

    def exportar_lista(self):
        if not self.sd:
            return
        destino = filedialog.asksaveasfilename(title="Guardar lista de mods en la Switch",
                                               initialdir=PC_MODS_DEFECTO if os.path.isdir(PC_MODS_DEFECTO) else None,
                                               initialfile="mods_en_la_switch.csv", defaultextension=".csv",
                                               filetypes=[("CSV", "*.csv")])
        if not destino:
            return
        with open(destino, "w", newline="", encoding="utf-8-sig") as f:
            w = csv.writer(f, delimiter=";")
            w.writerow(["Mod (carpeta)", "Personaje", "Slots", "MB", "Online", f"Activo en '{self.ws_actual}'"])
            for m in self.mods:
                vals, _ = self._fila(m)
                w.writerow([m, vals[2], vals[3], vals[4], vals[5], "sí" if m in self.marcados else "no"])
        messagebox.showinfo("Exportado", f"Lista guardada en:\n{destino}\n\nPásamela y actualizo la columna "
                                         "'En la Switch' de tu catálogo.")

    # ============================================================ modo Nintendo / Nextendo
    def actualizar_modo(self):
        if not self.sd:
            return
        p = os.path.join(self.sd, RUTA_SKYLINE, "plugins")
        on = [f for f in PLUGINS_NEXTENDO if os.path.isfile(os.path.join(p, f))]
        if not on:
            self.lbl_modo.config(text="NINTENDO: plugins de Nextendo apagados", foreground="#6fb2ff")
        elif len(on) == len(PLUGINS_NEXTENDO):
            self.lbl_modo.config(text="NEXTENDO: plugins de Nextendo activos", foreground=C_ORO)
        else:
            self.lbl_modo.config(text=f"MEZCLADO: {len(on)} de {len(PLUGINS_NEXTENDO)} plugins activos", foreground="#ff6b63")

    def cambiar_modo(self, modo):
        if not self.sd:
            return
        p = os.path.join(self.sd, RUTA_SKYLINE)
        on_dir, off_dir = os.path.join(p, "plugins"), os.path.join(p, "OFF_plugins")
        if not os.path.isdir(on_dir):
            messagebox.showerror("Error", "No encontré la carpeta de plugins de Smash en esta SD.")
            return
        os.makedirs(off_dir, exist_ok=True)
        hosts = os.path.join(self.sd, "atmosphere", "hosts")
        if os.path.isdir(hosts) and not os.path.isfile(os.path.join(hosts, "sysmmc.txt")):
            with abrir_sd(os.path.join(hosts, "sysmmc.txt")) as f:
                f.write("# sysNAND: sin bloqueos, para el online oficial\n")
        log = []
        for f in PLUGINS_NEXTENDO:
            a_on, a_off = os.path.join(on_dir, f), os.path.join(off_dir, f)
            if modo == "nintendo":
                if os.path.isfile(a_on):
                    os.replace(a_on, a_off)
                    log.append("[APAGADO] " + f)
                else:
                    log.append("[ya estaba fuera] " + f)
            else:
                if os.path.isfile(a_on):
                    log.append("[ya estaba activo] " + f)
                elif os.path.isfile(a_off):
                    os.replace(a_off, a_on)
                    log.append("[ACTIVADO] " + f)
                else:
                    log.append("[NO ENCONTRADO] " + f)
        self.actualizar_modo()
        fin = (f"Expulsa la SD, sal del modo USB en Hekate y entra a Smash con {self.nombre_online()}." if modo == "nintendo"
               else f"Expulsa la SD, sal del modo USB en Hekate y entra a Smash con {self.nombre_party()}.")
        messagebox.showinfo("MODO " + modo.upper(), "\n".join(log) + "\n\n" + fin)

    # ============================================================ Ultimate S (solo emuMMC)
    def _mods_ults(self):
        d = os.path.join(self.sd, "ultimate", "mods")
        try:
            return sorted(x for x in os.listdir(d) if x.lower().startswith("ultimate s") and os.path.isdir(os.path.join(d, x)))
        except Exception:
            return []

    def _pack_ults_pc(self):
        """Busca en el PC la carpeta del pack (la que tiene ultimate/mods/Ultimate S Arcropolis)."""
        raiz = self.var_pc.get()
        try:
            for d in os.listdir(raiz):
                cand = os.path.join(raiz, d)
                if os.path.isdir(os.path.join(cand, "ultimate", "mods", "Ultimate S Arcropolis")):
                    return cand
        except Exception:
            pass
        return None

    def nombre_perfil(self, uid):
        """Nombre que el usuario le puso a ese perfil, o 'Consola XXXXX' por defecto."""
        n = self.nombres_perfil.get(uid)
        return n if n else ("Consola " + uid[-5:] if uid else "Consola")

    def nombre_online(self):
        return self.nombre_perfil(self.id_online) if self.id_online else "tu perfil de online oficial"

    def nombre_party(self):
        return self.nombre_perfil(self.id_party) if self.id_party else "tu perfil de Nextendo"

    def _ids_detectados(self):
        """IDs de usuario (cuentas Switch) que tienen perfiles en la SD."""
        vistos = []
        for clave, _, _ in self.perfiles:
            uid = clave.split("/")[0]
            if uid not in vistos:
                vistos.append(uid)
        return vistos

    def _asegurar_perfil_party(self):
        """Si no está asignado cuál es el perfil de Nextendo, lo pregunta y lo guarda."""
        if self.id_party and self.id_party in self._ids_detectados():
            return True
        return self.dialogo_asignar_modos(foco="party")

    def dialogo_asignar_modos(self, foco=None):
        """Nombrar cada perfil de la Switch y marcar cuál es el de online oficial y cuál el de Nextendo."""
        if not self.sd or not self.perfiles:
            messagebox.showinfo("Perfiles", "Primero carga la SD para ver tus perfiles.")
            return False
        ids = self._ids_detectados()
        win = tk.Toplevel(self)
        win.title("Perfiles de la consola")
        win.configure(bg=C_FONDO)
        win.after(10, lambda: barra_oscura(win))
        win.transient(self)
        win.grab_set()
        ttk.Label(win, padding=8, justify="left",
                  text="Ponle nombre a cada perfil de tu Switch y marca cuál usas para el online\n"
                       "oficial de Nintendo y cuál para Nextendo. Se guarda en este PC.").pack(anchor="w")
        marco = ttk.Frame(win, padding=8)
        marco.pack(fill="x")
        for c, t in enumerate(("Perfil", "Nombre que quieras", "Online oficial", "Nextendo")):
            ttk.Label(marco, text=t).grid(row=0, column=c, sticky="w", padx=6, pady=(0, 4))
        var_online = tk.StringVar(value=self.id_online if self.id_online in ids else "")
        var_party = tk.StringVar(value=self.id_party if self.id_party in ids else "")
        entradas = {}
        for i, uid in enumerate(ids):
            ttk.Label(marco, text="Consola " + uid[-5:]).grid(row=i + 1, column=0, sticky="w", pady=2)
            e = ttk.Entry(marco, width=34)
            e.insert(0, self.nombres_perfil.get(uid, ""))
            e.grid(row=i + 1, column=1, padx=6, pady=2)
            entradas[uid] = e
            ttk.Radiobutton(marco, variable=var_online, value=uid).grid(row=i + 1, column=2)
            ttk.Radiobutton(marco, variable=var_party, value=uid).grid(row=i + 1, column=3)

        def ok():
            if var_online.get() and var_online.get() == var_party.get():
                messagebox.showerror("Perfiles", "El mismo perfil no puede ser el de online oficial y el de Nextendo.", parent=win)
                return
            for uid, e in entradas.items():
                nombre = e.get().strip()
                if nombre:
                    self.nombres_perfil[uid] = nombre
                else:
                    self.nombres_perfil.pop(uid, None)
            self.id_online = var_online.get()
            self.id_party = var_party.get()
            self.cfg["perfiles"] = dict(self.nombres_perfil)
            self.cfg["id_online"] = self.id_online
            self.cfg["id_party"] = self.id_party
            guardar_config(self.cfg)
            win.destroy()
            self.elegir_sd(self.sd)   # refresca los nombres en la lista

        bo = ttk.Frame(win, padding=8)
        bo.pack(fill="x")
        ttk.Button(bo, text="Guardar", command=ok, style="Oro.TButton").pack(side="right", padx=4)
        ttk.Button(bo, text="Cancelar", command=win.destroy).pack(side="right")
        win.wait_window()
        return bool(self.id_party)

    def _perfil_consola(self, uid):
        for i, (clave, rp, _) in enumerate(self.perfiles):
            if clave.split("/")[0] == uid:
                return i, rp
        return None, None

    def modo_ultimate_s(self):
        if not self.sd:
            messagebox.showinfo("Ultimate S", "Primero carga la SD.")
            return
        if not self._confirmar_descartar():
            return
        if not self._asegurar_perfil_party():
            return
        i_emu, rp_emu = self._perfil_consola(self.id_party)
        if rp_emu is None:
            messagebox.showerror("Ultimate S", f"No encontré la configuración de ARCropolis de {self.nombre_party()} en esta SD.\n"
                                 f"Abre Smash una vez con ese perfil para que ARCropolis la cree.")
            return
        mods = self._mods_ults()
        if not mods:
            pack = self._pack_ults_pc()
            if not pack:
                messagebox.showerror("Ultimate S", "Ultimate S no está en la SD y tampoco encontré el pack en tu carpeta de mods del PC.")
                return
            if not messagebox.askyesno("Instalar Ultimate S", f"Ultimate S no está en la SD. ¿Lo copio desde tu PC?\n\n{pack}\n\n"
                                       "Copia los mods 'Ultimate S Arcropolis' y 'Ultimate S Stages' y la carpeta 'ult-s' "
                                       "(son ~2 GB, puede tardar varios minutos)."):
                return
            self._copiar_ults(pack, lambda: self.modo_ultimate_s())
            return
        # plugins que necesita
        p = os.path.join(self.sd, RUTA_SKYLINE)
        on_dir, off_dir = os.path.join(p, "plugins"), os.path.join(p, "OFF_plugins")
        os.makedirs(off_dir, exist_ok=True)
        log, faltan = [], []
        # plugins guardados en el PC solo para Ultimate S: se meten ahora y se sacan al salir
        pack = self._pack_ults_pc()
        extra_dir = os.path.join(pack, CARPETA_PLUGINS_ULTS) if pack else None
        puestos = [x for x in leer_texto(os.path.join(p, MARCA_PLUGINS_ULTS)).splitlines() if x.strip()]
        if extra_dir and os.path.isdir(extra_dir):
            for f in sorted(os.listdir(extra_dir)):
                if not f.lower().endswith(".nro"):
                    continue
                a_on, a_off = os.path.join(on_dir, f), os.path.join(off_dir, f)
                if os.path.isfile(a_on):
                    continue
                if os.path.isfile(a_off):
                    os.replace(a_off, a_on)
                else:
                    shutil.copy2(os.path.join(extra_dir, f), a_on)
                log.append("[METIDO desde el PC] " + f)
                if f not in puestos:
                    puestos.append(f)
            with abrir_sd(os.path.join(p, MARCA_PLUGINS_ULTS)) as fh:
                fh.write("\n".join(puestos))
        for f in PLUGINS_ULTS:
            a_on, a_off = os.path.join(on_dir, f), os.path.join(off_dir, f)
            if os.path.isfile(a_on):
                continue
            if os.path.isfile(a_off):
                os.replace(a_off, a_on)
                log.append("[ACTIVADO] " + f)
            else:
                faltan.append(f)
        if faltan and not messagebox.askyesno("Faltan plugins", "Ultimate S necesita estos plugins y NO están en la SD:\n\n  • "
                                              + "\n  • ".join(faltan) + "\n\nSin ellos puede caerse o salir sin escenarios. ¿Sigo igual?"):
            return
        # 1) perfil Ultimate S en emuMMC con SOLO esos mods, y recordar el anterior
        antes = leer_texto(os.path.join(rp_emu, "workspace")).strip() or "Default"
        if antes != WS_ULTS:
            with abrir_sd(os.path.join(rp_emu, "_umc_antes_de_ultimate_s")) as f:
                f.write(antes)
        antes = leer_texto(os.path.join(rp_emu, "_umc_antes_de_ultimate_s")).strip() or antes
        self.elegir_perfil(i_emu, preguntar=False)
        self.cb_perfil.current(i_emu)
        self._guardar_ws_como(WS_ULTS, set(mods))
        ruta = os.path.join(rp_emu, "workspace")
        self._respaldar(ruta)
        with abrir_sd(ruta) as f:
            f.write(WS_ULTS)
        # 2) sacar Ultimate S de todos los perfiles de sysNAND
        hs = {hash_mod(m) for m in mods}
        sacados = 0
        for clave, rp, _ in self.perfiles:
            if clave.split("/")[0] == self.id_party:
                continue
            for a in set(leer_json(os.path.join(rp, "workspace_list"), {}).values()) | {"presets"}:
                r = os.path.join(rp, a)
                ids = leer_json(r, None)
                if isinstance(ids, list) and hs & set(ids):
                    self._respaldar(r)
                    with abrir_sd(r) as f:
                        f.write(json.dumps([x for x in ids if x not in hs], separators=(",", ":")))
                    sacados += 1
        self.activo = WS_ULTS
        self.cb_ws.set(WS_ULTS)
        self.elegir_ws(WS_ULTS, preguntar=False)
        self._actualizar_activo()
        txt = (f"MODO ULTIMATE S listo ({self.nombre_party()}):\n\n✔ Perfil '{WS_ULTS}' activo SOLO con: {', '.join(mods)}\n"
               f"✔ Todos tus otros mods quedan apagados (siguen en la SD, no se borra nada)\n"
               f"✔ Tu perfil anterior '{antes}' quedó guardado para 'Salir de Ultimate S'\n")
        if sacados:
            txt += f"✔ Lo saqué de {sacados} perfil(es) de {self.nombre_online()}\n"
        if log:
            txt += "\n" + "\n".join(log) + "\n"
        if faltan:
            txt += "\n⚠ Faltan: " + ", ".join(faltan) + "\n"
        txt += f"\nExpulsa la SD de forma segura, sal del USB en Hekate y entra a Smash con {self.nombre_party()}.\nNUNCA lo uses con {self.nombre_online()} (online oficial)."
        messagebox.showinfo("Ultimate S", txt)

    def salir_ultimate_s(self):
        if not self.sd:
            return
        if not self._asegurar_perfil_party():
            return
        i_emu, rp_emu = self._perfil_consola(self.id_party)
        if rp_emu is None:
            return
        antes = leer_texto(os.path.join(rp_emu, "_umc_antes_de_ultimate_s")).strip()
        wl = leer_json(os.path.join(rp_emu, "workspace_list"), {})
        if not antes or antes not in wl or antes == WS_ULTS:
            antes = "Todo" if "Todo" in wl else next((k for k in wl if k != WS_ULTS), "Default")
        ruta = os.path.join(rp_emu, "workspace")
        self._respaldar(ruta)
        with abrir_sd(ruta) as f:
            f.write(antes)
        # sacar los plugins que se metieron solo para Ultimate S (van a OFF_plugins, no se borran)
        p = os.path.join(self.sd, RUTA_SKYLINE)
        on_dir, off_dir = os.path.join(p, "plugins"), os.path.join(p, "OFF_plugins")
        os.makedirs(off_dir, exist_ok=True)
        sacados = []
        for f in [x for x in leer_texto(os.path.join(p, MARCA_PLUGINS_ULTS)).splitlines() if x.strip()]:
            a_on = os.path.join(on_dir, f)
            if os.path.isfile(a_on):
                os.replace(a_on, os.path.join(off_dir, f))
                sacados.append(f)
        if os.path.isfile(os.path.join(p, MARCA_PLUGINS_ULTS)):
            with abrir_sd(os.path.join(p, MARCA_PLUGINS_ULTS)) as fh:
                fh.write("")
        self.elegir_perfil(i_emu, preguntar=False)
        self.cb_perfil.current(i_emu)
        self.activo = antes
        self.cb_ws.set(antes)
        self.elegir_ws(antes, preguntar=False)
        self._actualizar_activo()
        extra = ("\n\nPlugins de Ultimate S apagados (a OFF_plugins): " + ", ".join(sacados)) if sacados else ""
        messagebox.showinfo("Ultimate S", f"Listo: {self.nombre_party()} vuelve a cargar tu perfil '{antes}' con tus mods de siempre.\n"
                                          "Ultimate S queda en la SD, pero apagado." + extra)

    def _copiar_ults(self, pack, despues):
        estado = {"fin": None, "prog": ""}
        destino = os.path.join(self.sd, "ultimate")

        def trabajo():
            try:
                origen_mods = os.path.join(pack, "ultimate", "mods")
                for d in os.listdir(origen_mods):
                    estado["prog"] = f"Copiando {d} a la SD..."
                    dst = os.path.join(destino, "mods", d)
                    if not os.path.exists(dst):
                        shutil.copytree(os.path.join(origen_mods, d), dst)
                ults = os.path.join(pack, "ultimate", "ult-s")
                if os.path.isdir(ults) and not os.path.exists(os.path.join(destino, "ult-s")):
                    estado["prog"] = "Copiando ult-s..."
                    shutil.copytree(ults, os.path.join(destino, "ult-s"))
                estado["fin"] = "ok"
            except Exception as e:
                estado["fin"] = e

        def vigilar():
            if estado["fin"] is None:
                self.lbl_escaneo.config(text=estado["prog"])
                self.after(300, vigilar)
                return
            self.lbl_escaneo.config(text="")
            if estado["fin"] != "ok":
                messagebox.showerror("Ultimate S", f"No pude copiar: {estado['fin']}")
                return
            self._leer_mods()
            self.escanear()
            despues()
        threading.Thread(target=trabajo, daemon=True).start()
        vigilar()

    # ============================================================ cambiar de slot
    def dialogo_slot(self):
        m = self._mod_sel()
        if not m:
            messagebox.showinfo("Cambiar de slot", "Selecciona un solo mod de la lista (un clic) y vuelve a apretar el botón.")
            return
        inf = self.info.get(m) or analizar_mod(os.path.join(self.sd, "ultimate", "mods", m))
        slots = sorted(inf["slots"])
        if not slots:
            messagebox.showinfo("Cambiar de slot", "No encontré slots (cXX) en este mod. Puede ser un escenario, UI o efecto global.")
            return
        win = tk.Toplevel(self)
        win.configure(bg=C_FONDO)
        win.after(10, lambda: barra_oscura(win))
        win.title("Cambiar de slot")
        win.configure(bg=C_FONDO)
        win.transient(self)
        win.grab_set()
        ttk.Label(win, padding=8, text=f"Mod: {m}\nSe crea una COPIA con los slots nuevos. El original no se toca.").pack(anchor="w")
        marco = ttk.Frame(win, padding=8)
        marco.pack(fill="x")
        opciones = [f"C{fmt_slot(i)}" for i in range(8)]
        combos = {}
        for i, sl in enumerate(slots):
            ttk.Label(marco, text=f"C{fmt_slot(sl)}  →").grid(row=i, column=0, sticky="w", pady=2)
            cb = ttk.Combobox(marco, values=opciones, width=6)
            cb.set(f"C{fmt_slot(sl)}")
            cb.grid(row=i, column=1, padx=6, pady=2, sticky="w")
            combos[sl] = cb
        # slots ocupados de ese personaje en el perfil
        ocup = self._ocupacion(set(self.marcados) - {m})
        pjs = sorted(inf["fighters"])
        if pjs:
            linea = []
            for pj in pjs:
                usados = sorted(s for (p_, s) in ocup if p_ == pj)
                linea.append(f"{pj}: ocupados en el perfil → {' '.join('C' + fmt_slot(s) for s in usados) or 'ninguno'}")
            ttk.Label(marco, text="\n".join(linea), foreground=C_SUAVE).grid(row=len(slots), column=0, columnspan=2, sticky="w", pady=(6, 0))
        ttk.Label(marco, text="Nombre de la copia:").grid(row=len(slots) + 1, column=0, sticky="w", pady=(10, 2))
        var_nombre = tk.StringVar(value=m + " (reslot)")
        ttk.Entry(marco, textvariable=var_nombre, width=50).grid(row=len(slots) + 1, column=1, pady=(10, 2), sticky="w")

        def sugerir(*a):
            mapa = self._leer_mapa(combos)
            if mapa is None:
                return
            nombre = m
            for s_, d_ in mapa.items():
                nombre = re.sub(r'(?i)(?<![0-9])c' + fmt_slot(s_) + r'(?![0-9])', 'C' + fmt_slot(d_), nombre)
            if nombre == m:
                nombre = m + " (" + " ".join("C" + fmt_slot(d) for d in sorted(mapa.values())) + ")"
            var_nombre.set(nombre)
        for cb in combos.values():
            cb.bind("<<ComboboxSelected>>", sugerir)
            cb.bind("<FocusOut>", sugerir)
        var_act = tk.BooleanVar(value=True)
        ttk.Checkbutton(win, padding=(8, 0), variable=var_act,
                        text="En el perfil que estoy editando: activar la copia y apagar el original").pack(anchor="w")

        def ok():
            mapa = self._leer_mapa(combos)
            if mapa is None:
                messagebox.showerror("Slot inválido", "Escribe los slots como C00, C01 ... C07.", parent=win)
                return
            cambios = {s_: d_ for s_, d_ in mapa.items() if s_ != d_}
            if not cambios:
                messagebox.showinfo("Sin cambios", "No cambiaste ningún slot.", parent=win)
                return
            if len(set(mapa.values())) != len(mapa):
                messagebox.showerror("Slots repetidos", "Dos slots del mod quedarían en el mismo destino.", parent=win)
                return
            nombre = var_nombre.get().strip()
            if not nombre or nombre == m or os.path.exists(os.path.join(self.sd, "ultimate", "mods", nombre)):
                messagebox.showerror("Nombre", "Elige un nombre nuevo que no exista en la carpeta de mods.", parent=win)
                return
            win.destroy()
            self.crear_reslot(m, nombre, cambios, var_act.get())

        b = ttk.Frame(win, padding=8)
        b.pack(fill="x")
        ttk.Button(b, text="Crear copia", command=ok).pack(side="right", padx=4)
        ttk.Button(b, text="Cancelar", command=win.destroy).pack(side="right")

    def _leer_mapa(self, combos):
        mapa = {}
        for sl, cb in combos.items():
            mm = re.fullmatch(r'[cC]?\s*(\d{1,3})', cb.get().strip())
            if not mm:
                return None
            mapa[sl] = int(mm.group(1))
        return mapa

    def crear_reslot(self, mod, nombre, cambios, activar):
        origen = os.path.join(self.sd, "ultimate", "mods", mod)
        destino = os.path.join(self.sd, "ultimate", "mods", nombre)
        avisos = set()

        def convertir(texto):
            t = texto
            for s_, d_ in cambios.items():
                t = cambiar_slot_texto(t, s_, 900 + d_)
            for s_, d_ in cambios.items():
                t = cambiar_slot_texto(t, 900 + d_, d_)
            return t

        self.config(cursor="watch")
        self.update()
        n = 0
        try:
            for raiz, dirs, archivos in os.walk(origen):
                rel_dir = os.path.relpath(raiz, origen)
                for a in archivos:
                    rel = (a if rel_dir == "." else os.path.join(rel_dir, a)).replace("\\", "/")
                    nuevo = convertir(rel)
                    dst = os.path.join(destino, *nuevo.split("/"))
                    os.makedirs(os.path.dirname(dst), exist_ok=True)
                    al = a.lower()
                    if al == "config.json" or al.endswith(".xmsbt"):
                        try:
                            with open(os.path.join(raiz, a), "r", encoding="utf-8-sig") as f:
                                txt = f.read()
                            with abrir_sd(dst) as f:
                                f.write(convertir(txt))
                        except UnicodeDecodeError:
                            shutil.copy2(os.path.join(raiz, a), dst)
                            avisos.add(f"No pude leer {rel} como texto: se copió igual.")
                    else:
                        shutil.copy2(os.path.join(raiz, a), dst)
                    if al.endswith(".prcxml"):
                        avisos.add("Trae ui_chara_db.prcxml (nombre en pantalla): puede que el nombre personalizado siga en el slot viejo.")
                    if al.endswith(".eff") and not re.search(r'_c\d{2,3}\.eff$', al):
                        avisos.add(f"{rel} son efectos de TODOS los slots del personaje (no se pueden mover de slot).")
                    if al.endswith(".nro"):
                        avisos.add("Este mod trae plugin propio: puede que el plugin siga apuntando al slot viejo.")
                    n += 1
        finally:
            self.config(cursor="")
        self.mods = sorted(self.mods + [nombre], key=str.lower)
        self.info[nombre] = analizar_mod(destino)
        if activar:
            self.marcados.discard(mod)
            self.marcados.add(nombre)
            self.cambios = True
        self.refrescar_lista()
        txt = (f"Listo: creé '{nombre}' ({n} archivos) con: " +
               ", ".join(f"C{fmt_slot(s_)} → C{fmt_slot(d_)}" for s_, d_ in sorted(cambios.items())) +
               "\nEl mod original quedó intacto.")
        if activar:
            txt += "\n\nAprieta 'Guardar cambios' para dejarlo activo en el perfil."
        if avisos:
            txt += "\n\nOjo:\n- " + "\n- ".join(sorted(avisos))
        messagebox.showinfo("Cambio de slot", txt)

    def dialogo_slot_unico(self):
        """Para un mod con varios slots (C00-C07): elegir UN solo slot para dejar activo,
        pudiendo además cambiarlo de destino. Se crea una copia solo con ese slot."""
        m = self._mod_sel()
        if not m:
            messagebox.showinfo("Dejar 1 solo slot", "Selecciona un solo mod de la lista (un clic) y vuelve a apretar el botón.")
            return
        inf = self.info.get(m) or analizar_mod(os.path.join(self.sd, "ultimate", "mods", m))
        slots = sorted(inf["slots"])
        if not slots:
            messagebox.showinfo("Dejar 1 solo slot", "No encontré slots (cXX) en este mod. Puede ser un escenario, UI o efecto global.")
            return
        if len(slots) == 1:
            messagebox.showinfo("Dejar 1 solo slot", f"Este mod ya trae un solo slot (C{fmt_slot(slots[0])}). Si quieres cambiarlo de lugar, usa 'Cambiar slot...'.")
            return
        win = tk.Toplevel(self)
        win.configure(bg=C_FONDO)
        win.after(10, lambda: barra_oscura(win))
        win.title("Dejar 1 solo slot")
        win.transient(self)
        win.grab_set()
        ttk.Label(win, padding=8, justify="left",
                  text=f"Mod: {m}\nEste mod trae {len(slots)} slots. Elige UNO para dejarlo activo.\n"
                       "Se crea una COPIA solo con ese slot (el original no se toca).").pack(anchor="w")
        marco = ttk.Frame(win, padding=8)
        marco.pack(fill="x")
        var_src = tk.IntVar(value=slots[0])
        ttk.Label(marco, text="Slot que quiero dejar:").grid(row=0, column=0, sticky="w", pady=(0, 4))
        cont = ttk.Frame(marco)
        cont.grid(row=1, column=0, columnspan=3, sticky="w")
        for i, sl in enumerate(slots):
            ttk.Radiobutton(cont, text=f"C{fmt_slot(sl)}", value=sl, variable=var_src).grid(row=0, column=i, padx=4)
        ttk.Label(marco, text="Ponerlo en el slot:").grid(row=2, column=0, sticky="w", pady=(10, 2))
        cb_dst = ttk.Combobox(marco, values=[f"C{fmt_slot(i)}" for i in range(8)], width=6, state="readonly")
        cb_dst.set(f"C{fmt_slot(slots[0])}")
        cb_dst.grid(row=2, column=1, sticky="w", pady=(10, 2))
        ttk.Label(marco, text="(déjalo igual si no quieres moverlo)", foreground=C_SUAVE).grid(row=2, column=2, sticky="w", padx=6)
        ttk.Label(marco, text="Nombre de la copia:").grid(row=3, column=0, sticky="w", pady=(10, 2))
        var_nombre = tk.StringVar(value=f"{m} (solo C{fmt_slot(slots[0])})")
        ttk.Entry(marco, textvariable=var_nombre, width=46).grid(row=3, column=1, columnspan=2, sticky="w", pady=(10, 2))

        def on_src(*a):
            cb_dst.set(f"C{fmt_slot(var_src.get())}")
            var_nombre.set(f"{m} (solo C{fmt_slot(var_src.get())})")
        var_src.trace_add("write", on_src)

        var_act = tk.BooleanVar(value=True)
        ttk.Checkbutton(win, padding=(8, 0), variable=var_act,
                        text="En el perfil que estoy editando: activar la copia y apagar el original").pack(anchor="w")

        def ok():
            src = var_src.get()
            mm = re.fullmatch(r'[cC]?\s*(\d{1,3})', cb_dst.get().strip())
            if not mm:
                messagebox.showerror("Slot inválido", "Elige el slot destino (C00 ... C07).", parent=win)
                return
            dst = int(mm.group(1))
            nombre = var_nombre.get().strip()
            if not nombre or nombre == m or os.path.exists(os.path.join(self.sd, "ultimate", "mods", nombre)):
                messagebox.showerror("Nombre", "Elige un nombre nuevo que no exista en la carpeta de mods.", parent=win)
                return
            win.destroy()
            self.crear_slot_unico(m, nombre, src, dst, var_act.get())

        b = ttk.Frame(win, padding=8)
        b.pack(fill="x")
        ttk.Button(b, text="Crear copia", command=ok, style="Oro.TButton").pack(side="right", padx=4)
        ttk.Button(b, text="Cancelar", command=win.destroy).pack(side="right")

    def crear_slot_unico(self, mod, nombre, src, dst, activar):
        origen = os.path.join(self.sd, "ultimate", "mods", mod)
        destino = os.path.join(self.sd, "ultimate", "mods", nombre)
        tok = re.compile(r'(?i)(?<![0-9])c(\d{2,3})(?![0-9])')

        def slots_en(path):
            return set(int(x) for x in tok.findall(path))

        def remap(t):
            if src == dst:
                return t
            return cambiar_slot_texto(cambiar_slot_texto(t, src, 900 + dst), 900 + dst, dst)

        avisos = set()
        self.config(cursor="watch")
        self.update()
        n = 0
        try:
            for raiz, dirs, archivos in os.walk(origen):
                rel_dir = os.path.relpath(raiz, origen)
                for a in archivos:
                    rel = (a if rel_dir == "." else os.path.join(rel_dir, a)).replace("\\", "/")
                    sset = slots_en(rel)
                    if sset and src not in sset:
                        continue
                    nuevo = remap(rel) if src in sset else rel
                    dst_f = os.path.join(destino, *nuevo.split("/"))
                    os.makedirs(os.path.dirname(dst_f), exist_ok=True)
                    al = a.lower()
                    if al == "config.json" or al.endswith(".xmsbt"):
                        try:
                            with open(os.path.join(raiz, a), "r", encoding="utf-8-sig") as f:
                                txt = f.read()
                            with abrir_sd(dst_f) as f:
                                f.write(remap(txt))
                        except UnicodeDecodeError:
                            shutil.copy2(os.path.join(raiz, a), dst_f)
                        if al == "config.json":
                            avisos.add("Trae config.json: revisa que no queden referencias a los otros slots.")
                    else:
                        shutil.copy2(os.path.join(raiz, a), dst_f)
                    if al.endswith(".eff") and not re.search(r'_c\d{2,3}\.eff$', al):
                        avisos.add("Tiene efectos GLOBALES (de todos los slots): esos no se separan por slot.")
                    if al.endswith(".nro"):
                        avisos.add("Trae plugin propio (.nro): puede seguir apuntando a varios slots.")
                    n += 1
        finally:
            self.config(cursor="")
        if n == 0:
            messagebox.showerror("Dejar 1 solo slot", f"No encontré archivos del slot C{fmt_slot(src)} en este mod.")
            return
        self.mods = sorted(self.mods + [nombre], key=str.lower)
        self.info[nombre] = analizar_mod(destino)
        if activar:
            self.marcados.discard(mod)
            self.marcados.add(nombre)
            self.cambios = True
        self.refrescar_lista()
        txt = (f"Listo: creé '{nombre}' ({n} archivos) solo con C{fmt_slot(src)}"
               + (f" puesto en C{fmt_slot(dst)}" if src != dst else "") + ".\nEl mod original quedó intacto.")
        if activar:
            txt += "\n\nAprieta 'Guardar cambios' para dejarlo activo en el perfil."
        if avisos:
            txt += "\n\nOjo:\n- " + "\n- ".join(sorted(avisos))
        messagebox.showinfo("Dejar 1 solo slot", txt)

    # ============================================================ personajes
    def _ocupacion(self, conjunto):
        occ = {}
        for m in conjunto:
            inf = self.info.get(m)
            if not inf:
                continue
            for pj, s in inf["slot_fighter"]:
                occ.setdefault((pj, s), set()).add(m)
        return occ

    def refrescar_personajes(self):
        if not hasattr(self, "tree_pj"):
            return
        self.tree_pj.delete(*self.tree_pj.get_children())
        conjunto = self.marcados if self.var_pj_modo.get() == "activos" else set(self.mods)
        occ = self._ocupacion(conjunto)
        pjs = sorted({pj for pj, _ in occ}, key=lambda x: nombre_pj(x).lower())
        for pj in pjs:
            fila = [nombre_pj(pj)]
            ing = NOMBRES_PJ.get(pj, pj)
            choque = False
            for i in range(8):
                ms = sorted(occ.get((pj, i), set()), key=str.lower)
                if len(ms) > 1:
                    choque = True
                cortos = [re.sub(r'(?i)\s*[-~]\s*(' + re.escape(pj) + '|' + re.escape(ing) + r')$', '', x) for x in ms]
                fila.append(("⚠ " if len(ms) > 1 else "") + " | ".join(cortos) if ms else "")
            extra = sorted(s for (p_, s) in occ if p_ == pj and s > 7)
            fila.append(" ".join("C" + fmt_slot(s) for s in extra))
            self.tree_pj.insert("", "end", iid=pj, values=fila, tags=("choque",) if choque else ())
        self._rayar(self.tree_pj)

    def detalle_personaje(self, event):
        fila = self.tree_pj.identify_row(event.y)
        if not fila:
            return
        pj = fila
        conjunto = self.marcados if self.var_pj_modo.get() == "activos" else set(self.mods)
        occ = self._ocupacion(conjunto)
        slots = sorted(s for (p_, s) in occ if p_ == pj)
        lineas = []
        for sl in range(max([7] + slots) + 1):
            ms = sorted(occ.get((pj, sl), set()), key=str.lower)
            lineas.append(f"C{fmt_slot(sl)}: " + ((" ⚠ " if len(ms) > 1 else "") + " | ".join(ms) if ms else "(libre)"))
        messagebox.showinfo(f"Slots de {nombre_pj(pj)}", "\n".join(lineas))


    # ============================================================ pestaña Diagnóstico
    def _tab_diagnostico(self):
        tab = ttk.Frame(self.nb, padding=(self.px(12), self.px(10)))
        self.nb.add(tab, text="Diagnóstico")
        # --- plugins
        f1 = ttk.LabelFrame(tab, text=" Plugins de Smash (skyline/plugins) ", padding=self.px(8))
        f1.pack(fill="x")
        top = ttk.Frame(f1)
        top.pack(fill="x")
        ttk.Button(top, text="🧹 Revisar plugins", command=self.revisar_plugins_ui).pack(side="left", padx=self.px(4))
        ttk.Button(top, text="Sacar los marcados de plugins", command=self.sacar_plugins).pack(side="left", padx=self.px(4))
        self.lbl_plug = ttk.Label(top, text="", foreground=C_SUAVE)
        self.lbl_plug.pack(side="left", padx=self.px(10))
        self.tree_plug = ttk.Treeview(f1, columns=("archivo", "motivo"), show="headings", height=2, selectmode="extended")
        self.tree_plug.heading("archivo", text="Archivo", anchor="w")
        self.tree_plug.heading("motivo", text="Problema", anchor="w")
        self.tree_plug.column("archivo", width=330)
        self.tree_plug.column("motivo", width=620)
        self.tree_plug.tag_configure("par", background=C_FILA_PAR)
        self.tree_plug.tag_configure("hover", background=C_HOVER)
        self._suavizar_tree(self.tree_plug)
        self.tree_plug.pack(fill="x", pady=(self.px(6), 0))
        ttk.Label(f1, foreground=C_SUAVE, text="Nada se borra: lo que saques queda en la SD en ultimate/_REVISAR_Y_BORRAR/plugins sacados "
                                              "(ahí Smash no lo carga).").pack(fill="x")
        # --- crashes
        f2 = ttk.LabelFrame(tab, text=" Crashes de Smash (atmosphere/crash_reports) ", padding=self.px(8))
        f2.pack(fill="both", expand=True, pady=(self.px(10), 0))
        top2 = ttk.Frame(f2)
        top2.pack(fill="x")
        ttk.Button(top2, text="🔎 Leer crashes", command=self.leer_crashes_ui).pack(side="left", padx=self.px(4))
        ttk.Button(top2, text="Ver captura", command=self.ver_captura_crash).pack(side="left", padx=self.px(4))
        ttk.Button(top2, text="Apagar el mod culpable", command=self.apagar_culpable).pack(side="left", padx=self.px(4))
        cuerpo = ttk.Frame(f2)
        cuerpo.pack(fill="both", expand=True, pady=(self.px(6), 0))
        izq = ttk.Frame(cuerpo)
        izq.pack(side="left", fill="both", expand=True)
        self.tree_crash = ttk.Treeview(izq, columns=("fecha", "causa"), show="headings", height=8, selectmode="browse")
        self.tree_crash.heading("fecha", text="Cuándo", anchor="w")
        self.tree_crash.heading("causa", text="Causa probable", anchor="w")
        self.tree_crash.column("fecha", width=150, stretch=False)
        self.tree_crash.column("causa", width=360)
        self.tree_crash.tag_configure("par", background=C_FILA_PAR)
        self.tree_crash.tag_configure("hover", background=C_HOVER)
        self._suavizar_tree(self.tree_crash)
        sb = ttk.Scrollbar(izq, orient="vertical", command=self.tree_crash.yview)
        self.tree_crash.configure(yscrollcommand=sb.set)
        self.tree_crash.pack(side="left", fill="both", expand=True)
        sb.pack(side="left", fill="y")
        self.tree_crash.bind("<<TreeviewSelect>>", lambda e: self._detalle_crash())
        self.txt_crash = tk.Text(cuerpo, width=60, wrap="word", bg=C_PANEL,
                                 fg="#e8e8ee", relief="flat", font=("Segoe UI", TAM), padx=10, pady=8)
        self.txt_crash.pack(side="left", fill="both", expand=True, padx=(self.px(10), 0))
        self.crashes = []

    def revisar_plugins_ui(self, avisar=False):
        if not self.sd or not hasattr(self, "tree_plug"):
            return []
        probs = revisar_plugins(self.sd)
        self.tree_plug.delete(*self.tree_plug.get_children())
        for f, motivo in probs:
            self.tree_plug.insert("", "end", iid=f, values=(f, motivo))
        self._rayar(self.tree_plug)
        if probs:
            self.lbl_plug.config(text=f"⚠ {len(probs)} problema(s): selecciónalos y aprieta 'Sacar los marcados'",
                                 foreground="#ff6b63")
            for f, _ in probs:
                self.tree_plug.selection_add(f)
            if avisar:
                messagebox.showwarning("Plugins: ojo", "Encontré archivos en skyline/plugins que pueden botar el juego:\n\n" +
                                       "\n".join(f"• {f}: {m}" for f, m in probs) +
                                       "\n\nVe a la pestaña 'Diagnóstico' para sacarlos con un clic.")
        else:
            self.lbl_plug.config(text="✔ Carpeta de plugins limpia", foreground="#5fd38d")
        return probs

    def sacar_plugins(self):
        sel = list(self.tree_plug.selection())
        if not sel:
            messagebox.showinfo("Selecciona", "Primero aprieta 'Revisar plugins' y selecciona lo que quieres sacar.")
            return
        if not messagebox.askyesno("Sacar de plugins", "Voy a mover estos archivos fuera de skyline/plugins "
                                   "(a ultimate/_REVISAR_Y_BORRAR/plugins sacados en la SD):\n\n" + "\n".join(sel) + "\n\n¿Sigo?"):
            return
        d = os.path.join(self.sd, RUTA_SKYLINE, "plugins")
        destino = os.path.join(self.sd, "ultimate", "_REVISAR_Y_BORRAR")
        hechos = []
        for f in sel:
            try:
                mover_a_revisar(destino, os.path.join(d, f), os.path.join("plugins sacados", time.strftime("%Y-%m-%d")))
                hechos.append(f)
            except OSError as e:
                messagebox.showerror("Error", f"No pude mover {f}:\n{e}")
        self.revisar_plugins_ui()
        if hechos:
            messagebox.showinfo("Listo", "Saqué de plugins:\n" + "\n".join(hechos) +
                                "\n\nExpulsa la SD con ⏏ y reinicia la consola completa.")

    def _mods_con_plugin(self):
        if not self.sd:
            return []
        base = os.path.join(self.sd, "ultimate", "mods")
        return [m for m in self.mods if os.path.isfile(os.path.join(base, m, "plugin.nro"))]

    def leer_crashes_ui(self):
        if not self.sd:
            return
        d = os.path.join(self.sd, "atmosphere", "crash_reports")
        if not os.path.isdir(d):
            messagebox.showinfo("Crashes", "No hay carpeta de reportes de crash en esta SD.")
            return
        logs = sorted((f for f in os.listdir(d) if f.lower().endswith(".log") and "01006a800016e000" in f.lower()),
                      reverse=True)[:15]
        con_plugin = self._mods_con_plugin()
        self.crashes = []
        self.tree_crash.delete(*self.tree_crash.get_children())
        for i, f in enumerate(logs):
            r = leer_crash(os.path.join(d, f))
            if not r:
                continue
            causa, expl, culpable = diagnosticar_crash(r, con_plugin)
            r.update(causa=causa, expl=expl, culpable=culpable)
            self.crashes.append(r)
            cuando = time.strftime("%d-%m-%Y %H:%M", time.localtime(r["fecha"]))
            self.tree_crash.insert("", "end", iid=str(i), values=(cuando, ("📷 " if r["captura"] else "") + causa))
        self._rayar(self.tree_crash)
        if self.crashes:
            self.tree_crash.selection_set("0")
        else:
            self._texto_crash("No hay crashes de Smash en la SD. ")

    def _texto_crash(self, t):
        self.txt_crash.config(state="normal")
        self.txt_crash.delete("1.0", "end")
        self.txt_crash.insert("1.0", t)
        self.txt_crash.config(state="disabled")

    def _crash_sel(self):
        sel = self.tree_crash.selection()
        if not sel:
            return None
        i = int(sel[0])
        return self.crashes[i] if i < len(self.crashes) else None

    def _detalle_crash(self):
        r = self._crash_sel()
        if not r:
            return
        mods = [m for m in r["modulos"] if m not in NUCLEO_SWITCH]
        t = (f"{r['causa']}\n\n{r['expl']}\n\n"
             f"Plugins cargados en ese momento: {', '.join(mods) or '-'}\n"
             f"Código: {r['resultado']}   ·   Archivo: {os.path.basename(r['ruta'])}")
        if r.get("culpable"):
            t += f"\n\nMod sospechoso: {r['culpable']}  → botón 'Apagar el mod culpable'"
        self._texto_crash(t)

    def ver_captura_crash(self):
        r = self._crash_sel()
        if not r or not r.get("captura"):
            messagebox.showinfo("Captura", "Ese crash no tiene captura de pantalla.")
            return
        try:
            os.startfile(r["captura"])
        except Exception as e:
            messagebox.showerror("Error", f"No pude abrir la imagen:\n{e}")

    def apagar_culpable(self):
        r = self._crash_sel()
        if not r or not r.get("culpable"):
            messagebox.showinfo("Culpable", "En ese crash no identifiqué un mod específico.")
            return
        m = r["culpable"]
        if m not in self.marcados:
            messagebox.showinfo("Culpable", f"'{m}' ya está apagado en el perfil que estás editando.")
            return
        if messagebox.askyesno("Apagar mod", f"¿Apago '{m}' en el perfil '{self.ws_actual}'?\n"
                                             "Después aprieta 'Guardar cambios'."):
            self.marcados.discard(m)
            self.cambios = True
            self._post_cambio()
            self.refrescar_personajes()

    # ============================================================ elegir slots por personaje
    def elegir_slots(self, pj=None):
        if pj is None:
            sel = self.tree_pj.selection()
            if not sel:
                messagebox.showinfo("Elige un personaje", "Selecciona un personaje en la lista y vuelve a apretar el botón.")
                return
            pj = sel[0]
        cubre = {}
        for m in self.mods:
            inf = self.info.get(m)
            if not inf:
                continue
            ss = sorted(s for p_, s in inf["slot_fighter"] if p_ == pj and 0 <= s <= 7)
            if ss:
                cubre[m] = ss
        if not cubre:
            messagebox.showinfo("Sin mods", f"No hay mods con slots para {nombre_pj(pj)} en la SD.")
            return
        ORIG = "(original del juego)"
        asign = {}
        for s in range(8):
            act = sorted((m for m, ss in cubre.items() if s in ss and m in self.marcados), key=str.lower)
            asign[s] = act[0] if act else ORIG

        win = tk.Toplevel(self)
        win.title(f"Slots de {nombre_pj(pj)}")
        win.configure(bg=C_FONDO)
        win.transient(self)
        try:
            barra_oscura(win)
        except Exception:
            pass
        ttk.Label(win, text=f"Elige un mod por slot para {nombre_pj(pj)}", font=("Segoe UI", TAM + 2, "bold"),
                  foreground=C_ORO).grid(row=0, column=0, columnspan=3, sticky="w", padx=12, pady=(12, 2))
        ttk.Label(win, foreground=C_SUAVE, text="Si un mod ocupa varios slots (ej. C01-C04) se asigna en todos de una vez.").grid(
            row=1, column=0, columnspan=3, sticky="w", padx=12, pady=(0, 8))
        combos, notas = {}, {}

        def etiqueta(m):
            if m == ORIG:
                return ORIG
            ss = cubre[m]
            rango = f"C{ss[0]:02d}" if len(ss) == 1 else ",".join(f"C{x:02d}" for x in ss)
            return f"{m}   [{rango}]"

        por_etq = {}

        def refrescar():
            for s in range(8):
                combos[s].set(etiqueta(asign[s]))
                m = asign[s]
                otros = [x for x, ss in cubre.items() if s in ss and x != m and x in self.marcados]
                notas[s].config(text=("también activo: " + ", ".join(otros) + " (se apagará)") if otros and m != ORIG else "")

        def al_elegir(s):
            m = por_etq.get(combos[s].get(), ORIG)
            if m == ORIG:
                viejo = asign[s]
                if viejo != ORIG:
                    for t in cubre[viejo]:
                        if asign[t] == viejo:
                            asign[t] = ORIG
                asign[s] = ORIG
            else:
                for t in cubre[m]:
                    viejo = asign[t]
                    if viejo not in (ORIG, m):
                        for u in cubre[viejo]:
                            if asign[u] == viejo:
                                asign[u] = ORIG
                    asign[t] = m
            refrescar()

        for s in range(8):
            ttk.Label(win, text=f"C{s:02d}", font=("Segoe UI", TAM, "bold")).grid(row=2 + s, column=0, sticky="w", padx=(12, 6), pady=3)
            opciones = [ORIG] + sorted((m for m, ss in cubre.items() if s in ss), key=str.lower)
            vals = [etiqueta(m) for m in opciones]
            for m in opciones:
                por_etq[etiqueta(m)] = m
            cb = ttk.Combobox(win, values=vals, state="readonly", width=58)
            cb.grid(row=2 + s, column=1, sticky="we", pady=3)
            cb.bind("<<ComboboxSelected>>", lambda e, s=s: al_elegir(s))
            combos[s] = cb
            n = ttk.Label(win, text="", foreground=C_SUAVE)
            n.grid(row=2 + s, column=2, sticky="w", padx=8)
            notas[s] = n
        refrescar()

        def aplicar():
            elegidos = {m for m in asign.values() if m != ORIG}
            otros_pj = sorted(m for m in cubre if m in self.marcados and m not in elegidos
                              and any(p_ != pj for p_, _ in self.info[m]["slot_fighter"]))
            for m in cubre:
                self.marcados.discard(m)
            self.marcados |= elegidos
            self.cambios = True
            self._post_cambio()
            self.refrescar_personajes()
            win.destroy()
            txt = (f"Listo: {nombre_pj(pj)} queda con {len(elegidos)} mod(s) activos, uno por slot.\n"
                   "Aprieta 'Guardar cambios' para dejarlo en el perfil.")
            if otros_pj:
                txt += "\n\nOjo: apagué mods que también cambian a otros personajes:\n- " + "\n- ".join(otros_pj)
            messagebox.showinfo("Slots", txt)

        bot = ttk.Frame(win)
        bot.grid(row=10, column=0, columnspan=3, sticky="e", padx=12, pady=12)
        ttk.Button(bot, text="Cancelar", command=win.destroy).pack(side="right", padx=4)
        ttk.Button(bot, text="✔ Aplicar al perfil", style="Oro.TButton", command=aplicar).pack(side="right", padx=4)
        win.columnconfigure(1, weight=1)
        win.grab_set()

    # ============================================================ copiar del PC
    def elegir_carpeta_pc(self):
        d = filedialog.askdirectory(initialdir=self.var_pc.get() if os.path.isdir(self.var_pc.get()) else None)
        if d:
            self.var_pc.set(d)
            self.cfg["pc_mods"] = d
            guardar_config(self.cfg)
            self.cargar_pc()

    def carp(self, clave):
        """Ruta completa de una subcarpeta de la base del PC, segun la configuracion."""
        return os.path.join(self.var_pc.get(), self.cfg["carpetas"].get(clave, CARPETAS_DEFECTO[clave]))

    def cargar_pc(self):
        raiz = self.var_pc.get()
        self.pc_lista = []
        if not os.path.isdir(raiz):
            self.refrescar_pc()
            return
        self.config(cursor="watch")
        self.update()
        try:
            for dirpath, dirs, files in os.walk(raiz):
                partes = os.path.relpath(dirpath, raiz).split(os.sep)
                bajo = partes[0].lower() if partes[0] != "." else ""
                if bajo.startswith(("_revisar", "arcexplorer", "__pycache__", "gestor de mods", "nextendo vs",
                                    "hosts bloqueo", "extras", "ultimate s")):
                    dirs[:] = []
                    continue
                if dirpath != raiz and es_mod(dirpath):
                    self.pc_lista.append((os.path.basename(dirpath), os.path.relpath(os.path.dirname(dirpath), raiz), dirpath))
                    dirs[:] = []
                    continue
                if len(partes) > 4:
                    dirs[:] = []
        finally:
            self.config(cursor="")
        self.pc_lista.sort(key=lambda x: (x[1].lower(), x[0].lower()))
        self.refrescar_pc()

    def refrescar_pc(self):
        self.tree_pc.delete(*self.tree_pc.get_children())
        self.pc_items = {}
        f = self.var_filtro_pc.get().lower().strip()
        en_sd = set(self.mods)
        for i, (nombre, grupo, ruta) in enumerate(self.pc_lista):
            if f and f not in nombre.lower() and f not in grupo.lower():
                continue
            iid = f"pc{i}"
            est = getattr(self, "pc_en_sd", {}).get(ruta)
            esta = est == "ya está" or (est is None and nombre in en_sd)
            if self.var_faltan.get() and (esta or est):
                continue
            self.pc_items[iid] = (nombre, ruta)
            self.tree_pc.insert("", "end", iid=iid, values=(nombre, grupo, est or ("ya está" if esta else "")),
                                tags=("ensd",) if esta else ())
        self._rayar(self.tree_pc)

    # ---------------- Instalar un mod desde un .zip/.rar/.7z (botón o arrastrar)
    def instalar_desde_zip(self, archivos=None):
        raiz_pc = self.var_pc.get()
        if not os.path.isdir(raiz_pc):
            messagebox.showwarning("Ojo", "No encuentro la carpeta de mods del PC.")
            return
        if not archivos:
            archivos = filedialog.askopenfilenames(
                title=L("Elige uno o más mods (.zip/.rar/.7z)"),
                filetypes=[(L("Comprimidos"), "*.zip *.rar *.7z"), (L("Todos"), "*.*")])
        archivos = [a for a in (archivos or []) if str(a).lower().endswith(EXT_COMPRIMIDOS)]
        if not archivos:
            return

        def tarea():
            tmp_base = os.path.join(raiz_pc, "_REVISAR_Y_BORRAR", "_tmp_install")
            instalados, saltados, errores = [], [], []
            for arch in archivos:
                try:
                    tmp = os.path.join(tmp_base, nombre_limpio(os.path.basename(arch)) + "_" + str(int(time.time() * 1000) % 100000))
                    shutil.rmtree(tmp, ignore_errors=True)
                    descomprimir(arch, tmp)
                    carpetas = mods_dentro(tmp)
                    if not carpetas:
                        errores.append(os.path.basename(arch) + " (no encontré una carpeta de mod adentro)")
                        continue
                    for cm in carpetas:
                        # clasificar el mod y mandarlo a la subcarpeta correcta de la base
                        # (skins por personaje, effects, stages, hud/varios o movesets), igual que Organizar Descargas
                        inf = analizar_mod(cm)
                        if inf.get("vacio"):
                            saltados.append(os.path.basename(cm) + " (vacío)")
                            continue
                        base_nom = os.path.basename(cm) if len(carpetas) > 1 else os.path.basename(arch)
                        nuevo = nombre_ordenado(base_nom, inf)
                        toca_pj = any(f.startswith("fighter/") for f in inf["files"])
                        moveset = toca_pj and (bool(inf["auto"][0]) or any(f.endswith((".nro", "motion_list.bin")) for f in inf["files"]))
                        dest_dir = (os.path.join(self.carp("pendientes"), "Movesets (desde Descargas)") if moveset
                                    else self._destino_pc(raiz_pc, inf))
                        os.makedirs(dest_dir, exist_ok=True)
                        dst = os.path.join(dest_dir, nuevo)
                        if os.path.isdir(dst):
                            if parecido(cm, dst) >= 0.98:
                                saltados.append(nuevo + " (ya estaba)")
                                continue
                            k = 2
                            while os.path.isdir(os.path.join(dest_dir, f"{nuevo} ({k})")):
                                k += 1
                            dst = os.path.join(dest_dir, f"{nuevo} ({k})")
                        shutil.copytree(cm, dst)
                        instalados.append(os.path.relpath(dst, raiz_pc))
                except Exception as e:
                    errores.append(os.path.basename(arch) + " (" + str(e)[:80] + ")")
            shutil.rmtree(tmp_base, ignore_errors=True)
            self.after(0, lambda: self._fin_instalar_zip(instalados, saltados, errores))

        threading.Thread(target=tarea, daemon=True).start()

    def _fin_instalar_zip(self, instalados, saltados, errores):
        try:
            self.refrescar_pc()
        except Exception:
            pass
        partes = []
        if instalados:
            partes.append(L("Instalados") + f" ({len(instalados)}):\n  • " + "\n  • ".join(instalados))
        if saltados:
            partes.append(L("Ya estaban") + ":\n  • " + "\n  • ".join(saltados))
        if errores:
            partes.append(L("No pude") + ":\n  • " + "\n  • ".join(errores))
        if not partes:
            partes = [L("No hice nada.")]
        messagebox.showinfo(L("Instalar mod"), "\n\n".join(partes) + "\n\n" +
                            L("Quedaron en tu base del PC. Usa 'Copiar del PC' para pasarlos a la SD."))

    # ---------------- Bajar un mod directo de GameBanana (link o ID) y ordenarlo en la base
    def descargar_gamebanana(self):
        raiz_pc = self.var_pc.get()
        if not os.path.isdir(raiz_pc):
            messagebox.showwarning("Ojo", "No encuentro la carpeta de mods del PC.")
            return
        texto = simpledialog.askstring("Bajar de GameBanana",
            "Pega el link del mod (o su ID o un nombre para buscar):\n"
            "ej: https://gamebanana.com/mods/123456", parent=self)
        if not texto:
            return
        mid = gb_id_de(texto)
        if not mid:
            try:
                res = gb_buscar(texto)
            except Exception as e:
                messagebox.showerror("GameBanana", "No pude conectar: %s" % e)
                return
            if not res:
                messagebox.showinfo("GameBanana", "No encontré nada con ese texto.")
                return
            mid = self._elegir_gb(res)
            if not mid:
                return

        def tarea():
            tmp = os.path.join(raiz_pc, "_REVISAR_Y_BORRAR", "_tmp_gb")
            shutil.rmtree(tmp, ignore_errors=True)
            os.makedirs(tmp, exist_ok=True)
            try:
                archs = gb_archivos(mid)
            except Exception as e:
                self.after(0, lambda: messagebox.showerror("GameBanana", "No pude leer los archivos: %s" % e))
                return
            comprimidos = [a for a in archs if a["nombre"].lower().endswith(EXT_COMPRIMIDOS)]
            if not comprimidos:
                self.after(0, lambda: messagebox.showinfo("GameBanana",
                    "Ese mod no tiene archivos .zip/.rar/.7z (quizá es un paquete especial)."))
                return
            bajados = []
            for a in comprimidos:
                dest = os.path.join(tmp, nombre_limpio(a["nombre"]))
                try:
                    data = gb_http(a["url"], timeout=120)
                    with open(dest, "wb") as f:
                        f.write(data)
                    bajados.append(dest)
                except Exception:
                    pass
            if not bajados:
                self.after(0, lambda: messagebox.showerror("GameBanana", "No pude descargar los archivos."))
                return
            self.after(0, lambda: self.instalar_desde_zip(bajados))

        threading.Thread(target=tarea, daemon=True).start()
        messagebox.showinfo("GameBanana", "Descargando y ordenando en tu base...\nTe aviso cuando termine.")

    def _elegir_gb(self, res):
        """Dialogo modal para elegir un resultado de GameBanana. Devuelve id o None."""
        win = tk.Toplevel(self)
        win.title("Elige el mod")
        win.transient(self)
        win.grab_set()
        tk.Label(win, text="Resultados de GameBanana:").pack(anchor="w", padx=8, pady=(8, 2))
        lb = tk.Listbox(win, width=70, height=12)
        for r in res:
            lb.insert("end", "%s   [%s]" % (r["n"], r.get("c", "")))
        lb.pack(padx=8, pady=4)
        lb.selection_set(0)
        elegido = {"id": None}
        def ok():
            s = lb.curselection()
            if s:
                elegido["id"] = res[s[0]]["id"]
            win.destroy()
        ttk.Button(win, text="Elegir", command=ok).pack(pady=6)
        lb.bind("<Double-Button-1>", lambda e: ok())
        win.wait_window()
        return elegido["id"]

    # ---------------- Buscar mods duplicados en toda la base del PC (no borra: mueve a _REVISAR_Y_BORRAR)
    def dedupe_base_pc(self):
        raiz_pc = self.var_pc.get()
        if not os.path.isdir(raiz_pc):
            messagebox.showwarning("Ojo", "No encuentro la carpeta de mods del PC.")
            return
        if not messagebox.askyesno("Buscar duplicados",
            "Voy a revisar TODA tu base buscando mods repetidos (por contenido).\n"
            "Los duplicados NO se borran: se mueven a _REVISAR_Y_BORRAR para que tú decidas.\n\n¿Sigo?"):
            return
        mods = []
        for sub in os.listdir(raiz_pc):
            p = os.path.join(raiz_pc, sub)
            if not os.path.isdir(p) or sub.startswith("_") or sub in ("ArcExplorer", "Gestor de mods", "__pycache__"):
                continue
            for root, dirs, files in os.walk(p):
                if "config.json" in files or any(d in ("fighter", "ui", "effect", "stage", "sound", "camera") for d in dirs):
                    mods.append(root)
                    dirs[:] = []
        import hashlib as _h
        def firma(d):
            fl = []
            for r, _, fs in os.walk(d):
                for f in fs:
                    fp = os.path.join(r, f)
                    try:
                        fl.append((os.path.relpath(fp, d).replace("\\", "/").lower(), os.path.getsize(fp)))
                    except OSError:
                        pass
            h = _h.md5()
            for rel, sz in sorted(fl):
                h.update(("%s|%d\n" % (rel, sz)).encode("utf-8", "replace"))
            return h.hexdigest()
        grupos = {}
        for d in mods:
            try:
                grupos.setdefault(firma(d), []).append(d)
            except Exception:
                pass
        dups = {k: v for k, v in grupos.items() if len(v) > 1}
        if not dups:
            messagebox.showinfo("Duplicados", "No encontré mods repetidos en tu base. 👌")
            return
        total = sum(len(v) - 1 for v in dups.values())
        if not messagebox.askyesno("Duplicados",
            "Encontré %d grupo(s) de duplicados (%d carpetas sobrantes).\n"
            "Dejo la primera de cada grupo y muevo las demás a _REVISAR_Y_BORRAR. ¿Sigo?" % (len(dups), total)):
            return
        revis = os.path.join(raiz_pc, "_REVISAR_Y_BORRAR")
        movidos = 0
        for v in dups.values():
            v.sort(key=lambda d: (len(d), d))
            for extra in v[1:]:
                try:
                    mover_a_revisar(revis, extra, os.path.join("duplicados base", os.path.basename(os.path.dirname(extra))))
                    movidos += 1
                except Exception:
                    pass
        messagebox.showinfo("Duplicados", "Moví %d carpeta(s) duplicadas a _REVISAR_Y_BORRAR." % movidos)
        try:
            self.refrescar_pc()
        except Exception:
            pass

    # ---------------- Reporte de skins por personaje
    def reporte_personajes(self):
        raiz_pc = self.var_pc.get()
        if not os.path.isdir(raiz_pc):
            messagebox.showwarning("Ojo", "No encuentro la carpeta de mods del PC.")
            return
        skins = self.carp("skins")
        conteo = {}
        if os.path.isdir(skins):
            for pj in sorted(os.listdir(skins)):
                pp = os.path.join(skins, pj)
                if os.path.isdir(pp):
                    conteo[pj] = sum(1 for x in os.listdir(pp) if os.path.isdir(os.path.join(pp, x)))
        lineas = ["REPORTE DE SKINS POR PERSONAJE", "=" * 34, ""]
        if conteo:
            ancho = max(len(k) for k in conteo)
            for pj in sorted(conteo, key=lambda k: (-conteo[k], k)):
                lineas.append("%-*s  %d" % (ancho, pj, conteo[pj]))
            lineas += ["", "Total personajes con skins: %d" % len(conteo),
                       "Total skins: %d" % sum(conteo.values())]
        else:
            lineas.append("(No encontré la carpeta de skins o está vacía.)")
        texto = "\n".join(lineas)
        win = tk.Toplevel(self)
        win.title("Reporte por personaje")
        win.transient(self)
        t = tk.Text(win, width=50, height=28, wrap="none")
        t.insert("1.0", texto)
        t.config(state="disabled")
        t.pack(fill="both", expand=True, padx=8, pady=8)
        def guardar():
            ruta = os.path.join(raiz_pc, "reporte_por_personaje.txt")
            try:
                with open(ruta, "w", encoding="utf-8") as f:
                    f.write(texto)
                messagebox.showinfo("Reporte", "Guardado en:\n%s" % ruta)
            except Exception as e:
                messagebox.showerror("Reporte", str(e))
        ttk.Button(win, text="Guardar .txt en la base", command=guardar).pack(pady=(0, 8))

    # ---------------- Organizar Descargas: descomprime, nombra y ordena en la base del PC
    def organizar_descargas(self):
        raiz_pc = self.var_pc.get()
        desc = os.path.join(os.path.expanduser("~"), "Downloads")
        if not os.path.isdir(desc) or not os.path.isdir(raiz_pc):
            messagebox.showerror("Descargas", "No encuentro tu carpeta Descargas o la carpeta de mods del PC.")
            return
        hechas = leer_json(RUTA_PROCESADAS, {})
        lista = []
        for f in os.listdir(desc):
            r = os.path.join(desc, f)
            if os.path.isfile(r) and f.lower().endswith(EXT_COMPRIMIDOS):
                st = os.stat(r)
                if f"{f}|{st.st_size}" not in hechas:
                    lista.append((st.st_mtime, f, st.st_size))
        if not lista:
            messagebox.showinfo("Descargas", "No hay comprimidos nuevos en Descargas. 👌")
            return
        lista.sort(reverse=True)
        win = tk.Toplevel(self)
        win.configure(bg=C_FONDO)
        win.title("Organizar Descargas")
        win.geometry(f"{self.px(900)}x{self.px(520)}")
        win.transient(self)
        win.after(10, lambda: barra_oscura(win))
        ttk.Label(win, padding=self.px(10), wraplength=self.px(860), justify="left",
                  text="Comprimidos en Descargas que todavía no ordené. Marqué los de los últimos 3 días; elige cuáles "
                       "descomprimir (Ctrl o Shift para varios). Los archivos originales NO se borran.").pack(fill="x")
        cuerpo = ttk.Frame(win, padding=(self.px(10), 0))
        cuerpo.pack(fill="both", expand=True)
        tree = ttk.Treeview(cuerpo, columns=("arch", "fecha", "mb"), show="headings", selectmode="extended")
        for c, t, w, a in (("arch", "Archivo", 560, "w"), ("fecha", "Descargado", 160, "w"), ("mb", "MB", 80, "e")):
            tree.heading(c, text=t, anchor=a)
            tree.column(c, width=self.px(w), anchor=a, stretch=(c == "arch"))
        tree.tag_configure("hover", background=C_HOVER)
        tree.tag_configure("par", background=C_FILA_PAR)
        self._suavizar_tree(tree)
        sb = ttk.Scrollbar(cuerpo, orient="vertical", command=tree.yview)
        tree.configure(yscrollcommand=sb.set)
        tree.pack(side="left", fill="both", expand=True)
        sb.pack(side="left", fill="y")
        ahora = time.time()
        for i, (mt, f, tam) in enumerate(lista):
            tree.insert("", "end", iid=f"d{i}", values=(f, time.strftime("%d-%m-%Y %H:%M", time.localtime(mt)), f"{tam / 1048576:.1f}"))
        self._rayar(tree)
        tree.selection_set([f"d{i}" for i, (mt, _, _) in enumerate(lista) if ahora - mt < 3 * 86400])
        b = ttk.Frame(win, padding=self.px(10))
        b.pack(fill="x")

        def seguir():
            sel = [lista[int(i[1:])] for i in tree.selection()]
            if not sel:
                return
            win.destroy()
            self._descomprimir_descargas([(os.path.join(desc, f), f, tam) for _, f, tam in sel], raiz_pc)
        ttk.Button(b, text="📦 Descomprimir y ordenar", command=seguir, style="Rojo.TButton").pack(side="right")
        ttk.Button(b, text="Cancelar", command=win.destroy).pack(side="right", padx=self.px(6))

    def _descomprimir_descargas(self, archivos, raiz_pc):
        tmp_base = os.path.join(raiz_pc, "_REVISAR_Y_BORRAR", "_tmp_descargas")
        estado = {"fin": None, "prog": ""}
        IMG = (".png", ".jpg", ".jpeg", ".webp")

        def trabajo():
            props, malos = [], []
            for k, (ruta, nombre, tam) in enumerate(archivos):
                estado["prog"] = f"Descomprimiendo {k + 1}/{len(archivos)}: {nombre}"
                destino = os.path.join(tmp_base, nombre_limpio(nombre) + "_" + time.strftime("%H%M%S"))
                try:
                    descomprimir(ruta, destino)
                except Exception as e:
                    malos.append(f"{nombre}: {e}")
                    continue
                mods = mods_dentro(destino)
                if not mods:
                    malos.append(f"{nombre}: no encontré ningún mod adentro (quedó en _REVISAR_Y_BORRAR)")
                    continue
                # imagen suelta del comprimido (fuera de las carpetas del mod) para usar de vista previa
                sueltas = []
                for dp, ds, fs in os.walk(destino):
                    if any(os.path.commonpath([dp, mm]) == mm for mm in mods):
                        continue
                    sueltas += [os.path.join(dp, x) for x in fs if x.lower().endswith(IMG)]
                img = max(sueltas, key=os.path.getsize) if sueltas else None
                for mm in mods:
                    inf = analizar_mod(mm)
                    if inf["vacio"]:
                        continue
                    base = nombre if len(mods) == 1 else os.path.basename(mm)
                    nuevo = nombre_ordenado(base, inf)
                    toca_pj = any(f.startswith("fighter/") for f in inf["files"])
                    moveset = toca_pj and (bool(inf["auto"][0]) or any(f.endswith((".nro", "motion_list.bin")) for f in inf["files"]))
                    dest = (os.path.join(self.carp("pendientes"), "Movesets (desde Descargas)") if moveset
                            else self._destino_pc(raiz_pc, inf))
                    props.append({"arch": nombre, "clave": f"{nombre}|{tam}", "ruta": mm, "nombre": nuevo, "dest": dest,
                                  "tipo": "Moveset" if moveset else TIPOS[inf["tipo"]], "img": img, "tmp": destino,
                                  "tiene_img": bool(inf["preview"])})
            estado["fin"] = (props, malos)

        def vigilar():
            if estado["fin"] is None:
                self.lbl_escaneo.config(text=estado["prog"])
                self.after(300, vigilar)
                return
            self.lbl_escaneo.config(text="")
            props, malos = estado["fin"]
            if malos:
                messagebox.showwarning("Descargas", "Algunos no se pudieron ordenar:\n\n" + "\n".join(malos[:15]))
            if props:
                self._confirmar_descargas(props, raiz_pc)
        threading.Thread(target=trabajo, daemon=True).start()
        vigilar()

    def _confirmar_descargas(self, props, raiz_pc):
        win = tk.Toplevel(self)
        win.configure(bg=C_FONDO)
        win.title("Así quedarían tus mods nuevos")
        win.geometry(f"{self.px(1100)}x{self.px(520)}")
        win.transient(self)
        win.after(10, lambda: barra_oscura(win))
        ttk.Label(win, padding=self.px(10), wraplength=self.px(1060), justify="left",
                  text="Revisa los nombres (doble clic en una fila para cambiarlo) y aprieta 'Mover a mi base'. "
                       "Los movesets van a 'Mods pendientes a meter' (no toco 'mods moveset'). Lo que sobre del comprimido "
                       "queda en _REVISAR_Y_BORRAR.").pack(fill="x")
        cuerpo = ttk.Frame(win, padding=(self.px(10), 0))
        cuerpo.pack(fill="both", expand=True)
        tree = ttk.Treeview(cuerpo, columns=("nombre", "tipo", "dest", "arch"), show="headings", selectmode="extended")
        for c, t, w in (("nombre", "Nombre en tu base", 330), ("tipo", "Tipo", 90), ("dest", "Va a", 330), ("arch", "Viene de", 260)):
            tree.heading(c, text=t, anchor="w")
            tree.column(c, width=self.px(w), anchor="w", stretch=(c == "dest"))
        tree.tag_configure("hover", background=C_HOVER)
        tree.tag_configure("par", background=C_FILA_PAR)
        self._suavizar_tree(tree)
        sb = ttk.Scrollbar(cuerpo, orient="vertical", command=tree.yview)
        tree.configure(yscrollcommand=sb.set)
        tree.pack(side="left", fill="both", expand=True)
        sb.pack(side="left", fill="y")
        datos = {}
        for i, pr in enumerate(props):
            datos[f"p{i}"] = pr
            tree.insert("", "end", iid=f"p{i}", values=(pr["nombre"], pr["tipo"], os.path.relpath(pr["dest"], raiz_pc), pr["arch"]))
        self._rayar(tree)
        tree.selection_set(list(datos))

        def renombrar(e):
            iid = tree.identify_row(e.y)
            if not iid:
                return
            n = simpledialog.askstring("Nombre", "Nombre de la carpeta en tu base:", initialvalue=datos[iid]["nombre"], parent=win)
            if n and n.strip() and not re.search(r'[\\/:*?"<>|]', n):
                datos[iid]["nombre"] = n.strip()
                tree.set(iid, "nombre", n.strip())
        tree.bind("<Double-1>", renombrar)
        b = ttk.Frame(win, padding=self.px(10))
        b.pack(fill="x")

        def mover():
            sel = [datos[i] for i in tree.selection()]
            if not sel:
                return
            hechas = leer_json(RUTA_PROCESADAS, {})
            ok, err = [], []
            for pr in sel:
                try:
                    os.makedirs(pr["dest"], exist_ok=True)
                    final = os.path.join(pr["dest"], pr["nombre"])
                    n = 2
                    while os.path.exists(final):
                        final = os.path.join(pr["dest"], f"{pr['nombre']} ({n})")
                        n += 1
                    shutil.move(pr["ruta"], final)
                    if not pr["tiene_img"] and pr["img"] and os.path.isfile(pr["img"]):
                        shutil.copy2(pr["img"], os.path.join(final, "preview" + os.path.splitext(pr["img"])[1].lower()))
                    hechas[pr["clave"]] = time.strftime("%Y-%m-%d %H:%M")
                    ok.append(os.path.relpath(final, raiz_pc))
                except Exception as e:
                    err.append(f"{pr['nombre']}: {e}")
            # lo que sobró de cada comprimido queda en _REVISAR_Y_BORRAR/descargas sobrantes
            for tmp in {pr["tmp"] for pr in sel}:
                if os.path.isdir(tmp):
                    dst = os.path.join(raiz_pc, "_REVISAR_Y_BORRAR", "descargas sobrantes", os.path.basename(tmp))
                    try:
                        if any(True for _ in os.scandir(tmp)):
                            os.makedirs(os.path.dirname(dst), exist_ok=True)
                            shutil.move(tmp, dst)
                        else:
                            os.rmdir(tmp)
                    except Exception:
                        pass
            with open(RUTA_PROCESADAS, "w", encoding="utf-8") as f:
                json.dump(hechas, f, ensure_ascii=False, indent=1)
            win.destroy()
            txt = f"Ordené {len(ok)} mods en tu base:\n\n" + "\n".join("  • " + x for x in ok[:20])
            if err:
                txt += "\n\nNo pude mover:\n" + "\n".join(err[:10])
            messagebox.showinfo("Descargas", txt)
            self.cargar_pc()
        ttk.Button(b, text="📥 Mover a mi base", command=mover, style="Rojo.TButton").pack(side="right")
        ttk.Button(b, text="Cancelar", command=win.destroy).pack(side="right", padx=self.px(6))

    # ---------------- SD -> PC: mods que están en la Switch pero no en la base del PC
    def sd_a_pc(self):
        if not self.sd:
            messagebox.showinfo("SD", "Primero carga la SD.")
            return
        raiz_pc = self.var_pc.get()
        if not os.path.isdir(raiz_pc):
            messagebox.showerror("PC", "No encuentro la carpeta de mods del PC.")
            return
        if not self.pc_lista:
            self.cargar_pc()
        mods_dir = os.path.join(self.sd, "ultimate", "mods")
        apagadas = carpetas_apagadas(self.sd)
        pc_lista = list(self.pc_lista)
        info_sd = dict(self.info)
        self.lbl_escaneo.config(text="Comparando SD con PC...")
        estado = {"fin": None, "prog": ""}

        def trabajo():
            try:
                pc_inf = {}
                for i, (_, _, ruta) in enumerate(pc_lista):
                    estado["prog"] = f"Leyendo PC {i + 1}/{len(pc_lista)}"
                    pc_inf[ruta] = analizar_mod(ruta)
                sd_items = [(m, os.path.join(mods_dir, m), "mods") for m in self.mods]
                for ap in apagadas:
                    for d in sorted(os.listdir(ap)):
                        r = os.path.join(ap, d)
                        if os.path.isdir(r) and es_mod(r):
                            sd_items.append((d, r, "apagado"))
                        elif os.path.isdir(r):   # mods anidados (carpeta con varias versiones adentro)
                            for d2 in sorted(os.listdir(r)):
                                r2 = os.path.join(r, d2)
                                if os.path.isdir(r2) and es_mod(r2):
                                    sd_items.append((d2, r2, "apagado"))
                faltan, en_sd = [], {}
                for i, (nombre, ruta, donde) in enumerate(sd_items):
                    estado["prog"] = f"Leyendo SD {i + 1}/{len(sd_items)}"
                    inf = info_sd.get(nombre) if donde == "mods" and nombre in info_sd and "contenido" in info_sd[nombre] \
                        else analizar_mod(ruta)
                    mejor, mejor_r = 0.0, None
                    for rp, ip in pc_inf.items():
                        v = parecido(inf["contenido"], ip["contenido"])
                        if v > mejor:
                            mejor, mejor_r = v, rp
                    if mejor >= 0.6:
                        txt = "ya está" if donde == "mods" else "apagado en la SD"
                        if en_sd.get(mejor_r) != "ya está":
                            en_sd[mejor_r] = txt
                    elif not inf["vacio"]:
                        faltan.append((nombre, ruta, donde, inf))
                estado["fin"] = (faltan, en_sd, None)
            except Exception as e:
                estado["fin"] = ([], {}, e)

        def vigilar():
            if estado["fin"] is None:
                self.lbl_escaneo.config(text=estado["prog"])
                self.after(200, vigilar)
                return
            self.lbl_escaneo.config(text="")
            faltan, en_sd, err = estado["fin"]
            if err:
                messagebox.showerror("Error", f"No pude comparar: {err}")
                return
            self.pc_en_sd = en_sd
            self.refrescar_pc()
            self._dialogo_sd_a_pc(faltan, raiz_pc)
        threading.Thread(target=trabajo, daemon=True).start()
        vigilar()

    def _destino_pc(self, raiz_pc, inf):
        tipo = inf["tipo"]
        if tipo == "skin":
            pj = sorted(inf["fighters"])[0] if inf["fighters"] else "otros"
            nombre = NOMBRES_PJ.get(pj, pj.title()).replace(" - ", " ").replace("/", "-")
            base = self.carp("skins")
            norm = lambda x: re.sub(r"[^a-z0-9]", "", x.lower())
            try:
                for d in os.listdir(base):
                    if os.path.isdir(os.path.join(base, d)) and norm(d) == norm(nombre):
                        return os.path.join(base, d)
            except Exception:
                pass
            return os.path.join(base, nombre)
        if tipo == "efecto":
            return self.carp("effects")
        if tipo == "escenario":
            return self.carp("stages")
        return os.path.join(self.carp("pendientes"), "HUD y varios (traídos de la SD)")

    def _dialogo_sd_a_pc(self, faltan, raiz_pc):
        if not faltan:
            messagebox.showinfo("Todo al día", "Todos los mods de la SD (activos y apagados) ya están en tu base del PC. 👌")
            return
        win = tk.Toplevel(self)
        win.configure(bg=C_FONDO)
        win.title("Mods de la SD que no están en el PC")
        win.geometry(f"{self.px(980)}x{self.px(520)}")
        win.transient(self)
        win.after(10, lambda: barra_oscura(win))
        ttk.Label(win, padding=self.px(10), text=f"Encontré {len(faltan)} mods en la Switch que no están en tu base del PC "
                  "(comparé el contenido, no el nombre). Elige cuáles copiar:").pack(anchor="w")
        cuerpo = ttk.Frame(win, padding=(self.px(10), 0))
        cuerpo.pack(fill="both", expand=True)
        tree = ttk.Treeview(cuerpo, columns=("mod", "donde", "tipo", "destino"), show="headings", selectmode="extended")
        for c, t, w in (("mod", "Mod", 300), ("donde", "En la SD", 110), ("tipo", "Tipo", 90), ("destino", "Se copia a", 420)):
            tree.heading(c, text=t, anchor="w")
            tree.column(c, width=self.px(w), anchor="w", stretch=(c == "destino"))
        tree.tag_configure("hover", background=C_HOVER)
        tree.tag_configure("par", background=C_FILA_PAR)
        self._suavizar_tree(tree)
        sb = ttk.Scrollbar(cuerpo, orient="vertical", command=tree.yview)
        tree.configure(yscrollcommand=sb.set)
        tree.pack(side="left", fill="both", expand=True)
        sb.pack(side="left", fill="y")
        datos = {}
        for i, (nombre, ruta, donde, inf) in enumerate(faltan):
            dest = self._destino_pc(raiz_pc, inf)
            iid = f"f{i}"
            datos[iid] = (nombre, ruta, dest)
            tree.insert("", "end", iid=iid, values=(nombre, "activo (mods)" if donde == "mods" else "apagado",
                                                    TIPOS[inf["tipo"]], os.path.relpath(dest, raiz_pc)))
        self._rayar(tree)
        tree.selection_set(list(datos))
        ttk.Label(win, foreground=C_SUAVE, padding=(self.px(10), self.px(4)), wraplength=self.px(940), justify="left",
                  text="Se COPIA (en la SD no se toca nada). Si ya existe una carpeta con ese nombre, la copia queda como "
                       "'nombre (desde SD)'. No uso 'mods hud, fuentes y varios': los HUD van a 'Mods pendientes a meter'.").pack(fill="x")
        b = ttk.Frame(win, padding=self.px(10))
        b.pack(fill="x")

        def copiar():
            sel = [datos[i] for i in tree.selection()]
            if not sel:
                return
            win.destroy()
            estado = {"fin": None, "prog": ""}

            def trabajo():
                hechos, errores = [], []
                for k, (nombre, ruta, dest) in enumerate(sel):
                    estado["prog"] = f"Copiando {k + 1}/{len(sel)}: {nombre}"
                    try:
                        os.makedirs(dest, exist_ok=True)
                        final = os.path.join(dest, nombre)
                        if os.path.exists(final):
                            final = os.path.join(dest, nombre + " (desde SD)")
                        n = 2
                        while os.path.exists(final):
                            final = os.path.join(dest, f"{nombre} (desde SD {n})")
                            n += 1
                        shutil.copytree(ruta, final)
                        hechos.append(os.path.relpath(final, raiz_pc))
                    except Exception as e:
                        errores.append(f"{nombre}: {e}")
                estado["fin"] = (hechos, errores)
            threading.Thread(target=trabajo, daemon=True).start()

            def vigilar():
                if estado["fin"] is None:
                    self.lbl_escaneo.config(text=estado["prog"])
                    self.after(250, vigilar)
                    return
                self.lbl_escaneo.config(text="")
                hechos, errores = estado["fin"]
                txt = f"Copié {len(hechos)} mods a tu base del PC."
                if errores:
                    txt += "\n\nNo pude copiar:\n" + "\n".join(errores[:15])
                messagebox.showinfo("SD → PC", txt)
                self.cargar_pc()
                for nombre, ruta, dest in sel:
                    for _, _, rp in self.pc_lista:
                        if os.path.dirname(rp) == dest and os.path.basename(rp).startswith(nombre):
                            self.pc_en_sd[rp] = "ya está"
                self.refrescar_pc()
            vigilar()

        ttk.Button(b, text="📥 Copiar seleccionados al PC", command=copiar, style="Rojo.TButton").pack(side="right")
        ttk.Button(b, text="Cancelar", command=win.destroy).pack(side="right", padx=self.px(6))

    def copiar_pc(self):
        if not self.sd:
            return
        sel = [self.pc_items[i] for i in self.tree_pc.selection() if i in self.pc_items]
        if not sel:
            messagebox.showinfo("Copiar", "Selecciona uno o más mods de la lista.")
            return
        ya = [n for n, _ in sel if n in self.mods]
        sel = [(n, r) for n, r in sel if n not in self.mods]
        if not sel:
            messagebox.showinfo("Copiar", "Todos los seleccionados ya están en la SD con ese nombre.")
            return
        nuevos = {}
        for n, r in sel:
            nuevos[n] = analizar_mod(r)
        # choques contra lo activo
        dueno = {}
        for m in self.marcados:
            for f in self._archivos_choque(m):
                dueno.setdefault(f, set()).add(m)
        lineas = []
        for n, inf in nuevos.items():
            con = set()
            for rel in inf["files"]:
                nom = rel.rsplit("/", 1)[-1]
                if nom in COMBINABLES or nom.endswith(COMBINABLES_EXT):
                    continue
                con |= dueno.get(rel, set())
            if con:
                lineas.append(f"• {n}  choca con: {', '.join(sorted(con))}")
        total = sum(i["bytes"] for i in nuevos.values())
        msg = f"Voy a copiar {len(sel)} mod(s) a la SD ({mb(total):,.0f} MB)."
        if ya:
            msg += f"\n\nYa estaban en la SD (no se copian): {', '.join(ya)}"
        if lineas:
            msg += "\n\n⚠ Chocan con mods activos del perfil '" + self.ws_actual + "':\n" + "\n".join(lineas[:20])
            if self.var_pc_activar.get():
                msg += "\n\n(Si los activo, se van a pisar: después elige cuál dejar o cámbialos de slot.)"
        if not messagebox.askyesno("Copiar a la SD", msg + "\n\n¿Copiar?"):
            return
        self.config(cursor="watch")
        self.update()
        hechos = []
        try:
            for n, r in sel:
                destino = os.path.join(self.sd, "ultimate", "mods", n)
                shutil.copytree(r, destino)
                hechos.append(n)
                self.info[n] = nuevos[n]
                self.lbl_escaneo.config(text=f"Copiado {len(hechos)}/{len(sel)}")
                self.update()
        except Exception as e:
            messagebox.showerror("Error al copiar", f"Falló en '{n}': {e}")
        finally:
            self.config(cursor="")
            self.lbl_escaneo.config(text="")
        self._leer_mods()
        if self.var_pc_activar.get() and hechos:
            self.marcados |= set(hechos)
            self.cambios = True
        self.refrescar_pc()
        self.refrescar_lista()
        txt = f"Copiados {len(hechos)} mod(s) a la SD."
        if self.var_pc_activar.get() and hechos:
            txt += "\nQuedaron marcados en el perfil: vuelve a la pestaña Perfiles y aprieta 'Guardar cambios'."
        messagebox.showinfo("Listo", txt)

    # ============================================================ limpieza
    def buscar_basura(self):
        if not self.sd:
            return
        if self.escaneando:
            messagebox.showinfo("Espera", "Todavía estoy analizando los mods. Prueba en unos segundos.")
            return
        self.tree_bas.delete(*self.tree_bas.get_children())
        self.basura = {}
        k = 0
        # duplicados
        por_firma = {}
        for m in self.mods:
            inf = self.info.get(m)
            if inf and inf["firma"]:
                por_firma.setdefault(inf["firma"], []).append(m)
        for firma, ms in por_firma.items():
            if len(ms) > 1:
                ms.sort(key=lambda x: (x not in self.marcados, len(x)))
                for dup in ms[1:]:
                    iid = f"b{k}"; k += 1
                    self.basura[iid] = ("mod", os.path.join(self.sd, "ultimate", "mods", dup))
                    self.tree_bas.insert("", "end", iid=iid, values=("Mod duplicado", dup, f"idéntico a: {ms[0]}"))
        # vacíos
        for m in self.mods:
            inf = self.info.get(m)
            if inf and inf["vacio"]:
                iid = f"b{k}"; k += 1
                self.basura[iid] = ("mod", os.path.join(self.sd, "ultimate", "mods", m))
                self.tree_bas.insert("", "end", iid=iid, values=("Carpeta vacía", m, "no tiene archivos"))
        # archivos basura dentro de mods
        for m in self.mods:
            inf = self.info.get(m)
            if not inf:
                continue
            for p in inf["basura"]:
                iid = f"b{k}"; k += 1
                self.basura[iid] = ("archivo", p)
                rel = os.path.relpath(p, os.path.join(self.sd, "ultimate", "mods"))
                try:
                    t = f"{mb(os.path.getsize(p)):.1f} MB"
                except OSError:
                    t = ""
                self.tree_bas.insert("", "end", iid=iid, values=("Archivo que el juego no usa", rel, t))
        # mods que no son mods (sin carpetas reconocibles)
        for m in self.mods:
            ruta = os.path.join(self.sd, "ultimate", "mods", m)
            inf = self.info.get(m)
            if inf and not inf["vacio"] and not es_mod(ruta):
                iid = f"b{k}"; k += 1
                self.basura[iid] = ("revisar", ruta)
                self.tree_bas.insert("", "end", iid=iid, values=("Mal armado", m,
                                     "no tiene fighter/ui/effect... en la raíz: el juego no lo lee bien"))
        self._rayar(self.tree_bas)
        if not self.basura:
            messagebox.showinfo("Limpieza", "No encontré duplicados, carpetas vacías ni archivos basura. 👌")
        else:
            messagebox.showinfo("Limpieza", f"Encontré {len(self.basura)} cosas para revisar. Selecciona las que quieras "
                                            "mover y aprieta 'Mover seleccionados'.\n\n'Mal armado' NO se mueve: hay que "
                                            "arreglarlo (avísale a Claude).")

    def mover_basura(self):
        sel = [i for i in self.tree_bas.selection() if i in self.basura and self.basura[i][0] != "revisar"]
        if not sel:
            messagebox.showinfo("Mover", "Selecciona filas de duplicados, carpetas vacías o archivos basura.")
            return
        if not messagebox.askyesno("Mover", f"Mover {len(sel)} elemento(s) a ultimate/_REVISAR_Y_BORRAR en la SD?\n"
                                            "(no se borra nada; el juego ya no los cargará)"):
            return
        raiz = os.path.join(self.sd, "ultimate", "_REVISAR_Y_BORRAR")
        n = 0
        for iid in sel:
            tipo, ruta = self.basura[iid]
            if not os.path.exists(ruta):
                continue
            if tipo == "mod":
                mover_a_revisar(raiz, ruta, "mods duplicados o vacios")
                nombre = os.path.basename(ruta)
                self.marcados.discard(nombre)
                self.info.pop(nombre, None)
            else:
                mod = os.path.relpath(ruta, os.path.join(self.sd, "ultimate", "mods")).split(os.sep)[0]
                mover_a_revisar(raiz, ruta, os.path.join("archivos sobrantes", mod))
                self.info.pop(mod, None)
            self.tree_bas.delete(iid)
            n += 1
        self._leer_mods()
        self.escanear()
        self.refrescar_lista()
        messagebox.showinfo("Listo", f"Moví {n} elemento(s) a _REVISAR_Y_BORRAR.\n"
                                     "Si moviste mods activos, revisa la pestaña Perfiles y guarda.")

    def limpiar_huerfanos(self):
        if not self.carpeta_perfil:
            return
        if not self.ids_huerfanos:
            messagebox.showinfo("Huérfanas", f"El perfil '{self.ws_actual}' no tiene entradas de mods que ya no existan.")
            return
        if not messagebox.askyesno("Huérfanas", f"El perfil '{self.ws_actual}' tiene {len(self.ids_huerfanos)} entradas de mods "
                                               "que ya no están en la SD (renombrados o sacados). ¿Quitarlas del perfil?\n"
                                               "(queda respaldo)"):
            return
        archivo = self._archivo_ws(self.ws_actual)
        self._respaldar(archivo)
        self.ids_huerfanos = []
        self._escribir_ws(archivo, self.marcados, [])
        self.cambios = False
        self._estado()
        messagebox.showinfo("Listo", "Entradas huérfanas quitadas y perfil guardado.")

    # ============================================================ varios
    def _confirmar_descartar(self):
        if getattr(self, "cambios", False):
            return messagebox.askyesno("Cambios sin guardar", "Tienes cambios sin guardar en este perfil. ¿Descartarlos?")
        return True

    def cerrar(self):
        if self._confirmar_descartar():
            self.destroy()


if __name__ == "__main__":
    cargar_veredictos()
    activar_dpi()
    Gestor().mainloop()
