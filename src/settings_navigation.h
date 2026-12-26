#pragma once
static char settingsQuery[128];
static TextEdit settingsSearchEdit;
static bool settingsSearching;
static void ResetSettingsSearch(void){
    settingsSearching=false;settingsQuery[0]=0;
    EditFocus(&settingsSearchEdit,settingsQuery,false);
}
static bool MatchSettings(int tab,const char* title){
    if(!*settingsQuery||stristr(title,settingsQuery))return true;
    const char* labels[][9]={
        {lab_tr("Monitor"),lab_tr("Panoramico"),lab_tr("Duplicato"),lab_tr("Disposizione dei monitor")},
        {lab_tr("Audio dello sfondo"),lab_tr("Risparmio GPU"),lab_tr("Risoluzione interna"),lab_tr("Fotogrammi al secondo"),"FPS","awww","HTTPS","MPRIS",lab_tr("Reazione alla musica")},
        {lab_tr("Shortcut del carousel"),lab_tr("Durata della transizione"),lab_tr("Mantieni aperto il carousel")},
        {lab_tr("Temi"),lab_tr("Vista libreria"),lab_tr("Galleria"),lab_tr("Cinema"),lab_tr("Studio"),lab_tr("Font generali"),lab_tr("Palette di colori"),lab_tr("Trasparenza della UI"),lab_tr("Densità")},
        {lab_tr("Lingua"),lab_tr("Riduci animazioni"),lab_tr("Ripristina lo sfondo all’accesso"),lab_tr("Interfaccia leggera"),lab_tr("Filtri della libreria")},
        {"Steam",lab_tr("Contenuti per adulti")},
        {lab_tr("Sfondi locali"),lab_tr("Importa file"),"Steam"},
        {"Caelestia","greetd",lab_tr("Schermata di accesso")},
        {"GPU","diagnostics.log","GPL","Wallpaper Lab",WALLPAPER_LAB_VERSION}
    };
    for(int n=0;n<9&&labels[tab][n];n++)if(stristr(labels[tab][n],settingsQuery))return true;
    return false;
}
static void SettingsNavigation(Rectangle area,const char** tabs){
    const UiIcon icons[]={UI_DISPLAY,UI_PLAY,UI_CAROUSEL,UI_CUSTOM,UI_GEAR,UI_DOWNLOAD,UI_LIBRARY,UI_FILTER,UI_LOGO};
    const int order[]={4,6,0,1,2,3,7,5,8};
    Rectangle field={area.x,area.y,area.width,34};
    bool hot=Hot(field,true);
    if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)&&!hot)settingsSearching=false;
    if(ControlActivated(field,hot,true)||(IsControlKeyPressed(KEY_F))){
        settingsSearching=true;EditFocus(&settingsSearchEdit,settingsQuery,true);
    }
    if(!settingsSearching&&!*settingsQuery)UiHint(field,hot,TextFormat("%s  ·  Ctrl + F",lab_tr("Cerca nelle impostazioni")));
    if(settingsSearching)EditInput(&settingsSearchEdit,settingsQuery,sizeof(settingsQuery));
    ThemePanel(field,.2f,8,control);
    if(settingsSearching||ControlFocused(field))ControlRing(field);
    Icon(UI_SEARCH,(Vector2){field.x+17,field.y+17},muted,false);
    if(!settingsSearching&&!*settingsQuery)UiText(lab_tr("Cerca"),field.x+34,field.y+9,14,muted);
    else EditDraw(&settingsSearchEdit,settingsQuery,(Rectangle){field.x+32,field.y+3,field.width-66,28},14,settingsSearching);
    if(*settingsQuery&&GlyphButton((Rectangle){field.x+field.width-30,field.y+3,26,28},UI_CLOSE,false,true,""))ResetSettingsSearch();
    float step=fminf(43,(area.height-46)/9);
    int slot=0;
    for(int n=0;n<9;n++){
        int i=order[n];
        if(!MatchSettings(i,tabs[i])){settingsTabs[i]=(Rectangle){0};continue;}
        settingsTabs[i]=(Rectangle){area.x,area.y+46+slot*step,area.width,fminf(38,step-4)};
        if(NavigationItem(settingsTabs[i],icons[i],tabs[i],settingsTab==i,!applying,true)||
           (!slot&&settingsSearching&&IsKeyPressed(KEY_ENTER))){
            settingsTab=i;settingsScroll=settingsScrollDraw=0;choiceOpen=-1;displayDragging=-1;SetRecording(false);
            ResetSettingsSearch();
        }
        slot++;
    }
    Rectangle selected=settingsTabs[settingsTab];
    NavigationMarker(selected.width?(Rectangle){selected.x+1,selected.y+6,3,selected.height-12}:(Rectangle){0},true);
    if(!slot)TextLines(lab_tr("Nessun risultato. Prova un altro filtro."),area.x+8,area.y+58,area.width-14,14,4,muted);
}
static void AboutSettings(int x,int* y,int w){
    UiText(TextFormat("Wallpaper Lab %s",WALLPAPER_LAB_VERSION),x,*y,20,AppTheme.text);*y+=38;
    *y+=TextLines(TextFormat("GPL-3.0   ·   %.12s",lab_commit()),x,*y,w,14,2,muted)+20;
    *y+=TextLines(TextFormat("%s   ·   %s",lab_tr("Font generali"),lab_font_family()),x,*y,w,15,2,AppTheme.text)+10;
    for(int i=0;i<lab_gpu_count();i++)
        *y+=TextLines(TextFormat("GPU %d   ·   %s",i+1,lab_gpu_name(i)),x,*y,w,15,3,AppTheme.text)+8;
    for(int i=0;i<lab_monitor_count();i++)
        *y+=TextLines(TextFormat("%s %d   ·   %s",lab_tr("Monitor"),i+1,lab_monitor(i)),x,*y,w,15,3,AppTheme.text)+8;
    *y+=TextLines(lab_diagnostics_path(),x,*y+12,w,14,5,muted)+32;
    *y+=TextLines(TextFormat("Caelestia   ·   %s",lab_tr(lab_option("caelestia_enabled")?"Attivo":"Disattivo")),x,*y,w,14,3,muted)+12;
}
