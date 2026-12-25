/**
 * @file    MainForm.cs
 * @brief   WinForms real-time serial plotter, Blue LED controller, and CSV exporter
 *          for the TI TM4C123GXL LaunchPad (115,200 baud UART0).
 * @author  Christina Austin (@cnaustin)
 * @date    12/25/2026
 * @version 1.0.0
 */
using System.Globalization;
using System.IO.Ports;
using System.Text;
using System.Text.RegularExpressions;

namespace TelemetryPlotter;

public sealed class MainForm : Form {
    private sealed record Sample(DateTime Time, int Idx, string Hex, double C, double F, double PeakC);

    private static readonly Regex FrameRegex = new(
        @"\[SAMPLE\s+(?<idx>\d+)\]\s+ADC0:\s+(?<hex>0x[0-9A-Fa-f]+)\s+\|\s+Core Temp:\s+(?<c>-?\d+(?:\.\d+)?)\s+C\s+\((?<f>-?\d+(?:\.\d+)?)\s+F\)\s+\|\s+Peak:\s+(?<peak>-?\d+(?:\.\d+)?)\s+C",
        RegexOptions.Compiled
    );

    private readonly List<Sample> _samples = new();
    private SerialPort? _port;

    private readonly ComboBox _cmbPorts = new() { DropDownStyle = ComboBoxStyle.DropDownList, Width = 105 };
    private readonly Button _btnRefresh = new() { Text = "Refresh", Width = 75 };
    private readonly Button _btnConnect = new() { Text = "Connect", Width = 85 };
    private readonly Button _btnLed = new() { Text = "Toggle Blue LED ('b')", Width = 145, Enabled = false, BackColor = Color.FromArgb(62, 66, 75), ForeColor = Color.White, FlatStyle = FlatStyle.Flat };
    private readonly CheckBox _chkF = new() { Text = "Plot \u00B0F", AutoSize = true, Margin = new Padding(8, 6, 4, 0) };
    private readonly Button _btnCsv = new() { Text = "Export CSV...", Width = 100 };
    private readonly Button _btnClear = new() { Text = "Clear", Width = 65 };

    private readonly Label _lblReadout = new() {
        Text = "Disconnected \u2014 Select Stellaris COM Port and click Connect",
        Dock = DockStyle.Top, Height = 32, Font = new Font("Segoe UI", 10f, FontStyle.Bold),
        TextAlign = ContentAlignment.MiddleLeft, Padding = new Padding(10, 0, 0, 0),
        BackColor = Color.FromArgb(30, 30, 34), ForeColor = Color.FromArgb(110, 231, 183)
    };

    private readonly Panel _chart = new() { Dock = DockStyle.Fill, BackColor = Color.FromArgb(20, 22, 26) };
    private readonly TextBox _txtLog = new() {
        Dock = DockStyle.Bottom, Height = 115, Multiline = true, ReadOnly = true,
        ScrollBars = ScrollBars.Vertical, Font = new Font("Consolas", 9.5f),
        BackColor = Color.FromArgb(15, 17, 20), ForeColor = Color.FromArgb(210, 215, 220)
    };

    public MainForm() {
        Text = "TM4C123G Real-Time Telemetry Plotter & CSV Exporter (v1.0)";
        Width = 940; Height = 600; StartPosition = FormStartPosition.CenterScreen;

        typeof(Panel).InvokeMember("DoubleBuffered",
            System.Reflection.BindingFlags.SetProperty | System.Reflection.BindingFlags.Instance | System.Reflection.BindingFlags.NonPublic,
            null, _chart, [true]);

        var bar = new FlowLayoutPanel { Dock = DockStyle.Top, Height = 40, Padding = new Padding(8, 5, 8, 5), BackColor = Color.FromArgb(40, 42, 48), ForeColor = Color.White };
        bar.Controls.AddRange([new Label { Text = "COM:", AutoSize = true, Margin = new Padding(2, 6, 4, 0) }, _cmbPorts, _btnRefresh, _btnConnect, _btnLed, _chkF, _btnCsv, _btnClear]);
        Controls.AddRange([_chart, _lblReadout, bar, _txtLog]);

        _btnRefresh.Click += (_, _) => RefreshPorts();
        _btnConnect.Click += (_, _) => TogglePort();
        _btnLed.Click += (_, _) => { if (_port is { IsOpen: true }) _port.Write("b"); };
        _chkF.CheckedChanged += (_, _) => _chart.Invalidate();
        _btnCsv.Click += (_, _) => ExportCsv();
        _btnClear.Click += (_, _) => { _samples.Clear(); _txtLog.Clear(); _chart.Invalidate(); };
        _chart.Paint += DrawChart;
        FormClosing += (_, _) => ClosePort();
        RefreshPorts();
    }

    private void RefreshPorts() {
        _cmbPorts.Items.Clear();
        _cmbPorts.Items.AddRange(SerialPort.GetPortNames().OrderBy(p => p).ToArray());
        if (_cmbPorts.Items.Count > 0) _cmbPorts.SelectedIndex = 0;
    }

