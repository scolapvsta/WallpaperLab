#pragma once

// Top-level destinations share a baseline. Secondary sections use an inset
// selection in the sidebar, without competing with primary actions.
static bool NavigationItem(Rectangle r,UiIcon icon,const char* label,bool active,bool enabled,bool sidebar){
    bool hot=Hot(r,enabled);
    bool compact=!*label;
    Color ink=active?AppTheme.border:hot?AppTheme.text:muted;
    if(!enabled)ink=Fade(ink,.55f);
    if(hot||(active&&sidebar)){
        Color face=active?controlHover:control;
        if(PixelTheme())DrawRectangleRec(r,face);
        else DrawRectangleRounded(r,Corners(r,8),10,face);
    }
    if(active&&!sidebar){
        float width=compact?28:r.width-20;
        DrawRectangleRounded((Rectangle){r.x+(r.width-width)/2,74,width,3},1,6,AppTheme.border);
    }
    Icon(icon,(Vector2){r.x+(compact?r.width/2:21),r.y+r.height/2},ink,active);
    if(!compact)ControlCaption(r,label,40,9,ink);
    if(hot)SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
    return hot&&IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

static void Masthead(int sw){
    headerPower=(Rectangle){sw-68,22,44,38};
    headerSettings=(Rectangle){sw-124,22,40,38};
    headerDecoration=(Rectangle){0};
    DrawRectangle(0,0,sw,76,surface);
    DrawLine(0,76,sw,76,lineColor);
    if(StrawberryTheme()){
        DrawCircle(42,38,27,Fade(AppTheme.border,.16f));
        BerryBunny(42,35,.6f);
    }else if(PixelTheme()){
        ArcadePac(44,39,2,false,lab_option("reduce_motion")?0:GetTime());
        ArcadeStar(64,25,1,AppTheme.border);
    }else if(CyberTheme()){
        DrawRectangle(25,21,3,39,AppTheme.border);
        ShapedText* brand=ShapeFamily("WALLPAPER LAB",22,lab_option("general_font_enabled")?lab_font_family():"Oxanium");
        DrawTexture(brand->texture,39,17,AppTheme.text);
        UiText("DESKTOP // CONTROL DECK",39,46,10,CyberSecondary());
    }else{
        // A two-print version of the landscape on the launcher icon.
        DrawRectangleRounded((Rectangle){24,26,32,24},.32f,10,Fade(AppTheme.border,.45f));
        DrawRectangleRounded((Rectangle){28,30,34,25},.32f,10,surface);
        DrawRectangleRounded((Rectangle){30,32,32,23},.32f,10,AppTheme.border);
        DrawCircle(53,38,2.6f,AccentInk());
        DrawTriangle((Vector2){34,51},(Vector2){50,51},(Vector2){42,40},AccentInk());
        DrawTriangle((Vector2){44,51},(Vector2){58,51},(Vector2){51,44},AccentInk());
    }
    if(!CyberTheme())UiText("Wallpaper Lab",74,StrawberryTheme()?17:25,23,AppTheme.text);
    if(StrawberryTheme())UiText("strawberry core",75,46,12,AppTheme.border);

    const char* names[5]={lab_tr("Libreria"),lab_tr("Carousel"),"Workshop"};
    UiIcon icons[5]={UI_LIBRARY,UI_CAROUSEL,UI_DOWNLOAD};
    int pages[5]={0,1,3},count=3;
    Rectangle* bounds[6]={&headerLibrary,&headerCarousel,NULL,&headerWorkshop,&headerIntegrations,&headerLogin};
    headerIntegrations=headerLogin=(Rectangle){0};
    if(IntegrationsEnabled()){names[count]=lab_tr("Integrazioni");icons[count]=UI_CUSTOM;pages[count++]=4;}
    if(lab_login_enabled()){names[count]=lab_tr("Schermata di accesso");icons[count]=UI_DISPLAY;pages[count++]=5;}
    float x=fmaxf(260,74+UiMeasure("Wallpaper Lab",23)+34),width=0;
    for(int i=0;i<count;i++)width+=UiMeasure(names[i],15)+66;
    bool compact=x+width+12>headerSettings.x;
    for(int i=0;i<count;i++){
        int destination=pages[i];
        Rectangle r={x,21,compact?44:UiMeasure(names[i],15)+56,38};
        *bounds[destination]=r;
        if(NavigationItem(r,icons[i],compact?"":names[i],page==destination,!applying,false)){
            ChangePage(destination);choiceOpen=-1;
        }
        if(compact&&Hot(r,true))UiText(names[i],r.x,60,12,AppTheme.text);
        x+=r.width+10;
    }
    if(GlyphButton(headerSettings,UI_GEAR,settingsOpen||page==2,!applying,"")){
        settingsOpen=!settingsOpen;choiceOpen=-1;settingsScroll=settingsScrollDraw=0;SetRecording(false);
    }
    if(GlyphButton(headerPower,UI_POWER,false,!applying&&!lab_files_busy(),"")){
        if(lab_stop_wallpapers())quitWallpaperLab=true;
        else snprintf(notice,sizeof(notice),"%s",lab_error());
    }
    if(Hot(headerPower,true))UiText(lab_tr("Spegni e esci"),sw-24-UiMeasure(lab_tr("Spegni e esci"),12),61,12,muted);
    float right=headerSettings.x-20;
    if(StrawberryTheme()&&right-x>176){
        headerDecoration=(Rectangle){right-142,5,142,65};
        BerryBow(right-108,36,.85f);BerryFruit(right-64,37,18);BerryCake(right-22,39,.85f);
    }
    if(CyberTheme())CyberWordmark(x+12,right,5);
    if(PixelTheme()){
        headerDecoration=(Rectangle){x+12,9,fmaxf(0,right-x-12),58};
        ArcadeMarquee(headerDecoration);
    }
}

static void SectionHeading(Rectangle row,const char* label,bool expanded){
    bool hot=Hot(row,true);
    if(hot)SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
    ThemePanel(row,.12f,8,hot?controlHover:control);
    ClippedText(label,(Rectangle){row.x+10,row.y+8,row.width-40,22},14,AppTheme.text);
    Chevron((Vector2){row.x+row.width-16,row.y+row.height/2},expanded,expanded?AppTheme.border:muted);
}

// A small landscape proof uses the actual surface, foreground and accent
// colours of the selected palette. It is not a wallpaper preview.
static void PalettePrint(Rectangle r){
    Color sky=ColorLerp(surface,AppTheme.border,.14f);
    DrawRectangleRounded(r,Corners(r,10),10,sky);
    DrawCircleV((Vector2){r.x+r.width*.73f,r.y+28},15,AppTheme.border);
    const float peaks[2][8]={{.69f,.5f,.64f,.27f,.58f,.52f,.63f,.41f},
                             {.49f,.65f,.73f,.56f,.71f,.64f,.47f,.67f}};
    for(int layer=0;layer<2;layer++){
        Color ink=layer?AppTheme.bg:ColorLerp(surface,AppTheme.border,.42f);
        for(int i=0;i<7;i++){
            float x=r.x+r.width*i/7,y=r.y+r.height-10,next=r.x+r.width*(i+1)/7;
            Vector2 a={x,r.y+r.height*peaks[layer][i]},b={next,r.y+r.height*peaks[layer][i+1]};
            DrawTriangle(a,(Vector2){x,y},b,ink);
            DrawTriangle(b,(Vector2){x,y},(Vector2){next,y},ink);
        }
    }
    DrawRectangleRounded((Rectangle){r.x,r.y+r.height-22,r.width,22},.82f,10,AppTheme.bg);
    ClippedText(labThemes[themeId].name,(Rectangle){r.x+10,r.y+r.height-23,r.width-20,20},13,AppTheme.text);
}
