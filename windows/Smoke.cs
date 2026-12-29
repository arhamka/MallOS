// Exercise only the window returned by ShellExecute for our disposable installation.
using System;
using System.IO;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.Drawing.Imaging;
using System.Runtime.InteropServices;
using System.Text;
using System.Threading;

internal class Smoke {
    delegate bool Callback(IntPtr window,IntPtr p);
    [DllImport("user32.dll")]static extern bool EnumChildWindows(IntPtr hwnd,Callback cb,IntPtr p);
    [DllImport("user32.dll",CharSet=CharSet.Unicode)]static extern IntPtr SendMessageTimeout(
        IntPtr hwnd,uint msg,IntPtr wParam,StringBuilder text,uint flags,uint ms,out IntPtr result);
    [DllImport("user32.dll")]static extern bool PostMessage(IntPtr hwnd,uint msg,IntPtr w,IntPtr l);
    [DllImport("user32.dll")]static extern bool IsWindowEnabled(IntPtr hwnd);
    [DllImport("user32.dll")]static extern IntPtr GetLastActivePopup(IntPtr owner);
    [DllImport("user32.dll")]static extern uint GetWindowThreadProcessId(IntPtr hwnd,out uint pid);
    [DllImport("user32.dll")]static extern bool GetWindowRect(IntPtr hwnd,out Rect rect);
    [DllImport("user32.dll")]static extern bool PrintWindow(IntPtr hwnd,IntPtr hdc,uint flags);
    struct Rect { public int x,y,r,b; }
    static string folder=AppDomain.CurrentDomain.BaseDirectory;
    static Process process;
    static Dictionary<string,IntPtr> Scan(IntPtr window=default(IntPtr)) {
        process.Refresh();
        if(process.HasExited)throw new Exception("Window exited early");
        var children=new Dictionary<string,IntPtr>();
        IntPtr win=window==IntPtr.Zero ? process.MainWindowHandle:window;
        if(win!=IntPtr.Zero)EnumChildWindows(win,delegate(IntPtr h,IntPtr p){
            var text=new StringBuilder(512);
            IntPtr result;
            SendMessageTimeout(h,13,new IntPtr(512),text,2,1000,out result);
            if(text.Length>0)children[text.ToString()]=h;
            return true;
        },IntPtr.Zero);
        return children;
    }
    static IntPtr Wait(string prefix,int seconds=25,bool enabled=false) {
        var elapsed=Stopwatch.StartNew();
        while(elapsed.Elapsed.TotalSeconds<seconds) {
            var children=Scan();
            if(prefix=="Running" && children.ContainsKey("Check setup")) {
                Capture("launch-error");
                throw new Exception("Launch error: "+String.Join(" | ",children.Keys));
            }
            foreach(var item in children)
                if(item.Key.StartsWith(prefix) && (!enabled || IsWindowEnabled(item.Value)))return item.Value;
            Thread.Sleep(250);
        }
        throw new Exception("Waiting for "+prefix+" in "+String.Join(" | ",Scan().Keys));
    }
    static void Click(string text) {
        if(!PostMessage(Wait(text,30,true),245,IntPtr.Zero,IntPtr.Zero))throw new Exception(text);
        Thread.Sleep(500);
    }
    static void Diagnostics(bool small) {
        IntPtr owner=process.MainWindowHandle;
        Click("Diagnostics");
        var elapsed=Stopwatch.StartNew();
        while(elapsed.Elapsed.TotalSeconds<30) {
            IntPtr win=GetLastActivePopup(owner);
            uint pid;
            if(win!=IntPtr.Zero && win!=owner && GetWindowThreadProcessId(win,out pid)!=0 && pid==process.Id) {
                string text=String.Join(" ",Scan(win).Keys);
                if(text.Contains("Image checksums verified") && text.Contains("Ready with") &&
                   text.Contains("build/launcher/"+(small ? "private":"private-five")+".log")) {
                    if(!PostMessage(win,16,IntPtr.Zero,IntPtr.Zero))throw new Exception("Close diagnostics");
                    Console.WriteLine("PASS displayed checksums and live deployment log");
                    Thread.Sleep(500);
                    return;
                }
            }
            Thread.Sleep(250);
        }
        throw new Exception("Missing deployment diagnostics");
    }
    static void Capture(string name) {
        Thread.Sleep(500);
        Rect r;
        IntPtr win=process.MainWindowHandle;
        if(!GetWindowRect(win,out r))throw new Exception("Missing window");
        using(Bitmap image=new Bitmap(r.r-r.x,r.b-r.y)) {
            using(Graphics g=Graphics.FromImage(image)) {
                IntPtr dc=g.GetHdc();
                try {if(!PrintWindow(win,dc,2))throw new Exception("PrintWindow");}
                finally {g.ReleaseHdc(dc);}
            }
            image.Save(Path.Combine(folder,name+".png"),ImageFormat.Png);
        }
        Console.WriteLine("Captured "+name);
    }
    static void Open() {
        process=Process.Start(new ProcessStartInfo(Path.Combine(folder,"MallOS.exe")){UseShellExecute=true});
        process.WaitForInputIdle(15000);
    }
    static void Close() {
        if(process!=null && !process.HasExited) {
            process.CloseMainWindow();
            if(!process.WaitForExit(10000))throw new Exception("Launcher still open");
        }
    }
    static int Main(string[] args) {
        if(!folder.Contains("m71-test-"))return 2;
        try {
            Open();
            if(args[0]=="missing") {
                Wait("Check setup",45);
                Capture("missing");
                Console.WriteLine(String.Join(" | ",Scan().Keys));
                return 0;
            }
            Wait("Stopped",45);
            Wait("KVM");
            Capture("idle");
            if(args[0]=="dependency") {
                Click("Launch MallOS");
                Wait("Check setup");
                Wait("Missing deployment script scenario");
                Capture("dependency");
                return 0;
            }
            if(args[0]=="idle")return 0;
            foreach(bool small in new[]{true,false}) {
                Click(small ? "Standard" : "Complete");
                Click(small ? "Quality":"Performance");
                Click("Launch MallOS");
                Wait("Running",135);
                Wait(small ? "quality    /    VM IDs  1,2,3,4":"performance    /    VM IDs  1,2,3,4,5,6");
                if(IsWindowEnabled(Wait("Launch MallOS")))throw new Exception("Duplicate permitted");
                Capture(small ? "standard":"complete");
                Diagnostics(small);
                if(!small) {
                    Close();
                    Open();
                    Wait("Running",45);
                    Click("Restart");
                    Wait("Running",45);
                    Thread.Sleep(18000);
                    Wait("performance    /    VM IDs  1,2,3,4,5,6");
                    Capture("reopened");
                }
                Click("Stop group");
                Wait("Stopped",70);
            }
            Console.WriteLine("PASS shell launch, selections, duplicate guard, reopen, restart and stop");
            return 0;
        } catch(Exception e) {Console.Error.WriteLine(e);return 1;}
        finally {Close();}
    }
}
