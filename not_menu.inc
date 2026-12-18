/*
	=====================================================
	NOT_MENU.INC - Interactive TextDraw Menu System
	=====================================================
	Author: not
	Version: 1.1
	Date: 2026
	License: MIT
	Credits / Inspiration: Nero_3D (td-string-width), Gammix (menu UI style)

	DESCRIPTION:
	Complete PlayerTextDraw-based menu system for SA-MP and open.mp.
	Supports keyboard (Up/Down/Space/Enter) and mouse (1st click highlights,
	2nd click selects) navigation, automatic pagination, dynamic-height item
	info box, and an optional 3D model preview side panel (Font 5).

	MAIN FEATURES:
	- Dual keyboard and mouse navigation with clickable Next/Back buttons
	- Automatic pagination with configurable items per page
	- Dynamic-height item info box calculated via character width tables
	- Optional 3D model preview panel with custom rotation, zoom, colors, and description
	- Flicker-free creation and clean MENU: callback macro
	- Standard ALS hooks compatible with YSI (y_hooks) and other includes
	- Built-in Latin character conversion for SA-MP TextDraws (pure ASCII source)

	BASIC CONFIGURATION:
	```pawn
	#define MENU_MAX_LISTITEMS          24         // Max items per menu (default: 24)
	#define MENU_MAX_LISTITEM_SIZE      128        // Max chars per item (default: 128)
	#define MENU_MAX_LISTITEMS_PERPAGE  10         // Items per page (default: 10)
	#define MENU_ITEM_PADDING           12.0       // Vertical item spacing (default: 12.0)
	#define MENU_INFO_MAX_WIDTH         600        // Info box wrap width (default: 600)
	#define MENU_CURSOR_COLOR           0x5A6FE7FF // Cursor hover highlight color
	#define MENU_PREVIEW_TITLE          "Preview"  // 3D preview panel header
	#define MENU_SOUND_UPDOWN           1054       // Navigation sound
	#define MENU_SOUND_CLOSE            1084       // Close sound
	#define MENU_SOUND_SELECT           1083       // Select sound
	#include <not_menu>
	```

	USAGE EXAMPLE:
	```pawn
	ShowPlayerMenu(playerid, shopMenu, "Shop", .type = "BUY ITEM", .captionBoxColor = 0xAC3E36BB);
	AddPlayerMenuItemModel(playerid, "Burger", "Restores 50 HP");
	AddPlayerMenuItemModel(playerid, "AK-47", "Assault rifle", 355, .rz = -45.0);
	FinalizePlayerMenu(playerid);

	MENU:shopMenu(playerid, response, listitem)
	{
	    if(response == MENU_RESPONSE_SELECT) { // listitem = global 0-based index }
	    if(response == MENU_RESPONSE_CLOSE)  { // player closed menu }
	    return 1;
	}
	```

	PUBLIC API:
	- ShowPlayerMenu, AddPlayerMenuItemModel, AddPlayerMenuItem, FinalizePlayerMenu
	- RemovePlayerMenuItemModel, HidePlayerMenu, IsPlayerInMenu
	- GetPlayerMenuListitem, GetPlayerMenuPage, GetPlayerMenuTotalItems
	- GetPlayerMenuID, SetPlayerMenuListitem

	RESPONSES:
	- MENU_RESPONSE_UP      -> navigated up
	- MENU_RESPONSE_DOWN    -> navigated down
	- MENU_RESPONSE_SELECT  -> selected item (SPACE or 2nd mouse click)
	- MENU_RESPONSE_CLOSE   -> closed menu (ENTER or ESC)

	COMPATIBILITY:
	- SA-MP 0.3.7 and open.mp
	- Zero external dependencies (requires only <a_samp>)
	- Compatible with not_notify.inc and not_taskbar.inc (shared char-width guard)

	=====================================================
*/

#if defined _not_menu_included
	#endinput
#endif
#define _not_menu_included

#include <a_samp>

// ----------------------------------------------------------------------------
// Configuracion - Sonidos
// ----------------------------------------------------------------------------

// 1 = teclado y raton en PC, 0 = solo teclado. Android conserva el cursor.
#if !defined MENU_PC_SELECTABLE
	#define MENU_PC_SELECTABLE 1
#endif
#if !MENU_PC_SELECTABLE && !defined MENU_IS_ANDROID
	#if defined IsPlayerAndroid
		#define MENU_IS_ANDROID(%0) IsPlayerAndroid(%0)
	#else
		#error Define MENU_IS_ANDROID(%0) before not_menu or include mobile.inc
	#endif
#endif

#if !defined MENU_SOUND_UPDOWN
	#define MENU_SOUND_UPDOWN (1054)
#endif

#if !defined MENU_SOUND_CLOSE
	#define MENU_SOUND_CLOSE (1084)
#endif

#if !defined MENU_SOUND_SELECT
	#define MENU_SOUND_SELECT (1083)
#endif

// ----------------------------------------------------------------------------
// Configuracion - Limites
// ----------------------------------------------------------------------------

#if !defined MENU_MAX_LISTITEMS
	#define MENU_MAX_LISTITEMS (24)
#endif

#if !defined MENU_MAX_LISTITEM_SIZE
	#define MENU_MAX_LISTITEM_SIZE (128)
#endif

#if !defined MENU_MAX_LISTITEMS_PERPAGE
	#define MENU_MAX_LISTITEMS_PERPAGE (10)
#endif

#if !defined MENU_DYNAMIC_MEMORY
    #define MENU_DYNAMIC_MEMORY 0
#endif
#if !defined MENU_INITIAL_CAPACITY
    #define MENU_INITIAL_CAPACITY 8
#endif
#if !defined MENU_MEMORY_KIB
    #define MENU_MEMORY_KIB 8192
#endif
#if !defined MENU_PREVIEW_CACHE
    #define MENU_PREVIEW_CACHE 1
#endif
#if !defined MENU_PREVIEW_DELAY
    #define MENU_PREVIEW_DELAY 250
#endif
#if MENU_INITIAL_CAPACITY < 1 || MENU_MAX_LISTITEMS < 1 || MENU_MAX_LISTITEMS_PERPAGE < 1 || MENU_MAX_LISTITEM_SIZE < 2
    #error Invalid not_menu capacity
#endif
#if MENU_DYNAMIC_MEMORY
    #if !defined _INC_y_malloc
        #include <YSI_Coding\y_malloc>
    #endif
    #if MENU_MEMORY_KIB < 1 || MENU_MEMORY_KIB > 1048576 || MENU_MAX_LISTITEM_SIZE > 16384 || MENU_MAX_LISTITEMS > 1000000
        #error Invalid not_menu memory configuration
    #endif
#endif
#if !defined MENU_DEFAULT_TYPE
    #define MENU_DEFAULT_TYPE "Options"
#endif
#if !defined MENU_DEFAULT_NEXT
    #define MENU_DEFAULT_NEXT "Next >>"
#endif
#if !defined MENU_DEFAULT_BACK
    #define MENU_DEFAULT_BACK "<< Back"
#endif


#if !defined MENU_ITEM_PADDING
	#define MENU_ITEM_PADDING (12.0)
#endif

#if !defined MENU_CURSOR_COLOR
	#define MENU_CURSOR_COLOR (0x5A6FE7FF)
#endif

#if !defined MENU_PREVIEW_TITLE
	#define MENU_PREVIEW_TITLE "Preview"
#endif

// ----------------------------------------------------------------------------
// Macros y constantes
// ----------------------------------------------------------------------------

#define INVALID_MENU_ID				(-1)

// Calcula cuantas paginas se necesitan dado N items y M items por pagina
#define MENU_COUNT_PAGES(%0,%1) \
	(((%0) - 1) / (%1) + 1)

// Declara el forward y public del callback de un menu
// Uso: MENU:miMenu(playerid, response, listitem) { }
#define MENU:%0(%1) \
	forward menu_%0(%1); public menu_%0(%1)

// Alias con M mayuscula (compatibilidad con codigo anterior)
#define Menu:%0(%1) \
	MENU:%0(%1)

// Acceso limpio a los campos de MenuInfo
#define MenuInfo::%0[%1]	g_MenuInfo[%1][%0]

// ----------------------------------------------------------------------------
// Enumeraciones
// ----------------------------------------------------------------------------

enum
{
	MENU_RESPONSE_UP,
	MENU_RESPONSE_DOWN,
	MENU_RESPONSE_SELECT,
	MENU_RESPONSE_CLOSE
};

static enum E_PLAYER_MENU
{
	E_PLAYER_MENU_ID[32],
	E_PLAYER_MENU_PAGE,
	E_PLAYER_MENU_LISTITEM,
	E_PLAYER_MENU_TOTAL_LISTITEMS,
	E_PLAYER_MENU_TICKCOUNT,
	E_PLAYER_MENU_NEXT_BTN[MENU_MAX_LISTITEM_SIZE],
	E_PLAYER_MENU_BACK_BTN[MENU_MAX_LISTITEM_SIZE],
	E_PLAYER_MENU_CAPTION_BOX_COLOR
};

static enum E_MENU_TD
{
	E_MENU_TD_LISTITEM_COUNT,
	E_MENU_TD_LISTITEMS[MENU_MAX_LISTITEMS_PERPAGE],
	E_MENU_TD_INFO_BOX,
	E_MENU_TD_INFO_ICON,
	E_MENU_TD_INFO_TEXT,
	E_MENU_TD_NAV_BAR,
	E_MENU_TD_NEXT_PAGE,
	E_MENU_TD_PREV_PAGE,
	// Panel de visualizacion de modelo
	E_MENU_TD_MDL_CAPTION_BOX,
	E_MENU_TD_MDL_CAPTION_TITLE,
	E_MENU_TD_MDL_BG,
	E_MENU_TD_MDL_ITEM_NAME,
	E_MENU_TD_MDL_PREVIEW,
	E_MENU_TD_MDL_INFO_BOX,
	E_MENU_TD_MDL_INFO_ICON,
	E_MENU_TD_MDL_INFO_TEXT
};

static enum _:E_MENU_MODEL_DATA
{
	E_MENU_MODEL_ID,
	Float:E_MENU_MODEL_RX,
	Float:E_MENU_MODEL_RY,
	Float:E_MENU_MODEL_RZ,
	Float:E_MENU_MODEL_ZOOM,
	E_MENU_MODEL_COLOR1,
	E_MENU_MODEL_COLOR2
	#if MENU_DYNAMIC_MEMORY
        , NM_OFFSET[3], NM_LENGTH[3]
    #endif
};

// ----------------------------------------------------------------------------
// Variables estaticas
// ----------------------------------------------------------------------------

static g_MenuInfo[MAX_PLAYERS][E_PLAYER_MENU];

static PlayerText:g_MenuTD[MAX_PLAYERS][24 + MENU_MAX_LISTITEMS_PERPAGE];
static g_MenuTDCount[MAX_PLAYERS];
static g_MenuTDID[MAX_PLAYERS][E_MENU_TD];
static g_MenuTDDynamicStart[MAX_PLAYERS];
static g_MenuRows[MAX_PLAYERS];
static bool:g_MenuSelectable[MAX_PLAYERS];
static g_MenuRenderedItem[MAX_PLAYERS];
static g_MenuRenderedTotal[MAX_PLAYERS];
static bool:g_MenuVisible[MAX_PLAYERS][E_MENU_TD];

// Records use cell offsets. Text is packed once and only the visible rows are unpacked.
#define NM_STR_CELLS (MENU_MAX_LISTITEM_SIZE char)
#define NM_RECORD_SIZE (_:E_MENU_MODEL_DATA)
#define NM_TEXT 0
#define NM_INFO 1
#define NM_DETAILS 2

#if MENU_DYNAMIC_MEMORY
static Alloc:nmRecords[MAX_PLAYERS], Alloc:nmText[MAX_PLAYERS];
static nmRecordCap[MAX_PLAYERS], nmTextCap[MAX_PLAYERS], nmUsed[MAX_PLAYERS];
static bool:nmFailed[MAX_PLAYERS];
static nmReserved, nmPeak;

stock Menu_GetReservedBytes() return nmReserved * 4;
stock Menu_GetPeakBytes() return nmPeak * 4;

// y_malloc rounds the requested cells plus header to a multiple of 16.
// Charge the old and new allocations together during growth.
static stock NM_Charge(size) return size ? (size / 16 + 1) * 16 : 0;

static stock bool:NM_Grow(&Alloc:block, &capacity, used, needed, first, limit)
{
    if(needed <= capacity) return true;
    if(needed > limit || used > capacity) return false;
    new target = capacity ? capacity : min(first, limit);
    // Small blocks double. At 16 KiB limit slack on large text buffers.
    while(target < needed) target = min(target + (target >= 4096 ? target / 4 : target), limit);
    new charge = NM_Charge(target);
    if(charge > MENU_MEMORY_KIB * 256 - nmReserved) return false;
    new Alloc:replacement = malloc(target);
    if(!_:replacement) return false;
    nmReserved += charge;
    if(nmReserved > nmPeak) nmPeak = nmReserved;
    if(_:block)
    {
        new tmp[128];
        for(new pos; pos < used; pos += sizeof tmp)
        {
            new count = min(sizeof tmp, used - pos);
            Malloc_GetA(tmp, count, block, pos);
            Malloc_SetA(replacement, pos, tmp, count);
        }
        free(block);
        nmReserved -= NM_Charge(capacity);
    }
    block = replacement;
    capacity = target;
    return true;
}

static stock NM_Release(p)
{
    if(_:nmRecords[p]) free(nmRecords[p]);
    if(_:nmText[p]) free(nmText[p]);
    nmReserved -= NM_Charge(nmRecordCap[p]) + NM_Charge(nmTextCap[p]);
    nmRecords[p] = nmText[p] = Alloc:0;
    nmRecordCap[p] = nmTextCap[p] = nmUsed[p] = 0;
    nmFailed[p] = false;
}

static stock NM_Cells(const value[])
{
    if(!value[0]) return 0;
    return min(strlen(value), MENU_MAX_LISTITEM_SIZE - 1) / 4 + 1;
}

