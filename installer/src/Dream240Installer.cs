// 240p Dream installer - detects an existing installation and updates it to the latest release.
// Destination: a mounted drive (Hdd1 partition) or the console over FTP.
// Clean-room WinForms app written for 240p Dream; it only handles 240p Dream and t240.xex.
#pragma warning disable SYSLIB0014
using System;
using System.Collections.Generic;
using System.Drawing;
using System.IO;
using System.IO.Compression;
using System.Linq;
using System.Net;
using System.Net.Http;
using System.Security.Cryptography;
using System.Text;
using System.Text.Json;
using System.Text.RegularExpressions;
using System.Threading.Tasks;
using System.Windows.Forms;

namespace Dream240Installer
{
    static class Program
    {
        [STAThread]
        static void Main()
        {
            Application.EnableVisualStyles();
            Application.SetCompatibleTextRenderingDefault(false);
            Application.Run(new InstallerForm());
        }
    }

    class ReleaseInfo
    {
        public string Version;
        public string ZipUrl;
        public string ZipName;
        public string PluginUrl;
    }

    public class InstallerForm : Form
    {
        const string Repo = "Tupapa2712/xbox360-240p-plugin";
        const string DreamRel = "Emulators/240p Dream";
        string scriptBaseRel = "Aurora/Scripts"; /* se detecta en InstallCore */

        readonly Color Bg = Color.FromArgb(24, 26, 32);
        readonly Color Card = Color.FromArgb(34, 38, 48);
        readonly Color Fg = Color.FromArgb(230, 232, 236);
        readonly Color Muted = Color.FromArgb(160, 166, 176);
        readonly Color Good = Color.FromArgb(16, 185, 129);
        readonly Color Bad = Color.FromArgb(239, 68, 68);
        readonly Color Warn = Color.FromArgb(245, 158, 11);

        RadioButton rbDrive, rbFtp;
        ComboBox cboDrive;
        TextBox txtIp, txtUser, txtPass;
        Button btnTest;
        Label lblDest;
        RadioButton rbHackRgh, rbHackXeu, rbHackPP;
        Label lblPPWarn;

        RadioButton rbGitHub, rbLocal;
        TextBox txtZip, txtPlugin;
        Label lblSource;

        Button btnCheck;
        Label lblStatus;

        CheckBox chkDream, chkPlugin, chkLaunch, chkKeep, chkXb, chkCombo;
        ListView lvSlots;
        ComboBox cboSlot;
        Button btnReadSlots;
        Label lblSlotInfo;
        Button btnInstall;
        ProgressBar progress;
        TextBox txtLog;

        bool useFtp;
        string ftpRoot = "/Hdd1";
        string driveRoot = "";
        string launchFtpRoot = "/Hdd1";   /* donde esta launch.ini (FTP): /Hdd1 o /Usb0 */
        string launchDriveRoot = "";        /* donde esta launch.ini (disco) */
        readonly HashSet<string> ftpDirsMade = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        bool busy;

        /* Copia de lo que hay en la UI, para poder usar los campos desde
         * hilos de fondo sin tocar los controles. */
        string ftpIp = "", ftpUser = "xbox", ftpPass = "xbox";
        string driveChoice = "";
        bool destFtp;
        bool hackXeu, hackPP;

        void CaptureUi()
        {
            destFtp = rbFtp.Checked;
            ftpIp = txtIp.Text.Trim();
            ftpUser = txtUser.Text.Trim();
            ftpPass = txtPass.Text;
            driveChoice = cboDrive.Text.Trim();
            hackXeu = rbHackXeu.Checked;
            hackPP = rbHackPP.Checked;
        }

        public InstallerForm()
        {
            Text = "Instalador 240p Dream";
            StartPosition = FormStartPosition.CenterScreen;
            ClientSize = new Size(850, 860);
            AutoScroll = true;
            AutoScrollMinSize = new Size(850, 1050);
            FormBorderStyle = FormBorderStyle.FixedSingle;
            MaximizeBox = false;
            BackColor = Bg;
            ForeColor = Fg;
            Font = new Font("Segoe UI", 9f);
            BuildUi();
            RefreshDrives();
            UpdateDestUi();
            UpdateSourceUi();
            DetectLocalFiles();
        }

