# Changelog — Ultimate Mod Changer

Gestor de mods de Super Smash Bros. Ultimate (ARCropolis), para Switch (`.nro`) y PC (`.exe`).
Formato: versión más reciente arriba. Nunca borra nada (lo que sobra va a `_REVISAR_Y_BORRAR`).

## v3.1.4
**Switch**
- **Barra de progreso en tiempo real** al cambiar una skin de slot y al dejar 1 solo slot: muestra el % y los archivos copiados (X/Y) mientras avanza, en vez de quedarse pegada hasta el final.

## v3.1.3
**Switch**
- **Arreglado el crash** al cambiar una skin de slot (pantalla negra / cierre). Causa: la copia corría en un hilo en segundo plano y chocaba con el acceso a la SD del hilo principal. Ahora la copia es sincrónica y segura; la pantalla de carga se muestra igual.

## v3.1.2
**Switch**
- **Línea de carga**: al cambiar una skin de slot y al dejar una skin en 1 solo slot ahora aparece un spinner mientras se copian los archivos (ya no se congela la pantalla).
- **Cambiar de slot más directo**: al mover una skin a otro slot, la copia nueva queda **activada** y la skin de origen **desactivada** automáticamente, sin tener que apagarla a mano después.

## v3.1.1
**Switch**
- **Arreglado**: "cambiar una skin de slot" fallaba ("no pude cambiar esta skin de slot"). Causa: el nombre de la copia usaba un carácter ilegal para la SD. Corregido.
- **Selector de slot visual**: al cambiar de slot (botón **X**) ya no hay que escribir el número; ahora eliges el destino en una grilla C00–C07 que marca cuál está libre, ocupado o es el actual.

## v3.1.0
**Switch**
- **GameBanana con spinner**: la búsqueda ahora corre en segundo plano, así que el spinner gira sin congelar la pantalla.
- **Pop al activar**: el personaje seleccionado "rebota" al elegirlo.
- **Transición de pantalla**: el contenido entra deslizándose al cambiar de pestaña.
- **Cambiar una skin de slot** (botón **X** dentro de la pantalla del slot): mueve la skin elegida a otro slot (0–7). Crea una **copia** con la skin ya renombrada (carpetas, archivos y `config.json` ajustados de `cXX` a `cYY`); el original queda intacto para que puedas revertir desactivándola.

**PC**
- Navegación lateral (sidebar), logo de Switch y número de versión en el encabezado.

## v3.0.0 — Rediseño
Identidad visual unificada entre Switch y PC: mismo ADN (rojo Smash / dorado / oscuro) con componentes modernos.

**PC**
- **Re-tema completo**: paleta refinada y coherente con la de Switch; se eliminó el azul marino que tenían los botones y la barra de scroll (rompía la identidad).
- Dorado más suave y elegante, botones primarios dorados / destructivos rojos / secundarios "fantasma" oscuros con borde dorado al pasar el mouse.

**Switch**
- **Encabezado modernizado**: pestañas limpias (solo texto) con un **subrayado dorado que se desliza** suave hacia la pestaña activa, en vez de bloques pesados.

## v2.4.6
**Switch**
- **Touch sin "tirón" al soltar**: el arrastre sigue al dedo 1:1 y fluido, pero al levantar rápido ya casi no sale disparado (antes era muy sensible). Se detiene prácticamente donde lo dejas.

## v2.4.5
**Switch**
- **Grilla de personajes arreglada**: con flechas o stick, la grilla scrolleaba antes de tiempo (bajaban todos los personajes aunque hubiera espacio). Ahora la grilla maneja su propio scroll y solo avanza al llegar al borde de arriba/abajo.
- **Touch más fluido**: glide más largo y sedoso, el flick responde más directo al tirón.

## v2.4.4
**Switch**
- **Flechas vs touch**: al pasar de arrastrar con el dedo a navegar con el control, la flecha movía toda la lista en vez de la selección. Ahora al tocar una flecha la vista se congela y la selección se pone en lo visible.
- **Touch aún más fluido**: glide más largo y sedoso, arranque más inmediato al seguir el dedo y cola de inercia más suave.
- **Animación de selección en todas las pestañas**: en Personajes, un selector dorado "aterriza" sobre el personaje; en GameBanana, el mismo marcador animado de las listas.
- Quitado el halo rojo superior en la pantalla de inicio (chocaba con el logo).

