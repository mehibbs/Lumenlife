using System;
using System.Drawing;
using System.IO;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Security.Cryptography;
using System.Security.Principal;
using System.Threading;
using System.Threading.Tasks;
using System.Windows.Forms;
using Microsoft.Web.WebView2.Core;
using Microsoft.Web.WebView2.WinForms;

[assembly: AssemblyTitle("Lumenlife Landfall")]
[assembly: AssemblyProduct("Lumenlife Landfall")]
[assembly: AssemblyDescription("An evolving world of light")]
[assembly: AssemblyVersion("3.0.0.0")]

namespace Lumenlife {
  internal static class Launcher {
    internal static string Root;
    internal static bool Smoke;
    internal static int ExitStatus;

    internal static byte[] ReadResource(string name) {
      using (var input = typeof(Launcher).Assembly.GetManifestResourceStream(name))
      using (var output = new MemoryStream()) {
        if (input == null) throw new FileNotFoundException("Missing embedded file " + name);
        input.CopyTo(output);
        return output.ToArray();
      }
    }

    // Resolve the two managed SDK assemblies before the CLR touches any WebView types.
    private static Assembly Resolve(object sender, ResolveEventArgs args) {
      var name = new AssemblyName(args.Name).Name;
      if (name != "Microsoft.Web.WebView2.Core" && name != "Microsoft.Web.WebView2.WinForms") return null;
      return Assembly.Load(ReadResource(name + ".dll"));
    }

    private static string Digest(byte[] bytes) {
      using (var sha = SHA256.Create()) return BitConverter.ToString(sha.ComputeHash(bytes)).Replace("-", "");
    }

    // WebView2 requires a physical native DLL. Always verify the local cached copy.
    private static string ExtractLoader() {
      const string loader = "WebView2Loader.dll";
      var payload = ReadResource(loader);
      var folder = Path.Combine(Root, "Runtime", Digest(payload).Substring(0, 20));
      Directory.CreateDirectory(folder);
      foreach (string name in new []{loader, "WebView2-LICENSE.txt", "WebView2-NOTICE.txt"}) {
        string destination = Path.Combine(folder, name);
        var bytes = name == loader ? payload : ReadResource(name);
        if (File.Exists(destination) && Digest(File.ReadAllBytes(destination)) == Digest(bytes)) continue;
        File.WriteAllBytes(destination, bytes);
      }
      return folder;
    }

    internal static void Fail(Exception ex) {
      ExitStatus = 1;
      if (Smoke) {
        if (Root != null) File.AppendAllText(Path.Combine(Root, "error.txt"), ex.ToString() + Environment.NewLine);
      } else {
        MessageBox.Show("Lumenlife could not run. This version needs Microsoft Edge WebView2 Runtime on Windows x64.\r\n\r\n" + ex.GetBaseException().Message, "Lumenlife", MessageBoxButtons.OK, MessageBoxIcon.Error);
      }
    }

