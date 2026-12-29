"""Typeset the MallOS report and build an editable widescreen lecture deck."""
import json
from pathlib import Path
from statistics import mean
import subprocess
from zipfile import ZipFile

from docx import Document
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.oxml import OxmlElement
from docx.oxml.ns import qn
from docx.shared import Inches as Inch, Pt as Point, RGBColor as Ink
from pptx import Presentation
from pptx.dml.color import RGBColor
from pptx.enum.shapes import MSO_SHAPE
from pptx.enum.text import MSO_ANCHOR, PP_ALIGN
from pptx.util import Inches, Pt

from soak_report import summarize
from office_privacy import scrub

DOCS=Path("docs")
E=DOCS/"evidence/m72"
LATEST=E
OUT=Path("build/academic")
SILVER="D6D6DF"
WHITE="F5F5F7"
MUTED="B4B4BB"
GRAPHITE="141416"
PANEL="28282B"
BLUE="60AFFF"
GOLD="FFC773"
W,H=13+1/3,7.5
TEAM="MallOS project team"


def report():
    path=OUT/"MallOS-report.docx"
    subprocess.run(["pandoc","--from=markdown","--resource-path=docs",
                    str(DOCS/"ACADEMIC_REPORT.md"),"-o",str(path)],check=True)
    doc=Document(path)
    doc.core_properties.title="MallOS | Unified Smart Shopping Mall Operating System"
    section=doc.sections[0]
    section.page_width=Inch(8.27)
    section.page_height=Inch(11.69)
    section.left_margin=section.right_margin=Inch(.88)
    section.top_margin=section.bottom_margin=Inch(.92)
    section.different_first_page_header_footer=True
    styles={s.name:s for s in doc.styles}
    for style in ("Normal","Body Text","First Paragraph","Caption","Image Caption",
                  "Heading 1","Heading 2","Title","Subtitle"):
        if style not in styles:
            continue
        s=styles[style]
        s.font.name="Calibri"
        heading=style.startswith("Heading")
        s.font.size=Point({"Heading 1":24,"Heading 2":15,"Title":40,
                            "Subtitle":19,"Image Caption":10,"Caption":10}.get(style,11))
        s.font.color.rgb=Ink.from_string("595574" if style in ("Heading 2","Subtitle","Image Caption")
                                        else "222226" if heading or style=="Title" else "303035")
        s.paragraph_format.space_after=Point(7)
        s.paragraph_format.space_before=Point(9 if heading else 0)
        s.paragraph_format.line_spacing=1.07
        if style=="Heading 1":
            s.paragraph_format.page_break_before=True
    for part,text in ((section.header,"M A L L O S     /     OPERATING SYSTEMS LAB"),
                      (section.footer,"MallOS      •      M7.2                                        PROJECT REPORT       /       ")):
        p=part.paragraphs[0]
        r=p.add_run(text)
        r.font.size=Point(9)
        r.font.bold=True
        r.font.color.rgb=Ink.from_string("595574")
    field=OxmlElement("w:fldSimple")
    field.set(qn("w:instr"),"PAGE")
    p._p.append(field)
    for table,ratios in zip(doc.tables,((.64,.36),(.26,.74),(.26,.74),(.43,.19,.19,.19),
                                         (.46,.27,.27),(.52,.24,.24)),strict=True):
        table.autofit=False
        for col,ratio in zip(table.columns,ratios,strict=True):
            col.width=Inch(6.44*ratio)
            for cell in col.cells:
                cell.width=col.width
        for index,row in enumerate(table.rows):
            for cell in row.cells:
                shading=OxmlElement("w:shd")
                shading.set(qn("w:fill"),"343437" if not index else "EFEFF2" if index%2 else "FAFAFC")
                cell._tc.get_or_add_tcPr().append(shading)
                for para in cell.paragraphs:
                    para.paragraph_format.space_before=Point(2)
                    para.paragraph_format.space_after=Point(2)
                    for run in para.runs:
                        run.font.size=Point(10)
                        run.font.color.rgb=Ink.from_string("FFFFFF" if not index else "29292C")
    for shape in doc.inline_shapes:
        ratio=shape.height/shape.width
        shape.width=Inch(5.86)
        shape.height=int(shape.width*ratio)
    for p in doc.paragraphs:
        if p._p.xpath(".//w:drawing"):
            p.alignment=WD_ALIGN_PARAGRAPH.CENTER
            p.paragraph_format.keep_with_next=True
    doc.save(path)
    scrub(path)
    saved=Document(path)
    assert len(saved.inline_shapes)==8 and len(saved.tables)==6 and len(saved.paragraphs)>85
    headings=[p for p in saved.paragraphs if p.style.name=="Heading 1"]
    assert len(headings)==17 and all(p.style.paragraph_format.page_break_before for p in headings)
    print("Report",len(saved.paragraphs),"paragraphs",len(saved.inline_shapes),"figures")
    return path