        // ------------------------------------------------------------------ UI
        void BuildUi()
        {
            var title = new Label
            {
                Text = "Instalador 240p Dream + t240.xex",
                Location = new Point(16, 12), AutoSize = true,
                Font = new Font("Segoe UI", 15f, FontStyle.Bold), ForeColor = Fg
            };
            Controls.Add(title);

            // 0. hack type
            var gHack = Group("1. Tipo de hack (donde se registra el plugin)", 16, 48, 818, 140);
            rbHackRgh = Radio("RGH 1/2/3 · JTAG  ->  launch.ini en Hdd1:", 16, 24);
            rbHackRgh.Checked = true;
            rbHackXeu = Radio("ABadAvatar · XeUnshackle  ->  launch.ini en el USB de arranque (Usb0:)", 16, 48);
            rbHackPP = Radio("Peer Pressure  ->  pploader.ini en Usb: o Hdd: (no usa launch.ini)  [EXPERIMENTAL]", 16, 72);
            rbHackPP.ForeColor = Bad;
            lblPPWarn = new Label
            {
                Location = new Point(36, 98), Size = new Size(770, 34), ForeColor = Bad,
                Text = "EXPERIMENTAL: Peer Pressure + PPLoader no ha sido verificado con t240.xex. Puede ser inestable, no cargar o chocar con los parches del softmod. Usalo bajo tu propio riesgo.",
                Visible = false
            };
            gHack.Controls.AddRange(new Control[] { rbHackRgh, rbHackXeu, rbHackPP, lblPPWarn });

            // 1. destination
            var gDest = Group("2. Destino (donde esta la Xbox)", 16, 192, 818, 160);
            rbDrive = Radio("Disco/unidad montada en este PC (carpeta de Hdd1)", 16, 28);
            rbDrive.Checked = true;
            cboDrive = new ComboBox { Location = new Point(430, 24), Width = 200, DropDownStyle = ComboBoxStyle.DropDown, BackColor = Card, ForeColor = Fg };
            var btnRefresh = Btn("Actualizar", 640, 23, 130);
            btnRefresh.Click += (s, e) => RefreshDrives();
            rbFtp = Radio("Por FTP (red)", 16, 62);
            var l1 = Lbl("IP Xbox:", 44, 94);
            txtIp = new TextBox { Location = new Point(110, 90), Width = 130, BackColor = Card, ForeColor = Fg, Text = "192.168.0.37" };
            var l2 = Lbl("Usuario:", 260, 94);
            txtUser = new TextBox { Location = new Point(330, 90), Width = 90, BackColor = Card, ForeColor = Fg, Text = "xbox" };
            var l3 = Lbl("Clave:", 440, 94);
            txtPass = new TextBox { Location = new Point(500, 90), Width = 90, BackColor = Card, ForeColor = Fg, Text = "xbox", UseSystemPasswordChar = true };
            btnTest = Btn("Probar conexion", 610, 88, 160);
            btnTest.Click += (s, e) => TestDestination();
            lblDest = new Label { Location = new Point(16, 126), Size = new Size(780, 26), ForeColor = Muted, Text = "Elige destino y pulsa 'Probar conexion'." };
            gDest.Controls.AddRange(new Control[] { rbDrive, cboDrive, btnRefresh, rbFtp, l1, txtIp, l2, txtUser, l3, txtPass, btnTest, lblDest });
            rbDrive.CheckedChanged += (s, e) => UpdateDestUi();
            rbFtp.CheckedChanged += (s, e) => UpdateDestUi();

            // 2. source
            var gSrc = Group("3. Origen del paquete", 16, 360, 818, 148);
            rbGitHub = Radio("Descargar la ultima version de GitHub", 16, 30);
            rbGitHub.Checked = true;
            rbLocal = Radio("Usar un ZIP local:", 16, 58);
            txtZip = new TextBox { Location = new Point(170, 55), Width = 470, BackColor = Card, ForeColor = Fg };
            var btnZip = Btn("Buscar ZIP...", 650, 53, 148);
            btnZip.Click += (s, e) =>
            {
                using (var d = new OpenFileDialog { Filter = "ZIP de 240p Dream|*.zip|Todos|*.*" })
                    if (d.ShowDialog() == DialogResult.OK) { txtZip.Text = d.FileName; rbLocal.Checked = true; }
            };
            var l4 = Lbl("t240.xex local (opcional):", 16, 90);
            txtPlugin = new TextBox { Location = new Point(200, 87), Width = 440, BackColor = Card, ForeColor = Fg };
            var btnPlug = Btn("Buscar .xex...", 650, 85, 148);
            btnPlug.Click += (s, e) =>
            {
                using (var d = new OpenFileDialog { Filter = "Plugin t240|t240*.xex|Todos|*.*" })
                    if (d.ShowDialog() == DialogResult.OK) txtPlugin.Text = d.FileName;
            };
            lblSource = new Label { Location = new Point(16, 110), Size = new Size(780, 34), ForeColor = Muted, Text = "" };
            gSrc.Controls.AddRange(new Control[] { rbGitHub, rbLocal, txtZip, btnZip, l4, txtPlugin, btnPlug, lblSource });
            rbGitHub.CheckedChanged += (s, e) => UpdateSourceUi();
            rbLocal.CheckedChanged += (s, e) => UpdateSourceUi();

            // 3. status
            var gState = Group("4. Version instalada y ultima version", 16, 514, 818, 84);
            btnCheck = Btn("Comprobar versiones", 16, 26, 190);
            btnCheck.Click += async (s, e) => await CheckAsync();
            lblStatus = new Label { Location = new Point(220, 22), Size = new Size(580, 50), ForeColor = Fg, Text = "Pulsa 'Comprobar versiones'." };
            gState.Controls.AddRange(new Control[] { btnCheck, lblStatus });

            // 4. options
            var gOpt = Group("5. Que instalar", 16, 606, 818, 92);
            chkDream = Check("240p Dream (emulador y cores)", 16, 26, true);
            chkPlugin = Check("Plugin t240.xex", 300, 26, true);
            chkLaunch = Check("Registrar en launch.ini", 470, 26, true);
            chkKeep = Check("Conservar mis ajustes, ROMs y BIOS", 16, 54, true);
            chkXb = Check("Toggle xbGuard (complemento)", 330, 54, true);
            chkCombo = Check("Script combinacion (Aurora)", 580, 54, true);
            gOpt.Controls.AddRange(new Control[] { chkDream, chkPlugin, chkLaunch, chkKeep, chkXb, chkCombo });
            rbHackPP.CheckedChanged += (s, e) =>
            {
                chkLaunch.Text = rbHackPP.Checked ? "Registrar en pploader.ini" : "Registrar en launch.ini";
                lblPPWarn.Visible = rbHackPP.Checked;
            };

            // 6. slots / plugins del ini
            var gSlots = Group("6. Plugins instalados y slot de t240.xex", 16, 706, 818, 154);
            lvSlots = new ListView
            {
                Location = new Point(16, 26), Size = new Size(400, 116), View = View.Details,
                FullRowSelect = true, GridLines = true, BackColor = Card, ForeColor = Fg,
                HeaderStyle = ColumnHeaderStyle.Nonclickable, MultiSelect = false
            };
            lvSlots.Columns.Add("Slot", 70);
            lvSlots.Columns.Add("Plugin", 310);
            btnReadSlots = Btn("Leer plugins", 430, 24, 150);
            btnReadSlots.Click += async (s, e) => await ReadSlotsAsync();
            var	lblS = Lbl("Instalar en el slot:", 430, 62);
            cboSlot = new ComboBox { Location = new Point(430, 84), Width = 250, DropDownStyle = ComboBoxStyle.DropDownList, BackColor = Card, ForeColor = Fg };
            cboSlot.Items.Add("Automatico (mismo slot / primer libre)");
            cboSlot.SelectedIndex = 0;
            lblSlotInfo = new Label { Location = new Point(430, 114), Size = new Size(370, 32), ForeColor = Muted, Text = "Pulsa 'Leer plugins' para ver los plugins actuales." };
            gSlots.Controls.AddRange(new Control[] { lvSlots, btnReadSlots, lblS, cboSlot, lblSlotInfo });

            btnInstall = Btn("Instalar / Actualizar", 16, 872, 230, true);
            btnInstall.Height = 38;
            btnInstall.Click += async (s, e) => await InstallAsync();
            progress = new ProgressBar { Location = new Point(262, 880), Width = 572, Height = 22 };
            txtLog = new TextBox
            {
                Location = new Point(16, 922), Size = new Size(818, 120), Multiline = true, ReadOnly = true,
                ScrollBars = ScrollBars.Vertical, BackColor = Color.FromArgb(16, 18, 22), ForeColor = Fg,
                Font = new Font("Consolas", 8.5f)
            };
            Controls.AddRange(new Control[] { gHack, gDest, gSrc, gState, gOpt, gSlots, btnInstall, progress, txtLog });
        }

        GroupBox Group(string text, int x, int y, int w, int h)
        {
            return new GroupBox { Text = text, Location = new Point(x, y), Size = new Size(w, h), ForeColor = Fg, BackColor = Bg };
        }
        Label Lbl(string text, int x, int y)
        {
            return new Label { Text = text, Location = new Point(x, y), AutoSize = true, ForeColor = Fg };
        }
        RadioButton Radio(string text, int x, int y)
        {
            return new RadioButton { Text = text, Location = new Point(x, y), AutoSize = true, ForeColor = Fg, BackColor = Bg };
        }
        CheckBox Check(string text, int x, int y, bool on)
        {
            return new CheckBox { Text = text, Location = new Point(x, y), AutoSize = true, Checked = on, ForeColor = Fg, BackColor = Bg };
        }
        Button Btn(string text, int x, int y, int w, bool primary = false)
        {
            var b = new Button
            {
                Text = text, Location = new Point(x, y), Size = new Size(w, 28),
                FlatStyle = FlatStyle.Flat, BackColor = primary ? Color.FromArgb(16, 185, 129) : Card,
                ForeColor = primary ? Color.Black : Fg, TabStop = false
            };
            b.FlatAppearance.BorderSize = 0;
            return b;
        }

        void RefreshDrives()
        {
            cboDrive.Items.Clear();
            foreach (var d in DriveInfo.GetDrives())
            {
                try
                {
                    if (!d.IsReady) continue;
                    cboDrive.Items.Add(d.Name);
                }
                catch { }
            }
            if (cboDrive.Items.Count > 0 && string.IsNullOrEmpty(cboDrive.Text)) cboDrive.SelectedIndex = 0;
        }

        void UpdateDestUi()
        {
            bool ftp = rbFtp.Checked;
            cboDrive.Enabled = !ftp;
            txtIp.Enabled = txtUser.Enabled = txtPass.Enabled = ftp;
        }

        void UpdateSourceUi()
        {
            txtZip.Enabled = rbLocal.Checked;
            if (lblSource == null) return;
            if (!rbLocal.Checked)
            {
                if (lblSource.ForeColor == Bad || lblSource.ForeColor == Warn)
                {
                    lblSource.ForeColor = Muted;
                    lblSource.Text = "";
                }
            }
            else if (string.IsNullOrWhiteSpace(txtZip.Text))
            {
                lblSource.ForeColor = Warn;
                lblSource.Text = "Elige un ZIP local (Buscar ZIP...) o vuelve a 'Descargar la ultima version de GitHub'.";
            }
        }

