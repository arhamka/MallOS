static unsigned admin_tab,member,desired_role;
static bool enable;
static void admin_reset(void) {
    admin_tab=member=0;
}
static void admin_view(void) {
    char buf[48];
    if (editing) {
        panel((box){232,160,1000,495},PANEL,EDGE);
        label(264,187,editing==SET_ACCOUNT ? "Change account":"Change enrollment",BOLD,HIGHLIGHT);
        label(692,189,fields[1].text,BODY,TEXT);
        button(264,255,220,enable ? "Enabled":"Disabled",TEAM_TOGGLE,enable,false);
        if (editing==SET_ACCOUNT) {
            button(499,255,230,roles[desired_role],TEAM_ROLE,false,false);
            if (desired_role==TENANT) input_field(0,756,229,229,"Shop unit");
        }
        label(264,354,"This change can end active sessions. Verify the identity and access level.",BODY,WARN);
        input_field(5,264,401,536,"Re-enter your administrator password");
        button(264,550,198,"Cancel",DISMISS,false,false);
        button(794,550,322,"Confirm access change",TEAM_COMMIT,true,client.stale || mall.pending);
        return;
    }
    button(232,152,221,"Accounts",TEAM_USERS,!admin_tab,false);
    button(464,152,235,"Workstations",TEAM_NODES,admin_tab==1,false);
    button(710,152,217,"Audit log",TEAM_AUDIT,admin_tab==2,false);
    button(940,152,291,"Device registry on map",MAP,false,false);
    if (admin_tab==2) {
        const struct body *a=&mall.audit;
        panel((box){232,220,1000,430},PANEL,EDGE);
        label(265,246,"Verified audit record",BOLD,TEXT);
        label(844,249,number(buf,"Latest known   #",mall.watermark),SMALL,MUTED);
        if (a->after) {
            label(265,304,number(buf,"#",a->after),BOLD,HIGHLIGHT);
            stamp(495,308,a->timestamp);
            label(265,363,a->detail,BODY,TEXT);
            if (a->op) {
                label(265,421,number(buf,"Actor    ",a->value),SMALL,MUTED);
                label(495,421,number(buf,"Source    ",a->target),SMALL,MUTED);
                label(731,421,"Target / operation",SMALL,MUTED);
                label(918,421,a->name,SMALL,HIGHLIGHT);
                label(265,463,number(buf,"Result code    ",a->status),SMALL,MUTED);
            }
        }
        button(265,557,174,"Older",TEAM_BACK,false,a->after<=1);
        button(454,557,174,"Newer",TEAM_NEXT,false,!a->after || a->after>=mall.watermark);
        button(974,557,220,"Latest",TEAM_LAST,false,!mall.watermark);
        return;
    }
    unsigned n=0;
    for (unsigned i=0;i<mall.members_count;i++) {
        if (mall.members[i].station!=admin_tab) continue;
        if (n>=offset && n<offset+ROWS && member==i+1) break;
        n++;
    }
    if (n>=offset+ROWS || n>=mall.members_count || !member || mall.members[member-1].station!=admin_tab)
        member=0;
    n=0;
    panel((box){232,218,603,449},PANEL,EDGE);
    label(254,239,"IDENTITY",SMALL,MUTED);
    label(467,239,admin_tab ? "PRESENCE":"ROLE",SMALL,MUTED);
    label(709,239,"ACCESS",SMALL,MUTED);
    for (unsigned i=0;i<mall.members_count;i++) {
        const struct member *m=mall.members+i;
        if (m->station!=admin_tab) continue;
        unsigned j=n++;
        if (j<offset || j>=offset+ROWS) continue;
        if (!member) member=i+1;
        int y=274+46*(j-offset);
        box b={242,y,582,43};
        bool hot=clickable(b,MEMBER_ID+i,false);
        panel(b,member==i+1 ? ACTIVE:PANEL,hot ? TEXT:member==i+1 ? ACCENT:PANEL);
        limited_label(254,y+10,196,m->name,TEXT);
        label(467,y+10,admin_tab ? (m->status ? health[m->status]:"Offline"):roles[m->role],SMALL,HIGHLIGHT);
        label(709,y+10,m->enabled ? "Enabled":"Disabled",SMALL,m->enabled ? OK:WARN);
    }
    button(511,610,146,"Previous",PREV,false,!offset);
    button(668,610,146,"Next",NEXT,false,offset+ROWS>=n);
    if (!member) return;
    const struct member *m=mall.members+member-1;
    panel((box){850,218,381,449},PANEL,EDGE);
    label(869,244,number(buf,admin_tab ? "Station   #":"Account   #",m->id),BOLD,HIGHLIGHT);
    label(869,302,m->name,BODY,TEXT);
    label(869,356,admin_tab ? "Last heartbeat":"Last sign-in",SMALL,MUTED);
    if (m->last) stamp(1051,356,m->last);
    else label(1051,356,"None",SMALL,MUTED);
    if (m->user) label(869,410,number(buf,"Signed in user   #",m->user),BODY,TEXT);
    if (m->shop) label(869,410,number(buf,"Assigned unit   ",m->shop),BODY,TEXT);
    if (!m->station && m->status) label(869,458,"Temporarily locked",BODY,WARN);
    bool self=m->station ? m->id==client.node:!strcmp(m->name,client.name);
    button(869,593,335,self ? "Current identity":"Manage access",TEAM_EDIT,false,
           self || client.stale || mall.pending);
}
static void admin_action(unsigned a) {
    if (a>=MEMBER_ID) {
        member=a-MEMBER_ID+1;
        return;
    }
    if (a<=TEAM_AUDIT) {
        admin_tab=a-TEAM_USERS;
        member=offset=0;
        if (a==TEAM_AUDIT) read_audit(mall.watermark);
        return;
    }
    switch (a) {
    case TEAM_BACK: read_audit(mall.audit.after-1); break;
    case TEAM_NEXT: read_audit(mall.audit.after+1); break;
    case TEAM_LAST: read_audit(mall.watermark); break;
    case TEAM_EDIT: {
        const struct member *m=mall.members+member-1;
        reset_form();
        enable=m->enabled;
        desired_role=m->role;
        editing=m->station ? SET_ENROLLMENT:SET_ACCOUNT;
        proposal=(struct body){.op=editing,.name="confirm",.target=m->id};
        set_text(1,m->name);
        set_value(0,m->shop);
        view.hover=view.focus=-1;
        break;
    }
    case TEAM_TOGGLE: enable=!enable; break;
    case TEAM_ROLE: desired_role=desired_role%5+1; break;
    case TEAM_COMMIT:
        if (!fields[5].length || fields[5].length>=64) {
            mall.notice="Enter your password.";
            return;
        }
        if (editing==SET_ACCOUNT && desired_role==TENANT && (!numeric(0) || numeric(0)>UNIT_COUNT)) {
            mall.notice="Enter a valid shop unit.";
            return;
        }
        proposal.value=editing==SET_ACCOUNT ? (enable<<8)|desired_role:enable;
        proposal.after=editing==SET_ACCOUNT && desired_role==TENANT ? numeric(0):0;
        memcpy(proposal.secret,fields[5].text,fields[5].length);
        send_change(proposal);
        reset_form();
        view.hover=view.focus=-1;
        break;
    }
}
