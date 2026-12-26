#pragma once
// The catalog is immutable between scan commits. Reuse an exact query snapshot
// while drawing and scrolling. Carousel order and membership can change separately.
typedef struct {
    int page,type,audio,origin,any,groups;
    bool favorites,resolution[64];
    char search[sizeof(searchBuffer)];
} LibraryQuery;
static LibraryQuery lastLibraryQuery;
static int libraryMatches[MAX_POSSIBLE_WALLPAPERS];

static int VisibleWallpapers(int* indices){
    if(page!=0&&page!=1)return 0;
    LibraryQuery query={0};
    query.page=page;query.type=filterType;query.audio=filterAudio;query.origin=filterSource;
    query.any=lab_option("filter_any");query.favorites=page==0&&favoritesOnly;
    for(int g=0;g<6;g++)if(wholeResGroups[g])query.groups|=1<<g;
    memcpy(query.resolution,selectedResolutions,sizeof(selectedResolutions));
    snprintf(query.search,sizeof(query.search),"%s",searchBuffer);
    if(memcmp(&lastLibraryQuery,&query,sizeof(query))){
        libraryPage=1;g_scroll.y=g_smoothScrollY=0;
        lastLibraryQuery=query;libraryDirty=true;
    }
    if(libraryDirty){
        libraryTotal=0;
        int codes[64],count=ActiveResolutionCodes(codes);
        int available=page==1?lab_carousel_count():wallpaper_count;
        char* needle=*query.search?SearchFold(query.search):NULL;
        for(int n=0;n<available&&libraryTotal<MAX_POSSIBLE_WALLPAPERS;n++){
            int i=page==1?lab_carousel_item(n):n;
            if(i<0||i>=wallpaper_count||deleted[i]||(query.favorites&&!lab_favorite(i)))continue;
            if(needle){
                char* title=SearchFold(lab_title(i));
                bool match=strstr(title,needle)!=NULL;
                g_free(title);
                if(!match)continue;
            }
            if(lab_matches_grouped(i,query.type,query.audio,codes,count,query.groups,query.origin))
                libraryMatches[libraryTotal++]=i;
        }
        g_free(needle);libraryDirty=false;
    }
    int begin=0,count=libraryTotal;
    if(page==0){
        int per=lab_option("page_size");if(per<=0)per=100;
        int pages=(libraryTotal+per-1)/per;
        libraryPage=Clamp(libraryPage,1,pages?pages:1);
        begin=(libraryPage-1)*per;count=fminf(per,libraryTotal-begin);
    }
    memcpy(indices,libraryMatches+begin,count*sizeof(int));
    return count;
}
