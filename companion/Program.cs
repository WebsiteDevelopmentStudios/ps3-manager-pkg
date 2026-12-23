using System.Diagnostics;
using System.IO.Pipes;
using System.Net;
using System.Net.Sockets;
using System.Text;
using System.Text.Json;
using Microsoft.Win32;

namespace PS3ToolkitPresence;

internal static class Program
{
    [STAThread]
    private static void Main()
    {
        ApplicationConfiguration.Initialize();
        Application.Run(new PresenceContext());
    }
}

internal sealed class PresenceContext : ApplicationContext
{
    private const string ApplicationId = "1585089783020126411";
    private const int ListenPort = 47321;
    private readonly NotifyIcon tray;
    private readonly ToolStripMenuItem statusItem;
    private readonly UdpClient udp = new(ListenPort);
    private readonly CancellationTokenSource stop = new();
    private readonly DiscordIpc discord = new(ApplicationId);
    private string? currentTitleId;
    private DateTime startedAt;
    private bool disposed;

    public PresenceContext()
    {
        statusItem = new ToolStripMenuItem("Waiting for PS3…") { Enabled = false };
        var menu = new ContextMenuStrip();
        menu.Items.Add(statusItem);
        menu.Items.Add(new ToolStripSeparator());
        var startup = new ToolStripMenuItem("Start with Windows")
        {
            Checked = IsStartupEnabled(),
            CheckOnClick = true
        };
        startup.CheckedChanged += (_, _) => SetStartup(startup.Checked);
        menu.Items.Add(startup);
        var clear = new ToolStripMenuItem("Clear Rich Presence");
        clear.Click += async (_, _) => { currentTitleId = null; await discord.ClearAsync(); statusItem.Text = "Presence cleared"; };
        menu.Items.Add(clear);
        menu.Items.Add(new ToolStripSeparator());
        var exit = new ToolStripMenuItem("Exit");
        exit.Click += (_, _) => ExitThread();
        menu.Items.Add(exit);

        tray = new NotifyIcon
        {
            Icon = SystemIcons.Application,
            Text = "PS3 Toolkit Rich Presence",
            ContextMenuStrip = menu,
            Visible = true
        };
        tray.DoubleClick += (_, _) => MessageBox.Show(
            "PS3 Toolkit Rich Presence is running in the system tray.\n\nWaiting for a PS3 game-detection plugin on UDP port " + ListenPort + ".",
            "PS3 Toolkit Rich Presence", MessageBoxButtons.OK, MessageBoxIcon.Information);
        _ = ReceiveLoopAsync(stop.Token);
        _ = DiscordReconnectLoopAsync(stop.Token);
    }

    private async Task ReceiveLoopAsync(CancellationToken token)
    {
        while (!token.IsCancellationRequested)
        {
            try
            {
                var packet = await udp.ReceiveAsync(token);
                using var doc = JsonDocument.Parse(packet.Buffer);
                var root = doc.RootElement;
                var titleId = root.TryGetProperty("titleId", out var id) ? id.GetString() : null;
                var title = root.TryGetProperty("title", out var name) ? name.GetString() : null;
                var state = root.TryGetProperty("state", out var s) ? s.GetString() : "playing";
                if (string.IsNullOrWhiteSpace(titleId) || titleId.Length > 16) continue;
                if (string.Equals(state, "stopped", StringComparison.OrdinalIgnoreCase))
                {
                    currentTitleId = null;
                    await discord.ClearAsync();
                    statusItem.Text = "No game detected";
                    continue;
                }
                title = string.IsNullOrWhiteSpace(title) ? titleId : title.Trim();
                if (title.Length > 128) title = title[..128];
                if (!string.Equals(currentTitleId, titleId, StringComparison.Ordinal))
                {
                    currentTitleId = titleId;
                    startedAt = DateTime.UtcNow;
                }
                statusItem.Text = "Playing: " + title;
                await discord.SetActivityAsync(title, titleId, startedAt);
            }
            catch (OperationCanceledException) { break; }
            catch (JsonException) { }
            catch (SocketException) { if (!token.IsCancellationRequested) await Task.Delay(1000, token); }
            catch (Exception) { if (!token.IsCancellationRequested) await Task.Delay(1500, token); }
        }
    }

    private async Task DiscordReconnectLoopAsync(CancellationToken token)
    {
        while (!token.IsCancellationRequested)
        {
            try
            {
                if (currentTitleId is not null)
                    await discord.SetActivityAsync(currentTitleId, currentTitleId, startedAt);
                await Task.Delay(5000, token);
            }
            catch (OperationCanceledException) { break; }
            catch { await Task.Delay(3000, token); }
        }
    }