static stock NM_Pack(p, const value[], count)
{
    new offset = nmUsed[p];
    if(count)
    {
        new buf[NM_STR_CELLS];
        strpack(buf, value, count);
        Malloc_SetA(nmText[p], offset, buf, count);
        nmUsed[p] += count;
    }
    return offset;
}
#else
static nmData[MAX_PLAYERS][MENU_MAX_LISTITEMS][E_MENU_MODEL_DATA];
static nmStrings[MAX_PLAYERS][MENU_MAX_LISTITEMS][3][NM_STR_CELLS];
#endif

static stock NM_Read(p, idx, row[E_MENU_MODEL_DATA])
{
    #if MENU_DYNAMIC_MEMORY
        Malloc_GetA(row, NM_RECORD_SIZE, nmRecords[p], idx * NM_RECORD_SIZE);
    #else
        row = nmData[p][idx];
    #endif
}

static stock NM_Write(p, idx, const row[E_MENU_MODEL_DATA])
{
    #if MENU_DYNAMIC_MEMORY
        Malloc_SetA(nmRecords[p], idx * NM_RECORD_SIZE, row, NM_RECORD_SIZE);
    #else
        nmData[p][idx] = row;
    #endif
}

static stock NM_String(p, idx, field, dest[], size = sizeof dest)
{
    dest[0] = EOS;
    if(idx < 0 || idx >= MenuInfo::E_PLAYER_MENU_TOTAL_LISTITEMS[p]) return 0;
    #if MENU_DYNAMIC_MEMORY
        new row[E_MENU_MODEL_DATA], buf[NM_STR_CELLS];
        NM_Read(p, idx, row);
        new count = row[NM_LENGTH][field], offset = row[NM_OFFSET][field];
        if(!count || count > sizeof buf || offset < 0 || offset > nmUsed[p] - count) return 0;
        Malloc_GetA(buf, count, nmText[p], offset);
        strunpack(dest, buf, size);
    #else
        strunpack(dest, nmStrings[p][idx][field], size);
    #endif
    return dest[0] != EOS;
}

#if MENU_DYNAMIC_MEMORY
static stock bool:NM_Store(p, idx, const label[], const info[], const details[], row[E_MENU_MODEL_DATA])
#else
static stock bool:NM_Store(p, idx, const label[], const info[], const details[], const row[E_MENU_MODEL_DATA])
#endif
{
    #if MENU_DYNAMIC_MEMORY
        if(nmFailed[p]) return false;
        row[NM_LENGTH][NM_TEXT] = NM_Cells(label);
        row[NM_LENGTH][NM_INFO] = NM_Cells(info);
        row[NM_LENGTH][NM_DETAILS] = row[E_MENU_MODEL_ID] == -1 ? 0 : NM_Cells(details);
        new need = nmUsed[p] + row[NM_LENGTH][0] + row[NM_LENGTH][1] + row[NM_LENGTH][2];
        if(!NM_Grow(nmRecords[p], nmRecordCap[p], idx * NM_RECORD_SIZE, (idx + 1) * NM_RECORD_SIZE,
            min(MENU_INITIAL_CAPACITY, MENU_MAX_LISTITEMS) * NM_RECORD_SIZE, MENU_MAX_LISTITEMS * NM_RECORD_SIZE)
            || !NM_Grow(nmText[p], nmTextCap[p], nmUsed[p], need, 128, MENU_MEMORY_KIB * 256))
        {
            nmFailed[p] = true;
            printf("[not_menu] Allocation failed for player %d at item %d", p, idx);
            return false;
        }
        row[NM_OFFSET][0] = NM_Pack(p, label, row[NM_LENGTH][0]);
        row[NM_OFFSET][1] = NM_Pack(p, info, row[NM_LENGTH][1]);
        row[NM_OFFSET][2] = NM_Pack(p, details, row[NM_LENGTH][2]);
    #else
        strpack(nmStrings[p][idx][NM_TEXT], label, NM_STR_CELLS);
        strpack(nmStrings[p][idx][NM_INFO], info, NM_STR_CELLS);
        strpack(nmStrings[p][idx][NM_DETAILS], details, NM_STR_CELLS);
    #endif
    NM_Write(p, idx, row);
    return true;
}


// ----------------------------------------------------------------------------
// Calculo de lineas de texto
// Portado de not_notify.inc - protegido contra doble definicion
// ----------------------------------------------------------------------------

// Ancho de la info box: texto de X=508 a X=616 (~108 unidades). Factor empirico: ~3.7
#if !defined MENU_INFO_MAX_WIDTH
	#define MENU_INFO_MAX_WIDTH (600)
#endif

#if !defined _NM_PRIVATE_WIDTH
#define _NM_PRIVATE_WIDTH
static const TDCharacterDefaultWidth[4] = {27, 20, 27, 20};
static const TDCharacterWidth[4][176] = {
	{
		 0,  12,  12,  12,  12,  12,  12,  12,
		12,  12,  12,  12,  12,  12,  12,  12,
		12,  12,  12,  12,  12,  12,  12,  12,
		12,  12,  12,  12,  12,  12,  12,  12,
		12,  13,  13,  28,  28,  28,  28,   8,
		17,  17,  30,  28,  28,  12,   9,  21,
		28,  14,  28,  28,  28,  28,  28,  28,
		28,  28,  13,  13,  30,  30,  30,  30,
		10,  25,  23,  21,  24,  22,  20,  24,
		24,  17,  20,  22,  20,  30,  27,  27,
		26,  26,  24,  23,  24,  31,  23,  31,
		24,  23,  21,  28,  33,  33,  14,  28,
		10,  11,  12,   9,  11,  10,  10,  12,
		12,   7,   7,  13,   5,  18,  12,  10,
		12,  11,  10,  12,   8,  13,  13,  18,
		17,  13,  12,  30,  30,  37,  35,  37,
		25,  25,  25,  25,  33,  21,  24,  24,
		24,  24,  17,  17,  17,  17,  27,  27,
		27,  27,  31,  31,  31,  31,  11,  11,
		11,  11,  11,  20,   9,  10,  10,  10,
		10,   7,   7,   7,   7,  10,  10,  10,
		10,  13,  13,  13,  13,  27,  12,  30
	}, {
		 0,  15,  15,  15,  15,  15,  15,  15,
		15,  15,  15,  15,  15,  15,  15,  15,
		15,  15,  15,  15,  15,  15,  15,  15,
		15,  15,  15,  15,  15,  15,  15,  15,
		15,   9,  17,  27,  20,  34,  23,  12,
		12,  12,  21,  20,  12,  14,  12,  15,
		23,  15,  21,  21,  21,  21,  21,  21,
		20,  21,  12,  12,  24,  24,  24,  19,
		10,  22,  19,  19,  22,  16,  19,  24,
		22,  11,  16,  21,  15,  28,  24,  27,
		20,  25,  19,  19,  18,  23,  23,  31,
		23,  19,  21,  21,  13,  35,  11,  21,
		10,  19,  20,  14,  20,  19,  13,  20,
		19,   9,   9,  19,   9,  29,  19,  21,
		19,  19,  15,  15,  14,  18,  19,  27,
		20,  20,  17,  21,  17,  20,  15,  15,
		22,  22,  22,  22,  29,  19,  16,  16,
		16,  16,  11,  11,  11,  11,  27,  27,
		27,  27,  23,  23,  23,  23,  20,  19,
		19,  19,  19,  30,  14,  19,  19,  19,
		19,   9,   9,   9,   9,  21,  21,  21,
		21,  18,  18,  18,  18,  24,  19,  19
	}, {
		 0,  15,  23,  15,  21,  21,  21,  21,
		21,  21,  20,  21,  12,  12,  24,  24,
		24,  19,  10,  22,  19,  19,  22,  16,
		19,  24,  22,  11,  16,  21,  15,  28,
		12,  13,  13,  28,  37,  28,  30,   8,
		17,  17,  30,  28,  28,  12,   9,  21,
		27,  16,  27,  27,  27,  27,  27,  27,
		27,  27,  18,  13,  30,  30,  30,  30,
		10,  29,  26,  25,  28,  26,  25,  27,
		28,  12,  24,  25,  24,  30,  27,  29,
		26,  26,  25,  26,  25,  26,  28,  32,
		27,  26,  26,  28,  33,  33,  10,  28,
		10,  29,  26,  25,  28,  26,  25,  27,
		28,  12,  24,  25,  24,  30,  27,  29,
		26,  26,  25,  26,  25,  26,  28,  32,
		27,  26,  26,  30,  30,  37,  35,  37,
		29,  29,  29,  29,  33,  25,  26,  26,
		26,  26,  14,  14,  14,  14,  29,  29,
		29,  29,  26,  26,  26,  26,  21,  29,
		29,  29,  29,  33,  25,  26,  26,  26,
		26,  14,  14,  14,  14,  29,  29,  29,
		29,  26,  26,  26,  26,  25,  25,  30
	}, {
		 0,   9,   9,  18,  18,  18,  18,  18,
		18,  18,  18,  19,  19,  19,   0,   9,
		 9,   9,   9,  18,  18,  18,  18,  18,
		18,  18,  18,  19,  19,  19,   0,   9,
		15,  10,  17,  27,  20,  34,  23,  10,
		15,  15,  21,  20,  12,  14,   9,  15,
		20,  18,  19,  19,  21,  19,  19,  19,
		19,  19,  16,  12,  24,  24,  24,  21,
		10,  19,  19,  19,  20,  19,  16,  19,
		19,   9,  19,  20,  14,  29,  19,  19,
		19,  19,  19,  19,  21,  19,  20,  32,
		21,  19,  19,  21,  13,  35,  10,  21,
		10,  19,  19,  19,  20,  19,  16,  19,
		19,   9,  19,  20,  14,  29,  19,  19,
		19,  19,  19,  19,  21,  19,  20,  32,
		21,  19,  19,  21,  17,  20,  15,  15,
		19,  19,  19,  19,  29,  19,  19,  19,
		19,  19,   9,   9,   9,   9,  19,  19,
		19,  19,  19,  19,  19,  19,  19,  19,
		19,  19,  19,  29,  19,  19,  19,  19,
		19,   9,   9,   9,   9,  19,  19,  19,
		19,  19,  19,  19,  19,  21,  21,  19
	}
};

static stock Internal_MenuCharWidth(character, font, bool:proportional = true)
{
	if(!(0 <= font <= 3) || !(0 <= character < 176)) return 0;
	if(!proportional || character >= sizeof(TDCharacterWidth[])) return TDCharacterDefaultWidth[font];
	return TDCharacterWidth[font][character];
}
#endif // _NM_PRIVATE_WIDTH

static stock GetMenuInfoLineCount(const message[], maxwidth = MENU_INFO_MAX_WIDTH)
{
	new size = 0, lines = 1, i = 0, c;
	while((c = message[i]) != '\0')
	{
		if(c == '~' && message[i + 1] != '\0' && message[i + 2] == '~')
		{
			if(message[i + 1] == 'n') { lines++; size = 0; }
			i += 3;
			continue;
		}
		new charWidth = Internal_MenuCharWidth(c, 1, true);
		if(size + charWidth > maxwidth) { lines++; size = charWidth; }
		else size += charWidth;
		i++;
	}
	return lines;
}


/**
 *   Y88b        888    888                   888                         888                     888          d8b          888                                      888
 *    Y88b       888    888                   888                         888                     888          Y8P          888                                      888
 *     Y88b      888    888                   888                         888                     888                       888                                      888
 *      Y88b     8888888888  .d88b.   .d88b.  888  888 .d8888b        .d88888  8888b.  88888b.   .d88888      888 88888b.  888888 .d88b.  888d888 88888b.   8888b.  888
 *      d88P     888    888 d88""88b d88""88b 888 .88P 88K           d88" 888     "88b 888 "88b d88" 888      888 888 "88b 888   d8P  Y8b 888P"   888 "88b     "88b 888
 *     d88P      888    888 888  888 888  888 888888K  "Y8888b.      888  888 .d888888 888  888 888  888      888 888  888 888   88888888 888     888  888 .d888888 888
 *    d88P       888    888 Y88..88P Y88..88P 888 "88b      X88      Y88b 888 888  888 888  888 Y88b 888      888 888  888 Y88b. Y8b.     888     888  888 888  888 888
 *   d88P        888    888  "Y88P"   "Y88P"  888  888  88888P'       "Y88888 "Y888888 888  888  "Y88888      888 888  888  "Y888 "Y8888  888     888  888 "Y888888 888
 */

// Convierte caracteres especiales latinos al equivalente interno de TextDraw.
// Soporta tildes (mayusculas y minusculas), ene y puntuacion especial.
// Parametros:
//   text[] - Texto con caracteres latinos (cp1252)
// Permite convertir en el mismo buffer, sin devolver una copia de 1024 celdas.
static stock Internal_LatinoText(const text[], string[], capacity = sizeof string)
{
	new len = strlen(text);
	if(len >= capacity) len = capacity - 1;

	for(new i = 0; i < len; i++)
	{
		switch(text[i] & 0xFF)
		{
			case '%':         string[i] = 37;
			case '&':         string[i] = 38;
			case '\xa1':      string[i] = 64;
			case '\xb0':      string[i] = 124;
			case '\xc0':      string[i] = 128;
			case '\xc1':      string[i] = 129;
			case '\xc2':      string[i] = 130;
			case '\xc4',
			     '\xc3':      string[i] = 131;
			case '\xc7':      string[i] = 133;
			case '\xc8':      string[i] = 134;
			case '\xc9':      string[i] = 135;
			case '\xca':      string[i] = 136;
			case '\xcb':      string[i] = 137;
			case '\xcc':      string[i] = 138;
			case '\xcd':      string[i] = 139;
			case '\xce':      string[i] = 140;
			case '\xcf':      string[i] = 141;
			case '\xd2':      string[i] = 142;
			case '\xd3':      string[i] = 143;
			case '\xd4':      string[i] = 144;
			case '\xd6',
			     '\xd5':      string[i] = 145;
			case '\xd9':      string[i] = 146;
			case '\xda':      string[i] = 147;
			case '\xdb':      string[i] = 148;
			case '\xdc':      string[i] = 149;
			case '\xe0':      string[i] = 151;
			case '\xe1':      string[i] = 152;
			case '\xe2':      string[i] = 153;
			case '\xe4',
			     '\xe3':      string[i] = 154;
			case '\xe7':      string[i] = 156;
			case '\xe8':      string[i] = 157;
			case '\xe9':      string[i] = 158;
			case '\xea':      string[i] = 159;
			case '\xeb':      string[i] = 160;
			case '\xec':      string[i] = 161;
			case '\xed':      string[i] = 162;
			case '\xee':      string[i] = 163;
			case '\xef':      string[i] = 164;
			case '\xf2':      string[i] = 165;
			case '\xf3':      string[i] = 166;
			case '\xf4':      string[i] = 167;
			case '\xf6',
			     '\xf5':      string[i] = 168;
			case '\xf9':      string[i] = 169;
			case '\xfa':      string[i] = 170;
			case '\xfb':      string[i] = 171;
			case '\xfc':      string[i] = 172;
			case '\xd1':      string[i] = 173;
			case '\xf1':      string[i] = 174;
			case '\xbf':      string[i] = 175;
			case '`':         string[i] = 177;
			default:          string[i] = text[i];
		}
	}
	string[len] = EOS;
	return len;
}