        /* Si esta marcado "usar ZIP local" pero no hay ruta (o no existe),
         * abre el selector de archivo en vez de fallar. */
        bool EnsureLocalZip()
        {
            if (!rbLocal.Checked) return true;
            string z = txtZip.Text.Trim();
            if (z.Length == 0)
            {
                using (var d = new OpenFileDialog { Title = "Elige el ZIP de 240p Dream", Filter = "ZIP de 240p Dream|*.zip|Todos|*.*" })
                {
                    if (d.ShowDialog() != DialogResult.OK)
                    {
                        lblSource.ForeColor = Bad;
                        lblSource.Text = "Elige un ZIP local o cambia a 'Descargar la ultima version de GitHub'.";
                        return false;
                    }
                    txtZip.Text = d.FileName;
                    z = txtZip.Text.Trim();
                }
            }
            if (!File.Exists(z))
            {
                using (var d = new OpenFileDialog { Title = "El ZIP no existe; elige otro", Filter = "ZIP de 240p Dream|*.zip|Todos|*.*" })
                {
                    if (d.ShowDialog() != DialogResult.OK)
                    {
                        lblSource.ForeColor = Bad;
                        lblSource.Text = "El ZIP local no existe.";
                        return false;
                    }
                    txtZip.Text = d.FileName;
                }
            }
            return true;
        }

        static IEnumerable<string> SafeFiles(string dir, string pattern, int depth)
        {
            if (depth < 0) yield break;
            List<string> files;
            try { files = Directory.EnumerateFiles(dir, pattern, SearchOption.TopDirectoryOnly).ToList(); }
            catch { yield break; }
            foreach (var f in files) yield return f;
            List<string> dirs;
            try { dirs = Directory.EnumerateDirectories(dir).ToList(); }
            catch { yield break; }
            foreach (var sub in dirs)
            {
                string n = Path.GetFileName(sub).ToLowerInvariant();
                if (n == "windows" || n == "$recycle.bin" || n == "system volume information" || n.StartsWith(".")) continue;
                foreach (var f in SafeFiles(sub, pattern, depth - 1)) yield return f;
            }
        }

        /* Busca un ZIP de 240p Dream y un t240.xex cerca del ejecutable (su
         * carpeta, la padre y la de los abuelos) y los propone como origen
         * local. El usuario puede cambiar a GitHub en cualquier momento. */
        static bool IsValidDreamZip(string path, out string why)
        {
            why = null;
            try
            {
                if (!File.Exists(path)) { why = "no existe"; return false; }
                var fi = new FileInfo(path);
                if (fi.Length < 100 * 1024) { why = "demasiado pequeno (" + fi.Length + " bytes), descarga incompleta"; return false; }
                using (var za = ZipFile.OpenRead(path))
                {
                    if (za.Entries.Count == 0) { why = "ZIP vacio"; return false; }
                    bool hasDefault = za.Entries.Any(e => e.FullName.Replace('\\', '/').EndsWith("default.xex", StringComparison.OrdinalIgnoreCase));
                    if (!hasDefault) { why = "no contiene 240p Dream/default.xex"; return false; }
                }
                return true;
            }
            catch (Exception ex) { why = "ZIP danado o incompleto (" + ex.Message + ")"; return false; }
        }

        void DetectLocalFiles()
        {
            try
            {
                var roots = new List<string>();
                var di = new DirectoryInfo(AppDomain.CurrentDomain.BaseDirectory);
                for (int i = 0; i < 4 && di != null; i++) { roots.Add(di.FullName); di = di.Parent; }
                var zipCandidates = new List<Tuple<string, Version, DateTime>>();
                string bestXex = null; DateTime bestXexTime = DateTime.MinValue;
                foreach (var root in roots)
                {
                    foreach (var f in SafeFiles(root, "*.zip", 1))
                    {
                        string n = Path.GetFileName(f);
                        if (!Regex.IsMatch(n, @"240p.*dream.*\.zip", RegexOptions.IgnoreCase)) continue;
                        zipCandidates.Add(Tuple.Create(f, ParseVer(n), File.GetLastWriteTime(f)));
                    }
                    foreach (var f in SafeFiles(root, "t240*.xex", 2))
                    {
                        var t = File.GetLastWriteTime(f);
                        if (t > bestXexTime) { bestXex = f; bestXexTime = t; }
                    }
                }
                string bestZip = null;
                foreach (var c in zipCandidates
                    .OrderByDescending(x => x.Item2 ?? new Version(0, 0))
                    .ThenByDescending(x => x.Item3))
                {
                    string why;
                    if (IsValidDreamZip(c.Item1, out why)) { bestZip = c.Item1; break; }
                }
                if (bestXex != null) txtPlugin.Text = bestXex;
                if (bestZip != null)
                {
                    txtZip.Text = bestZip;
                    rbLocal.Checked = true;
                    lblSource.ForeColor = Good;
                    lblSource.Text = "Locales detectados: " + Path.GetFileName(bestZip)
                        + (bestXex != null ? " + " + Path.GetFileName(bestXex) : " (t240.xex sale del ZIP)")
                        + " — o elige GitHub arriba.";
                }
            }
            catch { }
        }

        // ------------------------------------------------------------ logging
        void Ui(Action a)
        {
            if (IsDisposed) return;
            if (InvokeRequired) BeginInvoke(a); else a();
        }
        void Log(string s)
        {
            Ui(() => { if (txtLog.TextLength > 60000) txtLog.Clear(); txtLog.AppendText(s + "\r\n"); });
        }
        void SetProg(int v)
        {
            Ui(() => { progress.Value = Math.Max(0, Math.Min(100, v)); });
        }

        // ---------------------------------------------------------------- FTP
        string FtpUrl(string absPath)
        {
            var segs = absPath.Split(new[] { '/' }, StringSplitOptions.RemoveEmptyEntries).Select(Uri.EscapeDataString);
            string url = "ftp://" + ftpIp + ":21/" + string.Join("/", segs);
            if (absPath.EndsWith("/") && !url.EndsWith("/")) url += "/";
            return url;
        }
        FtpWebRequest FtpReq(string absPath, string method, int timeoutMs = 8000)
        {
            var r = (FtpWebRequest)WebRequest.Create(FtpUrl(absPath));
            r.Credentials = new NetworkCredential(ftpUser, ftpPass);
            r.Method = method;
            r.UseBinary = true;
            r.UsePassive = true;
            r.Proxy = null; /* no usar el proxy del sistema para la Xbox (LAN) */
            r.KeepAlive = false;
            r.Timeout = timeoutMs;
            r.ReadWriteTimeout = timeoutMs;
            return r;
        }
        List<string> FtpListAbs(string absDir)
        {
            var names = new List<string>();
            try
            {
                var req = FtpReq(absDir.TrimEnd('/') + "/", WebRequestMethods.Ftp.ListDirectory);
                using (var resp = (FtpWebResponse)req.GetResponse())
                using (var sr = new StreamReader(resp.GetResponseStream(), Encoding.UTF8))
                {
                    string line;
                    while ((line = sr.ReadLine()) != null)
                    {
                        var n = line.Trim().TrimEnd('/');
                        int slash = n.LastIndexOf('/');
                        if (slash >= 0) n = n.Substring(slash + 1);
                        if (n.Length > 0) names.Add(n);
                    }
                }
                return names;
            }
            catch { }
            try
            {
                var req = FtpReq(absDir.TrimEnd('/') + "/", WebRequestMethods.Ftp.ListDirectoryDetails);
                using (var resp = (FtpWebResponse)req.GetResponse())
                using (var sr = new StreamReader(resp.GetResponseStream(), Encoding.UTF8))
                {
                    string line;
                    while ((line = sr.ReadLine()) != null)
                    {
                        line = line.Trim();
                        if (line.Length == 0) continue;
                        var m = Regex.Match(line, @"^\S+\s+\d+\s+\S+\s+\S+\s+\d+\s+\S+\s+\d+\s+\S+\s+(.+)$");
                        if (m.Success) names.Add(m.Groups[1].Value.Trim());
                    }
                }
            }
            catch { }
            return names;
        }
        bool FtpFileExistsAbs(string abs)
        {
            try
            {
                var req = FtpReq(abs, WebRequestMethods.Ftp.GetFileSize);
                using (var resp = (FtpWebResponse)req.GetResponse()) return true;
            }
            catch { return false; }
        }
        bool FtpDirExistsAbs(string abs)
        {
            try
            {
                var req = FtpReq(abs.TrimEnd('/') + "/", WebRequestMethods.Ftp.ListDirectory);
                using (var resp = (FtpWebResponse)req.GetResponse()) return true;
            }
            catch { return false; }
        }
        byte[] FtpDownloadAbs(string abs)
        {
            var req = FtpReq(abs, WebRequestMethods.Ftp.DownloadFile, 180000);
            using (var resp = (FtpWebResponse)req.GetResponse())
            using (var ms = new MemoryStream())
            {
                resp.GetResponseStream().CopyTo(ms);
                return ms.ToArray();
            }
        }
        void FtpUploadAbs(string abs, byte[] data)
        {
            var req = FtpReq(abs, WebRequestMethods.Ftp.UploadFile, 180000);
            req.ContentLength = data.Length;
            using (var s = req.GetRequestStream()) s.Write(data, 0, data.Length);
            using (var resp = (FtpWebResponse)req.GetResponse()) { }
        }
        void FtpMakeDirAbs(string abs)
        {
            try
            {
                var req = FtpReq(abs, WebRequestMethods.Ftp.MakeDirectory);
                using (var resp = (FtpWebResponse)req.GetResponse()) { }
            }
            catch { }
        }

