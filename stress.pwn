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
native bool:PlayerTextDrawGetString(playerid,PlayerText:textid,string[],stringSize=sizeof string);
new walkTimer, prevTick, maxGap, beforeReplace;
new PlayerText:testFirstTD, modelCalls, lastModel, tester;
stock PlayerText:TrackCreate(p,Float:x,Float:y,const s[])
{
    new PlayerText:id = CreatePlayerTextDraw(p,x,y,s);
    if(x==496.0 && y==150.0 && !strcmp(s,"_")) testFirstTD=id;
    return id;
}
stock TrackModel(p,PlayerText:id,model)
{
    modelCalls++;
    lastModel=model;
    return PlayerTextDrawSetPreviewModel(p,id,model);
}
#define PlayerTextDrawSetPreviewModel TrackModel
#define CreatePlayerTextDraw TrackCreate
#include "not_menu.inc"
MENU:stress(playerid,response,listitem)
{
    #pragma unused playerid,response,listitem
    return 1;
}
main()
{
    tester=NPC_Create("StressMenu");
    SetTimer("RunStress",300,false);
}
forward RunStress();
public RunStress()
{
    new p=tester, s[550], out[520];
    printf("BENCH start npc %d",p);
    if(!IsPlayerConnected(p)) return print("FAIL NPC");
    for(new i; i<549; i++) s[i]='x';
    ShowPlayerMenu(p,stress,"Full");
    for(new i; i<512; i++) if(!AddPlayerMenuItemModel(p,s,s,400+i%10,.modelinfo=s)) return print("FAIL full");
    if(AddPlayerMenuItem(p,"extra")) print("FAIL over");
    if(!FinalizePlayerMenu(p)) print("FAIL final");
    PlayerTextDrawGetString(p,testFirstTD,out);
    printf("BENCH full len=%d memory=%d peak=%d",strlen(out),Menu_GetReservedBytes(),Menu_GetPeakBytes());
    if(strlen(out)!=511) print("FAIL length");
    SetPlayerMenuListitem(p,511);
    if(GetPlayerMenuPage(p)!=51) print("FAIL page");
    HidePlayerMenu(p);
    for(new i; i<1000; i++)
    {
        ShowPlayerMenu(p,stress,"Cycles");
        for(new j; j<11; j++) AddPlayerMenuItem(p,"Test","Check");
        FinalizePlayerMenu(p);
        HidePlayerMenu(p);
        if(Menu_GetReservedBytes()) return print("FAIL leak");
    }
    printf("BENCH cycles 1000 reserved=%d",Menu_GetReservedBytes());
    modelCalls=0;
    ShowPlayerMenu(p,stress,"Cache");
    AddPlayerMenuItemModel(p,"First","a",400);
    AddPlayerMenuItemModel(p,"Same","b",400);
    for(new i; i<15; i++) AddPlayerMenuItemModel(p,"Change","c",401+i);
    FinalizePlayerMenu(p);
    SetPlayerMenuListitem(p,1);
    if(modelCalls!=1) print("FAIL cache");
    walkTimer=SetTimer("WalkPreview",200,true);
    printf("BENCH immediate calls=%d last=%d",modelCalls,lastModel);
    return 1;
}
forward WalkPreview();
public WalkPreview()
{
    static pos=2;
    new now=GetTickCount();
    if(prevTick && now-prevTick > maxGap) maxGap=now-prevTick;
    prevTick=now;
    SetPlayerMenuListitem(tester,pos++);
    if(pos==17)
    {
        KillTimer(walkTimer);
        printf("BENCH navigation max gap=%d",maxGap);
        SetTimer("CheckResult",500,false);
    }
    return 1;
}
forward CheckResult();
public CheckResult()
{
    new p=tester;
    printf("BENCH delayed calls=%d last=%d",modelCalls,lastModel);
    if((maxGap < MENU_PREVIEW_DELAY && modelCalls!=2) || lastModel!=415) print("FAIL delay");
    beforeReplace=modelCalls;
    SetPlayerMenuListitem(p,2);
    ShowPlayerMenu(p,stress,"Replacement");
    AddPlayerMenuItem(p,"Plain");
    FinalizePlayerMenu(p);
    SetTimer("CheckCleanup",400,false);
    return 1;
}
forward CheckCleanup();
public CheckCleanup()
{
    if(modelCalls!=beforeReplace) print("FAIL stale");
    NPC_Destroy(tester);
    SetTimer("CheckFree",300,false);
    return 1;
}
forward CheckFree();
public CheckFree()
{
    printf("BENCH disconnect=%d",Menu_GetReservedBytes());
    if(Menu_GetReservedBytes()) print("FAIL disconnect");
    print("BENCH done");
    return 1;
}
