#pragma once
// Only the classic view applies on selection. Browsing in the other views
// changes the candidate, independently of the renderer on the chosen output.
enum LibraryView { CLASSIC, GALLERY, CINEMA, STUDIO };
static Rectangle libraryViewButtons[4],libraryApply,libraryHero;
static int libraryReveal=-1;
static int LibraryView(void){return page==0?lab_option("library_view"):CLASSIC;}

static void ChooseLibraryView(int x,int* y,int w){
    const char* labels[]={lab_tr("Classica"),lab_tr("Galleria"),lab_tr("Cinema"),lab_tr("Studio")};
    UiText(lab_tr("Vista libreria"),x,*y,15,AppTheme.text);*y+=28;
    float width=(w-24)/4.f;
    for(int view=0;view<4;view++){
        Rectangle box={x+view*(width+8),*y,width,78};
        libraryViewButtons[view]=box;
        bool active=lab_option("library_view")==view;
        if(Button(box,"",false,!applying)&&SelectLibraryView(view)){
            g_scroll.y=g_smoothScrollY=0;detailOpen=false;favoritesOnly=false;
        }
        if(active)DrawRectangleRoundedLinesEx(box,Corners(box,9),8,2,AppTheme.border);
        float left=box.x+box.width/2-29,top=box.y+10;
        Color ink=active?AppTheme.border:muted;
        if(view==STUDIO){
            for(int j=0;j<3;j++)DrawRectangleRounded((Rectangle){left,top+12*j,20,9},.36f,5,ink);
            DrawRectangleRounded((Rectangle){left+24,top,34,33},.25f,5,ink);
        }else{
            if(view==CINEMA)DrawRectangleRounded((Rectangle){left,top,58,18},.25f,5,ink);
            int cols=view==GALLERY?2:3;
            for(int j=view==CINEMA?cols:0;j<cols*2;j++){
                float pitch=61.f/cols;
                DrawRectangleRounded((Rectangle){left+j%cols*pitch,top+(j/cols)*(view==CINEMA?21:18),pitch-3,view==CINEMA?12:15},.35f,5,ink);
            }
        }
        ControlCaption((Rectangle){box.x,box.y+44,width,30},labels[view],0,0,active?AppTheme.text:muted);
    }
    *y+=94;
}
static void InspectWallpaper(int index){
    selected_index=index;g_hoveredIndex=index;detailOpen=true;detailScroll=detailScrollDraw=0;isSearching=false;variantOpen=false;
}
static void LibraryCandidate(int i){
    selected_index=g_hoveredIndex=i;detailScroll=detailScrollDraw=0;variantOpen=false;isSearching=false;
}
static void LibraryActions(Rectangle bar,int i){
    int current=lab_current();bool playing=current==i;
    int x=bar.x+12,y=bar.y+9;
    DrawRectangleRec(bar,surface);DrawLine(bar.x,bar.y,bar.x+bar.width,bar.y,lineColor);
    const char* action=playing?lab_tr("In uso"):lab_tr("Applica");
    float width=fminf(bar.width*.38f,fmaxf(96,UiMeasure(action,15)+42));
    libraryApply=(Rectangle){bar.x+bar.width-width-12,y,width,40};
    bool canApply=!playing&&!applying&&!*lab_reason(i);
    bool shortcut=!inputBlocked&&!controlInput.focused&&!isSearching&&choiceOpen<0&&
                  controlInput.frame.activate&&!IsKeyPressed(KEY_SPACE);
    if((Button(libraryApply,action,canApply,canApply)||(canApply&&shortcut))&&(!uiSmoke||getenv("WALLPAPER_LAB_TEST_APPLY")))applying=lab_select(i);
    Rectangle details={libraryApply.x-48,y,40,40};
    if(GlyphButton(details,UI_GEAR,detailOpen,true,"")){if(detailOpen)detailOpen=false;else InspectWallpaper(i);}
    Rectangle fav={details.x-46,y,40,40};
    UiHint(fav,Hot(fav,!applying),lab_tr(lab_favorite(i)?"Rimuovi dal carousel":"Aggiungi al carousel"));
    if(GlyphButton(fav,UI_STAR,lab_favorite(i),!applying,""))ToggleStar(i);
    float right=fav.x-10;
    if(bar.width>=510){
        float dw=fminf(188,bar.width*.26f);
        const char* target=lab_mode()==2&&lab_monitor_count()?lab_monitor(lab_screen()):lab_tr(lab_mode()==1?"Duplicato":"Panoramico");
        if(GlyphButton((Rectangle){right-dw,y,dw,40},UI_DISPLAY,false,!applying,target)){
            displayPopup=true;displaySelected=lab_screen();choiceOpen=-1;displayPopupScroll=displayPopupScrollDraw=0;
        }
        right-=dw+12;
    }
    if(right-x>44){
        ClippedText(lab_title(i),(Rectangle){x,y,right-x,22},16,AppTheme.text);
        ClippedText(*lab_reason(i)?lab_reason(i):TextFormat("%s   ·   %s",TypeLabel(i),ResolutionLabel(i)),
                    (Rectangle){x,y+23,right-x,18},13,*lab_reason(i)?DangerInk():muted);
    }
}
static void FeatureArtwork(Rectangle r,int i,bool cinema){
    libraryHero=r;
    bool hot=Hot(r,true);
    LibraryArtwork(i,r,false,UiTween(r,20,hot||ControlFocused(r),.16f));
    if(cinema){
        int shade=fminf(120,r.height*.8f);
        DrawRectangleGradientV(r.x,r.y+r.height-shade-10,r.width,shade,BLANK,Fade(BLACK,.86f));
        DrawRectangle(r.x+5,r.y+r.height-10,r.width-10,9,Fade(BLACK,.86f));
        ClippedText(lab_title(i),(Rectangle){r.x+20,r.y+r.height-50,r.width-40,42},r.height>165?27:20,WHITE);
    }
    if(r.height>=108)PreviewLabel(r,!strcmp(lab_origin(i),"local")?lab_tr("Anteprima"):lab_tr("Miniatura del Workshop"),false);
    if(hot)SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
    UiHint(r,hot,lab_tr("Apri i dettagli"));
    if(ControlActivated(r,hot,true)||(hot&&IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)))InspectWallpaper(i);
}
static void LibraryWorkspace(Rectangle area,int count,int* indices,float dt){
    int view=LibraryView(),at=-1;
    libraryHero=libraryApply=(Rectangle){0};
    for(int n=0;n<count;n++)if(indices[n]==selected_index)at=n;
    if(!count){EmptyLibrary(area);return;}
    if(at<0){at=0;LibraryCandidate(indices[0]);}
    int candidate=indices[at];
    Rectangle bar={area.x,area.y+area.height-58,area.width,58};
    area.height-=58;
    bool list=view==STUDIO;
    if(view==CINEMA&&area.height>275){
        int h=Clamp(area.height*.49f,128,440);
        FeatureArtwork((Rectangle){area.x+16,area.y+6,area.width-32,h},candidate,true);
        area.y+=h+10;area.height-=h+10;
    }else if(list&&area.width>=600){
        int left=Clamp(area.width*.35f,270,440);
        Rectangle panel={area.x+left+12,area.y+12,area.width-left-28,area.height-24};
        int h=fminf(panel.height-(lab_monitor_count()>1?148:96),panel.width*.6f);
        if(h>60){
            FeatureArtwork((Rectangle){panel.x,panel.y,panel.width,h},candidate,false);
            int y=panel.y+h+14;
            y+=TextLines(lab_title(candidate),panel.x,y,panel.width,20,2,AppTheme.text)+4;
            ClippedText(TextFormat("%s   ·   %s",TypeLabel(candidate),ResolutionLabel(candidate)),
                        (Rectangle){panel.x,y,panel.width,20},14,muted);
            if(lab_monitor_count()>1&&y+72<panel.y+panel.height){
                int outputs=fminf(lab_monitor_count(),floorf(panel.width/116));
                for(int n=0;n<outputs;n++){
                    float width=panel.width/outputs;
                    if(Button((Rectangle){panel.x+n*width,y+32,width-6,36},lab_monitor_name(n),lab_mode()==2&&lab_screen()==n,!applying)){
                        if(lab_set_mode(2))lab_set_screen(n);
                    }
                }
            }
            area.width=left;
        }
    }
    const int gap=list?8:16,pad=16;
    float desired=GalleryWidth()*(view==CINEMA?.76f:1.13f);
    int cols=list?1:fmaxf(1,floorf((area.width-2*pad+gap)/(desired+gap)+.45f));
    float tile=(area.width-2*pad+gap)/cols-gap;
    float image=list?54:fminf(tile*.585f,fmaxf(78,area.height-80));
    float row=list?78:image+65;
    float maxScroll=fmaxf(0,ceilf(count/(float)cols)*row+16-area.height);
    if(Hot(area,true)){
        float wheel=ScrollInput(area);
        if(!list&&(IsKeyDown(KEY_LEFT_CONTROL)||IsKeyDown(KEY_RIGHT_CONTROL)))masterScale=Clamp(masterScale+wheel*.05f,.7f,1.5f);
        else g_scroll.y-=wheel*80;
    }
    if(libraryReveal==candidate){
        float top=(at/cols)*row;
        if(top<g_scroll.y)g_scroll.y=top;
        if(top+row+8>g_scroll.y+area.height)g_scroll.y=top+row+8-area.height;
        libraryReveal=-1;
    }
    g_scroll.y=Clamp(g_scroll.y,0,maxScroll);
    g_smoothScrollY=lab_option("reduce_motion")?g_scroll.y:Lerp(g_smoothScrollY,g_scroll.y,1-expf(-dt*20));
    Rectangle saved=inputClip;inputClip=area;BeginScissorMode(area.x,area.y,area.width,area.height);
    int current=lab_current();
    for(int n=0;n<count;n++){
        int i=indices[n];float x=area.x+pad+n%cols*(tile+gap),y=area.y+12+n/cols*row-g_smoothScrollY;
        Rectangle r={x,y,tile,row-gap};
        libraryCards[i]=r;
        if(y+r.height<area.y||y>area.y+area.height)continue;
        bool selected=i==candidate,hot=Hot(r,true);
        Rectangle art=list?(Rectangle){x+8,y+8,fminf(90,tile*.33f),image}:(Rectangle){x,y,tile,image};
        float hover=UiTween(r,20,hot||ControlFocused(r),.16f);
        if(list||hover>0||selected){
            Color panel=selected?controlHover:list?ColorLerp(surface,control,hover):Fade(control,hover*control.a/255.f);
            DrawRectangleRounded(r,Corners(r,12),10,panel);
        }
        LibraryArtwork(i,art,false,hover);
        if(selected)DrawRectangleRoundedLinesEx(r,Corners(r,12),10,2,AppTheme.border);
        if(i==current)PlayingMark(art);
        float tx=list?art.x+art.width+10:x+8,ty=list?y+13:y+image+5,tw=x+tile-tx-8;
        // In a narrow Studio column keep the full title width. Leave room
        // for the playing mark on the opposite side of the thumbnail.
        bool beside=list&&tw>=176;
        Rectangle fav=beside?(Rectangle){r.x+r.width-40,y+(r.height-32)/2,32,32}:
                      (Rectangle){art.x+art.width-(list?36:40),art.y+(list?4:8),32,32};
        bool tools=beside||art.width>=74;
        if(beside)tw-=40;
        ClippedText(lab_title(i),(Rectangle){tx,ty,tw,22},16,AppTheme.text);
        ClippedText(TextFormat("%s  ·  %s",TypeLabel(i),current==i?lab_tr("In uso"):ResolutionLabel(i)),
                    (Rectangle){tx,ty+22,tw,18},13,muted);
        if(tools&&GalleryTool(fav,UI_STAR,lab_favorite(i),starPulse[i],hover))ToggleStar(i);
        bool cardHot=hot&&(!tools||!CheckCollisionPointRec(GetMousePosition(),fav));
        if(cardHot)SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
        if(ControlActivated(r,cardHot,true))LibraryCandidate(i);
        if(cardHot&&IsMouseButtonPressed(MOUSE_BUTTON_RIGHT))InspectWallpaper(i);
    }
    EndScissorMode();inputClip=saved;
    if(maxScroll>0){
        float length=area.height-20,h=fmaxf(24,length*area.height/(area.height+maxScroll));
        Rectangle track={area.x+area.width-12,area.y+10,12,length};
        if(Hot(track,true)&&IsMouseButtonDown(MOUSE_BUTTON_LEFT))g_scroll.y=Clamp((GetMouseY()-track.y-h/2)/(length-h),0,1)*maxScroll;
        DrawRectangleRounded((Rectangle){track.x+3,track.y+(length-h)*g_smoothScrollY/maxScroll,4,h},1,8,muted);
    }
    LibraryActions(bar,candidate);
}
