// Exercise Pango text editing without a desktop, GPU or system clipboard.
#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
static const char* lab_font_family(void){return "Sans";}
static int lab_font_revision(void){return 1;}
static int lab_option(const char* key){(void)key;return 1;}
#include "shaped_text.h"
static bool modalDrawing;
static Rectangle inputClip;
static struct {Color border,text;} AppTheme;
static void UiText(const char* text,int x,int y,int size,Color color){}
#include "text_edit.h"
#define CHECK(test) do{if(!(test)){fprintf(stderr,"%d: %s\n",__LINE__,#test);return 1;}}while(0)
int main(void){
 const char* clusters[]={"a\u0301","عَ","نُ","👨‍👩‍👧‍👦","👍🏾","🇮🇹","कि","কা"};
 for(size_t n=0;n<sizeof(clusters)/sizeof(*clusters);n++){
  char s[256];snprintf(s,sizeof(s),"A%sB",clusters[n]);
  int end=strlen(s)-1;
  CHECK(EditNext(s,1)==end);
  CHECK(EditPrev(s,end)==1);
  TextEdit e={end,1};CHECK(EditInsert(&e,s,sizeof(s),""));CHECK(!strcmp(s,"AB"));
  e=(TextEdit){1,1};CHECK(!EditInsert(&e,s,end+1,clusters[n]));CHECK(!strcmp(s,"AB"));
 }
 char s[32]="OK";TextEdit e={2,0};
 CHECK(!EditInsert(&e,s,sizeof(s),"\xf4\x90\x80\x80\xed\xa0\x80\xe0\x80\x80"));
 CHECK(!strcmp(s,"OK"));
 CHECK(EditInsert(&e,s,sizeof(s),"A\n\tB\u2028C"));CHECK(!strcmp(s,"ABC"));
 const char* words[]={"العربية","اردو","عَرَبِيّ"};
 for(int i=0;i<3;i++){
  const char* word=words[i];int end=strlen(word);
  PangoLayout* layout=EditorLayout(word,16);
  CHECK(EditCaret(layout,0)>EditCaret(layout,end));
  CHECK(EditVisual(word,0,1,false)==0);
  CHECK(EditVisual(word,end,-1,false)==end);
  CHECK(EditVisual(word,0,-1,false)==EditNext(word,0));
  CHECK(EditVisual(word,end,1,false)==EditPrev(word,end));
  CHECK(EditVisual(word,0,-1,true)==end);
 }
 const char* mixed="A مرحبا B";
 PangoLayout* layout=EditorLayout(mixed,16);
 int* ranges=NULL,count=0;
 pango_layout_line_get_x_ranges(pango_layout_get_line_readonly(layout,0),0,strlen("A مر"),&ranges,&count);
 CHECK(count>=2&&ranges[1]<ranges[2]);g_free(ranges);
 CHECK(EditVisual("abc def",0,1,true)==4);
 CHECK(EditVisual("abc def",4,-1,true)==0);
 CHECK(shapedRasterizations==0);
 return 0;
}
