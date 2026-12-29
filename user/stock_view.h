// Stock UI reads the authenticated unit cache only. Product IDs never
// index the public place table.
static bool shop_open;
static const char *const stock_labels[]={"Available","Low stock","Empty","Archived"};
static const char *const stock_filters[]={"Active products","Available","Low stock","Empty","Archived"};
static color stock_color(unsigned status) {
    return status==LOW ? WARN:status==EMPTY ? RED:status==RETIRED ? OFF:OK;
}
static const char *money(char *buf,unsigned amount) {
    char *p=decimal(buf,amount/100);
    *p++='.';
    *p++='0'+amount/10%10;
    *p++='0'+amount%10;
    *p=0;
    return buf;
}
static void limited_label(int x,int y,int width,const char *text,color ink) {
    char buf[68]={0};
    size_t n=strlen(text);
    if (n>64) n=64;
    memcpy(buf,text,n);
    while (n && measure(buf,SMALL)>width) {
        --n;
        memcpy(buf+n,"...",4);
    }
    label(x,y,buf,SMALL,ink);
}
static bool stock_match(const struct product *p) {
    return (!filter || p->category==filter) &&
        (!stock_filter ? p->status!=RETIRED : p->status==stock_filter-1) &&
        (contains(p->sku) || contains(p->name));
}
static void stock_metrics(void) {
    char buf[24];
    unsigned count=0,quantity=0,low=0,empty=0;
    for (unsigned i=0;i<mall.products;i++) {
        struct product *p=mall.items+i;
        if (p->status==RETIRED) continue;
        count++;
        quantity+=p->stock;
        low+=p->status==LOW;
        empty+=p->status==EMPTY;
    }
    metric(232,147,239,"ACTIVE PRODUCTS",number(buf,"",count),TEXT);
    metric(482,147,245,"UNITS IN STOCK",number(buf,"",quantity),HIGHLIGHT);
    metric(738,147,239,"LOW STOCK",number(buf,"",low),low ? WARN:TEXT);
    metric(988,147,248,"OUT OF STOCK",number(buf,"",empty),empty ? RED:TEXT);
}
static void movement_list(const struct product *p) {
    unsigned rows[MOVEMENTS],n=0;
    char buf[40];
    for (unsigned i=0;i<mall.movements;i++)
        if (mall.moves[i].id==p->id) rows[n++]=i;
    if (move_offset>=n) move_offset=0;
    label(923,450,"MOVEMENTS   /   UTC",SMALL,MUTED);
    if (!n) label(923,482,"No recent movements",SMALL,MUTED);
    for (unsigned j=move_offset;j<n && j<move_offset+3;j++) {
        const struct movement *m=mall.moves+rows[j];
        int y=480+33*(j-move_offset);
        stamp(923,y,m->time);
        char *end=decimal(buf,m->before);
        memcpy(end," > ",3);
        decimal(end+3,m->after);
        label(1046,y,buf,SMALL,m->before>m->after ? WARN:HIGHLIGHT);
    }
    button(922,589,137,"Newer",NEWER,false,!move_offset);
    button(1068,589,149,"Older",OLDER,false,move_offset+3>=n);
}
static void inventory_view(void) {
    char buf[48];
    for (unsigned i=1;i<=place_count;i++) if (places[i].kind==SHOP && places[i].unit==client.shop) {
        label(432,100,places[i].name,BODY,HIGHLIGHT);
        label(598,102,number(buf,"Unit ",client.shop),SMALL,TEXT);
    }
    stock_metrics();
    find_box(232,245,236);
    button(478,245,189,categories[filter],FILTER,filter,false);
    button(677,245,212,stock_filters[stock_filter],STOCK_FILTER,stock_filter,false);
    bool disabled=mall.pending || client.stale;
    button(905,245,331,"Add product",NEW_ITEM,true,disabled || mall.products==PRODUCT_LIMIT);
    matches=0;
    for (unsigned i=0;i<mall.products;i++)
        if (stock_match(mall.items+i)) matched[matches++]=i+1;
    if (offset>=matches) offset=0;
    panel((box){232,298,657,381},PANEL,EDGE);
    const int x[]={247,351,540,644,732,803};
    const char *const headers[]={"SKU","PRODUCT","PKR","QTY","MIN","STATE"};
    for (unsigned i=0;i<6;i++) label(x[i],311,headers[i],SMALL,MUTED);
    bool found=false;
    for (unsigned j=offset;j<matches && j<offset+ROWS;j++)
        if (matched[j]==item_focus) found=true;
    if (!found) {
        item_focus=matches ? matched[offset]:0;
        move_offset=0;
    }
    for (unsigned j=offset;j<matches && j<offset+ROWS;j++) {
        unsigned k=matched[j];
        const struct product *p=mall.items+k-1;
        int y=342+40*(j-offset);
        box b={240,y,641,37};
        bool hot=clickable(b,ITEM_ID+k,false);
        panel(b,k==item_focus ? ACTIVE:PANEL,hot ? TEXT:k==item_focus ? ACCENT:PANEL);
        limited_label(x[0],y+8,96,p->sku,HIGHLIGHT);
        limited_label(x[1],y+8,180,p->name,TEXT);
        label(x[2],y+8,money(buf,p->price),SMALL,TEXT);
        label(x[3],y+8,number(buf,"",p->stock),SMALL,TEXT);
        label(x[4],y+8,number(buf,"",p->threshold),SMALL,MUTED);
        status(x[5]+6,y+8,p->status==AVAILABLE ? "OK":p->status==LOW ? "Low":
              p->status==EMPTY ? "Empty":"Closed",stock_color(p->status));
    }
    if (!matches) label(247,361,"No products match these filters.",BODY,MUTED);
    label(248,639,number(buf,"Matches   ",matches),SMALL,MUTED);
    button(579,630,142,"Previous",PREV,false,!offset);
    button(735,630,138,"Next",NEXT,false,offset+ROWS>=matches);
    if (!item_focus) return;
    const struct product *p=mall.items+item_focus-1;
    panel((box){905,298,331,381},PANEL,EDGE);
    limited_label(923,312,293,p->name,TEXT);
    label(923,342,p->sku,SMALL,HIGHLIGHT);
    status(1093,342,stock_labels[p->status],stock_color(p->status));
    label(923,371,categories[p->category],SMALL,MUTED);
    label(1101,371,number(buf,"ID ",p->id),SMALL,MUTED);
    disabled|=p->status==RETIRED;
    button(922,399,137,"Edit",ALTER_ITEM,false,disabled);
    button(1068,399,149,"Adjust stock",ADJUST,true,disabled);
    movement_list(p);
    button(922,634,295,"Archive at zero stock",RETIRE,false,disabled || p->stock);
}

