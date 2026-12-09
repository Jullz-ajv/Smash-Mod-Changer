# Retratos de personajes (respaldo)

`retratos.zip` contiene los **86 retratos** usados por Ultimate Mod Changer en la
grilla de personajes. Son imágenes **fanmade** (hechas por la comunidad), para uso
personal. No son arte oficial ni van embebidas en la app.

## Cómo la app usa los retratos

- La app **NO** lleva las imágenes dentro del `.nro`. Las lee en vivo desde la SD, en:
  ```
  sd:/switch/UltimateModChanger/Retratos/
  ```
  (también funciona en minúscula `retratos/`; la SD no distingue mayúsculas)
- Cada archivo se llama con el **nombre interno del luchador**, en minúscula, por ej.
  `mario.png`, `donkey.png`, `koopa.png` (Bowser), `szerosuit.png` (Samus Zero), etc.
- Formatos aceptados: `.png`, `.jpg`, `.jpeg`. Si pones un `.gif` con el mismo nombre,
  se usa como **animación** del personaje cuando está seleccionado.
- Si un personaje no tiene su imagen, la grilla muestra la inicial del nombre como
  marcador de posición (no es un error).

## Instalar / restaurar

1. Descomprime `retratos.zip`.
2. Copia todos los `.png` dentro de `sd:/switch/UltimateModChanger/Retratos/`
   (crea la carpeta si no existe).
3. Listo: al abrir la app, la grilla toma los retratos automáticamente.

## Nota sobre los 5 que no están

No se incluyen retratos para Pyra (`eflame`), Mythra (`elight`) ni los tres Mii
(`miifighter`, `miigunner`, `miiswordsman`) porque no se usan en esta configuración.
Si algún día agregas mods para ellos, basta con dejar su `.png` con ese nombre en la
misma carpeta.
