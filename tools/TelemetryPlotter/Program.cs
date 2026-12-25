/**
 * @file    Program.cs
 * @brief   Entry point for the TM4C123G Real-Time Telemetry Plotter & CSV Exporter.
 * @author  Christina Austin (@cnaustin)
 * @date    12/25/2026
 * @version 1.0.0
 */
namespace TelemetryPlotter;

internal static class Program {
    [STAThread]
    static void Main() {
        ApplicationConfiguration.Initialize();
        Application.Run(new MainForm());
    }
}