/**
 *   Y88b        888 88888888888                                                    888
 *    Y88b       888     888                                                        888
 *     Y88b      888     888                                                        888
 *      Y88b     888     888   .d88b.  888  888  888 888d888 8888b.  888  888  888 .d8888b
 *      d88P     888     888  d8P  Y8b 888  888  888 888P"      "88b 888  888  888 88K
 *     d88P      888     888  88888888 888  888  888 888    .d888888 888  888  888 "Y8888b.
 *    d88P       888     888  Y8b.     Y88b 888 d88P 888    888  888 Y88b 888 d88P      X88
 *   d88P        888     888   "Y8888   "Y8888888P"  888    "Y888888  "Y8888888P"   88888P'
 */

// SetString actualiza el texto visible. Solo el estilo y el modelo requieren otro Show.
static stock Internal_MenuVisible(playerid, E_MENU_TD:slot, bool:visible, bool:refresh = false)
{
	if(!refresh && g_MenuVisible[playerid][slot] == visible) return 0;
	new PlayerText:td = g_MenuTD[playerid][g_MenuTDID[playerid][slot]];
	if(visible) PlayerTextDrawShow(playerid, td);
	else PlayerTextDrawHide(playerid, td);
	g_MenuVisible[playerid][slot] = visible;
	return 1;
}

// Actualiza la info box y el panel de visualizacion del item seleccionado.
// Muestra/oculta la info box y escala la caja al numero real de lineas de texto.
// Muestra/oculta el panel de modelo 3D segun si el item tiene modelid != -1.
// Parametros:
//   playerid - ID del jugador
// Cache only the properties sent to the current player's preview TD.
#if MENU_PREVIEW_CACHE
static nmLastModel[MAX_PLAYERS][E_MENU_MODEL_DATA];
static bool:nmModelValid[MAX_PLAYERS];
#endif
#if MENU_PREVIEW_DELAY > 0
static bool:nmWaiting[MAX_PLAYERS];
static nmSince[MAX_PLAYERS], nmTarget[MAX_PLAYERS], nmSession[MAX_PLAYERS], nmTicket[MAX_PLAYERS];
static nmClock, nmPending;
#endif

static stock NM_CancelPreview(p)
{
    #if MENU_PREVIEW_DELAY > 0
        if(nmWaiting[p])
        {
            nmWaiting[p] = false;
            if(--nmPending == 0)
            {
                KillTimer(nmClock);
                nmClock = 0;
            }
        }
    #else
        #pragma unused p
    #endif
}

static stock NM_Reset(p)
{
    NM_CancelPreview(p);
    #if MENU_PREVIEW_DELAY > 0
        nmSession[p]++;
    #endif
    #if MENU_PREVIEW_CACHE
        nmModelValid[p] = false;
    #endif
    #if MENU_DYNAMIC_MEMORY
        NM_Release(p);
    #endif
}

static stock bool:NM_Matches(p, const row[E_MENU_MODEL_DATA])
{
    #if MENU_PREVIEW_CACHE
        if(!nmModelValid[p]) return false;
        for(new i; i <= _:E_MENU_MODEL_COLOR2; i++)
            if(nmLastModel[p][i] != row[i]) return false;
        return true;
    #else
        #pragma unused p, row
        return false;
    #endif
}

static stock NM_ApplyPreview(p, const row[E_MENU_MODEL_DATA])
{
    new PlayerText:td = g_MenuTD[p][g_MenuTDID[p][E_MENU_TD_MDL_PREVIEW]];
    if(!NM_Matches(p, row))
    {
        PlayerTextDrawSetPreviewModel(p, td, row[E_MENU_MODEL_ID]);
        PlayerTextDrawSetPreviewRot(p, td, row[E_MENU_MODEL_RX], row[E_MENU_MODEL_RY], row[E_MENU_MODEL_RZ], row[E_MENU_MODEL_ZOOM]);
        PlayerTextDrawSetPreviewVehCol(p, td, row[E_MENU_MODEL_COLOR1], row[E_MENU_MODEL_COLOR2]);
        #if MENU_PREVIEW_CACHE
            nmLastModel[p] = row;
            nmModelValid[p] = true;
        #endif
        Internal_MenuVisible(p, E_MENU_TD_MDL_PREVIEW, true, true);
    }
    else Internal_MenuVisible(p, E_MENU_TD_MDL_PREVIEW, true);
}

#if MENU_PREVIEW_DELAY > 0
forward NM_PreviewTick();
public NM_PreviewTick()
{
    new now = GetTickCount();
    for(new p; p < MAX_PLAYERS && nmPending; p++)
    {
        if(!nmWaiting[p] || now - nmSince[p] < MENU_PREVIEW_DELAY) continue;
        NM_CancelPreview(p);
        if(nmTicket[p] != nmSession[p] || !g_MenuRows[p] || !IsPlayerConnected(p)) continue;
        if(nmTarget[p] != g_MenuRenderedItem[p] || nmTarget[p] >= g_MenuRenderedTotal[p]) continue;
        new row[E_MENU_MODEL_DATA];
        NM_Read(p, nmTarget[p], row);
        if(row[E_MENU_MODEL_ID] != -1) NM_ApplyPreview(p, row);
    }
    return 1;
}
#endif

static stock NM_RequestPreview(p, idx, const row[E_MENU_MODEL_DATA])
{
    #if MENU_PREVIEW_DELAY > 0
        if(g_MenuRenderedItem[p] >= 0 && !NM_Matches(p, row))
        {
            Internal_MenuVisible(p, E_MENU_TD_MDL_PREVIEW, false);
            if(!nmClock) nmClock = SetTimer("NM_PreviewTick", 25, true);
            if(nmClock)
            {
                if(!nmWaiting[p]) nmPending++;
                nmWaiting[p] = true;
                nmTarget[p] = idx;
                nmTicket[p] = nmSession[p];
                nmSince[p] = GetTickCount();
                return 1;
            }
        }
    #else
        #pragma unused idx
    #endif
    NM_CancelPreview(p);
    NM_ApplyPreview(p, row);
    return 1;
}


static stock Internal_UpdateListitemInfo(playerid)
{
	new listitemid = (MenuInfo::E_PLAYER_MENU_LISTITEM[playerid] + (MenuInfo::E_PLAYER_MENU_PAGE[playerid] * MENU_MAX_LISTITEMS_PERPAGE));

	// --- Info box del item ---
	new row[E_MENU_MODEL_DATA], string[MENU_MAX_LISTITEM_SIZE];
	NM_Read(playerid, listitemid, row);
	if(NM_String(playerid, listitemid, NM_INFO, string))
	{
		new lines = GetMenuInfoLineCount(string);
		PlayerTextDrawLetterSize(playerid, g_MenuTD[playerid][g_MenuTDID[playerid][E_MENU_TD_INFO_BOX]], 0.0, float(lines));

		Internal_MenuVisible(playerid, E_MENU_TD_INFO_BOX, true, true);
		Internal_MenuVisible(playerid, E_MENU_TD_INFO_ICON, true);
		Internal_LatinoText(string, string);
		PlayerTextDrawSetString(playerid, g_MenuTD[playerid][g_MenuTDID[playerid][E_MENU_TD_INFO_TEXT]], string);
		Internal_MenuVisible(playerid, E_MENU_TD_INFO_TEXT, true);
	}
	else
	{
		Internal_MenuVisible(playerid, E_MENU_TD_INFO_BOX, false);
		Internal_MenuVisible(playerid, E_MENU_TD_INFO_ICON, false);
		Internal_MenuVisible(playerid, E_MENU_TD_INFO_TEXT, false);
	}

	// --- Panel de visualizacion de modelo ---
	if(row[E_MENU_MODEL_ID] != -1)
	{
		// Nombre del item en el panel
		new itemName[MENU_MAX_LISTITEM_SIZE];
		NM_String(playerid, listitemid, NM_TEXT, itemName);
		Internal_LatinoText(itemName, itemName);
		PlayerTextDrawSetString(playerid, g_MenuTD[playerid][g_MenuTDID[playerid][E_MENU_TD_MDL_ITEM_NAME]], itemName);

		// Mostrar panel
		Internal_MenuVisible(playerid, E_MENU_TD_MDL_CAPTION_BOX, true);
		Internal_MenuVisible(playerid, E_MENU_TD_MDL_CAPTION_TITLE, true);
		Internal_MenuVisible(playerid, E_MENU_TD_MDL_BG, true);
		Internal_MenuVisible(playerid, E_MENU_TD_MDL_ITEM_NAME, true);
		NM_RequestPreview(playerid, listitemid, row);

		// Descripcion del objeto (opcional)
		new modelInfo[MENU_MAX_LISTITEM_SIZE];
		if(NM_String(playerid, listitemid, NM_DETAILS, modelInfo))
		{
			new mdlLines = GetMenuInfoLineCount(modelInfo);
			PlayerTextDrawLetterSize(playerid, g_MenuTD[playerid][g_MenuTDID[playerid][E_MENU_TD_MDL_INFO_BOX]], 0.0, float(mdlLines));

			Internal_LatinoText(modelInfo, modelInfo);
			PlayerTextDrawSetString(playerid, g_MenuTD[playerid][g_MenuTDID[playerid][E_MENU_TD_MDL_INFO_TEXT]], modelInfo);
			Internal_MenuVisible(playerid, E_MENU_TD_MDL_INFO_BOX, true, true);
			Internal_MenuVisible(playerid, E_MENU_TD_MDL_INFO_ICON, true);
			Internal_MenuVisible(playerid, E_MENU_TD_MDL_INFO_TEXT, true);
		}
		else
		{
			Internal_MenuVisible(playerid, E_MENU_TD_MDL_INFO_BOX, false);
			Internal_MenuVisible(playerid, E_MENU_TD_MDL_INFO_ICON, false);
			Internal_MenuVisible(playerid, E_MENU_TD_MDL_INFO_TEXT, false);
		}
	}
	else
	{
		// Sin modelo: ocultar todo el panel
		NM_CancelPreview(playerid);
		Internal_MenuVisible(playerid, E_MENU_TD_MDL_CAPTION_BOX, false);
		Internal_MenuVisible(playerid, E_MENU_TD_MDL_CAPTION_TITLE, false);
		Internal_MenuVisible(playerid, E_MENU_TD_MDL_BG, false);
		Internal_MenuVisible(playerid, E_MENU_TD_MDL_ITEM_NAME, false);
		Internal_MenuVisible(playerid, E_MENU_TD_MDL_PREVIEW, false);
		Internal_MenuVisible(playerid, E_MENU_TD_MDL_INFO_BOX, false);
		Internal_MenuVisible(playerid, E_MENU_TD_MDL_INFO_ICON, false);
		Internal_MenuVisible(playerid, E_MENU_TD_MDL_INFO_TEXT, false);
	}
}

