#include <stdio.h>
#include "../core/state.h"
static int32_t lr[512];
int main(int c,char**v){int l,k;FILE*f=fopen(v[1],"wb");(void)c;
for(l=0;l<64;l++){gb_init();gb_render(lr,256);gb_panic();for(k=0;k<500;k++)gb_render(lr,256);eng_note(l,INST[l].note,100,1);for(k=0;k<172;k++){if(k==86)eng_note(l,INST[l].note,0,0);gb_render(lr,256);fwrite(lr,4,512,f);}}return 0;}
