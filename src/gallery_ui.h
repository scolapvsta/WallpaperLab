#pragma once

// Library, Workshop and login editor use the same GPU crop. Keep the original
// texture intact so inspectors can still show the full image.
static void Artwork(Texture2D texture, Rectangle frame, bool selected) {
    if (frame.width <= 1 || frame.height <= 1) return;
    if (!texture.id) {
        ThemePanel(frame, .1f, 10, control);
        Icon(UI_LOGO, (Vector2){frame.x+frame.width/2,frame.y+frame.height/2}, muted, false);
        return;
    }
    InitPopupImages();
    PopupTexture(texture, (Rectangle){0,0,texture.width,texture.height}, frame,
                 12, selected ? 2.5f : 0, true, WHITE);
}

static float GalleryWidth(void) {
    int density=lab_option("layout_density");
    return Clamp((density==1?220:density==2?340:292)*masterScale,210,360);
}

static bool GalleryBacking(void) {
    return !DefaultTheme() || ActiveBackgroundPreset() || *lab_app_background();
}

static void GalleryMat(Rectangle frame, bool selected, bool hot) {
    if (!GalleryBacking() && !selected && !hot) return;
    Color panel = selected ? controlHover : hot ? control : surface;
    if (CyberTheme() || PixelTheme()) {
        ThemePanel(frame,.06f,8,panel);
    } else {
        DrawRectangleRounded(frame,Corners(frame,16),10,panel);
    }
}

static void PlayingMark(Rectangle r) {
    Vector2 center={r.x+21,r.y+r.height-21};
    DrawCircleV(center,12,Fade(BLACK,.74f));
    const int bars[]={7,13,9};
    for(int i=0;i<3;i++)
        DrawRectangleRounded((Rectangle){center.x-5+i*4,center.y-bars[i]*.5f,2.5f,bars[i]},1,5,WHITE);
}

static bool GalleryTool(Rectangle box, UiIcon icon, bool favorite, float pulse) {
    bool hot=Hot(box,!applying);
    Color face=hot && icon==UI_TRASH ? ThemeHex(0xb72d46) : Fade(BLACK,hot?.84f:.58f);
    Vector2 center={box.x+box.width/2,box.y+box.height/2};
    DrawRectangleRounded(box,PixelTheme()?0:CyberTheme()?.22f:1,12,face);
    Color ink=Fade(favorite?ThemeHex(0xffda73):WHITE,applying?.55f:1);
    if(icon==UI_STAR)StarIcon(center,8.5f+2.5f*sinf(pulse*PI),ink,favorite);
    else Icon(icon,center,ink,false);
    if(hot)SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
    return hot && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

static void GalleryCaption(int i, Rectangle r, bool selected, bool backing) {
    int x=roundf(r.x)+2, y=roundf(r.y+r.height)+10, width=(int)r.width-4;
    int height=TextLines(lab_title(i),x,y,width,17,2,selected?AppTheme.border:AppTheme.text);
    y+=backing?48:height+2;
    const char* origin=!strcmp(lab_origin(i),"local")?lab_tr("Locale"):"Steam";
    const char* resolution=lab_width(i)>0?ResolutionLabel(i):"";
    int rw=UiMeasure(resolution,13);
    const char* info=TextFormat("%s  ·  %s",TypeLabel(i),origin);
    ClippedText(info,(Rectangle){x,y,width-rw-6,18},13,muted);
    if(rw)UiText(resolution,x+width-rw,y,13,muted);
}

static void EmptyGallery(Rectangle area,const char* label,UiIcon glyph) {
    float cx=area.x+area.width/2,cy=area.y+area.height*.39f;
    float width=fminf(area.width-32,UiMeasure(label,17)+4);
    Rectangle panel={cx-width/2-12,cy-56,width+24,148};
    if(GalleryBacking())ThemePanel(panel,.15f,10,surface);
    for(int i=-1;i<=1;i++){
        Rectangle leaf={cx-27+i*15,cy-25+abs(i)*4,54,38};
        DrawRectangleRounded(leaf,.34f,8,i?controlHover:surface);
        DrawRectangleRoundedLinesEx(leaf,.34f,8,1,Fade(AppTheme.border,i?.32f:.7f));
    }
    Icon(glyph,(Vector2){cx,cy-6},AppTheme.border,false);
    TextLines(label,cx-width/2,cy+35,width,17,3,AppTheme.text);
}

static void PreviewLabel(Rectangle frame,const char* label,bool bottom) {
    float width=fminf(frame.width-16,UiMeasure(label,13)+20);
    Rectangle box={frame.x+8,frame.y+(bottom?frame.height-34:8),width,26};
    DrawRectangleRounded(box,.45f,8,Fade(BLACK,.79f));
    ClippedText(label,(Rectangle){box.x+10,box.y+5,width-18,18},13,WHITE);
}
