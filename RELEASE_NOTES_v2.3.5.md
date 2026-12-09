# Ultimate Mod Changer v2.3.5

## Switch — touch (revisado a fondo)
- **Inercia**: al soltar sigue corriendo con frenado suave (ya no se siente tosco ni lento).
- Arreglado el punto donde dejaba de ir 1:1 y el "al final no deja subir": ahora la posición es continua y se clampa parejo en ambos extremos.
- Menos recalculo por frame (iba lento en listas grandes).

## Switch — herramienta "dejar en 1 solo slot"
- Ahora la copia de 1 slot **también descarta los retratos `chara_..._NN.bntx` de los otros slots**. Antes la copia seguía ocupando varios slots (por eso "no funcionaba bien").

## Switch — HUD (textos al piso)
- Centrado vertical en **Personajes (C00→FX)**, **elegir mod del slot** ("original") y **Plugins** (ON/OFF y aviso). Ya no quedan pegados al borde inferior.