        // ----------------------------------------------------- target access
        string TAbs(string rel) { return ftpRoot.TrimEnd('/') + "/" + rel.TrimStart('/'); }
        string TLocal(string rel) { return Path.Combine(driveRoot, rel.Replace('/', '\\')); }

        List<string> TList(string rel)
        {
            try
            {
                if (useFtp) return FtpListAbs(TAbs(rel));
                var p = TLocal(rel);
                if (!Directory.Exists(p)) return new List<string>();
                return Directory.GetFileSystemEntries(p).Select(Path.GetFileName).ToList();
            }
            catch { return new List<string>(); }
        }
        bool TExists(string rel)
        {
            try
            {
                if (useFtp) return FtpFileExistsAbs(TAbs(rel)) || FtpDirExistsAbs(TAbs(rel));
                var p = TLocal(rel);
                return File.Exists(p) || Directory.Exists(p);
            }
            catch { return false; }
        }
        byte[] TRead(string rel)
        {
            if (useFtp) return FtpDownloadAbs(TAbs(rel));
            return File.ReadAllBytes(TLocal(rel));
        }
        void TEnsureDir(string relDir)
        {
            relDir = relDir.Trim('/');
            if (relDir.Length == 0) return;
            if (useFtp)
            {
                if (ftpDirsMade.Contains(relDir)) return;
                var parts = relDir.Split('/');
                string cur = "";
                foreach (var part in parts)
                {
                    cur = cur.Length == 0 ? part : cur + "/" + part;
                    if (ftpDirsMade.Contains(cur)) continue;
                    FtpMakeDirAbs(TAbs(cur));
                    ftpDirsMade.Add(cur);
                }
            }
            else Directory.CreateDirectory(TLocal(relDir));
        }
        void TWrite(string rel, byte[] data)
        {
            int slash = rel.LastIndexOf('/');
            if (slash > 0) TEnsureDir(rel.Substring(0, slash));
            if (useFtp) FtpUploadAbs(TAbs(rel), data);
            else File.WriteAllBytes(TLocal(rel), data);
        }
        void TDelete(string rel)
        {
            if (useFtp)
            {
                var req = FtpReq(TAbs(rel), WebRequestMethods.Ftp.DeleteFile);
                using (var resp = (FtpWebResponse)req.GetResponse()) { }
            }
            else if (File.Exists(TLocal(rel))) File.Delete(TLocal(rel));
        }

        /* launch.ini puede vivir en Hdd1 (RGH/JTAG) o en el USB de arranque
         * (Usb0) en ABadAvatar / XeUnshackle / Peer Pressure. */
        string LAbs(string rel) { return launchFtpRoot.TrimEnd('/') + "/" + rel.TrimStart('/'); }
        string LLocal(string rel) { return Path.Combine(launchDriveRoot, rel.Replace('/', '\\')); }
        bool LExists(string rel)
        {
            try
            {
                if (useFtp) return FtpFileExistsAbs(LAbs(rel)) || FtpDirExistsAbs(LAbs(rel));
                return File.Exists(LLocal(rel)) || Directory.Exists(LLocal(rel));
            }
            catch { return false; }
        }
        byte[] LRead(string rel)
        {
            if (useFtp) return FtpDownloadAbs(LAbs(rel));
            return File.ReadAllBytes(LLocal(rel));
        }
        void LWrite(string rel, byte[] data)
        {
            if (useFtp) FtpUploadAbs(LAbs(rel), data);
            else File.WriteAllBytes(LLocal(rel), data);
        }

        // ---------------------------------------------------------- versions
        static Version ParseVer(string s)
        {
            var m = Regex.Match(s ?? "", @"(\d+)\.(\d+)(?:\.(\d+))?");
            if (!m.Success) return null;
            int a = int.Parse(m.Groups[1].Value), b = int.Parse(m.Groups[2].Value);
            int c = m.Groups[3].Success ? int.Parse(m.Groups[3].Value) : 0;
            return new Version(a, b, c);
        }
        static string VerStr(Version v) { return v == null ? null : (v.Build > 0 ? v.ToString() : string.Format("{0}.{1}", v.Major, v.Minor)); }

        static string Sha256Hex(byte[] data)
        {
            using (var sha = SHA256.Create())
                return BitConverter.ToString(sha.ComputeHash(data)).Replace("-", "");
        }
        static readonly Dictionary<string, string> KnownDefaultXex = new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase)
        {
            { "05DFEC36D6FAB93B5AC41B1272BD48F21C010B4401B936B58A97B91AD4494785", "3.0" },
            { "C09099FB60378C15E0B9E52BEDBFC5E2FDE91757BCC0C4C041384D90CBBC6641", "3.1" },
            { "1DCE609858F37AA775DA33A5BC3A0F231ACF0C6BA3251ED1B357DB213B935D95", "3.1.1" },
        };

        string DetectInstalledVersion()
        {
            try
            {
                var names = TList(DreamRel);
                if (names.Count == 0) return null;
                if (names.Any(n => n.Equals("VERSION.txt", StringComparison.OrdinalIgnoreCase)))
                {
                    var v = ParseVer(Encoding.ASCII.GetString(TRead(DreamRel + "/VERSION.txt")));
                    if (v != null) return VerStr(v);
                }
                foreach (var n in names)
                {
                    var m = Regex.Match(n, @"^LEEME_v(\d+\.\d+(?:\.\d+)?)", RegexOptions.IgnoreCase);
                    if (m.Success) return m.Groups[1].Value;
                }
                if (names.Any(n => n.Equals("default.xex", StringComparison.OrdinalIgnoreCase)))
                {
                    var h = Sha256Hex(TRead(DreamRel + "/default.xex"));
                    string ver;
                    if (KnownDefaultXex.TryGetValue(h, out ver)) return ver;
                }
            }
            catch { }
            return null;
        }

        static ReleaseInfo FetchLatest()
        {
            using (var http = new HttpClient { Timeout = TimeSpan.FromSeconds(25) })
            {
                http.DefaultRequestHeaders.UserAgent.ParseAdd("240pDream-Installer/1.0");
                string json = http.GetStringAsync("https://api.github.com/repos/" + Repo + "/releases/latest").GetAwaiter().GetResult();
                using (var doc = JsonDocument.Parse(json))
                {
                    var root = doc.RootElement;
                    var info = new ReleaseInfo();
                    info.Version = (root.GetProperty("tag_name").GetString() ?? "").TrimStart('v', 'V');
                    foreach (var a in root.GetProperty("assets").EnumerateArray())
                    {
                        string name = a.GetProperty("name").GetString() ?? "";
                        string url = a.GetProperty("browser_download_url").GetString() ?? "";
                        if (name.EndsWith("Complete-NoROMs-NoBIOS.zip", StringComparison.OrdinalIgnoreCase)) { info.ZipName = name; info.ZipUrl = url; }
                        else if (name.Equals("t240.xex", StringComparison.OrdinalIgnoreCase)) info.PluginUrl = url;
                    }
                    return info;
                }
            }
        }

