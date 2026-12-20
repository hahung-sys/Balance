using System;
using System.IO.Ports;
using System.Text.Json;
using System.Text.Json.Serialization;
using System.Threading;
using System.Threading.Tasks;

namespace BalanceApp.Services.Sensor;

public class SerialSensorService : ISensorService
{
    private SerialPort? _serialPort;
    private Thread? _readThread;
    private bool _keepReading;

    public event Action<SensorData>? DataReceived;
    public event Action<string>? StatusChanged;

    public bool IsSimulationMode { get; private set; }
    
    // Timer for simulation
    private Timer? _simulationTimer;

    // Update IsConnected to be true if Serial is open OR Simulation is running
    public bool IsConnected => (_serialPort != null && _serialPort.IsOpen) || IsSimulationMode;

    public void ToggleSimulation(bool enable)
    {
        if (enable == IsSimulationMode) return;

        IsSimulationMode = enable;

        if (enable)
        {
            // Stop any real connection if exists (optional, or we can allow parallel but for now let's be exclusive)
            Disconnect();
            
            // Start Simulation
            _simX = 0;
            _simY = 0;
            _simulationTimer = new Timer(SimulationTick, null, 0, 20); // 50Hz (20ms)
            StatusChanged?.Invoke("Đã kết nối (Giả lập)");
        }
        else
        {
            // Stop Simulation
            _simulationTimer?.Dispose();
            _simulationTimer = null;
            StatusChanged?.Invoke("Đã dừng chế độ giả lập");
        }
    }

    private float _simX = 0;
    private float _simY = 0;
    private readonly Random _random = new Random();

    private void SimulationTick(object? state)
    {
        if (!IsSimulationMode) return;

        // chaotic Random Walk
        // Increase step size and reduce damping slightly to make it wander more
        _simX += (float)(_random.NextDouble() - 0.5) * 3.0f; // Step size increased from 1.5 to 3.0
        _simY += (float)(_random.NextDouble() - 0.5) * 3.0f;
        
        // Constrain to "Device Board" area (roughly -15 to 15 cm)
        // Damping: 0.99 allows more wander than 0.98
        _simX = Math.Clamp(_simX * 0.99f, -15, 15);
        _simY = Math.Clamp(_simY * 0.99f, -15, 15);

        // Add some noise to forces so they aren't static
        var fakeData = new SensorData
        {
            Timestamp = DateTimeOffset.Now.ToUnixTimeMilliseconds(),
            X = _simX,
            Y = _simY,
            Force1 = 10 + (float)_random.NextDouble() * 5.0f, // Range 10-15
            Force2 = 10 + (float)_random.NextDouble() * 5.0f, 
            Force3 = 10 + (float)_random.NextDouble() * 5.0f, 
            Force4 = 10 + (float)_random.NextDouble() * 5.0f
        };
        
        Console.WriteLine($"[Service] Tick: {fakeData.X:F2}, {fakeData.Y:F2}"); 
        DataReceived?.Invoke(fakeData);
    }

    public void Connect(string portName)
    {
        // If simulating, stop it first? Or block? 
        // Let's stop simulation if we try to connect real device
        if (IsSimulationMode) ToggleSimulation(false);

        Disconnect();

        try
        {
            _serialPort = new SerialPort(portName, 115200);
            _serialPort.ReadTimeout = 500;
            _serialPort.WriteTimeout = 500;
            _serialPort.Open();

            _keepReading = true;
            _readThread = new Thread(ReadPort) { IsBackground = true };
            _readThread.Start();

            StatusChanged?.Invoke($"Đã kết nối {portName}");
        }
        catch (Exception ex)
        {
            StatusChanged?.Invoke($"Lỗi kết nối: {ex.Message}");
        }
    }

    public void Disconnect()
    {
        // If simulating, stop it
        if (IsSimulationMode) ToggleSimulation(false);

        _keepReading = false;
        if (_readThread != null && _readThread.IsAlive)
        {
            try { _readThread.Join(500); } catch { }
        }

        if (_serialPort != null)
        {
            try 
            { 
                if (_serialPort.IsOpen) _serialPort.Close(); 
                _serialPort.Dispose(); 
            } 
            catch { }
            _serialPort = null;
        }

        StatusChanged?.Invoke("Đã ngắt kết nối");
    }

    // Probing each port blocks for up to ~2 s, so run the scan off the UI thread.
    public Task<bool> ScanAndConnectAsync() => Task.Run(ScanAndConnect);

    private bool ScanAndConnect()
    {
        if (IsSimulationMode) ToggleSimulation(false); // Stop sim before scanning
        
        Disconnect();
        StatusChanged?.Invoke("Đang quét thiết bị...");

        var ports = SerialPort.GetPortNames();
        foreach (var port in ports)
        {
            try
            {
                StatusChanged?.Invoke($"Đang thử {port}...");
                _serialPort = new SerialPort(port, 115200);
                _serialPort.ReadTimeout = 1000; // 1s timeout
                _serialPort.Open();

                // Listen for 1.5 seconds to see if valid JSON comes
                // Simple validation: Read 1 lines and check signature
                _serialPort.DiscardInBuffer();
                
                string? line = null;
                try { line = _serialPort.ReadLine(); } catch { } 
                // Try second line to avoid partial
                try { line = _serialPort.ReadLine(); } catch { }

                if (!string.IsNullOrEmpty(line) && line.Contains("\"ts\":"))
                {
                    // FOUND IT!
                    StatusChanged?.Invoke($"Đã tìm thấy thiết bị tại {port}");
                    
                    _keepReading = true;
                    _readThread = new Thread(ReadPort) { IsBackground = true };
                    _readThread.Start();
                    return true;
                }
                
                _serialPort.Close();
                _serialPort.Dispose();
                _serialPort = null;
            }
            catch 
            {
                // Ignore error and try next port
                if (_serialPort != null && _serialPort.IsOpen) _serialPort.Close();
                _serialPort = null;
            }
        }

        StatusChanged?.Invoke("Không tìm thấy thiết bị nào");
        return false;
    }

    public void StartReading() { /* Already reading in loop */ }
    public void StopReading() { /* Handled by Disconnect or logic flag */ }

    private void ReadPort()
    {
        while (_keepReading)
        {
            try
            {
                if (_serialPort == null || !_serialPort.IsOpen) break;

                string line = _serialPort.ReadLine();
                if (string.IsNullOrWhiteSpace(line)) continue;

                ParseLine(line);
            }
            catch (TimeoutException) { }
            catch (Exception)
            {
                // Ignore and retry; the loop exits once the port is closed.
            }
        }
    }

    private void ParseLine(string line)
    {
        try
        {
            // Expected format: {"ts":123,"x":0.1,"y":0.2,"f1":10...}
            int startIndex = line.IndexOf('{');
            int endIndex = line.LastIndexOf('}');

            if (startIndex != -1 && endIndex != -1)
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
        catch { /* Ignore parse errors */ }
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
