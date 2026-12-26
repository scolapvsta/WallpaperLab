// UTF-8 byte positions are always grapheme boundaries. A logical selection
// can have several visual ranges when the text mixes writing directions.
typedef struct {int cursor,anchor;bool selectOnFocus;} TextEdit;
static int EditBoundary(const char* s,int at,int direction){
 int len=strlen(s);at=Clamp(at,0,len);
 while(at>0&&((unsigned char)s[at]&0xc0)==0x80)at--;
 int count;
 const PangoLogAttr* attrs=pango_layout_get_log_attrs_readonly(EditorLayout(s,16),&count);
 int i=g_utf8_pointer_to_offset(s,s+at);
 if(direction<0&&i>0)i--;
 if(direction>0&&i<count-1)i++;
 while(i>0&&i<count-1&&!attrs[i].is_cursor_position)i+=direction>0?1:-1;
 return g_utf8_offset_to_pointer(s,i)-s;
}
static int EditPrev(const char* s,int at){return EditBoundary(s,at,-1);}
static int EditNext(const char* s,int at){return EditBoundary(s,at,1);}
static int EditCaret(PangoLayout* layout,int at){
 PangoRectangle strong;
 pango_layout_get_cursor_pos(layout,at,&strong,NULL);
 return PANGO_PIXELS(strong.x);
}
static int EditVisual(const char* s,int at,int direction,bool word){
 PangoLayout* layout=EditorLayout(s,16);
 const PangoLogAttr* attrs=pango_layout_get_log_attrs_readonly(layout,NULL);
 for(int steps=pango_layout_get_character_count(layout);steps>0;steps--){
  int index,trailing;
  pango_layout_move_cursor_visually(layout,TRUE,at,0,direction,&index,&trailing);
  if(index<0||index==G_MAXINT)break;
  int next=g_utf8_offset_to_pointer(s+index,trailing)-s;
  if(next==at)break;
  at=next;
  if(!word||attrs[g_utf8_pointer_to_offset(s,s+at)].is_word_start)break;
 }
 return at;
}
static void EditFocus(TextEdit* e,const char* s,bool select){e->cursor=strlen(s);e->anchor=select?0:e->cursor;e->selectOnFocus=select;}
static bool EditInsert(TextEdit* e,char* s,int cap,const char* value){
 if(!value)return false;
 char clean[8192];int n=0;
 const char* p=value;
 while(*p&&n<(int)sizeof(clean)-5){
  gunichar cp=g_utf8_get_char_validated(p,-1);
  if(cp==(gunichar)-1||cp==(gunichar)-2){p++;continue;}
  if(!g_unichar_iscntrl(cp)&&cp!=0x2028&&cp!=0x2029)n+=g_unichar_to_utf8(cp,clean+n);
  p=g_utf8_next_char(p);
 }
 clean[n]=0;
 int lo=EditBoundary(s,fminf(e->anchor,e->cursor),0),hi=EditBoundary(s,fmaxf(e->anchor,e->cursor),0);
 int len=strlen(s),room=cap-1-(len-(hi-lo));
 if(room<0)return false;
 if(*p)n=EditPrev(clean,n); // The last clipboard cluster might be incomplete.
 if(n>room)n=EditBoundary(clean,room,0);
 if(!n&&(*value||hi==lo))return false;
 memmove(s+lo+n,s+hi,len-hi+1);memcpy(s+lo,clean,n);
 int at=EditBoundary(s,lo+n,0);
 if(at<lo+n)at=EditNext(s,at);
 e->cursor=e->anchor=at;
 return true;
}
static bool EditKey(int key){return IsKeyPressed(key)||IsKeyPressedRepeat(key);}
static bool EditInput(TextEdit* e,char* s,int cap){
 int len=strlen(s);e->cursor=Clamp(e->cursor,0,len);e->anchor=Clamp(e->anchor,0,len);bool changed=false;
 bool ctrl=IsKeyDown(KEY_LEFT_CONTROL)||IsKeyDown(KEY_RIGHT_CONTROL),shift=IsKeyDown(KEY_LEFT_SHIFT)||IsKeyDown(KEY_RIGHT_SHIFT);
 if(IsControlKeyPressed(KEY_A)){e->anchor=0;e->cursor=len;}
 if((IsControlKeyPressed(KEY_C)||IsControlKeyPressed(KEY_X))&&e->cursor!=e->anchor){
  int lo=EditBoundary(s,fminf(e->cursor,e->anchor),0),hi=EditBoundary(s,fmaxf(e->cursor,e->anchor),0);
  char* copy=g_strndup(s+lo,hi-lo);SetClipboardText(copy);g_free(copy);
  if(IsKeyPressed(KEY_X))changed|=EditInsert(e,s,cap,"");
 }
 if(IsControlKeyPressed(KEY_V)){
  const char* clipboard=GetClipboardText();
  if(clipboard&&*clipboard)changed|=EditInsert(e,s,cap,clipboard);
 }
 if(EditKey(KEY_LEFT)||EditKey(KEY_RIGHT)||EditKey(KEY_HOME)||EditKey(KEY_END)){
  int next=EditBoundary(s,e->cursor,0);
  if(EditKey(KEY_HOME))next=0;
  else if(EditKey(KEY_END))next=strlen(s);
  else{
   int direction=EditKey(KEY_LEFT)?-1:1;
   if(!shift&&e->cursor!=e->anchor){
    int anchor=EditBoundary(s,e->anchor,0);PangoLayout* layout=EditorLayout(s,16);
    if((EditCaret(layout,anchor)-EditCaret(layout,next))*direction>0)next=anchor;
   }else next=EditVisual(s,next,direction,ctrl);
  }
  e->cursor=next;if(!shift)e->anchor=next;
 }
 if(EditKey(KEY_BACKSPACE)||EditKey(KEY_DELETE)){if(e->cursor==e->anchor){if(EditKey(KEY_BACKSPACE))e->anchor=EditPrev(s,e->cursor);else e->anchor=EditNext(s,e->cursor);}changed|=EditInsert(e,s,cap,"");}
 int cp;while((cp=GetCharPressed())>0)if(!ctrl&&cp>=32){int bytes;const char* utf=CodepointToUTF8(cp,&bytes);char value[8]={0};memcpy(value,utf,bytes);changed|=EditInsert(e,s,cap,value);}
 return changed;
}
static void EditDraw(TextEdit* e,const char* s,Rectangle r,int size,bool active){
 Rectangle old=inputClip;float top=fmaxf(r.y,old.y),bottom=fminf(r.y+r.height,old.y+old.height),left=fmaxf(r.x,old.x),right=fminf(r.x+r.width,old.x+old.width);
 BeginScissorMode(left,top,fmaxf(0,right-left),fmaxf(0,bottom-top));
 int tx=r.x,y=r.y+(r.height-size)/2,cx=0;
 if(active){
  PangoLayout* layout=EditorLayout(s,size);
  PangoRectangle ink;pango_layout_get_pixel_extents(layout,&ink,NULL);
  int offset=ink.x<0?-ink.x:0;
  int len=strlen(s);e->cursor=Clamp(e->cursor,0,len);e->anchor=Clamp(e->anchor,0,len);
  cx=EditCaret(layout,e->cursor)+offset;
  tx-=fmaxf(0,cx-r.width+8);
  if(!e->selectOnFocus&&IsMouseButtonPressed(MOUSE_BUTTON_LEFT)&&CheckCollisionPointRec(GetMousePosition(),r)){
   int index,trailing;
   pango_layout_xy_to_index(layout,(GetMouseX()-tx-offset)*PANGO_SCALE,0,&index,&trailing);
   e->cursor=g_utf8_offset_to_pointer(s+index,trailing)-s;
   if(!IsKeyDown(KEY_LEFT_SHIFT)&&!IsKeyDown(KEY_RIGHT_SHIFT))e->anchor=e->cursor;
   cx=EditCaret(layout,e->cursor)+offset;
  }
  e->selectOnFocus=false;
  if(e->cursor!=e->anchor){
   int* ranges=NULL,count=0;
   pango_layout_line_get_x_ranges(pango_layout_get_line_readonly(layout,0),fminf(e->anchor,e->cursor),fmaxf(e->anchor,e->cursor),&ranges,&count);
   for(int i=0;i<count;i++){
    int a=PANGO_PIXELS(ranges[i*2]),b=PANGO_PIXELS(ranges[i*2+1]);
    DrawRectangle(tx+offset+a,y-2,b-a,size+4,Fade(AppTheme.border,.35f));
   }
   g_free(ranges);
  }
 }
 UiText(s,tx,y,size,AppTheme.text);if(active&&fmod(GetTime(),1)<.55)DrawLine(tx+cx+1,y-1,tx+cx+1,y+size+2,AppTheme.text);
 EndScissorMode();if(modalDrawing)BeginScissorMode(old.x,old.y,old.width,old.height);
}