        static void DownloadToFile(string url, string path, Action<string> log)
        {
            using (var http = new HttpClient { Timeout = TimeSpan.FromMinutes(30) })
            {
                http.DefaultRequestHeaders.UserAgent.ParseAdd("240pDream-Installer/1.0");
                using (var resp = http.GetAsync(url, HttpCompletionOption.ResponseHeadersRead).GetAwaiter().GetResult())
                {
                    resp.EnsureSuccessStatusCode();
                    using (var s = resp.Content.ReadAsStreamAsync().GetAwaiter().GetResult())
                    using (var fs = File.Create(path)) s.CopyTo(fs);
                }
            }
            log("Descargado " + Path.GetFileName(path) + " (" + Math.Round(new FileInfo(path).Length / 1048576.0, 1) + " MB)");
        }

        // -------------------------------------------------------- destination
        bool PrepareDestination(out string err)
        {
            err = "";
            bool xeu = hackXeu;
            bool pp = hackPP;
            if (destFtp)
            {
                if (string.IsNullOrWhiteSpace(ftpIp)) { err = "Introduce la IP de la Xbox."; return false; }
                if (!TcpConnectTest(ftpIp, 21, 4000))
                {
                    err = "No se pudo conectar a " + ftpIp + ":21 (IP/red o FTP apagado).";
                    return false;
                }
                useFtp = true;
                var roots = FtpListAbs("/");
                if (roots.Any(r => r.Equals("Hdd1", StringComparison.OrdinalIgnoreCase))) ftpRoot = "/Hdd1";
                else if (roots.Any(r => r.Equals("Hdd", StringComparison.OrdinalIgnoreCase))) ftpRoot = "/Hdd";
                else if (FtpDirExistsAbs("/Hdd1")) ftpRoot = "/Hdd1";
                else if (FtpDirExistsAbs("/Hdd")) ftpRoot = "/Hdd";
                else
                {
                    string seen = roots.Count > 0 ? " Entradas: " + string.Join(", ", roots.Take(8)) : " (listado vacio)";
                    err = "Conectado, pero no encontre /Hdd1 en el FTP." + seen;
                    return false;
                }
                ftpDirsMade.Clear();
                if (pp)
                {
                    /* Peer Pressure usa PPLoader: pploader.ini se lee de Usb: y, si no
                     * existe, de Hdd:. Se actualiza el que ya exista; si no hay
                     * ninguno se crea en Hdd (ftpRoot). */
                    string usb = null;
                    foreach (var c in new[] { "/Usb", "/Usb0", "/Usb1", "/Usb2", "/Usb3" })
                        if (FtpFileExistsAbs(c + "/pploader.ini")) { usb = c; break; }
                    launchFtpRoot = usb ?? ftpRoot;
                }
                else if (!xeu)
                {
                    launchFtpRoot = ftpRoot;
                }
                else
                {
                    /* ABadAvatar / XeUnshackle / Peer Pressure: el dash lee
                     * launch.ini del USB de arranque (Usb0). Se busca cual de
                     * los UsbN lo tiene. */
                    string usb = null;
                    for (int i = 0; i < 4 && usb == null; i++)
                        if (FtpFileExistsAbs("/Usb" + i + "/launch.ini")) usb = "/Usb" + i;
                    if (usb == null && FtpDirExistsAbs("/Usb0")) usb = "/Usb0";
                    if (usb == null && FtpDirExistsAbs("/Usb1")) usb = "/Usb1";
                    if (usb == null)
                    {
                        err = "FTP OK, pero no encontre el USB de arranque (Usb0) con launch.ini.";
                        return false;
                    }
                    launchFtpRoot = usb;
                }
                return true;
            }
            else
            {
                string p = driveChoice;
                if (p.Length == 0) { err = "Elige una unidad o carpeta (raiz de Hdd1)."; return false; }
                if (!Directory.Exists(p)) { err = "Esa carpeta no existe: " + p; return false; }
                driveRoot = p.EndsWith("\\") ? p : p + "\\";
                useFtp = false;
                if (pp)
                {
                    launchDriveRoot = FindUsbWithFile("pploader.ini") ?? driveRoot;
                }
                else if (!xeu)
                {
                    launchDriveRoot = driveRoot;
                }
                else
                {
                    launchDriveRoot = FindUsbWithLaunchIni();
                    if (launchDriveRoot == null)
                    {
                        err = "No encontre el USB de arranque (una unidad con launch.ini). Conectalo o usa FTP.";
                        return false;
                    }
                }
                return true;
            }
        }

        string FindUsbWithLaunchIni()
        {
            return FindUsbWithFile("launch.ini");
        }

        static bool TcpConnectTest(string host, int port, int ms)
        {
            try
            {
                using (var c = new System.Net.Sockets.TcpClient())
                {
                    var t = c.ConnectAsync(host, port);
                    return t.Wait(ms) && c.Connected;
                }
            }
            catch { return false; }
        }

        string FindUsbWithFile(string fileName)
        {
            string fallback = null;
            foreach (var d in DriveInfo.GetDrives())
            {
                try
                {
                    if (!d.IsReady) continue;
                    if (!File.Exists(Path.Combine(d.RootDirectory.FullName, fileName))) continue;
                    if (d.DriveType == DriveType.Removable) return d.RootDirectory.FullName;
                    if (fallback == null) fallback = d.RootDirectory.FullName;
                }
                catch { }
            }
            return fallback;
        }

        async void TestDestination()
        {
            if (busy) return;
            CaptureUi();
            btnTest.Enabled = false;
            lblDest.ForeColor = Muted;
            lblDest.Text = "Conectando...";
            string msg = "";
            Color col = Muted;
            await Task.Run(() =>
            {
                try
                {
                    string err;
                    if (!PrepareDestination(out err)) { msg = err; col = Bad; return; }
                    string ini = IniName();
                    bool hasLaunch = LExists(ini);
                    if (useFtp)
                    {
                        msg = "FTP OK. Hdd: " + ftpRoot + " · " + ini + ": " + LAbs(ini) + (hasLaunch ? " (encontrado)" : " (NO encontrado)");
                        col = Good;
                    }
                    else
                    {
                        msg = "OK. Hdd: " + driveRoot + " · " + ini + ": " + LLocal(ini) + (hasLaunch ? " (encontrado)" : " (NO encontrado)");
                        col = hasLaunch ? Good : Warn;
                    }
                }
                catch (Exception ex) { msg = "Error: " + ex.Message; col = Bad; }
            });
            Ui(() => { lblDest.ForeColor = col; lblDest.Text = msg; btnTest.Enabled = true; });
            if (col == Good) await ReadSlotsAsync();
        }

        string IniName() { return hackPP ? "pploader.ini" : "launch.ini"; }

        /* Aurora puede estar en Hdd1:\AuroraLaunch (scripts en
         * User\Scripts\Utility) o en Hdd1:\Aurora (carpeta Scripts).
         * Se elige la carpeta de scripts que exista en la consola. */
        string DetectScriptsBase()
        {
            string[] cands = {
                "AuroraLaunch/User/Scripts/Utility", "AuroraLaunch/User/Scripts",
                "Aurora/User/Scripts/Utility", "Aurora/Scripts", "AuroraLaunch/Scripts"
            };
            foreach (var c in cands) if (TExists(c)) return c;
            if (TExists("AuroraLaunch/Aurora.xex")) return "AuroraLaunch/User/Scripts/Utility";
            return "Aurora/Scripts";
        }