// Solo cambian las coordenadas si cambia la altura o aparece la barra.
static stock Internal_ResizeDynamicTDs(playerid)
{
	new totalItems = MenuInfo::E_PLAYER_MENU_TOTAL_LISTITEMS[playerid];
	new itemsInPage = totalItems - MenuInfo::E_PLAYER_MENU_PAGE[playerid] * MENU_MAX_LISTITEMS_PERPAGE;
	if(itemsInPage > MENU_MAX_LISTITEMS_PERPAGE) itemsInPage = MENU_MAX_LISTITEMS_PERPAGE;
	if(g_MenuRows[playerid] == itemsInPage &&
		(g_MenuRenderedTotal[playerid] > MENU_MAX_LISTITEMS_PERPAGE) == (totalItems > MENU_MAX_LISTITEMS_PERPAGE))
		return 0;

	g_MenuRows[playerid] = itemsInPage;
	for(new E_MENU_TD:i = E_MENU_TD_INFO_BOX; i <= E_MENU_TD_PREV_PAGE; i++)
		g_MenuVisible[playerid][i] = false;

	// Destruir todos los TDs dinamicos anteriores
	for(new i = g_MenuTDDynamicStart[playerid]; i < g_MenuTDCount[playerid]; i++)
		PlayerTextDrawDestroy(playerid, g_MenuTD[playerid][i]);
	g_MenuTDCount[playerid] = g_MenuTDDynamicStart[playerid];

	// Posiciones clave calculadas dinamicamente
	new
		Float:listY       = 150.0,
		// LetterSize Y correcto: n*4/3 (sin el -1/3 de la formula anterior)
		// navBarY usa n*MENU_ITEM_PADDING que es exactamente consistente con el factor 9.0
		// Float:letterSizeY = (float(itemsInPage) * 4.0) / 3.0,
		Float:navBarY     = listY + (float(itemsInPage) * MENU_ITEM_PADDING),
		Float:infoY       = navBarY + 14.0;

	if(totalItems <= MENU_MAX_LISTITEMS_PERPAGE) infoY -= 12.0;

	// [5] Fondo de la lista de items - altura dinamica
	// Formula calibrada: (n * 4.0 - 1.0) / 3.0  ?  n=1:1.0, n=3:3.67, n=10:13.0
	g_MenuTD[playerid][g_MenuTDCount[playerid]] = CreatePlayerTextDraw(playerid, 496.0, listY, "_box_");
	PlayerTextDrawBackgroundColor(playerid, g_MenuTD[playerid][g_MenuTDCount[playerid]], 0);
	PlayerTextDrawFont(playerid,            g_MenuTD[playerid][g_MenuTDCount[playerid]], 1);
	PlayerTextDrawLetterSize(playerid,      g_MenuTD[playerid][g_MenuTDCount[playerid]], 0.0, (float(itemsInPage) * 4.0 - 1.0) / 3.0);
	PlayerTextDrawColor(playerid,           g_MenuTD[playerid][g_MenuTDCount[playerid]], -1);
	PlayerTextDrawSetOutline(playerid,      g_MenuTD[playerid][g_MenuTDCount[playerid]], 0);
	PlayerTextDrawSetProportional(playerid, g_MenuTD[playerid][g_MenuTDCount[playerid]], true);
	PlayerTextDrawSetShadow(playerid,       g_MenuTD[playerid][g_MenuTDCount[playerid]], 1);
	PlayerTextDrawUseBox(playerid,          g_MenuTD[playerid][g_MenuTDCount[playerid]], true);
	PlayerTextDrawBoxColor(playerid,        g_MenuTD[playerid][g_MenuTDCount[playerid]], 128);
	PlayerTextDrawTextSize(playerid,        g_MenuTD[playerid][g_MenuTDCount[playerid]], 618.0, 0.0);
	PlayerTextDrawSetSelectable(playerid,   g_MenuTD[playerid][g_MenuTDCount[playerid]], false);
	PlayerTextDrawShow(playerid,            g_MenuTD[playerid][g_MenuTDCount[playerid]++]);

	// [6..6+N] Slots de items - solo los que caben en la pagina
	for(new i; i < g_MenuRows[playerid]; i++)
	{
		g_MenuTD[playerid][g_MenuTDCount[playerid]] = CreatePlayerTextDraw(playerid, 496.0, (listY + (MENU_ITEM_PADDING * float(i))), "_");
		PlayerTextDrawBackgroundColor(playerid, g_MenuTD[playerid][g_MenuTDCount[playerid]], 0);
		PlayerTextDrawFont(playerid,            g_MenuTD[playerid][g_MenuTDCount[playerid]], 1);
		PlayerTextDrawLetterSize(playerid,      g_MenuTD[playerid][g_MenuTDCount[playerid]], 0.2, 1.0);
		PlayerTextDrawColor(playerid,           g_MenuTD[playerid][g_MenuTDCount[playerid]], -1);
		PlayerTextDrawSetOutline(playerid,      g_MenuTD[playerid][g_MenuTDCount[playerid]], 0);
		PlayerTextDrawSetProportional(playerid, g_MenuTD[playerid][g_MenuTDCount[playerid]], true);
		PlayerTextDrawSetShadow(playerid,       g_MenuTD[playerid][g_MenuTDCount[playerid]], 1);
		PlayerTextDrawUseBox(playerid,          g_MenuTD[playerid][g_MenuTDCount[playerid]], true);
		PlayerTextDrawBoxColor(playerid,        g_MenuTD[playerid][g_MenuTDCount[playerid]], 0x00000000);
		PlayerTextDrawTextSize(playerid,        g_MenuTD[playerid][g_MenuTDCount[playerid]], 618.0, 10.0);
		PlayerTextDrawSetSelectable(playerid,   g_MenuTD[playerid][g_MenuTDCount[playerid]], g_MenuSelectable[playerid]);
		g_MenuTDID[playerid][E_MENU_TD_LISTITEMS][i] = g_MenuTDCount[playerid]++;
	}

	// [N+1] Caja de informacion - Y dinamica
	g_MenuTD[playerid][g_MenuTDCount[playerid]] = CreatePlayerTextDraw(playerid, 496.0, infoY, "_box_");
	PlayerTextDrawBackgroundColor(playerid, g_MenuTD[playerid][g_MenuTDCount[playerid]], 128);
	PlayerTextDrawFont(playerid,            g_MenuTD[playerid][g_MenuTDCount[playerid]], 1);
	PlayerTextDrawLetterSize(playerid,      g_MenuTD[playerid][g_MenuTDCount[playerid]], 0.0, 1.0);
	PlayerTextDrawColor(playerid,           g_MenuTD[playerid][g_MenuTDCount[playerid]], -1);
	PlayerTextDrawSetOutline(playerid,      g_MenuTD[playerid][g_MenuTDCount[playerid]], 0);
	PlayerTextDrawSetProportional(playerid, g_MenuTD[playerid][g_MenuTDCount[playerid]], true);
	PlayerTextDrawSetShadow(playerid,       g_MenuTD[playerid][g_MenuTDCount[playerid]], 1);
	PlayerTextDrawUseBox(playerid,          g_MenuTD[playerid][g_MenuTDCount[playerid]], true);
	PlayerTextDrawBoxColor(playerid,        g_MenuTD[playerid][g_MenuTDCount[playerid]], 128);
	PlayerTextDrawTextSize(playerid,        g_MenuTD[playerid][g_MenuTDCount[playerid]], 618.0, 0.0);
	PlayerTextDrawSetSelectable(playerid,   g_MenuTD[playerid][g_MenuTDCount[playerid]], false);
	g_MenuTDID[playerid][E_MENU_TD_INFO_BOX] = g_MenuTDCount[playerid]++;

	// [N+2] Icono info - Y dinamica
	g_MenuTD[playerid][g_MenuTDCount[playerid]] = CreatePlayerTextDraw(playerid, 496.0, infoY, "LD_CHAT:badchat");
	PlayerTextDrawBackgroundColor(playerid, g_MenuTD[playerid][g_MenuTDCount[playerid]], 0);
	PlayerTextDrawFont(playerid,            g_MenuTD[playerid][g_MenuTDCount[playerid]], 4);
	PlayerTextDrawLetterSize(playerid,      g_MenuTD[playerid][g_MenuTDCount[playerid]], 0.159, 0.899);
	PlayerTextDrawColor(playerid,           g_MenuTD[playerid][g_MenuTDCount[playerid]], -1);
	PlayerTextDrawSetOutline(playerid,      g_MenuTD[playerid][g_MenuTDCount[playerid]], 0);
	PlayerTextDrawSetProportional(playerid, g_MenuTD[playerid][g_MenuTDCount[playerid]], true);
	PlayerTextDrawSetShadow(playerid,       g_MenuTD[playerid][g_MenuTDCount[playerid]], 1);
	PlayerTextDrawUseBox(playerid,          g_MenuTD[playerid][g_MenuTDCount[playerid]], true);
	PlayerTextDrawBoxColor(playerid,        g_MenuTD[playerid][g_MenuTDCount[playerid]], 0);
	PlayerTextDrawTextSize(playerid,        g_MenuTD[playerid][g_MenuTDCount[playerid]], 10.0, 10.0);
	PlayerTextDrawSetSelectable(playerid,   g_MenuTD[playerid][g_MenuTDCount[playerid]], false);
	g_MenuTDID[playerid][E_MENU_TD_INFO_ICON] = g_MenuTDCount[playerid]++;

	// [N+3] Texto info - Y dinamica
	g_MenuTD[playerid][g_MenuTDCount[playerid]] = CreatePlayerTextDraw(playerid, 508.0, infoY, "...");
	PlayerTextDrawBackgroundColor(playerid, g_MenuTD[playerid][g_MenuTDCount[playerid]], 0);
	PlayerTextDrawFont(playerid,            g_MenuTD[playerid][g_MenuTDCount[playerid]], 1);
	PlayerTextDrawLetterSize(playerid,      g_MenuTD[playerid][g_MenuTDCount[playerid]], 0.18, 1.0);
	PlayerTextDrawColor(playerid,           g_MenuTD[playerid][g_MenuTDCount[playerid]], -1);
	PlayerTextDrawSetOutline(playerid,      g_MenuTD[playerid][g_MenuTDCount[playerid]], 0);
	PlayerTextDrawSetProportional(playerid, g_MenuTD[playerid][g_MenuTDCount[playerid]], true);
	PlayerTextDrawSetShadow(playerid,       g_MenuTD[playerid][g_MenuTDCount[playerid]], 0);
	PlayerTextDrawUseBox(playerid,          g_MenuTD[playerid][g_MenuTDCount[playerid]], true);
	PlayerTextDrawBoxColor(playerid,        g_MenuTD[playerid][g_MenuTDCount[playerid]], 0);
	PlayerTextDrawTextSize(playerid,        g_MenuTD[playerid][g_MenuTDCount[playerid]], 616.0, 0.0);
	PlayerTextDrawSetSelectable(playerid,   g_MenuTD[playerid][g_MenuTDCount[playerid]], false);
	g_MenuTDID[playerid][E_MENU_TD_INFO_TEXT] = g_MenuTDCount[playerid]++;

	// [N+4] Barra de fondo de navegacion - mismo color que captionBoxColor
	g_MenuTD[playerid][g_MenuTDCount[playerid]] = CreatePlayerTextDraw(playerid, 496.0, navBarY, "_box_");
	PlayerTextDrawBackgroundColor(playerid, g_MenuTD[playerid][g_MenuTDCount[playerid]], 128);
	PlayerTextDrawFont(playerid,            g_MenuTD[playerid][g_MenuTDCount[playerid]], 1);
	PlayerTextDrawLetterSize(playerid,      g_MenuTD[playerid][g_MenuTDCount[playerid]], 0.0, 1.0);
	PlayerTextDrawColor(playerid,           g_MenuTD[playerid][g_MenuTDCount[playerid]], -1);
	PlayerTextDrawSetOutline(playerid,      g_MenuTD[playerid][g_MenuTDCount[playerid]], 0);
	PlayerTextDrawSetProportional(playerid, g_MenuTD[playerid][g_MenuTDCount[playerid]], true);
	PlayerTextDrawSetShadow(playerid,       g_MenuTD[playerid][g_MenuTDCount[playerid]], 1);
	PlayerTextDrawUseBox(playerid,          g_MenuTD[playerid][g_MenuTDCount[playerid]], true);
	PlayerTextDrawBoxColor(playerid,        g_MenuTD[playerid][g_MenuTDCount[playerid]], MenuInfo::E_PLAYER_MENU_CAPTION_BOX_COLOR[playerid]);
	PlayerTextDrawTextSize(playerid,        g_MenuTD[playerid][g_MenuTDCount[playerid]], 618.0, 0.0);
	PlayerTextDrawSetSelectable(playerid,   g_MenuTD[playerid][g_MenuTDCount[playerid]], false);
	// Oculto por defecto, Internal_UpdateListitems lo muestra si hay mas de una pagina
	g_MenuTDID[playerid][E_MENU_TD_NAV_BAR] = g_MenuTDCount[playerid]++;

	// [N+5] Boton "<< Anterior"
	new prevBtnText[MENU_MAX_LISTITEM_SIZE];
	format(prevBtnText, MENU_MAX_LISTITEM_SIZE, "%s", MenuInfo::E_PLAYER_MENU_BACK_BTN[playerid]);
	Internal_LatinoText(prevBtnText, prevBtnText);
	g_MenuTD[playerid][g_MenuTDCount[playerid]] = CreatePlayerTextDraw(playerid, 528.0, navBarY, prevBtnText);
	PlayerTextDrawAlignment(playerid,       g_MenuTD[playerid][g_MenuTDCount[playerid]], 2);
	PlayerTextDrawBackgroundColor(playerid, g_MenuTD[playerid][g_MenuTDCount[playerid]], 200);
	PlayerTextDrawFont(playerid,            g_MenuTD[playerid][g_MenuTDCount[playerid]], 1);
	PlayerTextDrawLetterSize(playerid,      g_MenuTD[playerid][g_MenuTDCount[playerid]], 0.18, 1.0);
	PlayerTextDrawColor(playerid,           g_MenuTD[playerid][g_MenuTDCount[playerid]], -1);
	PlayerTextDrawSetOutline(playerid,      g_MenuTD[playerid][g_MenuTDCount[playerid]], 0);
	PlayerTextDrawSetProportional(playerid, g_MenuTD[playerid][g_MenuTDCount[playerid]], true);
	PlayerTextDrawSetShadow(playerid,       g_MenuTD[playerid][g_MenuTDCount[playerid]], 0);
	PlayerTextDrawTextSize(playerid,        g_MenuTD[playerid][g_MenuTDCount[playerid]], 10.0, 60.0);
	PlayerTextDrawSetSelectable(playerid,   g_MenuTD[playerid][g_MenuTDCount[playerid]], g_MenuSelectable[playerid]);
	g_MenuTDID[playerid][E_MENU_TD_PREV_PAGE] = g_MenuTDCount[playerid]++;

	// [N+6] Boton "Siguiente >>"
	new nextBtnText[MENU_MAX_LISTITEM_SIZE];
	format(nextBtnText, MENU_MAX_LISTITEM_SIZE, "%s", MenuInfo::E_PLAYER_MENU_NEXT_BTN[playerid]);
	Internal_LatinoText(nextBtnText, nextBtnText);
	g_MenuTD[playerid][g_MenuTDCount[playerid]] = CreatePlayerTextDraw(playerid, 585.0, navBarY, nextBtnText);
	PlayerTextDrawAlignment(playerid,       g_MenuTD[playerid][g_MenuTDCount[playerid]], 2);
	PlayerTextDrawBackgroundColor(playerid, g_MenuTD[playerid][g_MenuTDCount[playerid]], 200);
	PlayerTextDrawFont(playerid,            g_MenuTD[playerid][g_MenuTDCount[playerid]], 1);
	PlayerTextDrawLetterSize(playerid,      g_MenuTD[playerid][g_MenuTDCount[playerid]], 0.18, 1.0);
	PlayerTextDrawColor(playerid,           g_MenuTD[playerid][g_MenuTDCount[playerid]], -1);
	PlayerTextDrawSetOutline(playerid,      g_MenuTD[playerid][g_MenuTDCount[playerid]], 0);
	PlayerTextDrawSetProportional(playerid, g_MenuTD[playerid][g_MenuTDCount[playerid]], true);
	PlayerTextDrawSetShadow(playerid,       g_MenuTD[playerid][g_MenuTDCount[playerid]], 0);
	PlayerTextDrawTextSize(playerid,        g_MenuTD[playerid][g_MenuTDCount[playerid]], 10.0, 60.0);
	PlayerTextDrawSetSelectable(playerid,   g_MenuTD[playerid][g_MenuTDCount[playerid]], g_MenuSelectable[playerid]);
	g_MenuTDID[playerid][E_MENU_TD_NEXT_PAGE] = g_MenuTDCount[playerid]++;
	return 1;
}