    private void TogglePort() {
        if (_port is { IsOpen: true }) { ClosePort(); return; }
        if (_cmbPorts.SelectedItem is not string name) return;
        try {
            _port = new SerialPort(name, 115200, Parity.None, 8, StopBits.One) { NewLine = "\n" };
            _port.DataReceived += OnDataReceived;
            _port.Open();
            _btnConnect.Text = "Disconnect"; _btnLed.Enabled = true; _cmbPorts.Enabled = false;
            _lblReadout.Text = $"Connected to {name} @ 115,200 baud \u2014 Waiting for samples...";
        } catch (Exception ex) { MessageBox.Show(ex.Message, "COM Port Error"); }
    }

    private void ClosePort() {
        if (_port != null) {
            try { _port.DataReceived -= OnDataReceived; _port.Close(); _port.Dispose(); } catch { }
            _port = null;
        }
        if (!IsDisposed) { _btnConnect.Text = "Connect"; _btnLed.Enabled = false; _cmbPorts.Enabled = true; }
    }

    private void OnDataReceived(object s, SerialDataReceivedEventArgs e) {
        if (_port is not { IsOpen: true }) return;
        try {
            while (_port.BytesToRead > 0) {
                string line = _port.ReadLine().Trim();
                if (line.Length > 0) BeginInvoke(() => ParseLine(line));
            }
        } catch { }
    }

    private void ParseLine(string line) {
        _txtLog.AppendText(line + Environment.NewLine);
        var m = FrameRegex.Match(line);
        if (!m.Success) return;

        var s = new Sample(DateTime.Now,
            int.Parse(m.Groups["idx"].Value, CultureInfo.InvariantCulture),
            m.Groups["hex"].Value,
            double.Parse(m.Groups["c"].Value, CultureInfo.InvariantCulture),
            double.Parse(m.Groups["f"].Value, CultureInfo.InvariantCulture),
            double.Parse(m.Groups["peak"].Value, CultureInfo.InvariantCulture));

        _samples.Add(s);
        _lblReadout.Text = $"Sample #{s.Idx}  |  ADC0: {s.Hex}  |  Core Temp: {s.C:F1} \u00B0C ({s.F:F1} \u00B0F)  |  Peak: {s.PeakC:F1} \u00B0C  |  Logged: {_samples.Count}";
        _chart.Invalidate();
    }
    private void DrawChart(object? sender, PaintEventArgs e) {
        Graphics g = e.Graphics;
        g.SmoothingMode = System.Drawing.Drawing2D.SmoothingMode.AntiAlias;
        Rectangle r = new(56, 20, Math.Max(10, _chart.Width - 80), Math.Max(10, _chart.Height - 50));

        using var gridPen = new Pen(Color.FromArgb(45, 50, 58), 1f);
        using var txtBrush = new SolidBrush(Color.FromArgb(175, 182, 192));
        using var font = new Font("Consolas", 8.5f);

        bool useF = _chkF.Checked;
        var win = _samples.TakeLast(120).ToList();
        double minV = win.Count > 0 ? Math.Floor(win.Min(s => useF ? s.F : s.C) - 1.5) : (useF ? 65 : 18);
        double maxV = win.Count > 0 ? Math.Ceiling(win.Max(s => useF ? s.F : s.C) + 1.5) : (useF ? 105 : 40);
        if (maxV - minV < 2.0) maxV = minV + 2.0;

        for (int i = 0; i <= 5; i++) {
            float y = r.Bottom - (r.Height * i / 5f);
            double v = minV + ((maxV - minV) * i / 5.0);
            g.DrawLine(gridPen, r.Left, y, r.Right, y);
            g.DrawString($"{v:F1}{(useF ? "\u00B0F" : "\u00B0C")}", font, txtBrush, 4, y - 7);
        }
        g.DrawRectangle(gridPen, r);

        if (win.Count < 2) {
            g.DrawString("Waiting for >= 2 temperature samples to plot...", font, txtBrush, r.Left + 14, r.Top + 14);
            return;
        }

        var pts = new PointF[win.Count];
        for (int i = 0; i < win.Count; i++) {
            double v = useF ? win[i].F : win[i].C;
            pts[i] = new PointF(
                r.Left + (r.Width * i / (float)(win.Count - 1)),
                r.Bottom - (float)((v - minV) / (maxV - minV) * r.Height));
        }

        using var linePen = new Pen(Color.FromArgb(56, 189, 248), 2.2f);
        using var dotBrush = new SolidBrush(Color.FromArgb(110, 231, 183));
        g.DrawLines(linePen, pts);
        g.FillEllipse(dotBrush, pts[^1].X - 4f, pts[^1].Y - 4f, 8f, 8f);
    }

    private void ExportCsv() {
        if (_samples.Count == 0) { MessageBox.Show("No samples recorded yet."); return; }
        using var sfd = new SaveFileDialog { Filter = "CSV (*.csv)|*.csv", FileName = $"TM4C123G_Telemetry_{DateTime.Now:yyyyMMdd_HHmmss}.csv" };
        if (sfd.ShowDialog() != DialogResult.OK) return;

        var sb = new StringBuilder("Timestamp,SampleIndex,AdcHex,TempC,TempF,PeakC\r\n");
        foreach (var s in _samples)
            sb.AppendLine($"{s.Time:yyyy-MM-dd HH:mm:ss.fff},{s.Idx},{s.Hex},{s.C:F1},{s.F:F1},{s.PeakC:F1}");

        File.WriteAllText(sfd.FileName, sb.ToString(), Encoding.UTF8);
        MessageBox.Show($"Saved {_samples.Count} samples to {sfd.FileName}", "CSV Exported");
    }
}
