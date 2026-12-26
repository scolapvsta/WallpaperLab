#pragma once
#include <glib.h>

// Unicode canonical equivalence and locale-independent full case folding.
static char* SearchFold(const char* text){
    char* valid=g_utf8_make_valid(text,-1);
    char* folded=g_utf8_casefold(valid,-1);
    char* normalized=g_utf8_normalize(folded,-1,G_NORMALIZE_ALL_COMPOSE);
    g_free(folded);g_free(valid);
    return normalized;
}
static bool stristr(const char* text,const char* query){
    if(!query||!*query)return true;
    char* haystack=SearchFold(text);
    char* needle=SearchFold(query);
    bool match=strstr(haystack,needle)!=NULL;
    g_free(haystack);g_free(needle);
    return match;
}
