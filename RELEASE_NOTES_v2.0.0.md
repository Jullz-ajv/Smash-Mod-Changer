# Ultimate Mod Changer v2.0.0

Rework grande de la versión de Switch con una interfaz estilo Smash, más opciones nuevas en ambas versiones.

## Descarga
- **Switch:** `UltimateModChanger.nro` → cópialo a `sd:/switch/UltimateModChanger/` y ábrelo desde el menú de homebrew.
- **Windows (portable):** `UltimateModChanger.exe` → doble clic, no instala nada.

Ambos editan los perfiles de mods de ARCropolis. **Nunca borran nada:** lo que sobra va a `sdmc:/ultimate/_REVISAR_Y_BORRAR`.

---

## 🎮 Switch — interfaz nueva (HUD estilo Smash)
- **Grilla de personajes** estilo "character select": tiles inclinados con navegación en cruz (2D), badge de slots (`x/8`) y marca roja de **CHOQUE**.
- **Retrato por personaje:** si pones imágenes en `sd:/switch/UltimateModChanger/retratos/<nombre>.png` (PNG/JPG/GIF), la grilla las muestra recortadas al centro. Si falta, sale la inicial.
- **GIF animado:** si el retrato es un `.gif`, el **personaje seleccionado se anima** (los demás quedan en su primer cuadro para ahorrar batería).
- **Casillas (C00–C07)** con **chip de color** por slot y **panel de vista previa** (muestra el `preview.png`/`render.png` del mod si lo trae).
- **Fila de Efectos (one slot effect):** además de los 8 slots, cada personaje tiene una fila **FX** para prender/apagar sus mods de efectos.
- **Opciones nuevas:**
  - **Y = Random loadout:** arma un set aleatorio de skins sin choques.
  - **X = Filtro:** cicla entre *todos / con choque / con mods / sin mods*.
  - **Dejar 1 solo slot (Y en la pantalla de slot):** de un mod con varios slots, deja uno solo en una copia (el original queda intacto).
- **Navegación:** cruz = moverse por la grilla, **ZL/ZR** = pestañas, **L/R** = usuario, **+** = guardar.
- **Suavizado visual:** paleta más cálida y con menos contraste, selección menos dura, sombras sutiles para dar profundidad y fondo más tenue.
- **Ícono nuevo** del homebrew (emblema de Smash + "MOD CHANGER") y cabecera con logo.

## 🖥️ Windows (portable)
- **Perfiles configurables por usuario:** cada quien nombra sus propios perfiles y marca cuál es el de **online oficial** y cuál el de **Nextendo** (se guarda en `umc_config.json`). Ya no hay nombres ni IDs fijos.
- **Herramienta "Dejar 1 solo slot":** para un mod con C00–C07, deja un solo slot activo (copia reversible), con opción de cambiarlo de destino.
- **Ícono del `.exe` corregido** (ya no muestra la pluma de Tk en la barra de tareas).

## 🔒 General
- Se quitaron los **nombres de perfil fijos** del código (privacidad): quien descargue ve sus perfiles como "Consola XXXXX" hasta ponerles nombre.
- README convertido en **guía completa** (qué es, requisitos, glosario, instalación, uso paso a paso, perfiles, seguridad, troubleshooting, FAQ).

---

### Nota
Herramienta hecha por un fan, sin relación con Nintendo. Usar mods/plugins en el online oficial puede llevar a un baneo: úsalo bajo tu propia responsabilidad.