static void retail_form(void) {
    bool listing=editing==EDIT_SHOP,adjust=editing==ADD_STOCK || editing==REMOVE_STOCK;
    const char *title=listing ? "Directory listing":adjust ? "Record stock movement":
        editing==CREATE_PRODUCT ? "Add product":"Edit product";
    panel((box){232,160,1004,504},PANEL,EDGE);
    label(263,183,title,BOLD,HIGHLIGHT);
    if (listing) {
        label(652,185,places[selected].name,BODY,TEXT);
        input_field(0,263,246,830,"Public contact   /   1 to 39 characters");
        if (client.role!=TENANT) {
            input_field(1,263,342,296,"Opening minute   /   0 to 1439");
            input_field(2,580,342,296,"Closing minute   /   1 to 1440");
            button(896,367,187,shop_open ? "Open":"Closed",SHOP_TOGGLE,shop_open,false);
            label(263,451,"Local time. For example, 600 means 10 a.m. and 1260 means 9 p.m.",BODY,MUTED);
        } else label(263,362,"Management maintains operating hours and status.",BODY,MUTED);
    } else if (adjust) {
        label(263,239,fields[1].text,BODY,TEXT);
        char buf[48];
        label(263,283,number(buf,"Starting quantity   ",numeric(2)),BODY,MUTED);
        button(263,341,216,"Add",PLUS,editing==ADD_STOCK,false);
        button(493,341,216,"Remove",MINUS,editing==REMOVE_STOCK,false);
        input_field(0,263,417,446,"Quantity   /   whole units");
    } else {
        input_field(0,263,239,264,"SKU   /   A-Z, 0-9, hyphen");
        input_field(1,543,239,630,"Product name   /   1 to 31 characters");
        input_field(2,263,339,282,"Price in paisa   /   100 per PKR");
        input_field(3,561,339,264,"Low-stock threshold");
        if (editing==CREATE_PRODUCT) input_field(4,841,339,332,"Opening quantity");
        label(263,452,"Category",BODY,MUTED);
        button(402,442,248,categories[draft_category],CATEGORY,true,false);
        label(263,518,"Stock and threshold range from 0 to 1,000,000. Use Adjust stock for later movements.",SMALL,MUTED);
    }
    button(263,589,211,"Cancel",DISMISS,false,false);
    button(911,589,262,"Review changes",REVIEW,true,client.stale || mall.pending);
}
static void retail_edit(unsigned action) {
    reset_form();
    view.hover=view.focus=-1;
    mall.notice=NULL;
    if (action==EDIT_CONTACT) {
        const struct listing *l=mall.shops+selected;
        editing=EDIT_SHOP;
        proposal=(struct body){.op=editing,.target=selected,.after=l->version,.name="confirm"};
        set_text(0,l->contact);
        set_value(1,l->from);
        set_value(2,l->until);
        shop_open=l->open;
        return;
    }
    if (action==NEW_ITEM) {
        editing=CREATE_PRODUCT;
        proposal=(struct body){.op=editing,.target=client.shop};
        draft_category=1;
        set_value(3,3);
        set_value(4,0);
        return;
    }
    const struct product *p=mall.items+item_focus-1;
    proposal=(struct body){.target=p->id,.after=p->version};
    set_text(1,p->name);
    if (action==ALTER_ITEM) {
        editing=proposal.op=EDIT_PRODUCT;
        set_text(0,p->sku);
        set_value(2,p->price);
        set_value(3,p->threshold);
        draft_category=p->category;
    } else {
        memcpy(proposal.name,"confirm",8);
        if (action==RETIRE) {
            proposal.op=ARCHIVE_PRODUCT;
            review_form("Permanently archive this zero-stock item?");
        } else {
            editing=ADD_STOCK;
            set_value(2,p->stock);
        }
    }
}
static void retail_review(void) {
    if (editing==EDIT_SHOP) {
        if (!fields[0].length || fields[0].length>=40 || fields[0].text[0]==' ') {
            mall.notice="Enter a contact of 1 to 39 characters.";
            return;
        }
        proposal.status=numeric(1);
        proposal.timestamp=numeric(2);
        proposal.value=shop_open;
        if (proposal.status>=proposal.timestamp || proposal.timestamp>1440) {
            mall.notice="Closing must follow opening within the day.";
            return;
        }
        memcpy(proposal.secret,fields[0].text,sizeof(proposal.secret));
        review_form("Publish these directory changes?");
        return;
    }
    if (editing==ADD_STOCK || editing==REMOVE_STOCK) {
        unsigned qty=numeric(0),old=numeric(2);
        if (!qty || qty>(editing==ADD_STOCK ? MAX_STOCK-old:old)) {
            mall.notice="Use a positive quantity within stock limits.";
            return;
        }
        proposal.op=editing;
        proposal.value=qty;
        char summary[56]="Change stock from ";
        char *end=decimal(summary+strlen(summary),old);
        memcpy(end," to ",4);
        end=decimal(end+4,editing==ADD_STOCK ? old+qty:old-qty);
        memcpy(end,"?",2);
        review_form(summary);
        return;
    }
    struct product p={.category=draft_category,.price=numeric(2),.threshold=numeric(3),
        .stock=editing==CREATE_PRODUCT ? numeric(4):0};
    if (!fields[0].length || fields[0].length>15) {
        mall.notice="SKU needs 1 to 15 characters.";
        return;
    }
    for (unsigned j=0;j<fields[0].length;j++) {
        char c=fields[0].text[j];
        p.sku[j]=c>='a' && c<='z' ? c-32:c;
    }
    memcpy(p.name,fields[1].text,sizeof(p.name));
    if (!valid_product(&p)) {
        mall.notice=!p.price || p.price>MAX_PRICE ? "Price must be 1 to 99999999 paisa.":
            p.stock>MAX_STOCK || p.threshold>MAX_STOCK ? "Quantity or threshold exceeds 1000000.":
            "Check SKU, name length and outer spaces.";
        return;
    }
    for (unsigned i=0;i<mall.products;i++)
        if (!strcmp(mall.items[i].sku,p.sku) && (editing==CREATE_PRODUCT || mall.items[i].id!=proposal.target)) {
            mall.notice="SKU already used by this shop.";
            return;
        }
    proposal.value=p.stock;
    proposal.timestamp=((uint64_t)p.threshold<<32)|p.price;
    proposal.status=p.category;
    memcpy(proposal.name,p.sku,sizeof(p.sku));
    memcpy(proposal.secret,p.name,sizeof(p.name));
    review_form(editing==CREATE_PRODUCT ? "Create this product and opening balance?":"Apply these product changes?");
}