    private static bool IsStartupEnabled()
    {
        using var key = Registry.CurrentUser.OpenSubKey(@"Software\Microsoft\Windows\CurrentVersion\Run");
        return key?.GetValue("PS3ToolkitPresence") is string;
    }

    private static void SetStartup(bool enabled)
    {
        using var key = Registry.CurrentUser.CreateSubKey(@"Software\Microsoft\Windows\CurrentVersion\Run");
        if (enabled) key.SetValue("PS3ToolkitPresence", '"' + Application.ExecutablePath + '"');
        else key.DeleteValue("PS3ToolkitPresence", false);
    }

    protected override void ExitThreadCore()
    {
        if (!disposed)
        {
            disposed = true;
            stop.Cancel();
            udp.Dispose();
            tray.Visible = false;
            tray.Dispose();
            discord.Dispose();
            stop.Dispose();
        }
        base.ExitThreadCore();
    }
}

internal sealed class DiscordIpc : IDisposable
{
    private readonly string appId;
    private readonly SemaphoreSlim gate = new(1, 1);
    private NamedPipeClientStream? pipe;
    private int pipeIndex;

    public DiscordIpc(string applicationId) => appId = applicationId;

    public async Task SetActivityAsync(string title, string titleId, DateTime startedAt)
    {
        var activity = new
        {
            details = title,
            state = "PlayStation 3 • " + titleId,
            timestamps = new { start = new DateTimeOffset(startedAt).ToUnixTimeSeconds() },
            assets = new { large_image = "ps3", large_text = "PlayStation 3" },
            instance = false
        };
        await SendCommandAsync("SET_ACTIVITY", new { pid = Environment.ProcessId, activity });
    }

    public async Task ClearAsync() =>
        await SendCommandAsync("SET_ACTIVITY", new { pid = Environment.ProcessId, activity = (object?)null });

    private async Task SendCommandAsync(string command, object args)
    {
        await gate.WaitAsync();
        try
        {
            await EnsureConnectedAsync();
            var payload = JsonSerializer.Serialize(new { cmd = command, args, nonce = Guid.NewGuid().ToString("N") });
            await WriteFrameAsync(1, payload);
            _ = await ReadFrameAsync();
        }
        catch
        {
            pipe?.Dispose();
            pipe = null;
            throw;
        }
        finally { gate.Release(); }
    }

    private async Task EnsureConnectedAsync()
    {
        if (pipe?.IsConnected == true) return;
        pipe?.Dispose();
        pipe = null;
        for (var i = 0; i < 10; i++)
        {
            var candidate = new NamedPipeClientStream(".", "discord-ipc-" + i, PipeDirection.InOut, PipeOptions.Asynchronous);
            try
            {
                await candidate.ConnectAsync(700);
                pipe = candidate;
                await WriteFrameAsync(0, JsonSerializer.Serialize(new { v = 1, client_id = appId }));
                _ = await ReadFrameAsync();
                pipeIndex = i;
                return;
            }
            catch { candidate.Dispose(); }
        }
        throw new IOException("Discord desktop IPC is not available.");
    }

    private async Task WriteFrameAsync(int opcode, string json)
    {
        if (pipe is null) throw new IOException("Discord IPC disconnected.");
        var data = Encoding.UTF8.GetBytes(json);
        var header = new byte[8];
        BitConverter.GetBytes(opcode).CopyTo(header, 0);
        BitConverter.GetBytes(data.Length).CopyTo(header, 4);
        await pipe.WriteAsync(header);
        await pipe.WriteAsync(data);
        await pipe.FlushAsync();
    }

    private async Task<string> ReadFrameAsync()
    {
        if (pipe is null) throw new IOException("Discord IPC disconnected.");
        var header = new byte[8];
        await ReadExactAsync(pipe, header);
        var length = BitConverter.ToInt32(header, 4);
        if (length < 0 || length > 1024 * 1024) throw new IOException("Invalid Discord IPC frame.");
        var data = new byte[length];
        await ReadExactAsync(pipe, data);
        return Encoding.UTF8.GetString(data);
    }

    private static async Task ReadExactAsync(Stream stream, byte[] buffer)
    {
        var offset = 0;
        while (offset < buffer.Length)
        {
            var count = await stream.ReadAsync(buffer.AsMemory(offset));
            if (count == 0) throw new EndOfStreamException();
            offset += count;
        }
    }

    public void Dispose()
    {
        pipe?.Dispose();
        gate.Dispose();
    }
}
