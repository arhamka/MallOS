#include "graphics.h"
void application(long arg){
    (void)arg;
    graphics();
    CHECK(call(PRESENT,0,0)==BAD_ADDRESS);
    box r={1,0,canvas.w,1};
    CHECK(call(PRESENT,(long)&r,0)==INVALID);
    fill((box){-10,-10,80,80},0x162238);
    border((box){0,0,64,64},0x14b8a6);
    line(-5,-5,60,60,0x3b82f6);
    label(6,4,"OS",BOLD,0xffffff);
    cursor(38,43);
    for(int i=0;i<64;i++)present((box){-1,-1,71,71});
    PRINT("graphics verified");
}
