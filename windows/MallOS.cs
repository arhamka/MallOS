// Build with scripts/windows.sh. Uses Windows .NET Framework and the WSL CLI.
using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Diagnostics;
using System.IO;
using System.Text;
using System.Text.RegularExpressions;
using System.Linq;
using System.Collections.Generic;
using System.Threading.Tasks;
using System.Web.Script.Serialization;
using System.Windows.Forms;

internal sealed class Tile : Button {
    internal bool Selected,Primary;
    bool hot;
    public Tile() {
        FlatStyle=FlatStyle.Flat;
        FlatAppearance.BorderSize=0;
        Cursor=Cursors.Hand;
        DoubleBuffered=true;
        TabStop=true;
    }
    protected override void OnMouseEnter(EventArgs e) { base.OnMouseEnter(e); hot=true; Invalidate(); }
    protected override void OnMouseLeave(EventArgs e) { base.OnMouseLeave(e); hot=false; Invalidate(); }
    protected override void OnPaint(PaintEventArgs e) {
        Graphics g=e.Graphics;
        g.SmoothingMode=SmoothingMode.AntiAlias;
        g.Clear(Top<490 ? Hub.Hex(0x1e1e20):Parent.BackColor);
        Color bg=Primary ? Hub.Accent : Selected ? Hub.Hex(0x303e54) :
            hot ? Hub.Hex(0x39393e) : Hub.Hex(0x28282b);
        Color ink=Enabled ? (Primary ? Hub.Graphite:Hub.White) : Hub.Mute;
        if(!Enabled)bg=Hub.Hex(0x222225);
        using(GraphicsPath path=new GraphicsPath()) {
            int d=24;
            path.AddArc(1,1,d,d,180,90); path.AddArc(Width-d-2,1,d,d,270,90);
            path.AddArc(Width-d-2,Height-d-2,d,d,0,90); path.AddArc(1,Height-d-2,d,d,90,90);
            path.CloseFigure();
            using(Brush brush=new LinearGradientBrush(ClientRectangle,
                    ControlPaint.Light(bg,0.035f),bg,90f))g.FillPath(brush,path);
            using(Pen pen=new Pen(Focused||hot ? Hub.White:Selected && !Primary ? Hub.Accent:Hub.Hex(0x454548)))g.DrawPath(pen,path);
        }
        if(Selected && !Primary) {
            using(Pen mark=new Pen(Hub.Accent,3))
                g.DrawLine(mark,Width/2-10,Height-6,Width/2+10,Height-6);
        }
        TextRenderer.DrawText(g,Text,Font,ClientRectangle,ink,
            TextFormatFlags.HorizontalCenter|TextFormatFlags.VerticalCenter|TextFormatFlags.NoPrefix);
    }
}

internal sealed class Hub : Form {
    internal static Color Hex(int c) { return Color.FromArgb(255,Color.FromArgb(c)); }
    internal static readonly Color Silver=Hex(0xd6d6df), Graphite=Hex(0x141416),
        Accent=Hex(0x60afff), Mute=Hex(0xb4b4bb), White=Hex(0xf5f5f7);
    readonly string folder=AppDomain.CurrentDomain.BaseDirectory;
    readonly string wsl=Path.Combine(Environment.SystemDirectory,"wsl.exe");
    readonly string[] profiles={"quality","balanced","performance"};
    string distro,root,home,homeDistro;
    bool busy,known;
    int count=5,mode=1;
    readonly Tile[] sizes=new Tile[2],modes=new Tile[3];
    readonly Label state,stats,engine,members,notice,location;
    readonly Tile start,stop,reopen;
    readonly ComboBox station=new ComboBox();
    readonly Timer timer=new Timer();
    readonly List<Tile> actions=new List<Tile>();

