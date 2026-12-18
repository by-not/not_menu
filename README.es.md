# not_menu

[Guía de uso](docs/Guia.md) · [Cambios frente a la versión anterior](docs/Cambios.md)

> **Idioma:** [English](README.md) | Español

Librería interactiva de menús mediante **PlayerTextDraws** para **SA-MP** y **open.mp**, con navegación por teclado y ratón, paginación automática, caja de información dinámica y panel de vista previa 3D.

## Características

- **Navegación dual:** Arriba/Abajo/Espacio/Enter con teclado y soporte de ratón (1er clic resalta, 2do clic selecciona).
- **Paginación automática:** Botones clicables `Next >>` / `<< Back` y cambio de página automático con teclado.
- **Caja de información dinámica:** Ajusta su altura según el wrapping real usando la tabla de anchos de fuente de GTA:SA.
- **Panel de vista previa 3D:** Panel lateral opcional (`Font 5`) con rotación, zoom, colores de vehículo y descripción por ítem.
- **Sintaxis limpia:** Macro `MENU:miMenu(playerid, response, listitem)`.
- **Sin dependencias externas:** Solo requiere `<a_samp>` y usa hooks ALS estándar compatibles con YSI (`y_hooks`).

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

## Uso rápido

```pawn
stock AbrirTienda(playerid)
{
    ShowPlayerMenu(playerid, menuTienda, "Tienda", .type = "COMPRAR", .captionBoxColor = 0xAC3E36BB);
    AddPlayerMenuItemModel(playerid, "Hamburguesa", "Restaura 50 HP");
    AddPlayerMenuItemModel(playerid, "AK-47", "Rifle de asalto", 355, .rz = -45.0, .modelinfo = "Dano: Alto");
    FinalizePlayerMenu(playerid);
}

MENU:menuTienda(playerid, response, listitem)
{
    if(response == MENU_RESPONSE_SELECT)
    {
        // listitem es el índice global (0-based)
    }
    else if(response == MENU_RESPONSE_CLOSE)
    {
        // El jugador cerró el menú
    }
    return 1;
}
```

## Resumen de API

- `ShowPlayerMenu(playerid, menuid, const caption[], ...)`
- `AddPlayerMenuItemModel(playerid, const text[], const info[] = "", modelid = -1, ...)`
- `AddPlayerMenuItem(playerid, const text[], const info[] = "")`
- `FinalizePlayerMenu(playerid)`
- `RemovePlayerMenuItemModel(playerid, listitem)`
- `HidePlayerMenu(playerid)`
- `IsPlayerInMenu(playerid)`
- `GetPlayerMenuListitem(playerid)`, `GetPlayerMenuPage(playerid)`, `GetPlayerMenuTotalItems(playerid)`, `GetPlayerMenuID(playerid)`, `SetPlayerMenuListitem(playerid, listitem)`

## Créditos

- Escrito y refactorizado por **not**.
- Tabla de anchos de caracteres por **Nero_3D** (`td-string-width`).
- Estilo y arquitectura de menús inspirada en **Gammix**.

## Licencia

Distribuido bajo la [Licencia MIT](LICENSE).

## Controles de PC y Android

Por defecto el teclado y el cursor están habilitados. Para usar solo teclado en PC y conservar los controles táctiles de Android, configura el detector antes del include. El detector debe estar disponible en tu gamemode.

```pawn
#include <mobile>
#define MENU_PC_SELECTABLE 0
#define MENU_IS_ANDROID(%0) IsPlayerAndroid(%0)
#include <not_menu>
```

Usa `1` para permitir también el ratón en PC. Los jugadores reconocidos como Android conservan la selección táctil en ambos modos. El detector se consulta al abrir cada menú. No se necesita mobile.inc en el modo predeterminado.

## Configuración y compatibilidad

La misma fuente admite almacenamiento estático y dinámico. Por defecto no requiere YSI. Para activar el almacenamiento por menú, configura YSI antes de tu primera inclusión de YSI y define estas opciones antes de incluir not_menu.

```pawn
#define YSI_YES_HEAP_MALLOC
#include <a_samp>
#include <YSI_Coding\y_malloc>
#define MENU_DYNAMIC_MEMORY 1
#define MENU_INITIAL_CAPACITY 8
#define MENU_MEMORY_KIB 8192
#define MENU_PREVIEW_CACHE 1
#define MENU_PREVIEW_DELAY 250
#include <not_menu>
```

MENU_MEMORY_KIB limita el total de los bloques de todos los menús, incluido el crecimiento temporal. No reserva memoria aparte de YSI. Ajusta el límite según el uso simultáneo de otras librerías. Menu_GetReservedBytes() y Menu_GetPeakBytes() exponen las reservas contabilizadas en modo dinámico. Comprueba los retornos de AddPlayerMenuItemModel y FinalizePlayerMenu. Si falla la reserva, la construcción queda marcada y FinalizePlayerMenu cierra sin mostrar una lista parcial. Llama siempre a FinalizePlayerMenu o HidePlayerMenu, incluso si interrumpes una construcción.

La primera vista se muestra al abrir. La espera se mide en milisegundos desde el último cambio. Con 0, las vistas se actualizan inmediatamente. Los nombres de los botones se configuran con MENU_DEFAULT_NEXT y MENU_DEFAULT_BACK. También se pueden configurar MENU_DEFAULT_TYPE y MENU_PREVIEW_TITLE.
