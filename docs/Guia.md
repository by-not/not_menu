# Guía de not_menu

## Instalación

1. Copia `not_menu.inc` en tu carpeta `pawno/include/` (o `qawno/include/`).
2. Inclúyelo después de `<a_samp>`:

```pawn
#include <a_samp>

// Configuración opcional (definir antes del #include):
#define MENU_MAX_LISTITEMS          24
#define MENU_MAX_LISTITEM_SIZE      128
#define MENU_MAX_LISTITEMS_PERPAGE  10
#define MENU_CURSOR_COLOR           0x5A6FE7FF
#define MENU_PREVIEW_TITLE          "Vista Previa"

#include <not_menu>
```

## Cómo dimensionar un menú

Configura `MENU_MAX_LISTITEMS` para la lista más larga. El valor predeterminado es 24. Para una lista de 1,000 entradas con diez filas visibles, cambia el valor del ejemplo a `#define MENU_MAX_LISTITEMS 1000` antes del include. El modo dinámico empieza con ocho posiciones y crece según la demanda. Los 8 MiB de presupuesto predeterminado se comparten entre todos los menús dinámicos.

Registra `Menu_GetReservedBytes()` antes de abrir y después de cerrar. Usa `Menu_GetPeakBytes()` para medir el máximo con varios jugadores. Si falla un alta, termina la construcción con `FinalizePlayerMenu` o cancela con `HidePlayerMenu`. Comprueba el resultado antes de dar por abierta la lista.

## Controles y modelos

Prueba la navegación rápida con `MENU_PREVIEW_DELAY` en 250 y en 0. El primer modelo aparece al abrir. El retardo evita cargar cada modelo intermedio. Si desactivas el cursor en PC, configura también el detector de Android para que el jugador móvil conserve la selección táctil.

## Recursos

[Ejemplo completo](https://github.com/by-not/not_menu/blob/main/test.pwn) · [Referencia y configuración](https://github.com/by-not/not_menu/blob/main/README.es.md)