        async Task ReadSlotsAsync()
        {
            if (busy) return;
            CaptureUi();
            btnReadSlots.Enabled = false;
            lblSlotInfo.ForeColor = Muted;
            lblSlotInfo.Text = "Leyendo...";
            string err = null;
            string[] slots = new string[6];
            int existingT240 = 0;
            await Task.Run(() =>
            {
                try
                {
                    string perr;
                    if (!PrepareDestination(out perr)) { err = perr; return; }
                    string ini = IniName();
                    string text = LExists(ini) ? DecodeText(LRead(ini)) : "";
                    slots = ParseSlotValues(text);
                    existingT240 = ExistingT240Slot(slots);
                }
                catch (Exception ex) { err = ex.Message; }
            });
            Ui(() =>
            {
                if (err != null)
                {
                    lblSlotInfo.ForeColor = Bad;
                    lblSlotInfo.Text = "Error leyendo plugins: " + err;
                }
                else
                {
                    lvSlots.Items.Clear();
                    for (int i = 1; i <= 5; i++)
                    {
                        var it = new ListViewItem("plugin" + i);
                        it.SubItems.Add(slots[i] ?? "(vacio)");
                        it.ForeColor = slots[i] == null ? Muted :
                            (slots[i].IndexOf("t240.xex", StringComparison.OrdinalIgnoreCase) >= 0 ? Good : Fg);
                        lvSlots.Items.Add(it);
                    }
                    cboSlot.Items.Clear();
                    cboSlot.Items.Add("Automatico (mismo slot / primer libre)");
                    for (int i = 1; i <= 5; i++) cboSlot.Items.Add("plugin" + i);
                    cboSlot.SelectedIndex = existingT240;
                    lblSlotInfo.ForeColor = Muted;
                    lblSlotInfo.Text = IniName() + " · " + (existingT240 > 0 ? "t240.xex detectado en plugin" + existingT240 : "t240.xex no esta registrado");
                }
            });
            btnReadSlots.Enabled = true;
        }

        // -------------------------------------------------------------- check
        async Task CheckAsync()
        {
            if (busy) return;
            if (!EnsureLocalZip()) return;
            CaptureUi();
            busy = true; btnCheck.Enabled = false;
            Ui(() => { lblStatus.ForeColor = Muted; lblStatus.Text = "Comprobando..."; });
            bool local = rbLocal.Checked;
            string zipPath = txtZip.Text.Trim();
            try
            {
                string prepErr = null;
                string inst = await Task.Run(() =>
                {
                    string perr;
                    if (!PrepareDestination(out perr)) { prepErr = perr; return null; }
                    return DetectInstalledVersion();
                });
                if (prepErr != null) throw new Exception(prepErr);
                Version latest = null;
                string latestText = null;
                if (local)
                {
                    if (!File.Exists(zipPath)) throw new Exception("El ZIP local no existe.");
                    string zipWhy;
                    if (!IsValidDreamZip(zipPath, out zipWhy))
                        throw new Exception("ZIP local no valido: " + zipWhy + " (" + zipPath + "). Vuelve a descargarlo o elige GitHub.");
                    latest = ParseVer(Path.GetFileName(zipPath));
                    latestText = VerStr(latest) ?? "(version no reconocida)";
                }
                else
                {
                    var rel = await Task.Run(() => FetchLatest());
                    latest = ParseVer(rel.Version);
                    latestText = rel.Version;
                }
                string instText = string.IsNullOrEmpty(inst) ? "no instalado" : "v" + inst;
                string state;
                Color col = Fg;
                if (string.IsNullOrEmpty(inst)) { state = "-> se instalara la version nueva"; col = Warn; }
                else if (latest != null && ParseVer(inst) != null && ParseVer(inst) >= latest) { state = "-> ya tienes la ultima version"; col = Good; }
                else { state = "-> se actualizara a la ultima version"; col = Warn; }
                Ui(() =>
                {
                    lblStatus.ForeColor = col;
                    lblStatus.Text = "Instalado: " + instText + "\r\nUltima version: " + (latestText ?? "?") + "  " + state;
                });
                Log("Instalado: " + instText + " | Ultima: " + (latestText ?? "?"));
            }
            catch (Exception ex)
            {
                Ui(() => { lblStatus.ForeColor = Bad; lblStatus.Text = "Error: " + ex.Message; });
            }
            finally
            {
                busy = false;
                Ui(() => btnCheck.Enabled = true);
            }
        }

        // ------------------------------------------------------------- launch.ini
        static string DecodeText(byte[] data)
        {
            if (data.Length >= 3 && data[0] == 0xEF && data[1] == 0xBB && data[2] == 0xBF) return Encoding.UTF8.GetString(data, 3, data.Length - 3);
            try { return new UTF8Encoding(false, true).GetString(data); }
            catch { return Encoding.Default.GetString(data); }
        }

        static string FindPluginRelFromLaunch(string text)
        {
            var m = Regex.Match(text ?? "", @"(?im)^\s*plugin[1-5]\s*=\s*([^\r\n]*t240\.xex[^\r\n]*)$");
            if (!m.Success) return null;
            string val = m.Groups[1].Value.Trim();
            if (!(val.StartsWith("Hdd:", StringComparison.OrdinalIgnoreCase) || val.StartsWith("Hdd1:", StringComparison.OrdinalIgnoreCase))) return null;
            int c = val.IndexOf(':');
            return val.Substring(c + 1).TrimStart('\\', '/').Replace('\\', '/');
        }

        static string[] ParseSlotValues(string text)
        {
            var cur = new string[6];
            /* Se quitan los CR y se limita el espacio a espacios/tabuladores:
             * asi las lineas vacias tipo "Plugin2 = " que crea PPLoader se leen
             * como hueco libre y el regex no se come el salto de linea. */
            string norm = (text ?? "").Replace("\r", "");
            foreach (Match m in Regex.Matches(norm, @"(?im)^[ \t]*plugin([1-5])[ \t]*=[ \t]*(.*)$"))
            {
                int n = int.Parse(m.Groups[1].Value);
                string v = m.Groups[2].Value.Trim(' ', '\t');
                if (v.Length > 0 && !v.StartsWith(";") && !v.StartsWith("#")) cur[n] = v;
            }
            return cur;
        }

        static int ExistingT240Slot(string[] cur)
        {
            for (int i = 1; i <= 5; i++)
                if (cur[i] != null && cur[i].IndexOf("t240.xex", StringComparison.OrdinalIgnoreCase) >= 0) return i;
            return 0;
        }

        /* Devuelve el slot donde debe quedar t240.xex: el pedido por el usuario,
         * el que ya ocupa t240.xex, o el primer libre. Si el slot elegido esta
         * ocupado por otro plugin, lo rechaza para no pisarlo. */
        static bool ResolveSlot(string text, int forcedSlot, out int slot, out string error)
        {
            slot = 0; error = null;
            var cur = ParseSlotValues(text);
            int existing = ExistingT240Slot(cur);
            slot = (forcedSlot >= 1 && forcedSlot <= 5) ? forcedSlot : existing;
            if (slot == 0)
                for (int i = 1; i <= 5; i++) if (cur[i] == null) { slot = i; break; }
            if (slot == 0) { error = "Los 5 slots plugin1..plugin5 estan ocupados; libera uno o elige un slot libre."; return false; }
            if (cur[slot] != null && slot != existing)
            {
                error = "plugin" + slot + " ya esta ocupado por " + cur[slot] + "; elige otro slot.";
                return false;
            }
            return true;
        }

        /* PPLoader crea por su cuenta un pploader.ini por defecto cuando no
         * encuentra ninguno: [Plugins] con Plugin1 = Hdd:\PeerPressure\xbdm.xex
         * (su xbdm parcheado). Si el instalador va a crear el archivo desde
         * cero, empezamos con ese mismo contenido para no quitarle ese plugin;
         * t240.xex se anade despues en el siguiente hueco libre. */
        static string PrepareIniText(string text, bool pp)
        {
            if (pp && string.IsNullOrWhiteSpace(text))
                return "[Plugins]\r\nPlugin1 = Hdd:\\PeerPressure\\xbdm.xex\r\n";
            return text ?? "";
        }

