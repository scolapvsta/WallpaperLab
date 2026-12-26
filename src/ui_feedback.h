#pragma once

// Collect hints while controls draw. Paint one winner after all scissor regions
// and dialogs, so a narrow rail never clips the help text.
static struct {
    Rectangle anchor;
    char label[512];
    double since, lastShown;
    int scope;
    bool seen, visible, keyboard, suppressed;
} hint;

static void UiHint(Rectangle r,bool hot,const char* text){
    bool keyboard=ControlFocused(r);
    if((!hot&&!keyboard)||!text||!*text||(!modalDrawing&&inputBlocked)||choiceOpen>=0)return;
    if(hint.seen&&hint.keyboard&&!keyboard)return;
    if(!CheckCollisionRecs(r,inputClip))return;
    if(hint.scope!=controlInput.frame.scope||!ControlSame(hint.anchor,r)||strcmp(hint.label,text)){
        hint.scope=controlInput.frame.scope;
        hint.anchor=r;
        snprintf(hint.label,sizeof(hint.label),"%s",text);
        hint.since=GetTime();
        hint.suppressed=false;
    }
    hint.seen=true;
    hint.keyboard=keyboard;
}
static void DrawHint(int sw,int sh){
    double now=GetTime();
    hint.visible=false;
    if(!hint.seen||!IsWindowFocused()){
        hint.seen=false;
        hint.anchor=(Rectangle){0};
        return;
    }
    hint.seen=false;
    if(IsMouseButtonDown(MOUSE_BUTTON_LEFT)||IsMouseButtonReleased(MOUSE_BUTTON_LEFT)||
       IsKeyPressed(KEY_ESCAPE)||IsKeyPressed(KEY_ENTER)||GetMouseWheelMove())hint.suppressed=true;
    double delay=hint.keyboard?.25:hint.lastShown>0&&now-hint.lastShown<.22?.08:.48;
    if(hint.suppressed||now-hint.since<delay)return;
    hint.visible=true;
    hint.lastShown=now;
    Rectangle a=hint.anchor;
    float width=fminf(sw-24,UiMeasure(hint.label,15)+26);
    float y=a.y+a.height+7;
    if(y+44>sh)y=a.y-43;
    Rectangle box={Clamp(a.x+(a.width-width)/2,12,sw-width-12),Clamp(y,8,sh-44),width,36};
    Color fill=surface;fill.a=255;
    DrawRectangleRounded(box,Corners(box,9),10,fill);
    DrawRectangleRoundedLinesEx(box,Corners(box,9),10,1,Fade(AppTheme.text,.32f));
    ControlCaption(box,hint.label,0,0,AppTheme.text);
}

typedef enum { UNDO_NONE, UNDO_CAROUSEL, UNDO_VIEW } UndoKind;
static struct {
    char text[1024];
    UndoKind undo;
    int previous, current;
    double started, until;
    bool error;
    Rectangle action;
} feedback;

