#define SAMP_COMPAT
#include <a_samp>
#undef MAX_PLAYERS
#define MAX_PLAYERS 64
#define MENU_MAX_LISTITEMS 1000
#include "not_menu.inc"

// Gamemode de prueba local, max_players <= 64.
main() {}

public OnGameModeInit()
{
    AddPlayerClass(0, 1958.3, 1343.1, 15.4, 270.0, 0,0,0,0,0,0);
    return 1;
}

public OnPlayerRequestClass(playerid, classid)
{
    #pragma unused classid
    SetPlayerPos(playerid, 1958.3, 1343.1, 15.4);
    SetPlayerCameraPos(playerid, 1962.3, 1343.1, 16.4);
    SetPlayerCameraLookAt(playerid, 1958.3, 1343.1, 15.4);
    return 1;
}

public OnPlayerSpawn(playerid)
{
    SendClientMessage(playerid, -1, "Prueba /lista o /modelos con 1000 opciones. /corta abre 24.");
    return 1;
}

public OnPlayerCommandText(playerid, cmdtext[])
{
    new bool:models = !strcmp(cmdtext, "/modelos", true);
    new bool:shortList = !strcmp(cmdtext, "/corta", true);
    if(!models && !shortList && strcmp(cmdtext, "/lista", true)) return 0;
    new count = shortList ? 24 : 1000;
    new label[48], start = GetTickCount();
    ShowPlayerMenu(playerid, rendimiento, "Prueba de menu");
    for(new i; i < count; i++)
    {
        format(label, sizeof label, "Opcion %d", i + 1);
        AddPlayerMenuItemModel(playerid, label, "Prueba de navegacion", models ? 400 + i % 10 : -1);
    }
    FinalizePlayerMenu(playerid);
    printf("Menu %s: %d ms en el servidor", cmdtext, GetTickCount() - start);
    return 1;
}

MENU:rendimiento(playerid, response, listitem)
{
    if(response == MENU_RESPONSE_SELECT)
    {
        new msg[48];
        format(msg, sizeof msg, "Seleccionaste la opcion %d", listitem + 1);
        SendClientMessage(playerid, -1, msg);
    }
    return 1;
}
