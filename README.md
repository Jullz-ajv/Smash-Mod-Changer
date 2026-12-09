# Ultimate Mod Changer — by Jullz

> [English version](README.en.md)

Gestor de mods de **Super Smash Bros. Ultimate** (ARCropolis). Sirve para tener tus mods
**ordenados**, elegir fácil **qué skin usa cada personaje**, evitar que choquen entre ellos y
cambiar de set de mods sin editar archivos a mano. Viene en dos versiones:

- 🎮 **Switch** — app homebrew (`.nro`) que corre directo en la consola, sin PC.
- 🖥️ **Windows** — app portable (`.exe`) que configuras una vez para tu propia SD.

---

## Índice
1. [¿Para qué sirve?](#-para-qué-sirve)
2. [Requisitos](#-requisitos)
3. [Glosario rápido](#-glosario-rápido-léelo-si-eres-nuevo)
4. [Instalar la versión de Switch](#-instalar-la-versión-de-switch)
5. [Instalar la versión de Windows](#️-instalar-la-versión-de-windows)
6. [Cómo se usa, paso a paso](#-cómo-se-usa-paso-a-paso)
7. [Perfiles de la consola](#-perfiles-de-la-consola-online-oficial-vs-nextendo)
8. [Dejar 1 solo slot](#-dejar-1-solo-slot)
9. [Seguridad: nunca borra nada](#-seguridad-nunca-borra-nada)
10. [Solución de problemas](#-solución-de-problemas)
11. [Preguntas frecuentes](#-preguntas-frecuentes)
12. [Cómo se compila](#-cómo-se-compila)
13. [Aviso](#-aviso)

---

## 🎯 ¿Para qué sirve?

Cuando tienes muchos mods de Smash con ARCropolis, pasan cosas molestas:

- Dos skins quieren ocupar **el mismo slot del mismo personaje** → **chocan** y una no carga.
- No sabes qué mod está activo ni en qué slot.
- Para probar otro set de mods tienes que activar/desactivar carpetas a mano.
- Un plugin malo bota el juego y no sabes cuál es.

Esta herramienta te deja hacer todo eso de forma visual:

- Ver tus mods **agrupados por personaje** y elegir **un mod por slot** (C00–C07).
- Prender / apagar cualquier mod, con **aviso cuando dos chocan** en el mismo slot.
- Guardar distintos **perfiles de mods** y cambiar entre ellos en un clic.
- Detectar plugins que botan el juego y sacarlos.
- Buscar (por nombre) y **ordenar** las listas; **foto previa de cada mod**, y traerla desde **GameBanana** (con búsqueda editable).
- En la versión de PC, además: mover un mod de slot, dejar **un solo slot** de un mod que trae
  varios, ordenar toda tu base de mods, **bajar un mod por link de GameBanana**, buscar **duplicados**
  en la base y sacar un **reporte por personaje**.

---

## 📦 Requisitos

**Para la versión de Switch (`.nro`):**
- Una Switch con **CFW** (Atmosphère) y **ARCropolis** instalado.
- Haber abierto Smash **al menos una vez con mods**, para que ARCropolis cree su configuración
  en `sd:/ultimate/arcropolis/config/`. (Si no existe, la app te avisa.)

**Para la versión de Windows (`.exe`):**
- Un PC con Windows.
- La **SD de la Switch** conectada (lector de tarjetas) o accesible desde el PC.
- No necesitas permisos de administrador ni instalar nada.

---

## 📖 Glosario rápido (léelo si eres nuevo)

| Término | Qué significa |
|--------|----------------|
| **Mod** | Una carpeta dentro de `sd:/ultimate/mods/` con una skin, efecto, escenario, HUD, etc. |
| **Slot (C00–C07)** | Cada personaje tiene 8 "colores"/espacios. Una skin ocupa uno (o varios). |
| **Choque** | Dos mods activos que quieren el mismo slot del mismo personaje. Solo uno carga bien. |
| **Perfil / workspace** | Un conjunto guardado de "qué mods están activos". Puedes tener varios y cambiar entre ellos. |
| **Plugins** | Archivos `.nro` que agregan funciones (online de Nextendo, etc.). Uno malo bota el juego. |
| **Nextendo** | Servidor alternativo para jugar online con mods. Usa sus propios plugins. |
| **Online oficial** | El online normal de Nintendo. **Con mods/plugins activos hay riesgo de baneo** (ver [Aviso](#-aviso)). |

---

## 🎮 Instalar la versión de Switch

1. Descarga `UltimateModChanger.nro` desde la última **[Release](../../releases/latest)**
   (o desde la carpeta [`dist/`](dist)).
2. Cópialo a tu SD en: `sd:/switch/UltimateModChanger/UltimateModChanger.nro`
3. En la Switch, abre el **menú homebrew** (álbum manteniendo R) y entra a **Ultimate Mod Changer**.

> No necesitas PC para usarla: lee y escribe directo en la SD de la consola.

### Controles
- **Menú:** arriba/abajo + **A** · **L/R** cambia el usuario de la Switch · **+** para salir
- **Listas:** **A** prende/apaga · **B** volver · izquierda/derecha cambia de pestaña
- **Personaje:** **A** elige un mod para ese slot · **Y** deja el original del juego
- **Todos los mods:** **X** muestra solo activos / todos (rojo = choque de slot)
- **Plugins:** **A** saca los archivos marcados · botones de modo online oficial / Nextendo
- También funciona por **toque** en la pantalla.

---

## 🖥️ Instalar la versión de Windows

1. Descarga `UltimateModChanger.exe` desde la última **[Release](../../releases/latest)**.
2. Doble clic. **No instala nada** y no pide administrador.
3. La **primera vez** te pide configurar:
   - **Dónde está la SD** de la Switch (la unidad del lector).
   - **La carpeta base** donde guardas tu colección total de mods en el PC (opcional).
   - Los nombres de las subcarpetas (skins, efectos, escenarios, etc.) si las tuyas se llaman distinto.
4. Todo eso queda guardado en `umc_config.json` junto al `.exe`. Lo puedes cambiar después
   con el botón de ajustes.

> La versión de PC sirve para **cualquier usuario**: tú eliges dónde está tu SD y tus carpetas,
> no viene amarrada a una consola específica.

---

## 🧭 Cómo se usa, paso a paso

1. **Carga tu SD** (en PC eliges la unidad; en Switch es automático).
2. Entra a la pestaña **Personajes**: ves cada luchador y cuántos de sus 8 slots tienen mod.
3. Abre un personaje y, en cada slot (C00–C07), elige **qué mod** quieres (o déjalo original).
   - Si dos mods pelean por el mismo slot, aparece en **rojo** (choque).
4. En **Todos los mods** puedes prender/apagar cualquier mod y filtrar "solo activos".
5. Guarda. Eso actualiza el **perfil** que carga Smash.
6. Abre Smash y disfruta. (En Switch hay botón para lanzarlo directo.)

> Nada se escribe en la SD hasta que aprietas **Guardar**.

---

## 👤 Perfiles de la consola (online oficial vs Nextendo)

Tu Switch puede tener **varias cuentas de usuario**, y cada una tiene su propia configuración de
mods. La app las detecta y, **tú les pones el nombre que quieras** (botón **⚙ Perfiles** en PC):

- Marca **cuál usas para el online OFICIAL** de Nintendo.
- Marca **cuál usas para Nextendo** (fiesta/offline con mods).

Esto queda guardado en tu PC. Por defecto, si no les pones nombre, aparecen como
**"Consola XXXXX"** (los últimos dígitos de la cuenta). Así, si descargas la herramienta, **no te
va a salir el nombre de otra persona**: le pones el tuyo.

Los botones de **modo** mueven los plugins de Nextendo:
- **Modo ONLINE OFICIAL** → apaga los plugins de Nextendo (más seguro para el online normal).
- **Modo NEXTENDO** → enciende los plugins de Nextendo.

---

## 🎯 Dejar 1 solo slot

*(solo en la versión de PC)*

Algunos mods vienen con la skin en **varios slots a la vez** (C00 hasta C07). Si solo quieres uno:

1. Selecciona el mod en la lista y aprieta **🎯 Dejar 1 solo slot**.
2. Elige **un solo slot** (radio, solo uno).
3. Si quieres, cámbialo de destino (ej. dejar el C03 pero ponerlo en C00).
4. Crea una **copia** solo con ese slot. **El mod original no se toca.**

Si el mod trae `config.json` o plugin propio, la app te avisa para que revises, porque esos
pueden apuntar a varios slots.

---

## 🛡️ Seguridad: nunca borra nada

- Lo que la app "saca" **no se borra**: se mueve a `sdmc:/ultimate/_REVISAR_Y_BORRAR`.
- Antes de guardar un perfil, deja un **respaldo** del perfil anterior.
- La versión de PC trabaja sobre tu SD; nunca toca tus carpetas base sin que se lo pidas.

---

## 🔧 Solución de problemas

**El juego se cierra al abrir / "se ha cerrado el software".**
Casi siempre es un **plugin** incompatible en `.../skyline/plugins/`. Entra a la pestaña
**Plugins**, saca lo que aparezca marcado (ej. archivos `.prelude-backup` o un `plugin.nro` de
una skin que ya no calza con la versión del juego) y vuelve a probar.

**Edité un perfil pero no se aplican los cambios.**
Revisa que estés editando **el perfil de la cuenta correcta** (la que de verdad abres en la
consola). La app te muestra qué perfil carga Smash; si usas dos cuentas, asegúrate de guardar
en la que vas a usar.

**En Switch no aparece nada / "no encontré la configuración de ARCropolis".**
Abre Smash una vez **con mods** para que ARCropolis cree su carpeta de configuración, y vuelve
a entrar a la app.

**El online de Nextendo no carga partidas (ej. error 2618-0201).**
Suele ser tema de red/servidor, no de la app (NAT estricto, arena cerrada o el servidor caído).
Prueba otra arena, reinicia la conexión o inténtalo más tarde.

---

## ❓ Preguntas frecuentes

**¿Necesito PC para usarla?**
No. La versión de Switch hace casi todo directo en la consola. La de PC agrega herramientas
extra (mover slots, dejar 1 solo slot, ordenar tu base completa).

**¿Me borra mis mods?**
No. Nunca borra; mueve a `_REVISAR_Y_BORRAR` y deja respaldos.

**¿Sirve para la SD de cualquier persona?**
Sí. La versión de PC te deja elegir dónde está tu SD y tus carpetas, y nombrar tus propios
perfiles.

**¿Puedo usar mods en el online oficial?**
Técnicamente la app te deja apagar los plugins de Nextendo para el online oficial, **pero usar
mods en los servidores de Nintendo puede llevar a un baneo.** Hazlo bajo tu propio riesgo
(ver [Aviso](#-aviso)).

---

## 🔩 Cómo se compila

Se compila solo en **GitHub Actions**: la versión de Switch con **devkitPro** y la de Windows con
**PyInstaller**. Cada push dispara el build y los binarios terminan en [`dist/`](dist) y en la
Release. No necesitas instalar nada en tu PC.

---

## ⚠️ Aviso

Herramienta hecha por un fan, sin relación con Nintendo. Los mods y el juego son de sus
respectivos dueños. Usar mods y plugins **en el online oficial de Nintendo puede resultar en un
baneo** de tu consola o cuenta: úsalo bajo tu propia responsabilidad, idealmente offline o en
servidores alternativos. El autor no se hace responsable del mal uso.