class Deck:
    def __init__(self):
        self.p=Presentation()
        self.p.slide_width=Inches(W)
        self.p.slide_height=Inches(H)
        self.p.core_properties.title="MallOS | Operating Systems Lab"
        self.n=0

    def block(self,x,y,w,h,c,rounding=False):
        kind=MSO_SHAPE.ROUNDED_RECTANGLE if rounding else MSO_SHAPE.RECTANGLE
        s=self.s.shapes.add_shape(kind,Inches(x),Inches(y),Inches(w),Inches(h))
        s.fill.solid()
        s.fill.fore_color.rgb=RGBColor.from_string(c)
        s.line.fill.background()
        if rounding:
            s.adjustments[0]=.06

    def text(self,x,y,w,h,s,size=18,c=WHITE,bold=False,center=False):
        f=self.s.shapes.add_textbox(Inches(x),Inches(y),Inches(w),Inches(h)).text_frame
        f.margin_left=f.margin_right=f.margin_top=f.margin_bottom=0
        f.vertical_anchor=MSO_ANCHOR.MIDDLE
        f.word_wrap=True
        f.auto_size=None
        p=f.paragraphs[0]
        p.alignment=PP_ALIGN.CENTER if center else PP_ALIGN.LEFT
        p.space_before=p.space_after=Pt(0)
        p.line_spacing=1.06
        r=p.add_run()
        r.text=s
        r.font.name="Calibri"
        r.font.bold=bold
        r.font.size=Pt(size)
        r.font.color.rgb=RGBColor.from_string(c)

    def slide(self,section,title):
        self.s=self.p.slides.add_slide(self.p.slide_layouts[6])
        self.n+=1
        bg=self.s.background.fill
        bg.solid()
        bg.fore_color.rgb=RGBColor.from_string(GRAPHITE)
        self.block(.55,.42,.34,.07,SILVER)
        self.text(1,.26,10,.36,"M A L L O S     /     "+section.upper(),12,SILVER,True)
        self.text(12.12,.26,.7,.36,f"{self.n:02d}",13,MUTED,True,True)
        self.text(.55,.77,12.3,.68,title,31,WHITE,True)

    def image(self,name,x,y,w):
        self.s.shapes.add_picture(str(E/(name+".png")),Inches(x),Inches(y),width=Inches(w))

    def screen(self,section,title,name,points):
        self.slide(section,title)
        self.image(name,.53,1.89,8.76)
        for i,(label,body) in enumerate(points):
            y=1.87+1.75*i
            self.text(9.56,y,3.33,.42,label,18,SILVER if i!=1 else BLUE,True)
            self.text(9.56,y+.47,3.27,1.05,body,15.5)

    def columns(self,section,title,items,note):
        self.slide(section,title)
        for i,(label,body) in enumerate(items):
            x=.55+4.16*i
            self.block(x,1.89,3.9,3.99,PANEL,True)
            self.text(x+.25,2.14,3.37,.51,f"0{i+1}",14,[SILVER,BLUE,GOLD][i],True)
            self.text(x+.25,2.83,3.37,.63,label,22,WHITE,True)
            self.text(x+.25,3.58,3.36,1.94,body,17,MUTED)
        self.text(.58,6.24,12.15,.72,note,17,SILVER,True)

    def bars(self,section,title,rows,note):
        self.slide(section,title)
        scale=7.2/max(v for _,v,_ in rows)
        for i,(name,value,unit) in enumerate(rows):
            y=1.94+4.07*i/len(rows)
            self.text(.62,y,2.73,.5,name,17,WHITE,True)
            self.block(3.42,y+.11,7.2,.27,PANEL)
            self.block(3.42,y+.11,scale*value,.27,(BLUE,SILVER,GOLD,SILVER)[i%4])
            self.text(10.94,y,2,.5,f"{value:g} {unit}",17,WHITE,True)
        self.text(.6,6.08,12.15,.9,note,17,MUTED)