static stock Internal_UpdateListitems(playerid)
{
	new total = MenuInfo::E_PLAYER_MENU_TOTAL_LISTITEMS[playerid];
	new selected = MenuInfo::E_PLAYER_MENU_LISTITEM[playerid];
	new page = MenuInfo::E_PLAYER_MENU_PAGE[playerid];
	new current = page * MENU_MAX_LISTITEMS_PERPAGE + selected;
	new previous = g_MenuRenderedItem[playerid];
	if(previous == current && g_MenuRenderedTotal[playerid] == total) return 0;

	new resized = Internal_ResizeDynamicTDs(playerid);
	new bool:reload = (resized || previous / MENU_MAX_LISTITEMS_PERPAGE != page);
	new string[MENU_MAX_LISTITEM_SIZE];
	format(string, sizeof string, "%i/%i", current + 1, total);
	PlayerTextDrawSetString(playerid, g_MenuTD[playerid][g_MenuTDID[playerid][E_MENU_TD_LISTITEM_COUNT]], string);

	// En la misma pagina solo cambia el estilo de la fila anterior y la nueva.
	for(new i; i < g_MenuRows[playerid]; i++)
	{
		if(!reload && i != selected && i != previous % MENU_MAX_LISTITEMS_PERPAGE) continue;
		if(i == MenuInfo::E_PLAYER_MENU_LISTITEM[playerid])
		{
			PlayerTextDrawColor(playerid,    g_MenuTD[playerid][g_MenuTDID[playerid][E_MENU_TD_LISTITEMS][i]], 200);
			PlayerTextDrawBoxColor(playerid, g_MenuTD[playerid][g_MenuTDID[playerid][E_MENU_TD_LISTITEMS][i]], 0xFFFFFF80);
		}
		else
		{
			PlayerTextDrawColor(playerid,    g_MenuTD[playerid][g_MenuTDID[playerid][E_MENU_TD_LISTITEMS][i]], -1);
			PlayerTextDrawBoxColor(playerid, g_MenuTD[playerid][g_MenuTDID[playerid][E_MENU_TD_LISTITEMS][i]], 0x00000000);
		}

		new PlayerText:row = g_MenuTD[playerid][g_MenuTDID[playerid][E_MENU_TD_LISTITEMS][i]];
		if(reload)
		{
			NM_String(playerid, page * MENU_MAX_LISTITEMS_PERPAGE + i, NM_TEXT, string);
			Internal_LatinoText(string, string);
			PlayerTextDrawSetString(playerid, row, string);
		}
		PlayerTextDrawShow(playerid, row);
	}

	if(resized || previous != current) Internal_UpdateListitemInfo(playerid);
	Internal_MenuVisible(playerid, E_MENU_TD_NAV_BAR, total > MENU_MAX_LISTITEMS_PERPAGE);
	Internal_MenuVisible(playerid, E_MENU_TD_NEXT_PAGE, (page + 1) * MENU_MAX_LISTITEMS_PERPAGE < total);
	Internal_MenuVisible(playerid, E_MENU_TD_PREV_PAGE, page > 0);
	g_MenuRenderedItem[playerid] = current;
	g_MenuRenderedTotal[playerid] = total;
	return 1;
}

// Destruye todos los textdraws del menu y limpia el estado del jugador.
// Restaura movimiento y cancela el cursor.
// Parametros:
//   playerid - ID del jugador
static stock Internal_DestroyMenu(playerid)
{
	NM_Reset(playerid);
	for(new i; i < g_MenuTDCount[playerid]; i++)
		PlayerTextDrawDestroy(playerid, g_MenuTD[playerid][i]);

	g_MenuTDCount[playerid]                = 0;
	MenuInfo::E_PLAYER_MENU_ID[playerid][0] = EOS;

	// Cada alta sobrescribe sus datos. No recorrer toda la capacidad al cerrar.
	g_MenuRows[playerid] = 0;

	TogglePlayerControllable(playerid, true);
	if(g_MenuSelectable[playerid]) CancelSelectTextDraw(playerid);
	g_MenuSelectable[playerid] = false;
}

/**
 *   Y88b        8888888888                              8888888          888                                      888
 *    Y88b       888                                       888            888                                      888
 *     Y88b      888                                       888            888                                      888
 *      Y88b     8888888 888  888 88888b.   .d8888b        888   88888b.  888888 .d88b.  888d888 88888b.   8888b.  888
 *      d88P     888     888  888 888 "88b d88P"           888   888 "88b 888   d8P  Y8b 888P"   888 "88b     "88b 888
 *     d88P      888     888  888 888  888 888             888   888  888 888   88888888 888     888  888 .d888888 888
 *    d88P       888     Y88b 888 888  888 Y88b.           888   888  888 Y88b. Y8b.     888     888  888 888  888 888
 *   d88P        888      "Y88888 888  888  "Y8888P      8888888 888  888  "Y888 "Y8888  888     888  888 "Y888888 888
 *
 *       .d8888b.  888                         88888888888                888      888888b.
 *      d88P  Y88b 888                             888                    888      888  "88b
 *      Y88b.      888                             888                    888      888  .88P
 *       "Y888b.   88888b.   .d88b.  888  888  888 888   8888b.  .d8888b  888  888 8888888K.   8888b.  888d888
 *          "Y88b. 888 "88b d88""88b 888  888  888 888      "88b 88K      888 .88P 888  "Y88b     "88b 888P"
 *            "888 888  888 888  888 888  888  888 888  .d888888 "Y8888b. 888888K  888    888 .d888888 888
 *      Y88b  d88P 888  888 Y88..88P Y88b 888 d88P 888  888  888      X88 888 "88b 888   d88P 888  888 888
 *       "Y8888P"  888  888  "Y88P"   "Y8888888P"  888  "Y888888  88888P' 888  888 8888888P"  "Y888888 888
 */

/*
	ShowPlayerMenu
	Abre un menu de TextDraws navegable. Bloquea el movimiento del jugador.
	Crea los TDs con tamano maximo desde el inicio para evitar parpadeo.

	Parametros:
		playerid         - ID del jugador
		menuid[]         - Nombre del callback sin el prefijo "menu_"
		caption[]        - Titulo del menu
		type[]           - Subtitulo/tipo (default "Opciones")
		captionTextColor - Color del texto del titulo (default 0xB1B1B1FF)
		captionBoxColor  - Color del fondo del caption (default 0x1B1B1BFF)
		nextbutton[]     - Texto boton siguiente pagina (default "Siguiente >>")
		backbutton[]     - Texto boton pagina anterior (default "<< Anterior")

	Retorna:
		1 si se creo correctamente
		0 si playerid es invalido

	Nota:
		Despues de ShowPlayerMenu, agregar items con AddPlayerMenuItemModel y
		llamar FinalizePlayerMenu al final. El callback se declara con la macro
		MENU: y recibe (playerid, response, listitem).

	Ejemplo:
		ShowPlayerMenu(playerid, miMenu, "Tienda", .type = "COMPRAR", .captionBoxColor = 0xAC3E36BB);
		AddPlayerMenuItemModel(playerid, "Hamburguesa", "Restaura 50HP");
		AddPlayerMenuItemModel(playerid, "AK-47", "", 355, .rz = -45.0);
		FinalizePlayerMenu(playerid);
*/

/*
stock ShowPlayerMenu(playerid, const menuid[], const caption[], const type[] = "Opciones", captionTextColor = 0x1B1B1BFF, captionBoxColor = 0xAC3E36BB, const nextbutton[] = "Siguiente >>", const backbutton[] = "<< Anterior")
*/