        static string RegisterPlugin(string text, string pluginRel, string iniName, int forcedSlot, Action<string> log, out bool changed)
        {
            changed = false;
            int slot; string err;
            if (!ResolveSlot(text, forcedSlot, out slot, out err)) { log(err); return text; }
            string newLine = "plugin" + slot + " = Hdd:\\" + pluginRel.Replace('/', '\\');
            string src = text ?? "";
            string nl = src.Contains("\r\n") ? "\r\n" : "\n";
            var lines = src.Replace("\r\n", "\n").Replace('\r', '\n').Split('\n').ToList();

            /* Quita cualquier linea previa que apunte a t240.xex (evita duplicados
             * si estaba en otro hueco o con otra capitalizacion). */
            for (int i = lines.Count - 1; i >= 0; i--)
                if (Regex.IsMatch(lines[i], @"^[ \t]*plugin[1-5][ \t]*=.*t240\.xex", RegexOptions.IgnoreCase))
                    lines.RemoveAt(i);

            int secIdx = -1;
            for (int i = 0; i < lines.Count; i++)
                if (Regex.IsMatch(lines[i].Trim(), @"^\[plugins\]$", RegexOptions.IgnoreCase)) { secIdx = i; break; }

            if (secIdx < 0)
            {
                while (lines.Count > 0 && lines[lines.Count - 1].Trim().Length == 0) lines.RemoveAt(lines.Count - 1);
                if (lines.Count > 0) lines.Add("");
                lines.Add("[Plugins]");
                lines.Add(newLine);
            }
            else
            {
                /* Limite de la seccion [Plugins]: la siguiente seccion [..] o el final. */
                int endIdx = lines.Count;
                for (int i = secIdx + 1; i < lines.Count; i++)
                    if (lines[i].TrimStart().StartsWith("[")) { endIdx = i; break; }

                /* Si el hueco elegido ya tenia una linea (por ejemplo las plantillas
                 * vacias "Plugin2 = " que crea PPLoader), se sustituye en su sitio
                 * para que no quede despues una linea vacia del mismo plugin que
                 * pise a t240.xex al leer PPLoader el archivo. */
                int insertAt = -1;
                for (int i = endIdx - 1; i > secIdx; i--)
                {
                    if (Regex.IsMatch(lines[i], @"^[ \t]*plugin" + slot + @"[ \t]*=", RegexOptions.IgnoreCase))
                    {
                        lines.RemoveAt(i);
                        insertAt = i;
                    }
                }
                if (insertAt < 0)
                {
                    /* Hueco nuevo: despues de la ultima linea pluginN de la seccion. */
                    insertAt = secIdx + 1;
                    for (int i = endIdx - 1; i > secIdx; i--)
                        if (Regex.IsMatch(lines[i], @"^[ \t]*plugin[1-5][ \t]*=", RegexOptions.IgnoreCase)) { insertAt = i + 1; break; }
                }
                lines.Insert(insertAt, newLine);
            }

            string result = string.Join(nl, lines);
            changed = !string.Equals(src, result, StringComparison.Ordinal);
            if (changed)
                log("Registrado en " + iniName + " (plugin" + slot + "): " + newLine);
            else
                log("t240.xex ya estaba registrado en " + iniName + " (plugin" + slot + "), sin cambios.");
            return result;
        }

        static bool IsUserFile(string subRel)
        {
            string s = subRel.Replace('\\', '/').ToLowerInvariant();
            if (s == "salvia.cfg" || s == "retropad.ini" || s == "default.xml" || s == "stickasdpad.ini") return true;
            if (s.StartsWith("config/")) return true;
            if (s.StartsWith("system/")) return true;
            if (s.StartsWith("roms/")) return true;
            if (s.StartsWith("data/")) return true;
            return false;
        }

        // -------------------------------------------------------------- install
        static string FindDreamFolder(string extractDir)
        {
            string direct = Path.Combine(extractDir, "240p Dream");
            if (Directory.Exists(direct) && File.Exists(Path.Combine(direct, "default.xex"))) return direct;
            foreach (var d in Directory.GetDirectories(extractDir))
            {
                if (File.Exists(Path.Combine(d, "default.xex"))) return d;
                foreach (var sub in Directory.GetDirectories(d))
                    if (File.Exists(Path.Combine(sub, "default.xex"))) return sub;
            }
            return null;
        }

        async Task InstallAsync()
        {
            if (busy) return;
            if (!EnsureLocalZip()) return;
            CaptureUi();
            bool optLocal = rbLocal.Checked;
            string optZip = txtZip.Text.Trim();
            string optPlugin = txtPlugin.Text.Trim();
            bool optDream = chkDream.Checked, optPluginOn = chkPlugin.Checked, optLaunch = chkLaunch.Checked;
            bool optKeep = chkKeep.Checked, optXb = chkXb.Checked;
            bool optCombo = chkCombo.Checked;
            bool optPP = hackPP;
            int optSlot = cboSlot.SelectedIndex; /* 0 = automatico; 1..5 = pluginN */
            if (optSlot < 0) optSlot = 0;
            if (optLocal && !File.Exists(optZip)) { lblSource.ForeColor = Bad; lblSource.Text = "El ZIP local no existe."; return; }

            if (optPP)
            {
                var r = MessageBox.Show(
                    "Peer Pressure + PPLoader es EXPERIMENTAL.\n\nNo ha sido verificado con t240.xex y puede ser inestable, no cargar o chocar con los parches de Peer Pressure.\n\n¿Quieres continuar bajo tu propio riesgo?",
                    "240p Dream - Aviso experimental", MessageBoxButtons.YesNo, MessageBoxIcon.Warning, MessageBoxDefaultButton.Button2);
                if (r != DialogResult.Yes) return;
            }

            busy = true;
            Ui(() =>
            {
                btnInstall.Enabled = btnCheck.Enabled = btnTest.Enabled = false;
                progress.Value = 0;
                txtLog.Clear();
            });
            try
            {
                await Task.Run(() =>
                {
                    string perr;
                    if (!PrepareDestination(out perr)) throw new Exception(perr);
                    InstallCore(optLocal, optZip, optPlugin, optDream, optPluginOn, optLaunch, optKeep, optXb, optCombo, optPP, optSlot);
                });
                Ui(() => { lblStatus.ForeColor = Good; lblStatus.Text = "Instalacion completada. Reinicia la consola."; });
                Log("=== Instalacion completada. Reinicia la consola. ===");
            }
            catch (Exception ex)
            {
                Log("ERROR: " + ex.Message);
                Ui(() => { lblStatus.ForeColor = Bad; lblStatus.Text = "Error: " + ex.Message; });
            }
            finally
            {
                busy = false;
                Ui(() => { btnInstall.Enabled = btnCheck.Enabled = btnTest.Enabled = true; });
            }
        }