## v2.4.3
**Switch**
- **Arreglado DE VERDAD el salto de slot**: al salir con B de un slot volvía al C00. Ahora el total se recalcula al cambiar de pantalla y vuelves exactamente al slot donde estabas.
- **Pantalla de inicio "toca para empezar"**, **touch por tiempo real**, **animación del marcador** en las listas y **número de versión** correcto (antes estaba fijo en 2.4.1).
- **Actualizador arreglado**: ahora actualiza el `.nro` **que realmente lanzaste** (usa la ruta real de arranque, no una fija) y lo reemplaza sobrescribiendo el contenido en el sitio (funciona aunque el loader tenga el archivo en uso). Soluciona el caso "se descarga, reinicio y sigue en la versión anterior".
- La pantalla de "Listo" ahora muestra la ruta exacta que se actualizó.
- **Touch estilo iOS**: scroll sub-pixel (no "encaja" a la fuerza), fricción de glide largo, velocidad real al soltar y rebote elástico en los bordes.

## v2.4.2
**Switch**
- **Touch estilo iOS**: scroll con posición sub-pixel (ya no "encaja" a la fuerza en filas, reposa donde lo sueltas), fricción suave de glide largo, velocidad real al soltar el dedo y **rebote elástico** al llegar al tope arriba/abajo. Adiós a la sensación tosca.

## v2.4.1
**Switch**
- **Fotos de GameBanana** más certeras: limpia el nombre de la carpeta (quita `C00_C07`, `- Personaje`, corchetes) antes de buscar, parseo de resultados más robusto y **diagnóstico en pantalla** si falla la red.
- **Sonido** rediseñado (ataque + cola exponencial + armónicos) con tonos distintos para navegar, **seleccionar** (sube) y **volver** (baja).
- **Touch más fluido**: la lista ya no se reconstruye en cada frame durante el scroll (mantiene 60fps) e inercia más suave.
- **Fundido** rápido al cambiar de pantalla/pestaña.
- **Arreglado**: al salir con B de un slot de skins vuelves al mismo slot (antes la inercia del touch se "colaba" y la selección saltaba al C00).

## v2.4.0
**Switch**
- **Fotos desde GameBanana**: botón **FOTO GB** en Todos / Stages / HUD; búsqueda **editable**, eliges el resultado, baja la imagen como `preview.jpg` y muestra autor + descripción. (webp habilitado.)
- **Ordenar listas** (L3: original / A-Z / Z-A) y **buscador** por nombre (R3).
- Scroll táctil 1:1 con **inercia** (tocar la pantalla la frena), varios arreglos de "solo bajaba / no subía".
- **Auto-actualizador arreglado** (swap robusto del `.nro`, se aplica solo al reabrir si el loader lo tiene tomado).
- **Sonido de navegación** con toggle (bocina del header).
- **"Dejar en 1 solo slot"** afinado: la copia filtra retratos de otros slots y limpia `config.json`.
- HUD: contadores y textos centrados, header con ES/EN y Perfil reordenados, footer retocado.

**PC**
- **Bajar un mod de GameBanana por link/ID** y ordenarlo solo en tu base.
- **Dedupe** de toda la base (mueve duplicados a `_REVISAR_Y_BORRAR`).
- **Reporte por personaje**.
- Arreglo de layout en "Copiar del PC" (botones Expulsar SD / Traer de la SD y controles de abajo ya no se cortan).
- Metadatos de versión/autor en el `.exe`.

## v2.3.0
Pulido grande de interfaz y arreglos.

**Switch**
- Header rediseñado (botón Actualizar, pills ES/EN, Perfil al lado).
- **Ice Climbers** como 1 solo personaje; **Pyra/Mythra** solo la entrada combinada.
- Texto de los listados centrado, subrayado dorado del tab alineado, barra de nombre simétrica, botones del footer ajustados.
- Toque para abrir personaje y deslizar para scroll.

**PC**
- Arrastrar / instalar mods ahora los **ordena en tu base** (skins por personaje, effects, stages, HUD, movesets).

Incluye v2.2.x: auto-actualizador con barra de progreso y diagnóstico, fondo de Smash, idioma ES/EN, instalar desde .zip, exportar/importar perfiles.

## v2.0.0
Rework grande de la versión de Switch con interfaz estilo Smash.

**Switch**
- Grilla de personajes estilo "character select" (badge de slots, marca de CHOQUE).
- Retratos por personaje (PNG/JPG/GIF animado), casillas C00–C07 con chip de color y vista previa, fila de Efectos.
- Random loadout (Y), filtro (X), "dejar 1 solo slot".
- Ícono nuevo del homebrew y cabecera con logo.

**PC**
- Perfiles configurables por usuario (online oficial / Nextendo), "dejar 1 solo slot", ícono del `.exe` corregido.

**General**
- Sin nombres de perfil fijos (privacidad). README como guía completa.

---
Hecho por un fan, sin relación con Nintendo. Usar mods/plugins en el online oficial puede llevar a baneo: úsalo bajo tu propia responsabilidad.
