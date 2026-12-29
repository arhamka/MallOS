#include "scene_buffer.h"
#include "ui.h"
#include "graphics.h"
void application(long arg) {
    (void)arg;
    graphics();
    CHECK(raster_checks());
    PRINT("3D visibility verified");
    for (int i=0;i<FACES;i++) {
        CHECK(measure("WW",i)>measure("ii",i));
        CHECK(measure("00",i)==measure("0",i)*2);
        CHECK(measure("\xff",i)==measure("?",i));
    }
    fill((box){100,20,120,50},CANVAS);
    CHECK(paragraph((box){100,20,measure("hello",BODY),48},"hello hello",BODY,TEXT)==2);
    caption(160,20,32,"A label that needs truncation",MEDIUM,TEXT);
    for (int y=20;y<68;y++) CHECK(canvas.pixels[y*canvas.w+192]==CANVAS);
    for (int id=0; id<SYMBOL_COUNT; id++) {
        fill((box){101,20,22,22},CANVAS);
        icon(id,102,21,HIGHLIGHT);
        unsigned ink=0;
        for (int j=0;j<22;j++)
            for (int i=0;i<22;i++)
                if (canvas.pixels[(20+j)*canvas.w+101+i]!=CANVAS) {
                    CHECK(i && i<21 && j && j<21);
                    ink++;
                }
        CHECK(ink>=20 && ink<320);
    }
    CHECK(call(PRESENT, 0, 0) == BAD_ADDRESS);
    box r = {1, 0, canvas.w, 1};
    for (int i=0;i<FACES;i++) {
        CHECK(measure("WW",i)>measure("ii",i));
        CHECK(measure("00",i)==measure("0",i)*2);
        CHECK(measure("\xff",i)==measure("?",i));
    }
    fill((box){100,20,120,50},CANVAS);
    CHECK(paragraph((box){100,20,measure("hello",BODY),48},"hello hello",BODY,TEXT)==2);
    caption(160,20,32,"A label that needs truncation",MEDIUM,TEXT);
    for (int y=20;y<68;y++) CHECK(canvas.pixels[y*canvas.w+192]==CANVAS);
    for (int id=0; id<SYMBOL_COUNT; id++) {
        fill((box){101,20,22,22},CANVAS);
        icon(id,102,21,HIGHLIGHT);
        unsigned ink=0;
        for (int j=0;j<22;j++)
            for (int i=0;i<22;i++)
                if (canvas.pixels[(20+j)*canvas.w+101+i]!=CANVAS) {
                    CHECK(i && i<21 && j && j<21);
                    ink++;
                }
        CHECK(ink>=20 && ink<320);
    }
    CHECK(call(PRESENT, (long)&r, 0) == INVALID);
    fill((box){-10, -10, 80, 80}, 0x162238);
    border((box){0, 0, 64, 64}, 0x14b8a6);
    line(-5, -5, 60, 60, 0x3b82f6);
    label(6, 4, "OS", BOLD, 0xffffff);
    cursor(38, 43);
    for (int i = 0; i < 64; i++)
        present((box){-1, -1, 71, 71});
    struct stack stack = {120, 80, 320, 8};
    struct control fields[] = {
        {.kind = SECRET, .bounds = row(&stack, 48), .caption = "Password"},
        {.kind = NAV, .bounds = row(&stack, 48), .caption = "Disabled", .disabled = true},
        {.kind = BUTTON, .bounds = row(&stack, 48), .caption = "Apply"}};
    struct view v = {fields, 3, 0, -1, -1, 0};
    struct event e = {.type = KEY, .down = 1, .ch = 65};
    for (int i = 0; i < 1024; i++)
        dispatch(&v, e);
    CHECK(fields[0].length == 64);
    draw_controls(&v);
    CHECK(fields[0].first && fields[0].caret == 64);
    struct event drag = {.type = POINTER, .x = 419, .y = 100, .buttons = 1};
    dispatch(&v, drag);
    CHECK(fields[0].anchor == 64);
    // The press is in the padding. End three mask advances before the last caret.
    drag.x = fields[0].bounds.x + 16 + (61 - fields[0].first) * 13;
    dispatch(&v, drag);
    drag.buttons = 0;
    dispatch(&v, drag);
    CHECK(fields[0].anchor == fields[0].caret + 3);
    dispatch(&v, (struct event){.type = KEY, .down = 1, .ch = 8});
    CHECK(fields[0].length == 61 && !fields[0].text[61] && !fields[0].text[63]);
    clear(fields);
    dispatch(&v, e);
    e.ch = 9;
    dispatch(&v, e);
    CHECK(v.focus == 2);
    e.ch = 10;
    CHECK(dispatch(&v, e) == 2);
    e = (struct event){.type = POINTER, .x = 125, .y = 204, .buttons = 1};
    dispatch(&v, e);
    e.buttons = 0;
    CHECK(dispatch(&v, e) == 2);
    draw_controls(&v);
    CHECK(canvas.pixels[102 * canvas.w + 139] == 0xf5f5f7);
    dialog((box){120, 260, 320, 90}, "Panel", "Dialog");
    CHECK(canvas.pixels[260 * canvas.w + 200] == 0x55555b);
    CHECK(canvas.pixels[260 * canvas.w + 120] != 0x55555b);
    CHECK(blend(0,0xffffff,128)==0x7f7f7f);
    CHECK(ease(10,10,8)==0 && ease(10,14,8)==224 && ease(10,18,8)==256);
    reduced_motion=true;
    CHECK(ease(0,0,10)==256);
    reduced_motion=false;
    toggle(100,400,true,false);
    CHECK(canvas.pixels[412*canvas.w+132]==TEXT);
    slider((box){150,400,200,24},150,ACCENT);
    CHECK(canvas.pixels[412*canvas.w+350]==TEXT);
    // Leave exactly one page and force a partial allocation failure
    // through the real Ring 3 quota. No partially built buffer may escape.
    for (long addr=0x10000000+((canvas.w*canvas.h*4+4095)&~4095);addr<0x10fff000;addr+=4096)
        CHECK(call(GROW,4096,0)==addr);
    CHECK(!allocate3() && unavailable && !samples && !scene);
    CHECK(!allocate3() && call(GROW,4096,0)==NO_MEMORY);
    fill((box){310,390,16,8},HIGHLIGHT);
    present((box){310,390,16,8});
    CHECK(canvas.pixels[390*canvas.w+310]==HIGHLIGHT);
    PRINT("3D quota refusal and 2D recovery verified");
    PRINT("MallUI verified");
    PRINT("graphics verified");
}
