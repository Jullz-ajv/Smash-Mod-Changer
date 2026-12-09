# Ultimate Mod Changer v2.3.1

Arreglo del auto-actualizador en Switch.

## Corregido
- **"No pude instalar la actualización. Detalle: (en blanco)"** al actualizar desde la app. El instalador ahora:
  - Maneja bien el respaldo y el reemplazo del `.nro` (libnx no sobrescribe si el destino existe).
  - **Nunca deja el detalle en blanco**: si algo falla, muestra el motivo real (`strerror`).
  - Si el loader tiene el `.nro` tomado en caliente, **deja la descarga lista y la aplica sola al reabrir la app** (y relanza directo a la versión nueva).

## Nota
Para que este arreglo quede activo, hay que instalar este `.nro` **una vez a mano** (copiándolo a `sd:/switch/UltimateModChanger/`). A partir de ahí, las próximas actualizaciones se instalan solas desde la app.
