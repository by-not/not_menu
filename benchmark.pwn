// Standalone open.mp benchmark. Compile with the SA-MP and Pawn standard includes.
// Local test server only, max_players <= 64, max_bots >= 1.
#include <a_samp>
native bool:IsPlayerTextDrawVisible(playerid, PlayerText:textid);
native bool:PlayerTextDrawGetString(playerid, PlayerText:textid, string[], stringSize = sizeof string);
new PlayerText:firstRow, PlayerText:preview, PlayerText:secondRow;
new direction, lastResponse, lastItem;
stock SimulateKeys(p, &keys, &ud, &lr)
{
    #pragma unused p
    keys = lr = 0;
    ud = direction;
    return 1;
}
#define GetPlayerKeys SimulateKeys
#undef MAX_PLAYERS
#define MAX_PLAYERS 64
#define MENU_MAX_LISTITEMS 1000
native NPC_Create(const name[]);
native bool:NPC_Destroy(npcid);
new creates, destroys, shows, hides, strings, previews;

stock PlayerText:CountCreate(p, Float:x, Float:y, const s[])
{
    creates++;
    new PlayerText:t = CreatePlayerTextDraw(p,x,y,s);
    if(t == PlayerText:INVALID_TEXT_DRAW) print("FAIL create");
    if(x == 496.0 && y == 150.0 && !strcmp(s, "_")) firstRow = t;
    if(x == 496.0 && y == 162.0 && !strcmp(s, "_")) secondRow = t;
    if(x == 410.0 && y == 148.0) preview = t;
    return t;
}
stock CountDestroy(p, PlayerText:t)
{
    destroys++;
    return PlayerTextDrawDestroy(p,t);
}
stock CountShow(p, PlayerText:t)
{
    shows++;
    return PlayerTextDrawShow(p,t);
}
stock CountHide(p, PlayerText:t)
{
    hides++;
    return PlayerTextDrawHide(p,t);
}
stock CountString(p, PlayerText:t, const s[])
{
    strings++;
    return PlayerTextDrawSetString(p,t,s);
}
stock CountModel(p, PlayerText:t, model)
{
    previews++;
    return PlayerTextDrawSetPreviewModel(p,t,model);
}
#define CreatePlayerTextDraw CountCreate
#define PlayerTextDrawDestroy CountDestroy
#define PlayerTextDrawShow CountShow
#define PlayerTextDrawHide CountHide
#define PlayerTextDrawSetString CountString
#define PlayerTextDrawSetPreviewModel CountModel
#include "not_menu.inc"

report(const label[])
{
    printf("BENCH %s create=%d destroy=%d show=%d hide=%d string=%d model=%d", label, creates, destroys, shows, hides, strings, previews);
    creates = destroys = shows = hides = strings = previews = 0;
}

MENU:sample(playerid, response, listitem)
{
    #pragma unused playerid
    lastResponse = response;
    lastItem = listitem;
    return 1;
}

main()
{
    new p = NPC_Create("MenuTest");
    if(p < 0 || p >= MAX_PLAYERS || !IsPlayerConnected(p)) return print("FAIL NPC");
    new sizes[] = {24, 1000};
    for(new n; n < sizeof sizes; n++)
    {
        printf("BENCH items=%d", sizes[n]);
        ShowPlayerMenu(p, sample, "Test");
        for(new i; i < sizes[n]; i++)
            AddPlayerMenuItemModel(p, "Item", "Info", 400 + i % 10, .modelinfo = "Details");
        FinalizePlayerMenu(p);
        report("open");
        SetPlayerMenuListitem(p,1);
        report("move");
        SetPlayerMenuListitem(p,10);
        report("page");
        SetPlayerMenuListitem(p,sizes[n]-1);
        if(GetPlayerMenuListitem(p) != sizes[n]-1) print("FAIL index");
        RemovePlayerMenuItemModel(p,sizes[n]-1);
        HidePlayerMenu(p);
        report("last/remove/close");
    }
    #if !defined BASELINE
        ShowPlayerMenu(p, sample, "Empty");
        if(FinalizePlayerMenu(p) || IsPlayerInMenu(p)) print("FAIL empty");

        ShowPlayerMenu(p, sample, "Test");
        new buffer[180];
        for(new i; i < 179; i++) buffer[i] = 'x';
        AddPlayerMenuItemModel(p, buffer, buffer, 400, .modelinfo = buffer);
        for(new i = 1; i < 24; i++)
        {
            format(buffer, sizeof buffer, "Row %d", i);
            AddPlayerMenuItem(p, buffer);
        }
        FinalizePlayerMenu(p);
        PlayerTextDrawGetString(p, firstRow, buffer);
        if(strlen(buffer) != 127 || !IsPlayerTextDrawVisible(p,preview)) print("FAIL long text/model");
        direction = KEY_UP;
        CallLocalFunction("OnPlayerUpdate", "i", p);
        if(lastResponse != MENU_RESPONSE_UP || lastItem != 23 || GetPlayerMenuPage(p) != 2) print("FAIL wrap up");
        PlayerTextDrawGetString(p, firstRow, buffer);
        if(strcmp(buffer,"Row 20") || IsPlayerTextDrawVisible(p,preview)) print("FAIL last page");
        SetPlayerMenuListitem(p,0);
        RemovePlayerMenuItemModel(p,0);
        if(IsPlayerTextDrawVisible(p,preview)) print("FAIL remove");
        if(SetPlayerMenuListitem(p,24) || SetPlayerMenuListitem(p,-1)) print("FAIL bounds");
        CallLocalFunction("OnPlayerClickPlayerTextDraw", "ii", p, _:secondRow);
        if(GetPlayerMenuListitem(p) != 1) print("FAIL click");
        CallLocalFunction("OnPlayerClickPlayerTextDraw", "ii", p, _:secondRow);
        if(IsPlayerInMenu(p) || lastResponse != MENU_RESPONSE_SELECT || lastItem != 1) print("FAIL select");
        ShowPlayerMenu(p, sample, "Reopen");
        AddPlayerMenuItem(p, "Only");
        FinalizePlayerMenu(p);
        direction = KEY_DOWN;
        CallLocalFunction("OnPlayerUpdate", "i", p);
        if(lastResponse != MENU_RESPONSE_DOWN || lastItem != 0 || IsPlayerTextDrawVisible(p,preview)) print("FAIL wrap down");
        CallLocalFunction("OnPlayerClickTextDraw", "ii", p, _:INVALID_TEXT_DRAW);
        if(IsPlayerInMenu(p) || lastResponse != MENU_RESPONSE_CLOSE) print("FAIL close");
    #endif
    NPC_Destroy(p);
    print("BENCH done");
    return 1;
}

