#define YSI_MAX_STRING 4096
#define YSI_YES_HEAP_MALLOC
#define YSI_NO_OPTIMISATION_MESSAGE
#define YSI_NO_VERSION_CHECK
#define YSI_NO_CACHE_MESSAGE
#define MENU_DYNAMIC_MEMORY 1
#define MENU_MAX_LISTITEMS 512
#define MENU_MAX_LISTITEM_SIZE 512
#include <a_samp>
#undef MAX_PLAYERS
#define MAX_PLAYERS 250
#include <YSI_Coding\y_malloc>
#define MENU_MEMORY_KIB 1
native NPC_Create(const name[]);
native bool:NPC_Destroy(npcid);
#include "not_menu.inc"
MENU:checkmem(playerid,response,listitem)
{
    #pragma unused playerid,response,listitem
    return 1;
}
main()
{
    SetTimer("TestBudget",350,false);
}
forward TestBudget();
public TestBudget()
{
    new p=NPC_Create("Budget");
    if(p < 0 || p >= MAX_PLAYERS || !IsPlayerConnected(p)) return print("FAIL NPC");
    new text[512];
    for(new i;i<511;i++) text[i]='X';
    ShowPlayerMenu(p, checkmem, "Budget");
    if(AddPlayerMenuItemModel(p,text,text,400,.modelinfo=text)) print("FAIL first allocation");
    if(FinalizePlayerMenu(p) || IsPlayerInMenu(p) || Menu_GetReservedBytes()) print("FAIL first cleanup");
    ShowPlayerMenu(p, checkmem, "Budget");
    new count;
    for(;count<10;count++) if(!AddPlayerMenuItem(p,"small")) break;
    if(count!=8 || FinalizePlayerMenu(p) || IsPlayerInMenu(p) || Menu_GetReservedBytes()) print("FAIL growth cleanup");
    ShowPlayerMenu(p, checkmem, "After");
    if(!AddPlayerMenuItem(p,"ok") || !FinalizePlayerMenu(p)) print("FAIL reopen");
    HidePlayerMenu(p);
    printf("BENCH growth failed at %d, reserved=%d",count,Menu_GetReservedBytes());
    NPC_Destroy(p);
    print("BENCH done");
    return 1;
}