#define ShowPlayerMenu(%0,%1, \
	Internal_ShowPlayerMenu(%0, #%1,

stock Internal_ShowPlayerMenu(playerid, const menuid[], const caption[], const type[] = MENU_DEFAULT_TYPE, captionTextColor = 0xB1B1B1FF, captionBoxColor = 0x1B1B1BFF, const nextbutton[] = MENU_DEFAULT_NEXT, const backbutton[] = MENU_DEFAULT_BACK)
{
	if(playerid < 0 || playerid >= MAX_PLAYERS) return 0;

	NM_Reset(playerid);
	// Destroy any previously active menu (each added item overwrites its own data)
	for(new i; i < g_MenuTDCount[playerid]; i++)
	{
		PlayerTextDrawDestroy(playerid, g_MenuTD[playerid][i]);
	}
	g_MenuTDCount[playerid] = 0;
	g_MenuRows[playerid] = 0;

	new headerText[1024];
	// [0] Fondo del caption
	g_MenuTD[playerid][g_MenuTDCount[playerid]] = CreatePlayerTextDraw(playerid, 496.0, 106.0, "_box_");
	PlayerTextDrawBackgroundColor(playerid, g_MenuTD[playerid][g_MenuTDCount[playerid]], 128);
	PlayerTextDrawFont(playerid,            g_MenuTD[playerid][g_MenuTDCount[playerid]], 1);
	PlayerTextDrawLetterSize(playerid,      g_MenuTD[playerid][g_MenuTDCount[playerid]], 0.0, 3.0);
	PlayerTextDrawColor(playerid,           g_MenuTD[playerid][g_MenuTDCount[playerid]], -1);
	PlayerTextDrawSetOutline(playerid,      g_MenuTD[playerid][g_MenuTDCount[playerid]], 0);
	PlayerTextDrawSetProportional(playerid, g_MenuTD[playerid][g_MenuTDCount[playerid]], true);
	PlayerTextDrawSetShadow(playerid,       g_MenuTD[playerid][g_MenuTDCount[playerid]], 1);
	PlayerTextDrawUseBox(playerid,          g_MenuTD[playerid][g_MenuTDCount[playerid]], true);
	PlayerTextDrawBoxColor(playerid,        g_MenuTD[playerid][g_MenuTDCount[playerid]], captionBoxColor);
	PlayerTextDrawTextSize(playerid,        g_MenuTD[playerid][g_MenuTDCount[playerid]], 618.0, 0.0);
	PlayerTextDrawSetSelectable(playerid,   g_MenuTD[playerid][g_MenuTDCount[playerid]], false);
	PlayerTextDrawShow(playerid,            g_MenuTD[playerid][g_MenuTDCount[playerid]++]);

	// [1] Titulo del menu
	Internal_LatinoText(caption, headerText);
	g_MenuTD[playerid][g_MenuTDCount[playerid]] = CreatePlayerTextDraw(playerid, 557.0, 113.0, headerText);
	PlayerTextDrawAlignment(playerid,       g_MenuTD[playerid][g_MenuTDCount[playerid]], 2);
	PlayerTextDrawBackgroundColor(playerid, g_MenuTD[playerid][g_MenuTDCount[playerid]], 150);
	PlayerTextDrawFont(playerid,            g_MenuTD[playerid][g_MenuTDCount[playerid]], 1);
	PlayerTextDrawLetterSize(playerid,      g_MenuTD[playerid][g_MenuTDCount[playerid]], 0.3, 1.5);
	PlayerTextDrawColor(playerid,           g_MenuTD[playerid][g_MenuTDCount[playerid]], captionTextColor);
	PlayerTextDrawSetOutline(playerid,      g_MenuTD[playerid][g_MenuTDCount[playerid]], 0);
	PlayerTextDrawSetProportional(playerid, g_MenuTD[playerid][g_MenuTDCount[playerid]], true);
	PlayerTextDrawSetShadow(playerid,       g_MenuTD[playerid][g_MenuTDCount[playerid]], 0);
	PlayerTextDrawTextSize(playerid,        g_MenuTD[playerid][g_MenuTDCount[playerid]], 0.0, 122.0);
	PlayerTextDrawSetSelectable(playerid,   g_MenuTD[playerid][g_MenuTDCount[playerid]], false);
	PlayerTextDrawShow(playerid,            g_MenuTD[playerid][g_MenuTDCount[playerid]++]);

	// [2] Fondo de la barra de subtitulo
	g_MenuTD[playerid][g_MenuTDCount[playerid]] = CreatePlayerTextDraw(playerid, 496.0, 136.0, "_box");
	PlayerTextDrawBackgroundColor(playerid, g_MenuTD[playerid][g_MenuTDCount[playerid]], 0);
	PlayerTextDrawFont(playerid,            g_MenuTD[playerid][g_MenuTDCount[playerid]], 1);
	PlayerTextDrawLetterSize(playerid,      g_MenuTD[playerid][g_MenuTDCount[playerid]], 0.0, 1.0);
	PlayerTextDrawColor(playerid,           g_MenuTD[playerid][g_MenuTDCount[playerid]], 0);
	PlayerTextDrawSetOutline(playerid,      g_MenuTD[playerid][g_MenuTDCount[playerid]], 0);
	PlayerTextDrawSetProportional(playerid, g_MenuTD[playerid][g_MenuTDCount[playerid]], true);
	PlayerTextDrawSetShadow(playerid,       g_MenuTD[playerid][g_MenuTDCount[playerid]], 1);
	PlayerTextDrawUseBox(playerid,          g_MenuTD[playerid][g_MenuTDCount[playerid]], true);
	PlayerTextDrawBoxColor(playerid,        g_MenuTD[playerid][g_MenuTDCount[playerid]], 421075300);
	PlayerTextDrawTextSize(playerid,        g_MenuTD[playerid][g_MenuTDCount[playerid]], 618.0, 0.0);
	PlayerTextDrawSetSelectable(playerid,   g_MenuTD[playerid][g_MenuTDCount[playerid]], false);
	PlayerTextDrawShow(playerid,            g_MenuTD[playerid][g_MenuTDCount[playerid]++]);

	// Convertir tipo a mayusculas

	// [3] Subtitulo (tipo de menu)
	Internal_LatinoText(type, headerText);
	g_MenuTD[playerid][g_MenuTDCount[playerid]] = CreatePlayerTextDraw(playerid, 498.0, 136.0, headerText);
	PlayerTextDrawBackgroundColor(playerid, g_MenuTD[playerid][g_MenuTDCount[playerid]], 150);
	PlayerTextDrawFont(playerid,            g_MenuTD[playerid][g_MenuTDCount[playerid]], 1);
	PlayerTextDrawLetterSize(playerid,      g_MenuTD[playerid][g_MenuTDCount[playerid]], 0.2, 1.0);
	PlayerTextDrawColor(playerid,           g_MenuTD[playerid][g_MenuTDCount[playerid]], -1);
	PlayerTextDrawSetOutline(playerid,      g_MenuTD[playerid][g_MenuTDCount[playerid]], 0);
	PlayerTextDrawSetProportional(playerid, g_MenuTD[playerid][g_MenuTDCount[playerid]], true);
	PlayerTextDrawSetShadow(playerid,       g_MenuTD[playerid][g_MenuTDCount[playerid]], 0);
	PlayerTextDrawTextSize(playerid,        g_MenuTD[playerid][g_MenuTDCount[playerid]], 130.0, 0.0);
	PlayerTextDrawSetSelectable(playerid,   g_MenuTD[playerid][g_MenuTDCount[playerid]], false);
	PlayerTextDrawShow(playerid,            g_MenuTD[playerid][g_MenuTDCount[playerid]++]);

	// [4] Contador de item (X/Total), alineado a la derecha
	g_MenuTD[playerid][g_MenuTDCount[playerid]] = CreatePlayerTextDraw(playerid, 616.0, 136.0, "-/-");
	PlayerTextDrawAlignment(playerid,       g_MenuTD[playerid][g_MenuTDCount[playerid]], 3);
	PlayerTextDrawBackgroundColor(playerid, g_MenuTD[playerid][g_MenuTDCount[playerid]], 150);
	PlayerTextDrawFont(playerid,            g_MenuTD[playerid][g_MenuTDCount[playerid]], 1);
	PlayerTextDrawLetterSize(playerid,      g_MenuTD[playerid][g_MenuTDCount[playerid]], 0.2, 1.0);
	PlayerTextDrawColor(playerid,           g_MenuTD[playerid][g_MenuTDCount[playerid]], -1);
	PlayerTextDrawSetOutline(playerid,      g_MenuTD[playerid][g_MenuTDCount[playerid]], 0);
	PlayerTextDrawSetProportional(playerid, g_MenuTD[playerid][g_MenuTDCount[playerid]], true);
	PlayerTextDrawSetShadow(playerid,       g_MenuTD[playerid][g_MenuTDCount[playerid]], 0);
	PlayerTextDrawSetSelectable(playerid,   g_MenuTD[playerid][g_MenuTDCount[playerid]], false);
	PlayerTextDrawShow(playerid,            g_MenuTD[playerid][g_MenuTDCount[playerid]]);
	g_MenuTDID[playerid][E_MENU_TD_LISTITEM_COUNT] = g_MenuTDCount[playerid]++;

	// [5..12] Panel de visualizacion de modelo - estatico, oculto por defecto
	// [5] Fondo del caption del panel
	g_MenuTD[playerid][g_MenuTDCount[playerid]] = CreatePlayerTextDraw(playerid, 400.0, 106.0, "_box_");
	PlayerTextDrawBackgroundColor(playerid, g_MenuTD[playerid][g_MenuTDCount[playerid]], 128);
	PlayerTextDrawFont(playerid,            g_MenuTD[playerid][g_MenuTDCount[playerid]], 1);
	PlayerTextDrawLetterSize(playerid,      g_MenuTD[playerid][g_MenuTDCount[playerid]], 0.0, 3.0);
	PlayerTextDrawColor(playerid,           g_MenuTD[playerid][g_MenuTDCount[playerid]], -1);
	PlayerTextDrawSetOutline(playerid,      g_MenuTD[playerid][g_MenuTDCount[playerid]], 0);
	PlayerTextDrawSetProportional(playerid, g_MenuTD[playerid][g_MenuTDCount[playerid]], true);
	PlayerTextDrawSetShadow(playerid,       g_MenuTD[playerid][g_MenuTDCount[playerid]], 1);
	PlayerTextDrawUseBox(playerid,          g_MenuTD[playerid][g_MenuTDCount[playerid]], true);
	PlayerTextDrawBoxColor(playerid,        g_MenuTD[playerid][g_MenuTDCount[playerid]], captionBoxColor);
	PlayerTextDrawTextSize(playerid,        g_MenuTD[playerid][g_MenuTDCount[playerid]], 480.0, 0.0);
	PlayerTextDrawSetSelectable(playerid,   g_MenuTD[playerid][g_MenuTDCount[playerid]], false);
	g_MenuTDID[playerid][E_MENU_TD_MDL_CAPTION_BOX] = g_MenuTDCount[playerid]++;

	// [6] Titulo MENU_PREVIEW_TITLE
	g_MenuTD[playerid][g_MenuTDCount[playerid]] = CreatePlayerTextDraw(playerid, 440.0, 113.0, MENU_PREVIEW_TITLE);
	PlayerTextDrawAlignment(playerid,       g_MenuTD[playerid][g_MenuTDCount[playerid]], 2);
	PlayerTextDrawBackgroundColor(playerid, g_MenuTD[playerid][g_MenuTDCount[playerid]], 150);
	PlayerTextDrawFont(playerid,            g_MenuTD[playerid][g_MenuTDCount[playerid]], 1);
	PlayerTextDrawLetterSize(playerid,      g_MenuTD[playerid][g_MenuTDCount[playerid]], 0.3, 1.5);
	PlayerTextDrawColor(playerid,           g_MenuTD[playerid][g_MenuTDCount[playerid]], captionTextColor);
	PlayerTextDrawSetOutline(playerid,      g_MenuTD[playerid][g_MenuTDCount[playerid]], 0);
	PlayerTextDrawSetProportional(playerid, g_MenuTD[playerid][g_MenuTDCount[playerid]], true);
	PlayerTextDrawSetShadow(playerid,       g_MenuTD[playerid][g_MenuTDCount[playerid]], 0);
	PlayerTextDrawTextSize(playerid,        g_MenuTD[playerid][g_MenuTDCount[playerid]], 0.0, 80.0);
	PlayerTextDrawSetSelectable(playerid,   g_MenuTD[playerid][g_MenuTDCount[playerid]], false);
	g_MenuTDID[playerid][E_MENU_TD_MDL_CAPTION_TITLE] = g_MenuTDCount[playerid]++;

	// [7] Fondo del area del modelo
	g_MenuTD[playerid][g_MenuTDCount[playerid]] = CreatePlayerTextDraw(playerid, 400.0, 136.0, "_box_");
	PlayerTextDrawBackgroundColor(playerid, g_MenuTD[playerid][g_MenuTDCount[playerid]], 128);
	PlayerTextDrawFont(playerid,            g_MenuTD[playerid][g_MenuTDCount[playerid]], 1);
	PlayerTextDrawLetterSize(playerid,      g_MenuTD[playerid][g_MenuTDCount[playerid]], 0.0, 8.2);
	PlayerTextDrawColor(playerid,           g_MenuTD[playerid][g_MenuTDCount[playerid]], -1);
	PlayerTextDrawSetOutline(playerid,      g_MenuTD[playerid][g_MenuTDCount[playerid]], 0);
	PlayerTextDrawSetProportional(playerid, g_MenuTD[playerid][g_MenuTDCount[playerid]], true);
	PlayerTextDrawSetShadow(playerid,       g_MenuTD[playerid][g_MenuTDCount[playerid]], 1);
	PlayerTextDrawUseBox(playerid,          g_MenuTD[playerid][g_MenuTDCount[playerid]], true);
	PlayerTextDrawBoxColor(playerid,        g_MenuTD[playerid][g_MenuTDCount[playerid]], 128);
	PlayerTextDrawTextSize(playerid,        g_MenuTD[playerid][g_MenuTDCount[playerid]], 480.0, 0.0);
	PlayerTextDrawSetSelectable(playerid,   g_MenuTD[playerid][g_MenuTDCount[playerid]], false);
	g_MenuTDID[playerid][E_MENU_TD_MDL_BG] = g_MenuTDCount[playerid]++;

	// [8] Nombre del item seleccionado
	g_MenuTD[playerid][g_MenuTDCount[playerid]] = CreatePlayerTextDraw(playerid, 440.0, 138.0, "_");
	PlayerTextDrawAlignment(playerid,       g_MenuTD[playerid][g_MenuTDCount[playerid]], 2);
	PlayerTextDrawBackgroundColor(playerid, g_MenuTD[playerid][g_MenuTDCount[playerid]], 150);
	PlayerTextDrawFont(playerid,            g_MenuTD[playerid][g_MenuTDCount[playerid]], 1);
	PlayerTextDrawLetterSize(playerid,      g_MenuTD[playerid][g_MenuTDCount[playerid]], 0.18, 1.0);
	PlayerTextDrawColor(playerid,           g_MenuTD[playerid][g_MenuTDCount[playerid]], -1);
	PlayerTextDrawSetOutline(playerid,      g_MenuTD[playerid][g_MenuTDCount[playerid]], 0);
	PlayerTextDrawSetProportional(playerid, g_MenuTD[playerid][g_MenuTDCount[playerid]], true);
	PlayerTextDrawSetShadow(playerid,       g_MenuTD[playerid][g_MenuTDCount[playerid]], 0);
	PlayerTextDrawTextSize(playerid,        g_MenuTD[playerid][g_MenuTDCount[playerid]], 0.0, 80.0);
	PlayerTextDrawSetSelectable(playerid,   g_MenuTD[playerid][g_MenuTDCount[playerid]], false);
	g_MenuTDID[playerid][E_MENU_TD_MDL_ITEM_NAME] = g_MenuTDCount[playerid]++;

	// [9] Preview Font 5 del modelo
	g_MenuTD[playerid][g_MenuTDCount[playerid]] = CreatePlayerTextDraw(playerid, 410.0, 148.0, "_");
	PlayerTextDrawBackgroundColor(playerid, g_MenuTD[playerid][g_MenuTDCount[playerid]], 0);
	PlayerTextDrawFont(playerid,            g_MenuTD[playerid][g_MenuTDCount[playerid]], 5);
	PlayerTextDrawLetterSize(playerid,      g_MenuTD[playerid][g_MenuTDCount[playerid]], 0.0, 0.0);
	PlayerTextDrawColor(playerid,           g_MenuTD[playerid][g_MenuTDCount[playerid]], -1);
	PlayerTextDrawSetOutline(playerid,      g_MenuTD[playerid][g_MenuTDCount[playerid]], 0);
	PlayerTextDrawSetProportional(playerid, g_MenuTD[playerid][g_MenuTDCount[playerid]], false);
	PlayerTextDrawSetShadow(playerid,       g_MenuTD[playerid][g_MenuTDCount[playerid]], 0);
	PlayerTextDrawTextSize(playerid,        g_MenuTD[playerid][g_MenuTDCount[playerid]], 60.0, 60.0);
	PlayerTextDrawSetSelectable(playerid,   g_MenuTD[playerid][g_MenuTDCount[playerid]], false);
	g_MenuTDID[playerid][E_MENU_TD_MDL_PREVIEW] = g_MenuTDCount[playerid]++;

	// [10] Fondo de la descripcion del modelo
	g_MenuTD[playerid][g_MenuTDCount[playerid]] = CreatePlayerTextDraw(playerid, 400.0, 216.0, "_box_");
	PlayerTextDrawBackgroundColor(playerid, g_MenuTD[playerid][g_MenuTDCount[playerid]], 128);
	PlayerTextDrawFont(playerid,            g_MenuTD[playerid][g_MenuTDCount[playerid]], 1);
	PlayerTextDrawLetterSize(playerid,      g_MenuTD[playerid][g_MenuTDCount[playerid]], 0.0, 1.0);
	PlayerTextDrawColor(playerid,           g_MenuTD[playerid][g_MenuTDCount[playerid]], -1);
	PlayerTextDrawSetOutline(playerid,      g_MenuTD[playerid][g_MenuTDCount[playerid]], 0);
	PlayerTextDrawSetProportional(playerid, g_MenuTD[playerid][g_MenuTDCount[playerid]], true);
	PlayerTextDrawSetShadow(playerid,       g_MenuTD[playerid][g_MenuTDCount[playerid]], 1);
	PlayerTextDrawUseBox(playerid,          g_MenuTD[playerid][g_MenuTDCount[playerid]], true);
	PlayerTextDrawBoxColor(playerid,        g_MenuTD[playerid][g_MenuTDCount[playerid]], 128);
	PlayerTextDrawTextSize(playerid,        g_MenuTD[playerid][g_MenuTDCount[playerid]], 480.0, 0.0);
	PlayerTextDrawSetSelectable(playerid,   g_MenuTD[playerid][g_MenuTDCount[playerid]], false);
	g_MenuTDID[playerid][E_MENU_TD_MDL_INFO_BOX] = g_MenuTDCount[playerid]++;

	// [11] Icono LD_CHAT:badchat
	g_MenuTD[playerid][g_MenuTDCount[playerid]] = CreatePlayerTextDraw(playerid, 400.0, 216.0, "LD_CHAT:badchat");
	PlayerTextDrawBackgroundColor(playerid, g_MenuTD[playerid][g_MenuTDCount[playerid]], 0);
	PlayerTextDrawFont(playerid,            g_MenuTD[playerid][g_MenuTDCount[playerid]], 4);
	PlayerTextDrawLetterSize(playerid,      g_MenuTD[playerid][g_MenuTDCount[playerid]], 0.158, 0.898);
	PlayerTextDrawColor(playerid,           g_MenuTD[playerid][g_MenuTDCount[playerid]], -1);
	PlayerTextDrawSetOutline(playerid,      g_MenuTD[playerid][g_MenuTDCount[playerid]], 0);
	PlayerTextDrawSetProportional(playerid, g_MenuTD[playerid][g_MenuTDCount[playerid]], true);
	PlayerTextDrawSetShadow(playerid,       g_MenuTD[playerid][g_MenuTDCount[playerid]], 1);
	PlayerTextDrawUseBox(playerid,          g_MenuTD[playerid][g_MenuTDCount[playerid]], true);
	PlayerTextDrawBoxColor(playerid,        g_MenuTD[playerid][g_MenuTDCount[playerid]], 0);
	PlayerTextDrawTextSize(playerid,        g_MenuTD[playerid][g_MenuTDCount[playerid]], 10.0, 10.0);
	PlayerTextDrawSetSelectable(playerid,   g_MenuTD[playerid][g_MenuTDCount[playerid]], false);
	g_MenuTDID[playerid][E_MENU_TD_MDL_INFO_ICON] = g_MenuTDCount[playerid]++;

	// [12] Texto de descripcion del modelo
	g_MenuTD[playerid][g_MenuTDCount[playerid]] = CreatePlayerTextDraw(playerid, 412.0, 216.0, "_");
	PlayerTextDrawBackgroundColor(playerid, g_MenuTD[playerid][g_MenuTDCount[playerid]], 150);
	PlayerTextDrawFont(playerid,            g_MenuTD[playerid][g_MenuTDCount[playerid]], 1);
	PlayerTextDrawLetterSize(playerid,      g_MenuTD[playerid][g_MenuTDCount[playerid]], 0.18, 1.0);
	PlayerTextDrawColor(playerid,           g_MenuTD[playerid][g_MenuTDCount[playerid]], -1);
	PlayerTextDrawSetOutline(playerid,      g_MenuTD[playerid][g_MenuTDCount[playerid]], 0);
	PlayerTextDrawSetProportional(playerid, g_MenuTD[playerid][g_MenuTDCount[playerid]], true);
	PlayerTextDrawSetShadow(playerid,       g_MenuTD[playerid][g_MenuTDCount[playerid]], 0);
	PlayerTextDrawTextSize(playerid,        g_MenuTD[playerid][g_MenuTDCount[playerid]], 478.0, 0.0);
	PlayerTextDrawSetSelectable(playerid,   g_MenuTD[playerid][g_MenuTDCount[playerid]], false);
	g_MenuTDID[playerid][E_MENU_TD_MDL_INFO_TEXT] = g_MenuTDCount[playerid]++;

	// Inicializar estado del menu ANTES de crear los TDs dinamicos,
	// para que Internal_ResizeDynamicTDs use los valores correctos (captionBoxColor, etc.)
	format(MenuInfo::E_PLAYER_MENU_ID[playerid], 32, "%s", menuid);
	MenuInfo::E_PLAYER_MENU_PAGE[playerid]              = 0;
	MenuInfo::E_PLAYER_MENU_LISTITEM[playerid]          = 0;
	MenuInfo::E_PLAYER_MENU_TOTAL_LISTITEMS[playerid]   = 0;
	MenuInfo::E_PLAYER_MENU_TICKCOUNT[playerid]         = GetTickCount() - 200;
	MenuInfo::E_PLAYER_MENU_CAPTION_BOX_COLOR[playerid] = captionBoxColor;
	format(MenuInfo::E_PLAYER_MENU_NEXT_BTN[playerid], MENU_MAX_LISTITEM_SIZE, "%s", nextbutton);
	format(MenuInfo::E_PLAYER_MENU_BACK_BTN[playerid], MENU_MAX_LISTITEM_SIZE, "%s", backbutton);

	// La lista se crea al finalizar, una vez conocido el numero de filas.
	#if MENU_PC_SELECTABLE
		g_MenuSelectable[playerid] = true;
	#else
		g_MenuSelectable[playerid] = !!MENU_IS_ANDROID(playerid);
	#endif
	g_MenuTDDynamicStart[playerid] = g_MenuTDCount[playerid];
	g_MenuRenderedItem[playerid] = -1;
	g_MenuRenderedTotal[playerid] = 0;
	for(new E_MENU_TD:i = E_MENU_TD_INFO_BOX; i < E_MENU_TD; i++)
		g_MenuVisible[playerid][i] = false;

	TogglePlayerControllable(playerid, false);
	return 1;
}

/*
	AddPlayerMenuItemModel
	Agrega un item al menu. Si modelid != -1, activa el panel de visualizacion 3D.
	Reemplaza a AddPlayerMenuItem - ambas signaturas son validas.

	Parametros:
		playerid    - ID del jugador
		text[]      - Texto del item
		info[]      - Texto de la info box (opcional, "" para omitir)
		modelid     - ID del modelo 3D (-1 = sin modelo, por defecto)
		rx/ry/rz    - Rotacion del modelo (rz por defecto -45.0)
		zoom        - Zoom del modelo (por defecto 1.0)
		color1/2    - Colores del vehiculo (-1 para no aplicar)
		modelinfo[] - Descripcion del objeto en el panel (opcional)

	Retorna:
		1 si se agrego correctamente
		0 si playerid invalido, sin menu activo o maximo alcanzado

	Ejemplos:
		AddPlayerMenuItemModel(playerid, "Hamburguesa", "Restaura 50HP");
		AddPlayerMenuItemModel(playerid, "AK-47", "Rifle de asalto", 355, .rz = -30.0, .modelinfo = "Dano: Alto");
		AddPlayerMenuItemModel(playerid, "Infernus", "", 411, .color1 = 3, .color2 = 3, .modelinfo = "240km/h");
*/
stock AddPlayerMenuItemModel(playerid, const text[], const info[] = "", modelid = -1, Float:rx = 0.0, Float:ry = 0.0, Float:rz = -45.0, Float:zoom = 1.0, color1 = -1, color2 = -1, const modelinfo[] = "")
{
	if(playerid < 0 || playerid >= MAX_PLAYERS)       return 0;
	if(!MenuInfo::E_PLAYER_MENU_ID[playerid][0])      return 0;
	if(MenuInfo::E_PLAYER_MENU_TOTAL_LISTITEMS[playerid] == MENU_MAX_LISTITEMS) return 0;

	new idx = MenuInfo::E_PLAYER_MENU_TOTAL_LISTITEMS[playerid];

	new row[E_MENU_MODEL_DATA];
	row[E_MENU_MODEL_ID] = modelid;
	row[E_MENU_MODEL_RX] = rx;
	row[E_MENU_MODEL_RY] = ry;
	row[E_MENU_MODEL_RZ] = rz;
	row[E_MENU_MODEL_ZOOM] = zoom;
	row[E_MENU_MODEL_COLOR1] = color1;
	row[E_MENU_MODEL_COLOR2] = color2;
	if(!NM_Store(playerid, idx, text, info, modelinfo, row)) return 0;

	MenuInfo::E_PLAYER_MENU_TOTAL_LISTITEMS[playerid]++;

	return 1;
}

/*
	AddPlayerMenuItem
	Wrapper de AddPlayerMenuItemModel sin modelo, mantenido por compatibilidad.

	Ejemplo:
		AddPlayerMenuItem(playerid, "Hamburguesa", "Restaura 50HP");
*/
stock AddPlayerMenuItem(playerid, const text[], const info[] = "")
{
	return AddPlayerMenuItemModel(playerid, text, info);
}

/*
	FinalizePlayerMenu
	Obligatoria despues de agregar todos los items con AddPlayerMenuItemModel.
	Redimensiona el fondo al tamano real de items en la pagina y actualiza la vista.

	Ejemplo:
		ShowPlayerMenu(playerid, miMenu, "Tienda");
		for(new i; i < total; i++)
			AddPlayerMenuItemModel(playerid, nombre[i], "", modelo[i]);
		FinalizePlayerMenu(playerid);
*/
stock FinalizePlayerMenu(playerid)
{
	if(playerid < 0 || playerid >= MAX_PLAYERS)  return 0;
	if(!MenuInfo::E_PLAYER_MENU_ID[playerid][0]) return 0;

	#if MENU_DYNAMIC_MEMORY
		if(nmFailed[playerid])
		{
			Internal_DestroyMenu(playerid);
			return 0;
		}
	#endif
	if(!MenuInfo::E_PLAYER_MENU_TOTAL_LISTITEMS[playerid])
	{
		Internal_DestroyMenu(playerid);
		return 0;
	}
	Internal_UpdateListitems(playerid);

	if(g_MenuSelectable[playerid]) SelectTextDraw(playerid, MENU_CURSOR_COLOR);
	return 1;
}

/*
	RemovePlayerMenuItemModel
	Elimina el modelo de un listitem en tiempo real.
	Si ese item estaba seleccionado, oculta el panel inmediatamente.

	Parametros:
		playerid - ID del jugador
		listitem - Indice del item

	Retorna:
		1 si se elimino correctamente
		0 si playerid invalido, sin menu activo o listitem fuera de rango
*/
stock RemovePlayerMenuItemModel(playerid, listitem)
{
	if(playerid < 0 || playerid >= MAX_PLAYERS)                                       return 0;
	if(!MenuInfo::E_PLAYER_MENU_ID[playerid][0])                                     return 0;
	if(listitem < 0 || listitem >= MenuInfo::E_PLAYER_MENU_TOTAL_LISTITEMS[playerid]) return 0;

	new row[E_MENU_MODEL_DATA];
	NM_Read(playerid, listitem, row);
	row[E_MENU_MODEL_ID] = -1;
	NM_Write(playerid, listitem, row);

	if(g_MenuRows[playerid] && listitem == GetPlayerMenuListitem(playerid))
		Internal_UpdateListitemInfo(playerid);

	return 1;
}

/*
	HidePlayerMenu
	Cierra y destruye el menu activo. Restaura el movimiento automaticamente.

	Parametros:
		playerid - ID del jugador

	Retorna:
		1 si se cerro correctamente
		0 si playerid es invalido

	Ejemplo:
		HidePlayerMenu(playerid);
*/
stock HidePlayerMenu(playerid)
{
	if(playerid < 0 || playerid >= MAX_PLAYERS) return 0;

	Internal_DestroyMenu(playerid);
	return 1;
}

/*
	IsPlayerInMenu
	Verifica si el jugador tiene un menu activo.

	Parametros:
		playerid - ID del jugador

	Retorna:
		true si tiene menu abierto
		false si no hay menu o playerid es invalido

	Ejemplo:
		if(IsPlayerInMenu(playerid)) { ... }
*/
stock bool:IsPlayerInMenu(playerid)
{
	if(playerid < 0 || playerid >= MAX_PLAYERS) return false;
	return (MenuInfo::E_PLAYER_MENU_ID[playerid][0] != EOS);
}

/*
	GetPlayerMenuListitem
	Retorna el indice global del item actualmente seleccionado.

	Parametros:
		playerid - ID del jugador

	Retorna:
		Indice global del item seleccionado (0 a MENU_MAX_LISTITEMS-1)
		-1 si no hay menu activo

	Ejemplo:
		new item = GetPlayerMenuListitem(playerid);
*/
stock GetPlayerMenuListitem(playerid)
{
	if(!IsPlayerInMenu(playerid)) return -1;
	return (MenuInfo::E_PLAYER_MENU_LISTITEM[playerid] + (MenuInfo::E_PLAYER_MENU_PAGE[playerid] * MENU_MAX_LISTITEMS_PERPAGE));
}

/*
	GetPlayerMenuPage
	Retorna la pagina actual del menu (0-indexed).

	Parametros:
		playerid - ID del jugador

	Retorna:
		Pagina actual (0-indexed), o -1 si no hay menu activo
*/
stock GetPlayerMenuPage(playerid)
{
	if(!IsPlayerInMenu(playerid)) return -1;
	return MenuInfo::E_PLAYER_MENU_PAGE[playerid];
}

/*
	GetPlayerMenuTotalItems
	Retorna cuantos items tiene el menu actual.

	Parametros:
		playerid - ID del jugador

	Retorna:
		Total de items del menu, o -1 si no hay menu activo
*/
stock GetPlayerMenuTotalItems(playerid)
{
	if(!IsPlayerInMenu(playerid)) return -1;
	return MenuInfo::E_PLAYER_MENU_TOTAL_LISTITEMS[playerid];
}

/*
	GetPlayerMenuID
	Copia el nombre del menu activo a un buffer.

	Parametros:
		playerid - ID del jugador
		dest[]   - Buffer destino
		len      - Tamano del buffer

	Retorna:
		true si hay menu activo y se copio
		false si no hay menu activo
*/
stock bool:GetPlayerMenuID(playerid, dest[], len = sizeof dest)
{
	if(!IsPlayerInMenu(playerid)) return false;
	strmid(dest, MenuInfo::E_PLAYER_MENU_ID[playerid], 0, strlen(MenuInfo::E_PLAYER_MENU_ID[playerid]), len);
	return true;
}

/*
	SetPlayerMenuListitem
	Fuerza la seleccion a un item especifico.
	Util para abrir un menu con un item pre-seleccionado.

	Parametros:
		playerid - ID del jugador
		listitem - Indice global del item a seleccionar

	Retorna:
		true si se aplico correctamente
		false si listitem invalido o sin menu activo

	Ejemplo:
		SetPlayerMenuListitem(playerid, 2); // Seleccionar el 3er item
*/
stock bool:SetPlayerMenuListitem(playerid, listitem)
{
	if(!IsPlayerInMenu(playerid)) return false;
	if(listitem < 0 || listitem >= MenuInfo::E_PLAYER_MENU_TOTAL_LISTITEMS[playerid]) return false;

	MenuInfo::E_PLAYER_MENU_PAGE[playerid]     = (listitem / MENU_MAX_LISTITEMS_PERPAGE);
	MenuInfo::E_PLAYER_MENU_LISTITEM[playerid] = (listitem % MENU_MAX_LISTITEMS_PERPAGE);

	if(g_MenuRows[playerid]) Internal_UpdateListitems(playerid);
	return true;
}

/**
 *   Y88b        8888888888                                          888
 *    Y88b       888                                                 888
 *     Y88b      888                                                 888
 *      Y88b     8888888  888  888  .d88b.  88888b.  888888 .d8888b  888
 *      d88P     888      888  888 d8P  Y8b 888 "88b 888    88K      888
 *     d88P      888      Y88  88P 88888888 888  888 888    "Y8888b. 888
 *    d88P        888      Y8bd8P  Y8b.     888  888 Y88b.       X88 888
 *   d88P         8888888   Y88P    "Y8888  888  888  "Y888  88888P' 888
 */

// Inicializa el contador de TDs y limpia el ID de menu al conectarse el jugador.
public OnPlayerConnect(playerid)
{
	NM_Reset(playerid);
	g_MenuTDCount[playerid] = 0;
	g_MenuRows[playerid] = 0;
	MenuInfo::E_PLAYER_MENU_ID[playerid][0] = EOS;

	#if defined NMNU_OnPlayerConnect
		return NMNU_OnPlayerConnect(playerid);
	#else
		return 1;
	#endif
}
#if defined _ALS_OnPlayerConnect
	#undef OnPlayerConnect
#else
	#define _ALS_OnPlayerConnect
#endif
#define OnPlayerConnect NMNU_OnPlayerConnect
#if defined NMNU_OnPlayerConnect
	forward NMNU_OnPlayerConnect(playerid);
#endif

public OnGameModeExit()
{
	for(new p; p < MAX_PLAYERS; p++) NM_Reset(p);
	#if defined NMNU_OnGameModeExit
		return NMNU_OnGameModeExit();
	#else
		return 1;
	#endif
}
#if defined _ALS_OnGameModeExit
	#undef OnGameModeExit
#else
	#define _ALS_OnGameModeExit
#endif
#define OnGameModeExit NMNU_OnGameModeExit
#if defined NMNU_OnGameModeExit
	forward NMNU_OnGameModeExit();
#endif

public OnPlayerDisconnect(playerid, reason)
{
	if(MenuInfo::E_PLAYER_MENU_ID[playerid][0] != EOS)
	{
		Internal_DestroyMenu(playerid);
	}

	#if defined NMNU_OnPlayerDisconnect
		return NMNU_OnPlayerDisconnect(playerid, reason);
	#else
		return 1;
	#endif
}
#if defined _ALS_OnPlayerDisconnect
	#undef OnPlayerDisconnect
#else
	#define _ALS_OnPlayerDisconnect
#endif
#define OnPlayerDisconnect NMNU_OnPlayerDisconnect
#if defined NMNU_OnPlayerDisconnect
	forward NMNU_OnPlayerDisconnect(playerid, reason);
#endif



// Captura ENTER (KEY_SECONDARY_ATTACK) para cerrar el menu
// y SPACE (KEY_SPRINT) para seleccionar el item actual.
// Aplica debounce de 200ms usando E_PLAYER_MENU_TICKCOUNT.
#if defined _INC_open_mp
	#define NMNU_KEY_TAG KEY:
#else
	#define NMNU_KEY_TAG
#endif

public OnPlayerKeyStateChange(playerid, NMNU_KEY_TAG newkeys, NMNU_KEY_TAG oldkeys)
{
	if(g_MenuRows[playerid])
	{
		// ENTER -> Cerrar menu
		if(newkeys == KEY_SECONDARY_ATTACK && (GetTickCount() - MenuInfo::E_PLAYER_MENU_TICKCOUNT[playerid]) >= 200)
		{
			MenuInfo::E_PLAYER_MENU_TICKCOUNT[playerid] = GetTickCount();
			PlayerPlaySound(playerid, MENU_SOUND_CLOSE, 0.0, 0.0, 0.0);

			new menuid[32] = "menu_";
			strcat(menuid, MenuInfo::E_PLAYER_MENU_ID[playerid]);
			new listitem = GetPlayerMenuListitem(playerid);

			Internal_DestroyMenu(playerid);
			CallLocalFunction(menuid, "iii", playerid, MENU_RESPONSE_CLOSE, listitem);
		}
		// SPACE -> Seleccionar item
		else if(newkeys == KEY_SPRINT && (GetTickCount() - MenuInfo::E_PLAYER_MENU_TICKCOUNT[playerid]) >= 200)
		{
			MenuInfo::E_PLAYER_MENU_TICKCOUNT[playerid] = GetTickCount();
			PlayerPlaySound(playerid, MENU_SOUND_SELECT, 0.0, 0.0, 0.0);

			new menuid[32] = "menu_";
			strcat(menuid, MenuInfo::E_PLAYER_MENU_ID[playerid]);
			new listitem = GetPlayerMenuListitem(playerid);

			Internal_DestroyMenu(playerid);
			CallLocalFunction(menuid, "iii", playerid, MENU_RESPONSE_SELECT, listitem);
		}
	}

	#if defined NMNU_OnPlayerKeyStateChange
		return NMNU_OnPlayerKeyStateChange(playerid, newkeys, oldkeys);
	#else
		return 1;
	#endif
}
#if defined _ALS_OnPlayerKeyStateChange
	#undef OnPlayerKeyStateChange
#else
	#define _ALS_OnPlayerKeyStateChange
#endif
#define OnPlayerKeyStateChange NMNU_OnPlayerKeyStateChange
#if defined NMNU_OnPlayerKeyStateChange
	forward NMNU_OnPlayerKeyStateChange(playerid, NMNU_KEY_TAG newkeys, NMNU_KEY_TAG oldkeys);
#endif


// Captura navegacion con teclas arriba/abajo. Aplica debounce de 200ms.
// Gestiona ciclo al llegar al ultimo/primer item y cambio automatico de pagina.
public OnPlayerUpdate(playerid)
{
	if(g_MenuRows[playerid])
	{
		new NMNU_KEY_TAG keys, updown, leftright;
		GetPlayerKeys(playerid, keys, updown, leftright);

		#pragma unused leftright
		#pragma unused keys

		if((updown == KEY_DOWN || updown == KEY_UP) && (GetTickCount() - MenuInfo::E_PLAYER_MENU_TICKCOUNT[playerid]) >= 200)
		{
			MenuInfo::E_PLAYER_MENU_TICKCOUNT[playerid] = GetTickCount();
			PlayerPlaySound(playerid, MENU_SOUND_UPDOWN, 0.0, 0.0, 0.0);

			new total = MenuInfo::E_PLAYER_MENU_TOTAL_LISTITEMS[playerid];
			new next = GetPlayerMenuListitem(playerid) + (updown == KEY_DOWN ? 1 : -1);
			if(next < 0) next = total - 1;
			else if(next >= total) next = 0;
			SetPlayerMenuListitem(playerid, next);

			new menuid[32] = "menu_";
			strcat(menuid, MenuInfo::E_PLAYER_MENU_ID[playerid]);
			CallLocalFunction(menuid, "iii", playerid, updown == KEY_DOWN ? MENU_RESPONSE_DOWN : MENU_RESPONSE_UP, next);
		}
	}

	#if defined NMNU_OnPlayerUpdate
		return NMNU_OnPlayerUpdate(playerid);
	#else
		return 1;
	#endif
}
#if defined _ALS_OnPlayerUpdate
	#undef OnPlayerUpdate
#else
	#define _ALS_OnPlayerUpdate
#endif
#define OnPlayerUpdate NMNU_OnPlayerUpdate
#if defined NMNU_OnPlayerUpdate
	forward NMNU_OnPlayerUpdate(playerid);
#endif


// Captura ESC (INVALID_TEXT_DRAW) para cerrar el menu con MENU_RESPONSE_CLOSE.
// Si no hay menu activo, pasa el evento al siguiente hook.
public OnPlayerClickTextDraw(playerid, Text:clickedid)
{
    if(g_MenuRows[playerid] && g_MenuSelectable[playerid])
	{
		// if(playertextid == g_MenuTD[playerid][g_MenuTDID[playerid][E_MENU_TD_CLOSE]] || playertextid == PlayerText:INVALID_TEXT_DRAW)
		if(clickedid == Text:INVALID_TEXT_DRAW)
		{
			PlayerPlaySound(playerid, MENU_SOUND_CLOSE, 0.0, 0.0, 0.0);

			new menuid[32] = "menu_";
			strcat(menuid, MenuInfo::E_PLAYER_MENU_ID[playerid]);
			new listitem = GetPlayerMenuListitem(playerid);

			Internal_DestroyMenu(playerid);
			CallLocalFunction(menuid, "iii", playerid, MENU_RESPONSE_CLOSE, listitem);
			return 1;
		}
	}

    // Continue ALS chain if not handled
    #if defined NMNU_OnPlayerClickTextDraw
        return NMNU_OnPlayerClickTextDraw(playerid, clickedid);
    #else
        return 1;
    #endif
}
#if defined _ALS_OnPlayerClickTextDraw
	#undef OnPlayerClickTextDraw
#else
	#define _ALS_OnPlayerClickTextDraw
#endif
#define OnPlayerClickTextDraw NMNU_OnPlayerClickTextDraw
#if defined NMNU_OnPlayerClickTextDraw
	forward NMNU_OnPlayerClickTextDraw(playerid, Text:clickedid);
#endif


// Captura clics en los TDs del menu: botones de pagina, seleccion por doble clic.
// 1er clic resalta el item; 2do clic sobre el mismo lo ejecuta (MENU_RESPONSE_SELECT).
// Si el TD no pertenece al menu, pasa el evento al siguiente hook.
public OnPlayerClickPlayerTextDraw(playerid, PlayerText:playertextid)
{
    if(g_MenuRows[playerid] && g_MenuSelectable[playerid])
    {
		// Clic en "Siguiente pagina"
		if(playertextid == g_MenuTD[playerid][g_MenuTDID[playerid][E_MENU_TD_NEXT_PAGE]])
		{
			new totalPages = MENU_COUNT_PAGES(MenuInfo::E_PLAYER_MENU_TOTAL_LISTITEMS[playerid], MENU_MAX_LISTITEMS_PERPAGE);
			if((MenuInfo::E_PLAYER_MENU_PAGE[playerid] + 1) < totalPages)
			{
				PlayerPlaySound(playerid, MENU_SOUND_UPDOWN, 0.0, 0.0, 0.0);
				MenuInfo::E_PLAYER_MENU_PAGE[playerid]++;
				MenuInfo::E_PLAYER_MENU_LISTITEM[playerid] = 0;

				Internal_UpdateListitems(playerid);
			}
			return 1;
		}

		// Clic en "Pagina anterior"
		if(playertextid == g_MenuTD[playerid][g_MenuTDID[playerid][E_MENU_TD_PREV_PAGE]])
		{
			if(MenuInfo::E_PLAYER_MENU_PAGE[playerid] > 0)
			{
				PlayerPlaySound(playerid, MENU_SOUND_UPDOWN, 0.0, 0.0, 0.0);
				MenuInfo::E_PLAYER_MENU_PAGE[playerid]--;
				MenuInfo::E_PLAYER_MENU_LISTITEM[playerid] = 0;

				Internal_UpdateListitems(playerid);
			}
			return 1;
		}

        for(new i; i < g_MenuRows[playerid]; i++)
        {
            if(playertextid == g_MenuTD[playerid][g_MenuTDID[playerid][E_MENU_TD_LISTITEMS][i]])
            {
                new listitem = (i + (MenuInfo::E_PLAYER_MENU_PAGE[playerid] * MENU_MAX_LISTITEMS_PERPAGE));

                if(listitem >= MenuInfo::E_PLAYER_MENU_TOTAL_LISTITEMS[playerid]) return 1;

                // 1er clic: si el item clickeado NO es el actualmente seleccionado,
                // solo lo resaltamos (igual que navegar con teclas)
                if(i != MenuInfo::E_PLAYER_MENU_LISTITEM[playerid])
                {
                    PlayerPlaySound(playerid, MENU_SOUND_UPDOWN, 0.0, 0.0, 0.0);
                    MenuInfo::E_PLAYER_MENU_LISTITEM[playerid] = i;
                    Internal_UpdateListitems(playerid);
                    return 1;
                }

                // 2do clic: el item ya estaba seleccionado, lo ejecutamos
                PlayerPlaySound(playerid, MENU_SOUND_SELECT, 0.0, 0.0, 0.0);

                new menuid[32] = "menu_";
                strcat(menuid, MenuInfo::E_PLAYER_MENU_ID[playerid]);

                Internal_DestroyMenu(playerid);
                CallLocalFunction(menuid, "iii", playerid, MENU_RESPONSE_SELECT, listitem);
                return 1;
            }
        }
    }

	#if defined NM_OnPlClickPlTD
		return NM_OnPlClickPlTD(playerid, playertextid);
	#else
		return 0;
	#endif
}
#if defined _ALS_OnPlayerClickPlayerTD || defined _ALS_OnPlClickPlTD
	#undef OnPlayerClickPlayerTextDraw
#else
	#define _ALS_OnPlayerClickPlayerTD
#endif
#if !defined _ALS_OnPlClickPlTD
	#define _ALS_OnPlClickPlTD
#endif
#define OnPlayerClickPlayerTextDraw NM_OnPlClickPlTD
#if defined NM_OnPlClickPlTD
	forward NM_OnPlClickPlTD(playerid, PlayerText:playertextid);
#endif

// # END :D
