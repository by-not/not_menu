#define MENU_PC_SELECTABLE 1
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
native NPC_Create(const name[]);
native bool:NPC_Destroy(npcid);
native bool:PlayerTextDrawIsSelectable(playerid, PlayerText:textid);
new bool:mobile, selects, cancels, clickable, responseId, itemId, created,shown;
new PlayerText:controlRow,PlayerText:nextTD,PlayerText:prevTD;
stock bool:IsPlayerAndroid(p)
{
    #pragma unused p
    return mobile;
}
stock CountSelect(p, color)
{
    selects++;
    return SelectTextDraw(p,color);
}
stock CountCancel(p)
{
    cancels++;
    return CancelSelectTextDraw(p);
}
stock PlayerText:MakeTD(p,Float:x,Float:y,const s[])
{
    new PlayerText:id = CreatePlayerTextDraw(p,x,y,s);
    if(x == 496.0 && y == 162.0) controlRow=id;
    if(x == 585.0) nextTD=id;
    if(x == 528.0) prevTD=id;
    
    created++;
    return id;
}
stock CountShow(p,PlayerText:id)
{
    
    shown++;
    if(PlayerTextDrawIsSelectable(p,id)) clickable++;
    return PlayerTextDrawShow(p,id);
}
#define CreatePlayerTextDraw MakeTD
#define PlayerTextDrawShow CountShow
#define CancelSelectTextDraw CountCancel
#define SelectTextDraw CountSelect
#define MENU_IS_ANDROID(%0) IsPlayerAndroid(%0)

#include "not_menu.inc"
MENU:testing(playerid,response,listitem)
{
    #pragma unused playerid
    responseId=response;
    itemId=listitem;
    return 1;
}
main()
{
    new p=NPC_Create("MenuInput");
    if(p < 0 || p >= MAX_PLAYERS || !IsPlayerConnected(p)) return print("FAIL NPC");
    for(new choice;choice<2;choice++)
    {
        mobile=bool:choice;
        new bool:want = mobile || bool:MENU_PC_SELECTABLE;
        clickable=selects=cancels=created=shown=0;
    
        ShowPlayerMenu(p,testing,"Test");

        for(new j;j<512;j++) AddPlayerMenuItemModel(p,"Car","Desc",400+j%10,.modelinfo="Stats");

        FinalizePlayerMenu(p);

        printf("BENCH PCsetting=%d android=%d selects=%d clickable=%d created=%d shown=%d", MENU_PC_SELECTABLE, choice, selects, clickable,created,shown);
        if(selects!=_:want || clickable!=(want ? 11 : 0)) print("FAIL cursor");
        if(PlayerTextDrawIsSelectable(p,controlRow)!=want || PlayerTextDrawIsSelectable(p,nextTD)!=want || PlayerTextDrawIsSelectable(p,prevTD)!=want) print("FAIL selectable");
        CallLocalFunction("OnPlayerClickPlayerTextDraw","ii",p,_:nextTD);
        if(GetPlayerMenuListitem(p)!=(want?10:0)) print("FAIL next");
        CallLocalFunction("OnPlayerClickPlayerTextDraw","ii",p,_:prevTD);
        if(GetPlayerMenuListitem(p)!=0) print("FAIL prev");
        CallLocalFunction("OnPlayerClickPlayerTextDraw","ii",p,_:controlRow);
        if(GetPlayerMenuListitem(p)!=_:want) print("FAIL row");
        if(want) CallLocalFunction("OnPlayerClickPlayerTextDraw","ii",p,_:controlRow);
        else
        {
            CallLocalFunction("OnPlayerClickTextDraw","ii",p,_:INVALID_TEXT_DRAW);
            if(!IsPlayerInMenu(p)) print("FAIL esc");
            CallLocalFunction("OnPlayerKeyStateChange","iii",p,KEY_SPRINT,0);
        }
        if(IsPlayerInMenu(p) || responseId!=MENU_RESPONSE_SELECT || itemId!=_:want || cancels!=_:want) print("FAIL callback");
    }
    NPC_Destroy(p);
    print("BENCH done");
    return 1;
}
