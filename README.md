# Ultimate Mod Changer — by Jullz

> [English version](README.en.md)

Gestor de mods de **Super Smash Bros. Ultimate** (ARCropolis). Viene en dos versiones:

- 🎮 **Switch** — app homebrew (`.nro`) que corre directo en la consola, sin PC.
- 🖥️ **Windows** — app portable (`.exe`) que configuras una vez para tu propia SD.

---

## ⬇️ Descargar (ya compilado)

Todo listo en la última **[Release](../../releases/latest)**:

| Versión | Archivo | Dónde va |
|--------|---------|----------|
| Switch | `UltimateModChanger.nro` | `sd:/switch/UltimateModChanger/` y lo abres desde el menú homebrew |
| Windows | `UltimateModChanger.exe` | donde quieras; ábrelo con doble clic (no instala nada) |

> No necesitas compilar nada: ambos se generan solos en los servidores de GitHub.
> (Si prefieres, también están siempre actualizados en la carpeta [`dist/`](dist).)

---

## ✨ Qué hace

- Ver tus mods agrupados **por personaje** y elegir **un mod por slot** (C00–C07).
- Prender / apagar cualquier mod de la SD, con aviso cuando dos **chocan** en el mismo slot.
- Cambiar el **perfil de mods** (workspace) que carga Smash.
- **Perfiles de la consola configurables:** cada usuario les pone su propio nombre y marca
  cuál usa para el **online oficial** y cuál para **Nextendo**. (Se guarda en tu PC; no hay
  nombres fijos.)
- **🎯 Dejar 1 solo slot:** para un mod que trae C00–C07, dejar **un solo slot** activo y,
  si quieres, cambiarlo de destino. Crea una copia; el original queda intacto.
- Revisar la carpeta de **plugins** y sacar archivos que botan el juego (ej. `.prelude-backup`).
- Modo **online oficial / Nextendo** (mueve los plugins de Nextendo).

**Nunca borra nada:** lo que saca va a `sdmc:/ultimate/_REVISAR_Y_BORRAR`, y antes de guardar
un perfil deja un respaldo.

---

## 🎮 Controles (Switch)

- **Menú:** arriba/abajo + A · **L/R** cambia de usuario de la Switch · **+** para salir
- **Listas:** A prende/apaga · B volver · izquierda/derecha cambia de pestaña
- **Personaje:** A elige un mod para el slot · Y deja el original del juego
- **Todos los mods:** X muestra solo activos / todos (rojo = choque de slot)
- **Plugins:** A saca los archivos marcados · botones de modo online oficial / Nextendo

---

## 🔧 Cómo se compila

Se compila solo en los servidores de GitHub (Actions): la versión de Switch con **devkitPro**
y la de Windows con **PyInstaller**. Cada push dispara el build y los binarios terminan en
[`dist/`](dist) y en la Release. No necesitas instalar nada en tu PC.