def deck():
    a=Deck()
    a.slide("Operating Systems Lab   /   M7.2","MallOS")
    a.text(.55,1.93,5.1,1.9,"A bootable operating system for a simulated shopping mall",29,WHITE,True)
    a.text(.55,4.15,4.85,1.1,"One Core server, five stations and a live 3D view of Tideway Arcade.",18,SILVER)
    a.image("twin/exploded",5.7,1.74,7.12)
    a.text(.55,6.37,12.3,.56,TEAM,14,MUTED)
    a.columns("Problem","A camera goes dark. Who needs to know?",[
        ("Security","The operator needs a clear signal-loss warning and a way to find the camera."),
        ("Management","A second station needs the same case history, even after reconnecting."),
        ("Tenant","A shop needs its own stock and alerts. A private camera feed is outside that role.")],
        "One durable event can produce different views for each authenticated role.")
    a.slide("Architecture","Core mediates two isolated networks")
    for i,(label,caption,body) in enumerate([
        ("01   /   Stations","3 or 5 guests","MallShell runs in Ring 3. Each VM has a certificate and a disk."),
        ("02   /   Core","1 server guest","Core checks the role, records the request and publishes scoped updates."),
        ("03   /   Field","76 endpoints","An isolated host simulator supplies fictional reports and outcomes.")]):
        x=.55+4.25*i
        a.block(x,1.96,3.74,3.4,PANEL,True)
        a.text(x+.25,2.17,3.25,.5,label,15,SILVER,True)
        a.text(x+.25,2.82,3.3,.54,caption,22,WHITE,True)
        a.text(x+.25,3.48,3.2,1.62,body,16,MUTED)
        if i!=2:
            a.text(x+3.73,3.18,.52,.7,"↔",25,SILVER,True,True)
    a.text(.65,5.86,5.98,.63,"Station NIC   /   MallProto over mutual TLS",16,BLUE,True)
    a.text(6.88,5.86,5.96,.63,"Field NIC   /   authenticated device reports",16,GOLD,True)
    a.screen("Kernel","Where the operating system starts","boot",[
        ("UEFI boot","OVMF starts Limine. The kernel receives the role and initial archive."),
        ("Ring 0","MallOS owns paging, interrupts, scheduling and device access."),
        ("Ring 3","Core and MallShell enter the kernel through checked system calls.")])
    a.columns("Kernel","Thirteen OS concepts in one execution path",[
        ("Execution","1  Boot\n2  Kernel architecture\n3  Processes\n4  Threads\n5  CPU scheduling"),
        ("Resources","6  Memory\n7  Interrupts\n8  Devices and I/O\n9  Filesystems"),
        ("Coordination","10  Networking\n11  IPC\n12  Synchronization\n13  Protection")],
        "Boot probes exercise faults, memory exhaustion, message passing and cleanup.")
    a.screen("Protection","A workstation and its operator sign in separately","login",[
        ("Station","Core checks a pinned TLS identity and current enrollment."),
        ("Person","Core verifies a salted Argon2id value and throttles failures."),
        ("Session","The connection owns a token. A reboot requires a new login.")])
    a.slide("MallUI","One native framebuffer, a new visual hierarchy")
    for i,(label,file) in enumerate((("M7.1   /   Midnight","before/dashboard"),
                                      ("M7.2   /   Graphite","m6-dashboard-admin"))):
        x=.55+6.25*i
        a.image(file,x,2.12,5.98)
        a.text(x,5.62,5.98,.46,label,17,SILVER,True)
    a.text(.55,6.35,12.2,.56,"The guest draws cached type, vector-derived icons and time-based feedback.",17,MUTED)
    a.screen("Operations","Five roles share a plan with different permissions","m6-dashboard-manager",[
        ("Admin and Manager","Audit and enrollment belong to Admin. Manager follows operations."),
        ("Security and Facilities","Cameras and staff doors differ from power and lighting controls."),
        ("Tenant","Stock and movement reports follow the signed-in shop.")])
    a.screen("Digital twin","One catalog drives both map modes","twin/building",[
        ("4 floors","The same coordinates place 30 shops and all authorized device markers."),
        ("434 solids","The shell reuses geometry. Separation moves markers with each floor."),
        ("2 projections","Drag to orbit, pan or tilt. The wheel changes zoom.")])
    a.screen("Rasterization","The closest visible fragment identifies a shop","twin/shop",[
        ("Transform","Rotate into camera space and clip against the near plane."),
        ("Rasterize","Test triangle edges and keep the nearer depth, colour and object ID."),
        ("Pick","Read the ID under the pointer. A separate confirmation starts a command.")])
    a.screen("Operations","Camera loss creates a shared incident","twin/incident",[
        ("Inject","A synthetic camera stops delivering its test pattern."),
        ("Observe","Core publishes a scoped change. Authorized viewers see the affected ID."),
        ("Resolve","Restore the signal, acknowledge and close the incident.")])
    a.screen("Facilities","Demand changes the colour of a zone","twin/peak",[
        ("Meter","Eight disjoint areas report watts. Red indicates abnormal demand."),
        ("Lighting","A confirmed percentage changes the light layer. UTC rules can override it after resume."),
        ("PA","A zone accepts an approved announcement template. Playback is silent.")])
    a.screen("Tenant","An inventory movement can cross a threshold","operations/m6-low-stock",[
        ("Update","Core checks unit ownership and product version."),
        ("Alert","A quantity at the threshold changes the visible status."),
        ("Review","The tenant can inspect movements. Other shops cannot read them.")])
    trials=json.loads((LATEST/"scheduler-kvm.json").read_text())
    mixed=[(key.upper(),round(mean(2*j["response"] for run in runs for j in run[1]["jobs"]),1),"ms")
           for key,runs in trials.items()]
    a.bars("Scheduling","Mixed workload   /   time to first service",mixed,
           "Three KVM boots per policy, six workers per batch. MLFQ favored early service. RR achieved a higher fairness index in this workload.")
    performance=json.loads((LATEST/"performance.json").read_text())
    a.bars("Performance","Balanced orbit   /   frames per host second",[
        (label,performance[mode]["fps"][index],"FPS") for label,mode,index in
        (("KVM   /   single","kvm",0),("TCG   /   single","tcg",0),
         ("KVM   /   dual WS-02","kvm",1),("TCG   /   dual WS-02","tcg",1))],
        "Serial markers count moving frames. Balanced can reduce resolution in motion. The scene returns to native resolution at rest.")
    a.columns("Field investigation","Why five live sessions disappeared",[
        ("Observation","Core stopped reporting. Five clients lost contact before the idle limit. Disk flushes also stalled in later trials."),
        ("Reproduction","An 8.8-second Core pause crossed the old seven-second cutoff. M7 lost five users before the 12-second lease ended."),
        ("Recovery","Mark the view stale. Block commands. Verify a fresh reply and refresh state. All five users stayed signed in on M7.1.")],
        "A lost TLS stream or an expired session still requires sign-in. Uncertain commands never replay automatically.")
    pair=json.loads((LATEST/"controls.json").read_text())
    old,new=pair["memory71"],pair["memory72"]
    def compare(key):
        return f'{old[key]} and {new[key]}'
    a.columns("Performance","Two moving views on the Windows desktop",[
        ("Throughput",f"Each scene averaged {compare('Two views mean FPS per host second')} FPS. Mean paint time was {compare('Mean paint guest ms')} guest ms."),
        ("Host cost",f"CPU use reached {compare('active host CPU %')} percent. QEMU used {compare('active QEMU summed RSS MiB')} MiB of summed RSS."),
        ("Response",f"Median sign-in took {compare('Login median s')} s. Median heartbeat RTT was {compare('Heartbeat median RTT guest ms')} guest ms.")],
        "M7.1 then M7.2, Balanced on WSLg and KVM. Copies ran in memory. Disk trials varied with host I/O pressure.")
    a.columns("Desktop acceptance","Guarded recovery on M7.2",[
        ("Stall","Core paused for 8.8 seconds. The stations marked data stale. The test tried to confirm a command."),
        ("Resume","All five sessions recovered. The blocked command was never issued. Three authorized viewers received the new event."),
        ("Restart","In a separate five-role run, WS-06 closed independently. Its replacement reused the station identity and needed a fresh sign-in.")],
        "Default time limits still apply. The separate hour-long exercises used longer limits on disposable accounts.")
    a.slide("Windows","The launcher controls the deployment")
    a.image("complete",.55,1.73,6.45)
    for i,(label,body) in enumerate([
        ("Choose a group","The native Windows program asks WSL to start four or six independent QEMU guests."),
        ("Check live status","The launcher shows the accelerator, rendering mode and active VM IDs."),
        ("Keep sessions separate","Reopen one workstation with the same identity. Closing the launcher leaves the group running.")]):
        y=1.92+1.64*i
        a.text(7.35,y,5.25,.4,label,19,SILVER if i!=1 else BLUE,True)
        a.text(7.35,y+.48,5.25,1.04,body,17)
    a.screen("Reliability","The server stays up when one station closes","operations/soak-recovered",[
        ("Disconnect","Only WS-06 goes stale and then offline during the planned restart."),
        ("Reopen","The same disk and certificate return. The tenant signs in again."),
        ("Replay","After the run, a new Core process verifies the prior record prefix.")])
    runs=[summarize(LATEST/f"soak-{mode}.jsonl") for mode in ("kvm","tcg")]
    a.columns("Reliability","Two continuous six-guest exercises",[
        (mode.upper(),f'{r["Monotonic seconds"]} seconds\n{r["New field reports"]:,} new reports\n{r["Orbits and camera loss/restore cycles"]} orbits\n{r["Commands / outcomes"]} requests / results')
        for mode,r in runs]+[("Audit","Both independent replays retained the original record prefix. The only planned outage was WS-06.")],
        "The host monotonic clock starts after five logins and 76 online devices.")
    a.screen("Verification","Failures must stay inside their boundary","soak-core",[
        ("Storage","Power cuts exercise journal replay. Corruption disables unsafe startup."),
        ("Network","Wrong-interface traffic and malformed device reports are refused."),
        ("Graphics","Invalid geometry is rejected. A failed allocation leaves the 2D plan usable.")])
    a.columns("Demonstration","Live route through Tideway Arcade",[
        ("Boot","Sign in on two stations. Compare the roles and open the floor plan."),
        ("Explore","Explode the floors. Orbit the building, then select the Ground camera."),
        ("Recover","Inject a signal loss, restore the feed, restart a station and inspect the audit trail.")],
        "Use the isolated six-guest profile and keep the credential handout off screen.")
    a.columns("Conclusion","What the demonstration establishes",[
        ("Kernel","The guest boots and enforces process, memory and device boundaries on one virtual CPU."),
        ("Operations","One authenticated catalog drives the map, controls, reports and audit trail."),
        ("Limits","The operator and host are trusted. The devices are fictional. Longer retention needs archival support.")],
        "The reproducible disks, editable report, test records and recorded tour accompany this presentation.")
    path=OUT/"MallOS-presentation.pptx"
    a.p.save(path)
    scrub(path)
    saved=Presentation(path)
    assert len(saved.slides)==a.n
    for slide in saved.slides:
        for s in slide.shapes:
            assert min(s.left,s.top)>=0 and s.left+s.width<=saved.slide_width+1
            assert s.top+s.height<=saved.slide_height+1
    print("Presentation",a.n,"slides")
    return path


if __name__=="__main__":
    OUT.mkdir(exist_ok=True,parents=True)
    for path in (report(),deck()):
        with ZipFile(path) as z:
            assert not z.testzip()
            assert len([n for n in z.namelist() if "/media/" in n])>=8
        print("PASS",path)
