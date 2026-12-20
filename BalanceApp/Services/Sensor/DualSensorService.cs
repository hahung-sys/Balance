using System;
using System.Threading.Tasks;

namespace BalanceApp.Services.Sensor;

public enum ConnectionChannelMode
{
    Tcp,
    Serial,
    Both
}

public class DualSensorService : ISensorService
{
    public SerialSensorService SerialService { get; }
    public TcpSensorService TcpService { get; }

    public ConnectionChannelMode Mode { get; set; } = ConnectionChannelMode.Tcp;

    public event Action<SensorData>? DataReceived;
    public event Action<string>? StatusChanged;

    public bool IsTcpConnected => TcpService.IsConnected;
    public bool IsSerialConnected => SerialService.IsConnected;

    public bool IsConnected => IsSimulationMode || (Mode switch
    {
        ConnectionChannelMode.Tcp => IsTcpConnected,
        ConnectionChannelMode.Serial => IsSerialConnected,
        ConnectionChannelMode.Both => IsTcpConnected || IsSerialConnected,
        _ => false
    });

    public bool IsSimulationMode => SerialService.IsSimulationMode;

    public string TcpStatus { get; private set; } = "Chưa kết nối";
    public string SerialStatus { get; private set; } = "Chưa kết nối";

    private long _lastReceivedTimestamp = -1;
    private readonly object _lock = new();

    public DualSensorService()
    {
        SerialService = new SerialSensorService();
        TcpService = new TcpSensorService();

        SerialService.DataReceived += OnDataReceivedFromChannel;
        TcpService.DataReceived += OnDataReceivedFromChannel;

        SerialService.StatusChanged += status =>
        {
            SerialStatus = status;
            NotifyStatus();
        };

        TcpService.StatusChanged += status =>
        {
            TcpStatus = status;
            NotifyStatus();
        };
    }

    private void OnDataReceivedFromChannel(SensorData data)
    {
        lock (_lock)
        {
            // If both channels are active, deduplicate identical timestamp packets
            if (data.Timestamp == _lastReceivedTimestamp && _lastReceivedTimestamp != -1)
            {
                return;
            }
            _lastReceivedTimestamp = data.Timestamp;
        }

        DataReceived?.Invoke(data);
    }

    private void NotifyStatus()
    {
        string statusText = Mode switch
        {
            ConnectionChannelMode.Tcp => TcpStatus,
            ConnectionChannelMode.Serial => SerialStatus,
            ConnectionChannelMode.Both => $"TCP: {TcpStatus} | COM: {SerialStatus}",
            _ => "Chưa kết nối"
        };
        StatusChanged?.Invoke(statusText);
    }

    public void ToggleSimulation(bool enable)
    {
        SerialService.ToggleSimulation(enable);
        NotifyStatus();
    }

    public void Connect(string connectionString)
    {
        switch (Mode)
        {
            case ConnectionChannelMode.Tcp:
                TcpService.Connect(connectionString);
                break;
            case ConnectionChannelMode.Serial:
                SerialService.Connect(connectionString);
                break;
            case ConnectionChannelMode.Both:
                // connectionString may be "host:port;COMx" or use service defaults
                var parts = connectionString.Split(';');
                if (parts.Length > 0 && !string.IsNullOrWhiteSpace(parts[0]))
                    TcpService.Connect(parts[0]);
                if (parts.Length > 1 && !string.IsNullOrWhiteSpace(parts[1]))
                    SerialService.Connect(parts[1]);
                break;
        }
    }

    public void ConnectTcp(string host, int port)
    {
        TcpService.Connect(host, port);
    }

    public void DisconnectTcp()
    {
        TcpService.Disconnect();
    }

    public void ConnectSerial(string portName)
    {
        SerialService.Connect(portName);
    }

    public void DisconnectSerial()
    {
        SerialService.Disconnect();
    }

    public async Task<bool> ScanAndConnectAsync()
    {
        bool success = false;
        if (Mode == ConnectionChannelMode.Tcp || Mode == ConnectionChannelMode.Both)
        {
            bool tcpOk = await TcpService.ScanAndConnectAsync();
            if (tcpOk) success = true;
        }

        if (Mode == ConnectionChannelMode.Serial || Mode == ConnectionChannelMode.Both)
        {
            bool serialOk = await SerialService.ScanAndConnectAsync();
            if (serialOk) success = true;
        }

        return success;
    }

    public void Disconnect()
    {
        TcpService.Disconnect();
        SerialService.Disconnect();
        _lastReceivedTimestamp = -1;
    }

    public void StartReading()
    {
        TcpService.StartReading();
        SerialService.StartReading();
    }

    public void StopReading()
    {
        TcpService.StopReading();
        SerialService.StopReading();
    }
}