        void InstallCore(bool optLocal, string optZip, string optPlugin, bool optDream, bool optPluginOn, bool optLaunch, bool optKeep, bool optXb, bool optCombo, bool optPP, int optSlot)
        {
            string tmp = Path.Combine(Path.GetTempPath(), "240pDreamInst_" + Guid.NewGuid().ToString("N"));
            Directory.CreateDirectory(tmp);
            try
            {
                string iniName = optPP ? "pploader.ini" : "launch.ini";
                scriptBaseRel = DetectScriptsBase();
                Log("Scripts de Aurora: Hdd:\\" + scriptBaseRel.Replace('/', '\\'));
                if (optPP)
                    Log("AVISO: Peer Pressure + PPLoader es EXPERIMENTAL y no ha sido verificado con t240.xex. Continua bajo tu propio riesgo.");
                string zipPath;
                string ver = null;
                string pluginUrl = null;
                if (optLocal)
                {
                    zipPath = optZip;
                    ver = VerStr(ParseVer(Path.GetFileName(zipPath)));
                    Log("Origen: ZIP local " + Path.GetFileName(zipPath));
                }
                else
                {
                    Log("Consultando la ultima version en GitHub...");
                    var rel = FetchLatest();
                    if (string.IsNullOrEmpty(rel.ZipUrl)) throw new Exception("La ultima release no tiene ZIP.");
                    ver = rel.Version;
                    pluginUrl = rel.PluginUrl;
                    zipPath = Path.Combine(tmp, rel.ZipName);
                    Log("Ultima version: v" + ver + " · descargando " + rel.ZipName + "...");
                    DownloadToFile(rel.ZipUrl, zipPath, Log);
                }
                SetProg(15);

                string extract = Path.Combine(tmp, "x");
                {
                    string zipWhy;
                    if (!IsValidDreamZip(zipPath, out zipWhy))
                        throw new Exception("El ZIP no es valido: " + zipWhy + " (" + zipPath + "). Vuelve a descargarlo o elige otro origen.");
                }
                ZipFile.ExtractToDirectory(zipPath, extract);
                if (ver == null)
                {
                    var leeme = Directory.GetFiles(extract, "LEEME_v*.txt").FirstOrDefault();
                    if (leeme != null) ver = VerStr(ParseVer(Path.GetFileName(leeme)));
                }
                string dreamSrc = FindDreamFolder(extract);
                Log("Version del paquete: " + (ver ?? "(desconocida)"));
                string oldVer = DetectInstalledVersion();
                Log("Version instalada detectada: " + (string.IsNullOrEmpty(oldVer) ? "ninguna" : "v" + oldVer) + " -> se instalara " + (ver != null ? "v" + ver : "el paquete"));
                if (optDream && dreamSrc == null) throw new Exception("El ZIP no contiene la carpeta 240p Dream.");

                // plugin bytes
                byte[] pluginBytes = null;
                if (optPluginOn)
                {
                    if (!string.IsNullOrEmpty(optPlugin) && File.Exists(optPlugin)) pluginBytes = File.ReadAllBytes(optPlugin);
                    else if (dreamSrc != null && File.Exists(Path.Combine(dreamSrc, "plugin", "t240.xex"))) pluginBytes = File.ReadAllBytes(Path.Combine(dreamSrc, "plugin", "t240.xex"));
                    else if (!string.IsNullOrEmpty(pluginUrl))
                    {
                        string pp = Path.Combine(tmp, "t240.xex");
                        DownloadToFile(pluginUrl, pp, Log);
                        pluginBytes = File.ReadAllBytes(pp);
                    }
                    if (pluginBytes == null) Log("AVISO: no encontre t240.xex en el paquete; se omite el plugin.");
                }

                // launch.ini / pploader.ini first: an existing t240 entry tells us where the plugin lives
                Log(iniName + ": " + (useFtp ? LAbs(iniName) : LLocal(iniName)));
                bool launchExists = LExists(iniName);
                byte[] launchBytes = launchExists ? LRead(iniName) : null;
                string launchText = PrepareIniText(launchExists ? DecodeText(launchBytes) : "", optPP);
                string pluginRel = FindPluginRelFromLaunch(launchText) ?? "plugins/t240.xex";
                if (optPluginOn && pluginBytes != null)
                {
                    int slot; string slotErr;
                    if (!ResolveSlot(launchText, optSlot, out slot, out slotErr)) throw new Exception(slotErr);
                    Log("Slot para t240.xex: plugin" + slot + (optSlot >= 1 ? " (elegido por ti)" : " (automatico)"));
                }
                if (optPP && !TExists("PeerPressure/pploader.xex"))
                    Log("AVISO: no encontre Hdd:\\PeerPressure\\pploader.xex. Instala PPLoader (pploader) antes de usar t240.xex con Peer Pressure.");

                // 240p Dream files
                if (optDream)
                {
                    var files = Directory.GetFiles(dreamSrc, "*", SearchOption.AllDirectories);
                    int done = 0, uploaded = 0, kept = 0;
                    Log("Instalando 240p Dream (" + files.Length + " archivos)...");
                    foreach (var f in files)
                    {
                        string sub = f.Substring(dreamSrc.Length).TrimStart('\\', '/').Replace('\\', '/');
                        string target = DreamRel + "/" + sub;
                        if (optKeep && IsUserFile(sub) && TExists(target)) { kept++; }
                        else
                        {
                            TEnsureDir(target.Substring(0, target.LastIndexOf('/')));
                            TWrite(target, File.ReadAllBytes(f));
                            uploaded++;
                        }
                        done++;
                        if (done % 8 == 0) SetProg(15 + (int)(40.0 * done / files.Length));
                    }
                    Log("240p Dream: " + uploaded + " archivos copiados, " + kept + " conservados (ajustes/ROMs/BIOS).");
                }
                SetProg(60);

                // plugin
                if (optPluginOn && pluginBytes != null)
                {
                    TWrite(pluginRel, pluginBytes);
                    Log("Plugin t240.xex -> Hdd:\\" + pluginRel.Replace('/', '\\'));
                }
                SetProg(70);

                // launch.ini
                if (optLaunch)
                {
                    if (optPluginOn && pluginBytes != null)
                    {
                        bool changed;
                        string newText = RegisterPlugin(launchText, pluginRel, iniName, optSlot, Log, out changed);
                        if (changed || !launchExists)
                        {
                            if (launchExists && !LExists(iniName + ".t240.old"))
                                LWrite(iniName + ".t240.old", launchBytes);
                            LWrite(iniName, new UTF8Encoding(false).GetBytes(newText));
                        }
                    }
                    else if (!Regex.IsMatch(launchText, @"(?im)^\s*plugin[1-5]\s*=\s*[^\r\n]*t240\.xex"))
                    {
                        Log("AVISO: launch.ini no tiene t240.xex y el plugin no se esta instalando ahora.");
                    }
                }
                SetProg(80);

                // Toggle xbGuard (companion, independent)
                if (optXb)
                {
                    string xbSrc = Path.Combine(extract, "Toggle_xbGuard");
                    if (Directory.Exists(xbSrc))
                    {
                        foreach (var f in Directory.GetFiles(xbSrc))
                        {
                            string rel = scriptBaseRel + "/Toggle_xbGuard/" + Path.GetFileName(f);
                            TWrite(rel, File.ReadAllBytes(f));
                        }
                        Log("Toggle xbGuard instalado en Hdd:\\" + scriptBaseRel.Replace('/', '\\') + "\\Toggle_xbGuard");
                    }
                    else Log("AVISO: el ZIP no trae Toggle_xbGuard; se omite.");
                }

                // T240Combo: script de Aurora para elegir la combinacion de botones
                if (optCombo)
                {
                    string comboDir = Path.Combine(extract, "T240Combo");
                    if (!Directory.Exists(comboDir))
                        comboDir = Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "T240Combo");
                    if (!Directory.Exists(comboDir) && !string.IsNullOrEmpty(optZip))
                        comboDir = Path.Combine(Path.GetDirectoryName(optZip), "T240Combo");
                    if (Directory.Exists(comboDir))
                    {
                        foreach (var f in Directory.GetFiles(comboDir))
                            TWrite(scriptBaseRel + "/T240Combo/" + Path.GetFileName(f), File.ReadAllBytes(f));
                        Log("T240Combo instalado en Hdd:\\" + scriptBaseRel.Replace('/', '\\') + "\\T240Combo");
                    }
                    else Log("AVISO: no encontre la carpeta T240Combo (script de combinacion); se omite.");
                }
                SetProg(90);

                if (optDream && !string.IsNullOrEmpty(ver))
                    TWrite(DreamRel + "/VERSION.txt", Encoding.ASCII.GetBytes("v" + ver + "\r\n"));
                if (optPP)
                    Log("Peer Pressure/PPLoader: pploader.ini se lee al arrancar; reinicia la consola para que cargue t240.xex.");
                SetProg(100);
            }
            finally
            {
                try { Directory.Delete(tmp, true); } catch { }
            }
        }
    }
}
