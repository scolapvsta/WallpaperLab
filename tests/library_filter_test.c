#include <stdbool.h>
#include <string.h>
#include "library_filter.h"
int main(void){
    if(!stristr("Зимний лес","ЗИМНИЙ")||!stristr("Straße","STRASSE"))return 1;
    if(!stristr("café","CAFE\xcc\x81")||!stristr("ＭＯＯＮ","moon"))return 2;
    if(!stristr("首都の夜","の夜")||stristr("café","tea")||!stristr("",""))return 3;
    return 0;
}