    [STAThread]
    private static int Main(string[] args) {
      Smoke = args.Length > 0 && args[0] == "--smoke";
      if (Smoke && args.Length != 2) return 2;
      try {
        Root = Smoke ? Path.GetFullPath(args[1]) :
          Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "LumenlifeLandfall3");
        Directory.CreateDirectory(Root);
        AppDomain.CurrentDomain.AssemblyResolve += Resolve;
        Application.EnableVisualStyles();
        Application.SetCompatibleTextRenderingDefault(false);
        Application.ThreadException += (sender, e) => { Fail(e.Exception); Application.ExitThread(); };

        // Only one process writes the autosave in a given desktop session.
        string key = @"Local\LumenlifeLandfall3." + WindowsIdentity.GetCurrent().User.Value;
        if (Smoke) key += "." + Guid.NewGuid().ToString("N");
        bool first;
        using (var active = new EventWaitHandle(false, EventResetMode.AutoReset, key, out first)) {
          if (!first) { active.Set(); return 0; }
          Desktop.Run(ExtractLoader(), active);
        }
      } catch (Exception ex) { Fail(ex); }
      return ExitStatus;
    }
  }

  internal sealed class Desktop : Form {
    private const string Page = "https://lumen.invalid/index.html";
    private const string Headers = "Content-Type: text/html; charset=utf-8\r\nCache-Control: no-store\r\n" +
      "Content-Security-Policy: default-src 'none'; script-src 'unsafe-inline' 'wasm-unsafe-eval' blob:; " +
      "style-src 'unsafe-inline'; img-src data: blob:; font-src data:; media-src blob: data:; " +
      "worker-src blob:; connect-src blob: data:; base-uri 'none'; form-action 'none'";
    private readonly WebView2 web = new WebView2();
    private CoreWebView2 core;
    private bool full, ready, closing, canClose;
    private Rectangle previousBounds;
    private FormWindowState previousState;
    private TaskCompletionSource<bool> finalSave;
    private bool choosingFile;
    private readonly bool testing = Launcher.Smoke;

    [DllImport("dwmapi.dll")]
    private static extern int DwmSetWindowAttribute(IntPtr hWnd, int attribute, ref int value, int size);

    internal static void Run(string loader, EventWaitHandle activate) {
      CoreWebView2Environment.SetLoaderDllFolderPath(loader);
      using (var window = new Desktop()) {
        var registration = ThreadPool.RegisterWaitForSingleObject(activate, delegate {
          if (window.IsHandleCreated && !window.IsDisposed) {
            try { window.BeginInvoke((Action)window.RaiseWindow); } catch (InvalidOperationException) {}
          }
        }, null, Timeout.Infinite, false);
        try { Application.Run(window); } finally { registration.Unregister(null); }
      }
    }

    internal Desktop() {
      AutoScaleMode = AutoScaleMode.None;
      Text = "Lumenlife 3.0 · Landfall";
      BackColor = Color.FromArgb(5, 9, 21);
      Icon = Icon.ExtractAssociatedIcon(Application.ExecutablePath);
      var bounds = Screen.FromPoint(Cursor.Position).WorkingArea;
      var width = Math.Min(bounds.Width, Math.Max(920, (int)(bounds.Width * .90)));
      var height = Math.Min(bounds.Height, Math.Max(620, (int)(bounds.Height * .90)));
      MinimumSize = new Size(Math.Min(720, bounds.Width), Math.Min(480, bounds.Height));
      StartPosition = FormStartPosition.Manual;
      Bounds = new Rectangle(bounds.Left + (bounds.Width - width) / 2, bounds.Top + (bounds.Height - height) / 2, width, height);
      if (testing) {
        ShowInTaskbar = false;
        Opacity = 0;
        FormBorderStyle = FormBorderStyle.None;
        Bounds = new Rectangle(-32000, -32000, 1280, 800);
      }
      web.Dock = DockStyle.Fill;
      web.DefaultBackgroundColor = BackColor;
      web.AllowExternalDrop = false;
      Controls.Add(web);
      web.KeyDown += (sender, e) => {
        if (e.KeyCode == Keys.F11) {
          e.Handled = true;
          BeginInvoke((Action)ToggleFullscreen);
        }
      };
    }

    protected override bool ShowWithoutActivation { get { return testing; } }
    protected override void OnHandleCreated(EventArgs e) {
      base.OnHandleCreated(e);
      int dark = 1;
      DwmSetWindowAttribute(Handle, 20, ref dark, sizeof(int));
    }
    private void RaiseWindow() {
      if (testing) return;
      if (WindowState == FormWindowState.Minimized) WindowState = FormWindowState.Normal;
      Activate();
    }

    private void ToggleFullscreen() {
      if (closing) return;
      if (!testing) {
        if (!full) {
          previousState = WindowState;
          previousBounds = WindowState == FormWindowState.Normal ? Bounds : RestoreBounds;
          var monitor = Screen.FromControl(this).Bounds;
          WindowState = FormWindowState.Normal;
          FormBorderStyle = FormBorderStyle.None;
          Bounds = monitor;
        } else {
          FormBorderStyle = FormBorderStyle.Sizable;
          Bounds = previousBounds;
          WindowState = previousState;
        }
      }
      full = !full;
      if (ready) core.ExecuteScriptAsync("window.lumenFullscreen=" + (full ? "true" : "false") +
        ";window.dispatchEvent(new CustomEvent('lumenfullscreen',{detail:window.lumenFullscreen}))");
    }

    protected override async void OnShown(EventArgs e) {
      base.OnShown(e);
      try {
        var options = new CoreWebView2EnvironmentOptions();
        options.AdditionalBrowserArguments = "--autoplay-policy=no-user-gesture-required " +
          "--disable-background-timer-throttling --disable-renderer-backgrounding --disable-backgrounding-occluded-windows" +
          (testing ? " --mute-audio" : "");
        var environment = await CoreWebView2Environment.CreateAsync(null, Path.Combine(Launcher.Root, "Profile"), options);
        if (IsDisposed) return;
        await web.EnsureCoreWebView2Async(environment);
        if (IsDisposed) return;
        core = web.CoreWebView2;
        core.IsMuted = testing;
        core.Settings.AreBrowserAcceleratorKeysEnabled = false;
        core.Settings.AreDefaultContextMenusEnabled = false;
        core.Settings.AreHostObjectsAllowed = false;
        core.Settings.AreDevToolsEnabled = false;
        core.Settings.IsZoomControlEnabled = false;
        core.Settings.IsStatusBarEnabled = false;
        core.Settings.IsSwipeNavigationEnabled = false;
        core.Profile.PreferredColorScheme = CoreWebView2PreferredColorScheme.Dark;
        core.Profile.IsGeneralAutofillEnabled = false;
        core.Profile.IsPasswordAutosaveEnabled = false;
        core.PermissionRequested += (s, p) => p.State = CoreWebView2PermissionState.Deny;
        core.NewWindowRequested += (s, p) => p.Handled = true;
        core.NavigationStarting += (s, p) => p.Cancel = p.Uri != Page && !p.Uri.StartsWith(Page + "#", StringComparison.Ordinal);
        core.AddWebResourceRequestedFilter("https://*/*", CoreWebView2WebResourceContext.All, CoreWebView2WebResourceRequestSourceKinds.All);
        core.AddWebResourceRequestedFilter("http://*/*", CoreWebView2WebResourceContext.All, CoreWebView2WebResourceRequestSourceKinds.All);
        core.WebResourceRequested += (s, p) => {
          // Answer requests from the executable. No server, port, or temp HTML file.
          p.Response = p.Request.Uri == Page
            ? environment.CreateWebResourceResponse(new MemoryStream(Launcher.ReadResource("index.html"), false), 200, "OK", Headers)
            : environment.CreateWebResourceResponse(null, 404, "Not Found", "");
        };
        core.ProcessFailed += (s, p) => {
          if (!closing && (p.ProcessFailedKind == CoreWebView2ProcessFailedKind.BrowserProcessExited ||
                           p.ProcessFailedKind == CoreWebView2ProcessFailedKind.RenderProcessExited))
            StopWithError(new InvalidOperationException("The renderer closed unexpectedly. Reopen Lumenlife to recover the last autosave."));
        };
        core.DownloadStarting += (s, p) => p.Cancel = true;
        core.WebMessageReceived += (s, p) => {
          if (p.Source != Page && !p.Source.StartsWith(Page + "#", StringComparison.Ordinal)) return;
          string message;
          try { message = p.TryGetWebMessageAsString(); } catch (ArgumentException) { return; }
          if (message == "fullscreen") ToggleFullscreen();
          if (message.StartsWith("lumen:save:", StringComparison.Ordinal))
            BeginInvoke((Action)(() => SaveAs(message)));
          if (finalSave != null && (message == "lumen:saved" || message == "lumen:failed"))
            finalSave.TrySetResult(message == "lumen:saved");
        };
        await core.AddScriptToExecuteOnDocumentCreatedAsync(@"
          window.lumenFullscreen = false;
          (() => {
            let serial = 0;
            const pending = new Map();
            chrome.webview.addEventListener('message', e => {
              const [kind, id, status] = String(e.data).split(':');
              if (kind !== 'saved' || !pending.has(id)) return;
              const {resolve,reject} = pending.get(id);
              pending.delete(id);
              if (status === 'error') reject(new Error('Windows could not save this file.'));
              else resolve(status === 'ok');
            });
            window.lumenSaveAs = async (name, data) => {
              const file = data instanceof Blob ? data : new Blob([data]);
              if (!file.size || file.size > 32000000) throw new Error('Unsupported export size');
              const base64 = await new Promise((resolve,reject)=>{
                const reader = new FileReader();
                reader.onerror = () => reject(reader.error);
                reader.onload = () => resolve(reader.result.split(',')[1]);
                reader.readAsDataURL(file);
              });
              const id = String(++serial);
              return new Promise((resolve,reject)=>{
                pending.set(id,{resolve,reject});
                chrome.webview.postMessage('lumen:save:'+id+':'+encodeURIComponent(name)+':'+base64);
              });
            };
          })();
          addEventListener('keydown', e => {
            if (e.key === 'F11' || (e.key === 'Escape' && window.lumenFullscreen && !document.querySelector('dialog[open]'))) {
              e.preventDefault(); e.stopImmediatePropagation();
              if (!e.repeat) chrome.webview.postMessage('fullscreen');
            }
          }, true);");
        if (testing) await core.AddScriptToExecuteOnDocumentCreatedAsync(@"
          window.__lumenErrors=[];
          addEventListener('error',e=>window.__lumenErrors.push(String(e.message)));
          addEventListener('unhandledrejection',e=>window.__lumenErrors.push(String(e.reason)));");
        core.NavigationCompleted += Loaded;
        core.Navigate(Page);
      } catch (Exception ex) { if (!IsDisposed) StopWithError(ex); }
    }

    private async void Loaded(object sender, CoreWebView2NavigationCompletedEventArgs e) {
      if (!e.IsSuccess) {
        if (e.WebErrorStatus != CoreWebView2WebErrorStatus.OperationCanceled)
          StopWithError(new InvalidOperationException("World failed to load. " + e.WebErrorStatus));
        return;
      }
      ready = true;
      if (!testing) { web.Focus(); return; }
      try {
        // Two checks of a hidden renderer. Time-based work must continue even without animation frames.
        await Task.Delay(1400);
        if (await core.ExecuteScriptAsync("!!document.getElementById('universe')") == "true") {
          // A fully loaded document can still be awaiting local storage,
          // background rendering or GPU compilation. Wait for the game clock.
          for (int i=0; i<130 && await core.ExecuteScriptAsync("typeof booted !== 'undefined' && booted") != "true"; i++)
            await Task.Delay(100);
          var stage = await core.ExecuteScriptAsync(@"(() => {
            if(!booted || !time || !$('loading').hidden) return {ok:false};
            try {
              const demo = new Timeline(306,'Opal Deep');
              demo.advance(225*HZ);
              const e=demo.log.find(v=>v.type===10);
              demo.seek(e.t);
              const subject=demo.view.get(e.a), stamp=check(demo.view.data);
              const restored=Timeline.unpack(demo.pack(demo.view));
              let mode='overhead',error=0,step=null,checked=true,detail=false;
              if(scene.shore && !scene.shore.error) {
                firstLesson=false;endIntro();
                const original=time,originalRate=rate,wasPlaying=playing;
                const before=check(demo.live.data);
                try {
                  time=demo;startCrossing(e);
                  for(const sec of [5.9,6.7,7.12,8.5,13.65,21.58]){
                    opening.shot(sec);
                    scene.shore.draw(scene,time.view,fraction,opening);
                    opening.overlay(scene.c,scene);
                  }
                  const gl=scene.shore.renderer.getContext();
                  error=gl.getError();mode=scene.shore.software?'software':'3D';
                  step=opening.contact;detail=scene.shore.detail;
                  endIntro();
                  checked=!!step&&step.time>=5.8&&step.time<=8.5&&scene.follow&&scene.select===e.a&&
                      check(demo.live.data)===before&&demo.view.tick===e.t;
                } finally {
                  if(opening)endIntro();
                  time=original;activateLens(false);scene.reset();scene.select=0;
                  panel.reset();setRate(originalRate);play(wasPlaying);
                }
              }
              if(modal.open) modal.close();
              return {ok:checked && !!subject.onLand && subject.pairs===3 && subject.id===48 && subject.mind.stats[0]>0 &&
                check(restored.live.data)===stamp && error===0, mode, error,step,detail,
                tick:e.t, clock:time.live.tick, seed:time.seed, audio:sound.ctx?.state,
                background:scene.bg.constructor.name};
            } catch(e) {return {ok:false,detail:String(e)}}
          })()");
          File.WriteAllText(Path.Combine(Launcher.Root, "shore.json"), stage);
          if (stage == "null" || !stage.Contains("\"ok\":true"))
            throw new InvalidOperationException("Landfall integration failed. " + stage);
        }
        var result = await core.ExecuteScriptAsync(@"(() => ({
            origin:location.origin,title:document.title,canvas:document.querySelectorAll('canvas').length,
            dom:document.body.innerText.slice(0,450),readyState:document.readyState,
            secure:isSecureContext,wasm:typeof WebAssembly === 'object',storage:!!indexedDB,
            onClose:typeof window.lumenBeforeClose==='function',errors:window.__lumenErrors
          }))()");
        File.WriteAllText(Path.Combine(Launcher.Root, "smoke.json"), result);
        if (result == "null" || !result.Contains("\"errors\":[]") || !result.Contains("\"secure\":true") || !core.IsMuted)
          throw new InvalidOperationException("Smoke check failed. See smoke.json.");
        await core.ExecuteScriptAsync(@"
          window.lumenSaveAs('lumen-probe.json',new Blob([JSON.stringify({data:'x'.repeat(1048576)})],{type:'application/json'}))
            .then(ok => window.__exportOK = ok);");
        for (int i=0; i<30 && await core.ExecuteScriptAsync("window.__exportOK") != "true"; i++) await Task.Delay(100);
        if (await core.ExecuteScriptAsync("window.__exportOK") != "true" ||
            File.ReadAllText(Path.Combine(Launcher.Root, "lumen-probe.json")) != "{\"data\":\"" + new string('x', 1048576) + "\"}")
          throw new InvalidOperationException("WebView2 did not export the test world.");
        await core.ExecuteScriptAsync("chrome.webview.postMessage('fullscreen')");
        await Task.Delay(350);
        if (!full || await core.ExecuteScriptAsync("window.lumenFullscreen") != "true")
          throw new InvalidOperationException("Fullscreen message was not delivered.");
        await core.ExecuteScriptAsync("dispatchEvent(new KeyboardEvent('keydown',{key:'Escape'}))");
        await Task.Delay(350);
        if (full) throw new InvalidOperationException("Escape did not restore the window.");
        Close();
      } catch (Exception ex) { StopWithError(ex); }
    }

    private void StopWithError(Exception ex) {
      if (IsDisposed || canClose) return;
      canClose = true;
      BeginInvoke((Action)(() => { Launcher.Fail(ex); Close(); }));
    }

    // The page can suggest only a filename. Only the native picker can choose a destination.
    private void SaveAs(string message) {
      string[] parts = message.Split(new []{':'}, 5);
      int id;
      if (parts.Length != 5 || !Int32.TryParse(parts[2], out id) || id <= 0) return;
      string reply = "saved:" + id + ":";
      if (choosingFile || closing) { core.PostWebMessageAsString(reply + "cancel"); return; }
      string status = "error";
      choosingFile = true;
      try {
        string suggestion = Path.GetFileName(Uri.UnescapeDataString(parts[3]));
        string ext = Path.GetExtension(suggestion).ToLowerInvariant();
        if ((ext != ".json" && ext != ".lumen" && ext != ".png") || parts[4].Length > 43000000) return;
        string path;
        if (testing) {
          if (suggestion != "lumen-probe.json") return;
          path = Path.Combine(Launcher.Root, suggestion);
        } else {
          using (var dialog = new SaveFileDialog()) {
            dialog.Title = "Save from Lumenlife";
            dialog.FileName = suggestion;
            dialog.Filter = (ext == ".png" ? "Image" : "Lumenlife world") + " (*" + ext + ")|*" + ext;
            dialog.DefaultExt = ext.Substring(1);
            dialog.RestoreDirectory = true;
            dialog.OverwritePrompt = true;
            dialog.FileOk += (s, e) => {
              if (String.Equals(Path.GetExtension(dialog.FileName), ext, StringComparison.OrdinalIgnoreCase)) return;
              e.Cancel = true;
              MessageBox.Show(this,"Please use the " + ext + " file extension.",Text);
            };
            if (dialog.ShowDialog(this) != DialogResult.OK) { status = "cancel"; return; }
            path = dialog.FileName;
          }
        }
        byte[] bytes = Convert.FromBase64String(parts[4]);
        string temp = Path.Combine(Path.GetDirectoryName(path), "." + Guid.NewGuid().ToString("N") + ".tmp");
        try {
          using (var output = new FileStream(temp, FileMode.CreateNew, FileAccess.Write, FileShare.None)) {
            output.Write(bytes, 0, bytes.Length);
            output.Flush(true);
          }
          if (File.Exists(path)) File.Replace(temp, path, null);
          else File.Move(temp, path);
          status = "ok";
        } finally { if (File.Exists(temp)) File.Delete(temp); }
      } catch (Exception ex) {
        if (testing) Launcher.Fail(ex);
        else MessageBox.Show(this, ex.Message, "Could not save the file", MessageBoxButtons.OK, MessageBoxIcon.Warning);
      } finally {
        choosingFile = false;
        if (!IsDisposed) core.PostWebMessageAsString(reply + status);
      }
    }

    protected override async void OnFormClosing(FormClosingEventArgs e) {
      base.OnFormClosing(e);
      if (canClose || !ready || e.CloseReason == CloseReason.WindowsShutDown) return;
      e.Cancel = true;
      if (closing) return;
      closing = true;
      finalSave = new TaskCompletionSource<bool>(TaskCreationOptions.RunContinuationsAsynchronously);
      bool saved = false;
      try {
        var ticket = core.ExecuteScriptAsync(@"
          Promise.resolve().then(()=>window.lumenBeforeClose?.()).then(
            result=>chrome.webview.postMessage(result===false?'lumen:failed':'lumen:saved'),
            ()=>chrome.webview.postMessage('lumen:failed'));
          true");
        var timeout = Task.Delay(5000);
        if (await Task.WhenAny(ticket, timeout) == ticket && await ticket == "true" &&
            await Task.WhenAny(finalSave.Task, timeout) == finalSave.Task) saved = await finalSave.Task;
      } catch (Exception) { saved = false; }
      if (IsDisposed) return;
      if (!saved) {
        if (testing) Launcher.Fail(new InvalidOperationException("Closing save failed or timed out."));
        else if (MessageBox.Show(this, "Lumenlife could not confirm the last autosave. Close anyway?", "Lumenlife",
                 MessageBoxButtons.YesNo, MessageBoxIcon.Warning, MessageBoxDefaultButton.Button2) != DialogResult.Yes) {
          closing = false;
          return;
        }
      }
      canClose = true;
      BeginInvoke((Action)Close);
    }
  }
}