    Label Copy(string text,int x,int y,int w,int h,float size,Color ink,bool strong=false) {
        Label l=new Label { Text=text,BackColor=y>=110 && y<490 ? Hex(0x1e1e20):Graphite,Bounds=new Rectangle(x,y,w,h),ForeColor=ink,
            Font=new Font("Segoe UI",size,strong ? FontStyle.Bold:FontStyle.Regular,GraphicsUnit.Pixel),
            TextAlign=ContentAlignment.MiddleLeft,AutoEllipsis=true,UseMnemonic=false };
        Controls.Add(l);return l;
    }
    Tile ButtonAt(string name,int x,int y,int w,int h,Action click) {
        Tile b=new Tile { Text=name, Bounds=new Rectangle(x,y,w,h),
            Font=new Font("Segoe UI",14,FontStyle.Bold,GraphicsUnit.Pixel) };
        b.Click+=async delegate { while(busy && !IsDisposed)await Task.Delay(70); if(!IsDisposed && b.Enabled)click(); };
        Controls.Add(b);actions.Add(b);return b;
    }
    protected override void OnPaint(PaintEventArgs e) {
        base.OnPaint(e);
        Graphics g=e.Graphics;
        g.SmoothingMode=SmoothingMode.AntiAlias;
        foreach(Rectangle card in new[]{new Rectangle(16,98,472,398),new Rectangle(518,98,326,398)}) {
            using(GraphicsPath path=new GraphicsPath()) {
                int d=36;
                path.AddArc(card.Left,card.Top,d,d,180,90);
                path.AddArc(card.Right-d,card.Top,d,d,270,90);
                path.AddArc(card.Right-d,card.Bottom-d,d,d,0,90);
                path.AddArc(card.Left,card.Bottom-d,d,d,90,90);
                path.CloseFigure();
                using(Brush panel=new SolidBrush(Hex(0x1e1e20)))g.FillPath(panel,path);
                using(Pen edge=new Pen(Hex(0x39393e)))g.DrawPath(edge,path);
            }
        }
        using(Pen p=new Pen(Silver,5)) {
            g.DrawLines(p,new[]{new Point(36,63),new Point(36,36),new Point(52,49),new Point(68,36),new Point(68,63)});
            p.Color=Hex(0xb4a7e4);g.DrawLines(p,new[]{new Point(44,64),new Point(52,57),new Point(60,64)});
        }
        using(Pen p=new Pen(Hex(0x454548))) {
            g.DrawLine(p,32,592,828,592);
        }
    }
    Hub() {
        Text="MallOS  /  Deployment";
        BackColor=Graphite;ForeColor=White;DoubleBuffered=true;
        StartPosition=FormStartPosition.CenterScreen;
        FormBorderStyle=FormBorderStyle.FixedSingle;MaximizeBox=false;
        ClientSize=new Size(860,664);
        Copy("MallOS",85,24,155,46,33,White,true);
        Copy("M7.2    /    GRAPHITE",245,36,310,26,13,Silver,true);
        Copy("ISOLATED SIMULATION",657,36,180,26,13,Mute,true);
        Copy("Deployment",34,114,425,32,22,White,true);
        sizes[0]=ButtonAt("Standard   /   4 VMs",34,160,211,51,()=>SelectSize(3));
        sizes[1]=ButtonAt("Complete   /   6 VMs",255,160,211,51,()=>SelectSize(5));
        Copy("One Core Server plus three or five workstations",35,217,432,24,14,Mute);
        Copy("Rendering",34,261,420,30,21,White,true);
        for(int j=0;j<3;j++) {
            int i=j;
            modes[i]=ButtonAt(new[]{"Quality","Balanced","Performance"}[i],34+i*147,304,138,46,()=>SelectMode(i));
        }
        Copy("Native graphics    /    One virtual CPU per guest",35,357,438,24,14,Mute);
        start=ButtonAt("Launch MallOS",34,408,271,57,()=>Run("start"));
        start.Primary=true;
        stop=ButtonAt("Stop group",315,408,151,57,()=>Run("stop"));
        Copy("LIVE STATUS",537,113,260,25,13,Silver,true);
        state=Copy("Checking WSL…",536,143,297,48,28,White,true);
        stats=Copy("",537,196,293,30,15,Mute);
        engine=Copy("",537,229,292,43,15,White,true);
        members=Copy("",537,279,294,39,15,Mute);
        Copy("Workstation",537,337,283,29,17,White,true);
        station.Bounds=new Rectangle(538,386,114,38);
        station.Font=new Font("Segoe UI",16,FontStyle.Regular,GraphicsUnit.Pixel);
        station.DropDownStyle=ComboBoxStyle.DropDownList;
        station.BackColor=Hex(0x28282b);station.ForeColor=White;
        station.FlatStyle=FlatStyle.Flat;
        station.DrawMode=DrawMode.OwnerDrawFixed;
        station.ItemHeight=26;
        station.DrawItem+=delegate(object sender,DrawItemEventArgs e) {
            if(e.Index<0 || e.Index>=station.Items.Count)return;
            bool selected=(e.State&DrawItemState.Selected)!=0;
            using(Brush panel=new SolidBrush(selected ? Hex(0x303e54):Hex(0x28282b)))
                e.Graphics.FillRectangle(panel,e.Bounds);
            TextRenderer.DrawText(e.Graphics,station.Items[e.Index].ToString(),station.Font,
                e.Bounds,White,TextFormatFlags.HorizontalCenter|TextFormatFlags.VerticalCenter);
            if((e.State&DrawItemState.Focus)!=0)e.DrawFocusRectangle();
        };
        Controls.Add(station);
        reopen=ButtonAt("Restart",664,377,160,46,()=>Run("restart"));
        ButtonAt("Diagnostics",536,437,139,40,()=>Run("diagnostics"));
        ButtonAt("Rebuild",686,437,138,40,()=>Run("rebuild"));
        location=Copy("",35,516,791,26,14,Silver,true);
        notice=Copy("",35,543,794,45,14,Mute);
        ButtonAt("Project folder",34,603,194,41,()=>Open(""));
        ButtonAt("Documentation",237,603,192,41,()=>Open("docs"));
        ButtonAt("Logs",438,603,184,41,()=>Open(@"build\launcher"));
        ButtonAt("Refresh",631,603,193,41,()=>Run("status"));
        SelectMode(1);
        SelectSize(5);
        timer.Interval=5000;
        timer.Tick+=delegate { if(!busy && known)Run("poll"); };
        Shown+=delegate { Run("status");timer.Start(); };
    }
    void SelectSize(int n) {
        count=n;
        station.Items.Clear();
        for(int i=2;i<=n+1;i++)station.Items.Add("WS-0"+i);
        station.SelectedIndex=0;
        for(int i=0;i<2;i++) { sizes[i].Selected=i==(n==5 ? 1:0);sizes[i].Invalidate(); }
        if(Visible)Run("status");
    }
    void SelectMode(int n) {
        mode=n;
        for(int i=0;i<3;i++) { modes[i].Selected=i==n;modes[i].Invalidate(); }
    }
    void Config() {
        if(!File.Exists(wsl))throw new IOException("Windows Subsystem for Linux is missing. Install WSL 2 with Ubuntu and WSLg.");
        string[] lines=File.ReadAllLines(Path.Combine(folder,"MallOS.ini"));
        distro=lines.Single(x=>x.StartsWith("Distro=")).Substring(7).Trim();
        root=lines.Single(x=>x.StartsWith("Project=")).Substring(8).Trim();
        if(!Regex.IsMatch(distro,@"^[A-Za-z0-9][A-Za-z0-9._-]{0,62}$"))
            throw new IOException("Check Distro in MallOS.ini.");
        if(root.StartsWith("~/",StringComparison.Ordinal)) {
            if(homeDistro!=distro) {
                string path=InvokeWSL("--distribution "+distro+" --cd ~ --exec /bin/pwd",30000);
                if(!Regex.IsMatch(path,@"^/home/[A-Za-z0-9_-][A-Za-z0-9._-]*$"))
                    throw new IOException("Use an absolute Linux home path in MallOS.ini.");
                home=path;
                homeDistro=distro;
            }
            root=home+root.Substring(1);
        }
        if(
           !Regex.IsMatch(root,@"^/home/[A-Za-z0-9._/-]+$") ||
           root.Split('/').Any(x=>x==".."||x=="."))
            throw new IOException("Check Distro and Project in MallOS.ini. Use an absolute Linux home path.");
    }
    void Open(string relative) {
        try {
            Config();
            string unc=@"\\wsl.localhost\"+distro+root.Replace('/','\\');
            string target=Path.Combine(unc,relative);
            if(!Directory.Exists(target))throw new IOException("Unavailable folder. Check MallOS.ini and WSL.");
            Process.Start(new ProcessStartInfo("explorer.exe","\""+target+"\""){UseShellExecute=false});
        } catch(Exception e){Error(e.Message);}
    }
    void Error(string s) {
        state.Text="Check setup";state.ForeColor=Hex(0xffb340);
        notice.Text=s;notice.ForeColor=state.ForeColor;
        stats.Text=engine.Text=members.Text="";
        known=false;
    }
    string InvokeWSL(string arguments,int timeout,bool list=false) {
        var psi=new ProcessStartInfo(wsl,arguments) {
            UseShellExecute=false, CreateNoWindow=true,RedirectStandardError=true,RedirectStandardOutput=true,
            StandardOutputEncoding=list ? Encoding.Unicode:Encoding.UTF8,StandardErrorEncoding=Encoding.UTF8 };
        using(Process p=Process.Start(psi)) {
            Task<string> output=p.StandardOutput.ReadToEndAsync(),errors=p.StandardError.ReadToEndAsync();
            if(!p.WaitForExit(timeout))throw new TimeoutException("WSL response timed out. Check the log and refresh before retrying.");
            string text=output.Result.Trim();
            if(p.ExitCode!=0 && !text.StartsWith("{")) {
                string detail=errors.Result.Replace("\0","").Trim();
                if(detail.Length==0)detail=text.Replace("\0","").Trim();
                if(detail.Length>320)detail=detail.Substring(0,320);
                if(detail.Contains("chdir(") || detail.Contains("can't open file"))
                    throw new IOException("Installation unavailable. Check Project in MallOS.ini and restore scripts/launcher.py in Ubuntu.");
                throw new IOException("WSL exited with code "+p.ExitCode+". "+
                    (list ? "Check wsl.exe -l -v. " : "Check Ubuntu, Project and Python. ")+detail);
            }
            return text;
        }
    }
    Dictionary<string,object> Request(string action,int n,int quality,int node,bool verify) {
        if(verify) {
            string[] distros=InvokeWSL("--list --quiet",30000,true).Split(new[]{'\n','\r'},StringSplitOptions.RemoveEmptyEntries);
            if(!distros.Any(s=>s.Trim().TrimStart('\ufeff')==distro))
                throw new IOException("Ubuntu distribution "+distro+" was not found. Check MallOS.ini.");
        }
        // No cmd.exe, shell, password or interpolated command line fragments.
        string args="--distribution "+distro+" --cd "+root+" --exec /usr/bin/python3 "+root+"/scripts/launcher.py "+
            action+" "+n+" "+profiles[quality]+" "+node;
        string text=InvokeWSL(args,action=="rebuild" ? 620000:75000);
        if(!text.StartsWith("{"))throw new IOException("No launcher response. Check the configured MallOS installation.");
        var data=new JavaScriptSerializer().Deserialize<Dictionary<string,object>>(text);
        if(data.ContainsKey("error"))throw new IOException(data["error"].ToString());
        return data;
    }
    async void Run(string action) {
        if(busy)return;
        busy=true;
        int n=count,quality=mode,node=station.SelectedIndex+2;
        bool poll=action=="poll";
        bool check=!known;
        if(!poll) {
            foreach(Tile button in actions)button.Enabled=false;
            station.Enabled=false;
            state.Text=action=="start" ? "Launching…" : action=="restart" ? "Restarting…" :
                action=="stop" ? "Stopping…" : action=="rebuild" ? "Building…" : "Checking…";
        }
        try {
            await Task.Run((Action)Config);
            if(IsDisposed)return;
            location.Text=distro+"    /    "+Regex.Replace(root,@"^/home/[^/]+/","~/");
            Dictionary<string,object> data;
            try {
                data=await Task.Run(()=>Request(poll ? "status":action,n,quality,node,check));
            } catch(IOException) {
                // Retry only a failed background read. A command may already
                // have started even when its WSL response is unavailable.
                if(!poll || IsDisposed)throw;
                data=null;
            }
            if(data==null) {
                state.Text="Rechecking…";
                await Task.Delay(1000);
                if(IsDisposed)return;
                data=await Task.Run(()=>Request("status",n,quality,node,true));
            }
            if(IsDisposed)return;
            string status=data["state"].ToString();
            bool active=status!="Stopped";
            string accel=data.ContainsKey("accelerator") ? data["accelerator"].ToString():data["mode"].ToString();
            string profile=data.ContainsKey("profile") ? data["profile"].ToString():profiles[mode];
            state.Text=status; state.ForeColor=status=="Running" ? Hex(0x30d158):active ? Hex(0xffb340):White;
            stats.Text=data["cpu"]+" CPUs    /    "+data["available"]+" MiB free";
            engine.ForeColor=accel=="tcg" ? Hex(0xffb340):White;
            engine.Text=accel=="tcg" ? "TCG software    /    Slower emulation":"KVM    /    Hardware acceleration";
            if(active && data.ContainsKey("profile"))SelectMode(Array.IndexOf(profiles,profile));
            members.Text=active ? profile+"    /    VM IDs  "+data["stations"]:"No active guests in this group";
            string message=data["message"].ToString();
            notice.ForeColor=Mute;
            bool failed=!active && message.Length>0 &&
                Regex.IsMatch(message.Split('\n').Last(),@"Error|failed|failure|timeout|missing",RegexOptions.IgnoreCase);
            if(failed)notice.ForeColor=Hex(0xffb340);
            notice.Text=(active || failed) && message.Length>0 ? message.Split('\n').Last():
                "Closing this launcher leaves running guests open. Use Stop group to shut them down.";
            notice.Text=notice.Text.Replace("Press Ctrl+C to stop this group.","Use Stop group to shut down.");
            if(action=="diagnostics")MessageBox.Show(this,stats.Text+"\n"+engine.Text+
                "\nImage checksums verified\n"+data["log"]+"\n\n"+message,"MallOS diagnostics");
            known=true;
            foreach(Tile b in modes)b.Enabled=!active;
            start.Enabled=!active;stop.Enabled=active;reopen.Enabled=status=="Running";
        } catch(Exception e) {
            if(!IsDisposed)Error(e.Message);
        } finally {
            if(!IsDisposed) {
                foreach(Tile b in actions)if(b!=start && b!=stop && b!=reopen && (!known || !modes.Contains(b)))b.Enabled=true;
                if(!known) { start.Enabled=false; stop.Enabled=false; reopen.Enabled=false; }
                station.Enabled=true;
                busy=false;
            }
        }
    }
    [STAThread] static void Main() {
        Application.EnableVisualStyles();
        Application.SetCompatibleTextRenderingDefault(false);
        Application.Run(new Hub());
    }
}
