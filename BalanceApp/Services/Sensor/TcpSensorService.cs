using System;
using System.IO;
using System.Net.Sockets;
using System.Text.Json;
using System.Threading;
using System.Threading.Tasks;

namespace BalanceApp.Services.Sensor;

public class TcpSensorService : ISensorService
{
    private TcpClient? _tcpClient;
    private StreamReader? _reader;

    public event Action<SensorData>? DataReceived;
    public event Action<string>? StatusChanged;

    public bool IsConnected => _tcpClient != null && _tcpClient.Connected;
    public bool IsSimulationMode { get; private set; }

    public string Host { get; set; } = "127.0.0.1";
    public int Port { get; set; } = 8888;

    public void ToggleSimulation(bool enable)
    {
        IsSimulationMode = enable;
    }

    public void Connect(string connectionString)
    {
        // Format: "127.0.0.1:8888" or "192.168.1.50:8888" or "127.0.0.1"
        if (!string.IsNullOrWhiteSpace(connectionString))
        {
            var parts = connectionString.Split(':');
            Host = parts[0].Trim();
            if (parts.Length > 1 && int.TryParse(parts[1].Trim(), out int parsedPort))
            {
                Port = parsedPort;
            }
        }

        Connect(Host, Port);
    }

    public void Connect(string host, int port)
    {
        Disconnect();
        Host = host;
        Port = port;

        Task.Run(async () =>
        {
            try
            {
                StatusChanged?.Invoke($"[TCP] Đang kết nối {Host}:{Port}...");
                var client = new TcpClient();
                
                // Connect with 5s timeout
                var connectTask = client.ConnectAsync(Host, Port);
                var timeoutTask = Task.Delay(5000);
                var completedTask = await Task.WhenAny(connectTask, timeoutTask);

                if (completedTask == timeoutTask)
                {
                    client.Close();
                    StatusChanged?.Invoke($"[TCP] Hết thời gian chờ kết nối ({Host}:{Port})");
                    return;
                }

                await connectTask;
                var reader = new StreamReader(client.GetStream());
                _tcpClient = client;
                _reader = reader;

                // Report before reading, so a later "Mất kết nối" is never overwritten
                StatusChanged?.Invoke($"[TCP] Đã kết nối ({Host}:{Port})");

                new Thread(() => ReadStream(client, reader)) { IsBackground = true }.Start();
            }
            catch (Exception ex)
            {
                CloseConnection();
                StatusChanged?.Invoke($"[TCP] Lỗi kết nối: {ex.Message}");
            }
        });
    }

    public void Disconnect()
    {
        CloseConnection();
        StatusChanged?.Invoke("[TCP] Đã ngắt kết nối");
    }

    private void CloseConnection()
    {
        // Clear the fields before closing, so the reader thread that fails on the
        // closed socket sees it is no longer current and does not report "Mất kết nối".
        var reader = _reader;
        var client = _tcpClient;
        _reader = null;
        _tcpClient = null;

        try { reader?.Dispose(); } catch { }
        try { client?.Close(); client?.Dispose(); } catch { }
    }

    public async Task<bool> ScanAndConnectAsync()
    {
        StatusChanged?.Invoke($"[TCP] Đang tìm kiếm thiết bị tại {Host}:{Port}...");
        try
        {
            using var testClient = new TcpClient();
            var connectTask = testClient.ConnectAsync(Host, Port);
            var timeoutTask = Task.Delay(3000);
            if (await Task.WhenAny(connectTask, timeoutTask) == connectTask)
            {
                await connectTask; // Throws if the connection was refused
                testClient.Close();
                Connect(Host, Port);
                return true;
            }
        }
        catch { }

        StatusChanged?.Invoke("[TCP] Không tìm thấy thiết bị qua TCP");
        return false;
    }

    public void StartReading() { }
    public void StopReading() { Disconnect(); }

    private void ReadStream(TcpClient client, StreamReader reader)
    {
        while (ReferenceEquals(_tcpClient, client))
        {
            try
            {
                string? line = reader.ReadLine();
                if (line == null) break; // End of stream: server closed the connection
                if (string.IsNullOrWhiteSpace(line)) continue;

                ParseLine(line);
            }
            catch (Exception)
            {
                break;
            }
        }

        // Still the current connection => not closed by Disconnect() or a newer Connect().
        // Close first so listeners see IsConnected == false.
        if (ReferenceEquals(_tcpClient, client))
        {
            CloseConnection();
            StatusChanged?.Invoke("[TCP] Mất kết nối");
        }
    }

    private void ParseLine(string line)
    {
        try
        {
            int startIndex = line.IndexOf('{');
            int endIndex = line.LastIndexOf('}');

            if (startIndex != -1 && endIndex != -1 && endIndex > startIndex)
            {
                string json = line.Substring(startIndex, endIndex - startIndex + 1);
                var data = JsonSerializer.Deserialize<SensorDataRaw>(json);

                if (data != null)
                {
                    var sensorData = new SensorData
                    {
                        Timestamp = data.ts,
                        X = data.x,
                        Y = data.y,
                        Force1 = data.f1,
                        Force2 = data.f2,
                        Force3 = data.f3,
                        Force4 = data.f4
                    };
                    DataReceived?.Invoke(sensorData);
                }
            }
        }
        catch { }
    }

    private class SensorDataRaw
    {
        public long ts { get; set; }
        public float x { get; set; }
        public float y { get; set; }
        public float f1 { get; set; }
        public float f2 { get; set; }
        public float f3 { get; set; }
        public float f4 { get; set; }
    }
}