static void Notify(const char* label,UndoKind undo,bool error){
    if(!label||!*label)return;
    snprintf(feedback.text,sizeof(feedback.text),"%s",label);
    feedback.started=GetTime();
    feedback.until=feedback.started+(undo||error?7:3);
    feedback.undo=undo;
    feedback.error=error;
    feedback.action=(Rectangle){0};
}
static void ChangeFavorite(int i,int direction){
    if(!lab_favorite_change(i,direction)){
        Notify(lab_error(),UNDO_NONE,true);
        return;
    }
    libraryDirty=true;
    if(!direction)starPulse[i]=lab_option("reduce_motion")?0:1;
    Notify(direction?lab_tr("Modifiche al carousel salvate"):
           lab_favorite(i)?lab_tr("Aggiunto al carousel"):lab_tr("Rimosso dal carousel"),UNDO_CAROUSEL,false);
}
static void ToggleStar(int i){ChangeFavorite(i,0);}
static void ResetLibraryView(void){
    g_scroll.y=g_smoothScrollY=0;
    detailOpen=favoritesOnly=false;
    libraryReveal=lab_option("library_view")?selected_index:-1;
}
static bool SelectLibraryView(int view){
    int previous=lab_option("library_view");
    if(previous==view)return false;
    if(!lab_change_view(previous,view)){
        Notify(lab_error(),UNDO_NONE,true);
        return false;
    }
    ResetLibraryView();
    feedback.previous=previous;
    feedback.current=view;
    Notify(lab_tr("Vista libreria aggiornata"),UNDO_VIEW,false);
    return true;
}
static bool SettingResult(bool saved){
    if(saved)Notify(lab_tr("Impostazioni salvate"),UNDO_NONE,false);
    else Notify(lab_error(),UNDO_NONE,true);
    return saved;
}
static bool SaveUiOption(const char* key,int value){
    return SettingResult(lab_set_option(key,value));
}
static void UndoFeedback(void){
    if(!feedback.undo||GetTime()>=feedback.until)return;
    bool view=feedback.undo==UNDO_VIEW;
    bool restored=view?lab_change_view(feedback.current,feedback.previous):lab_undo_favorite();
    if(!restored){
        Notify(lab_error(),UNDO_NONE,true);
        return;
    }
    if(view)ResetLibraryView();
    libraryDirty=true;
    Notify(lab_tr("Modifica annullata"),UNDO_NONE,false);
}
static bool FeedbackAvailable(void){
    return GetTime()<feedback.until&&!applying&&!scanning&&!lab_files_busy()&&
           !displayPopup&&!transitionPreview&&!switcherPreview&&!animationCustomize&&
           !switcherPreviewBlocks&&deleteIndex<0&&choiceOpen<0&&!recordingKey;
}
// The action lives in the status row. It cannot cover a card or move its
// click target during the short entrance of the icon and message.
static bool DrawFeedback(Rectangle row){
    feedback.action=(Rectangle){0};
    if(!FeedbackAvailable())return false;
    double now=GetTime();
    float inset=0;
    if(!lab_option("reduce_motion")){
        float t=Clamp((now-feedback.started)/.15f,0,1);
        inset=9*(1-t)*(1-t);
    }
    Color accent=feedback.error?DangerInk():AppTheme.border;
    Rectangle close={row.x+row.width-32,row.y+2,32,32};
    Rectangle action={0};
    const char* undo=lab_tr("Annulla modifica");
    if(feedback.undo){
        float width=Clamp(UiMeasure(undo,15)+30,84,row.width*.4f);
        action=(Rectangle){close.x-width-8,row.y+1,width,34};
        feedback.action=action;
    }
    if(Hot(row,true)||ControlFocused(close)||(feedback.undo&&ControlFocused(action)))
        feedback.until=fmax(feedback.until,now+2);
    DrawCircle(row.x+16,row.y+18+inset,14,Fade(accent,.14f));
    Icon(feedback.error?UI_CLOSE:UI_CHECK,(Vector2){row.x+16,row.y+18+inset},accent,false);
    float right=feedback.undo?action.x:close.x;
    Rectangle label={row.x+29,row.y+inset,right-row.x-31,36};
    ControlCaption(label,feedback.text,10,6,AppTheme.text);
    if(UiMeasure(feedback.text,14)>label.width-16)UiHint(label,Hot(label,true),feedback.text);
    if(feedback.undo){
        UiHint(action,Hot(action,true),"Ctrl + Z");
        if(Button(action,undo,true,true))UndoFeedback();
    }
    if(GlyphButton(close,UI_CLOSE,false,true,"")){
        if(feedback.error)lab_dismiss_error(feedback.text);
        feedback.until=0;
        feedback.undo=UNDO_NONE;
    }
    return true;
}

// Keep page content interactive while it settles. Only the selection marker
// moves across the rail. A new destination retargets from its current position.
static void NavigationMarker(Rectangle target,bool sidebar){
    static Rectangle positions[2];
    Rectangle* p=&positions[sidebar];
    if(!target.width){*p=target;return;}
    if(!p->width||lab_option("reduce_motion"))*p=target;
    else{
        float weight=1-expf(-GetFrameTime()*28);
        p->x=Lerp(p->x,target.x,weight);p->y=Lerp(p->y,target.y,weight);
        p->width=Lerp(p->width,target.width,weight);p->height=Lerp(p->height,target.height,weight);
        if(fabsf(p->x-target.x)+fabsf(p->y-target.y)+fabsf(p->width-target.width)+fabsf(p->height-target.height)<.3f)*p=target;
    }
    DrawRectangleRounded(*p,1,6,AppTheme.border);
}
static void PageEntrance(Rectangle body,int id,bool settings){
    static int last[2]={-1,-1};
    static double started[2]={-1,-1};
    double now=GetTime();
    if(last[settings]!=id){
        if(last[settings]>=0)started[settings]=now;
        last[settings]=id;
    }
    if(lab_option("reduce_motion"))return;
    float remaining=1-(now-started[settings])/.14;
    if(remaining>0)DrawRectangleRec(body,Fade(settings?surface:AppTheme.bg,.34f*remaining*remaining));
}
