#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <WiFi.h>
#include <WebServer.h>

// ---------------- LCD ----------------
LiquidCrystal_I2C lcd(0x27, 16, 2);  // I2C address 0x27, 16x2 display

// ---------------- WiFi Credentials ----------------
const char* ssid = "Redmi 13 5G";      // Change to your WiFi SSID
const char* password = "999999999";  // Change to your WiFi password

// ---------------- Web Server ----------------
WebServer server(80);

// ---------------- PINS ----------------
#define LDR_PIN 34       // LDR analog pin (ADC1 channel)
#define TDS_PIN 35       // TDS sensor analog pin (ADC1 channel)

// ---------------- THRESHOLDS ----------------
// Modified thresholds according to your specifications
#define NO_SAMPLE_THRESHOLD 400        // Values 0-400 = NO SAMPLE
#define MICROPLASTIC_THRESHOLD 500      // Values 401-500 = NO MICROPLASTIC
                                       // Values 501-4095 = MICROPLASTIC

// ---------------- VARIABLES ----------------
int ldrValue = 0;
int tdsRaw = 0;
float tdsValue = 0;
float ecValue = 0;
float voltage = 0;
bool lastStateNoSample = false;  // Track if "No Sample" was displayed

// TDS calibration variables
#define TDS_VREF 3.3          // ESP32 ADC reference voltage
#define ADC_RESOLUTION 4095   // 12-bit ADC

// HTML Web Page
const char* htmlPage = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Microplastic Detector Monitor</title>
    <style>
        * { margin: 0; padding: 0; box-sizing: border-box; }
        body { font-family: 'Arial', sans-serif; background: linear-gradient(135deg, #667eea 0%, #764ba2 100%); min-height: 100vh; padding: 20px; }
        .container { max-width: 1200px; margin: 0 auto; }
        .header { text-align: center; color: white; margin-bottom: 30px; }
        .header h1 { font-size: 2.5em; margin-bottom: 10px; text-shadow: 2px 2px 4px rgba(0,0,0,0.3); }
        .header p { font-size: 1.2em; opacity: 0.9; }
        .dashboard { display: grid; grid-template-columns: 1fr 1fr; gap: 20px; margin-bottom: 30px; }
        @media (max-width: 768px) { .dashboard { grid-template-columns: 1fr; } }
        .card { background: white; border-radius: 15px; padding: 25px; box-shadow: 0 10px 30px rgba(0,0,0,0.2); transition: transform 0.3s ease; }
        .card:hover { transform: translateY(-5px); }
        .card h2 { color: #333; margin-bottom: 20px; font-size: 1.5em; border-bottom: 2px solid #667eea; padding-bottom: 10px; }
        .sensor-data { display: grid; gap: 15px; }
        .data-item { display: flex; justify-content: space-between; align-items: center; padding: 12px; background: #f8f9fa; border-radius: 8px; border-left: 4px solid #667eea; }
        .data-label { font-weight: bold; color: #555; }
        .data-value { font-size: 1.2em; font-weight: bold; color: #333; }
        .status-no-sample { color: #6c757d; } 
        .status-clean { color: #28a745; } 
        .status-contaminated { color: #dc3545; } 
        .data-log { max-height: 400px; overflow-y: auto; background: #f8f9fa; border-radius: 8px; padding: 15px; }
        .log-entry { padding: 10px; margin-bottom: 8px; background: white; border-radius: 6px; border-left: 4px solid #667eea; animation: fadeIn 0.5s ease; }
        .log-entry.new { background: #e3f2fd; border-left-color: #2196f3; }
        .log-timestamp { font-size: 0.8em; color: #666; margin-bottom: 5px; }
        .log-data { display: grid; grid-template-columns: repeat(auto-fit, minmax(150px, 1fr)); gap: 10px; font-size: 0.9em; }
        .controls { display: flex; gap: 15px; margin-top: 20px; }
        button { padding: 12px 24px; border: none; border-radius: 8px; background: #667eea; color: white; font-size: 1em; cursor: pointer; transition: all 0.3s ease; }
        button:hover { background: #5a6fd8; transform: translateY(-2px); }
        button:active { transform: translateY(0); }
        .connection-status { display: flex; align-items: center; gap: 10px; margin-top: 15px; }
        .status-dot { width: 12px; height: 12px; border-radius: 50%; background: #dc3545; }
        .status-dot.connected { background: #28a745; animation: pulse 2s infinite; }
        @keyframes pulse { 0% { opacity: 1; } 50% { opacity: 0.5; } 100% { opacity: 1; } }
        @keyframes fadeIn { from { opacity: 0; transform: translateY(10px); } to { opacity: 1; transform: translateY(0); } }
        .no-data { text-align: center; color: #666; font-style: italic; padding: 20px; }
    </style>
</head>
<body>
    <div class="container">
        <div class="header">
            <h1>🧪 Microplastic Detector</h1>
            <p>Real-time Water Quality Monitoring</p>
            <p>Device IP: %IP_ADDRESS%</p>
        </div>

        <div class="dashboard">
            <div class="card">
                <h2>📊 Current Readings</h2>
                <div class="sensor-data">
                    <div class="data-item">
                        <span class="data-label">Microplastic Status:</span>
                        <span class="data-value" id="microplasticStatus">--</span>
                    </div>
                    <div class="data-item">
                        <span class="data-label">LDR Value:</span>
                        <span class="data-value" id="ldrValue">--</span>
                    </div>
                    <div class="data-item">
                        <span class="data-label">TDS Value:</span>
                        <span class="data-value" id="tdsValue">-- ppm</span>
                    </div>
                    <div class="data-item">
                        <span class="data-label">EC Value:</span>
                        <span class="data-value" id="ecValue">-- uS/cm</span>
                    </div>
                </div>
                
                <div class="connection-status">
                    <div class="status-dot connected" id="statusDot"></div>
                    <span id="statusText">Connected to ESP32</span>
                </div>
            </div>

            <div class="card">
                <h2>📈 Data Log</h2>
                <div class="data-log" id="dataLog">
                    <div class="no-data">No data recorded yet</div>
                </div>
                <div class="controls">
                    <button onclick="clearLog()">Clear Log</button>
                    <button onclick="exportData()">Export Data</button>
                    <button onclick="location.reload()">Refresh</button>
                </div>
            </div>
        </div>
    </div>

    <script>
        let currentData = {
            microplasticStatus: "Not Detected",
            ldrValue: 0,
            tdsValue: 0,
            ecValue: 0,
            timestamp: null
        };
        
        let previousData = { ...currentData };
        let logEntries = [];
        let updateInterval;

        const microplasticStatusEl = document.getElementById('microplasticStatus');
        const ldrValueEl = document.getElementById('ldrValue');
        const tdsValueEl = document.getElementById('tdsValue');
        const ecValueEl = document.getElementById('ecValue');
        const dataLogEl = document.getElementById('dataLog');

        function getStatusClass(status) {
            if (status === "NO SAMPLE") return "status-no-sample";
            else if (status === "NO MICROPLASTIC") return "status-clean";
            else if (status === "MICROPLASTIC") return "status-contaminated";
            return "status-no-sample";
        }

        async function fetchData() {
            try {
                const response = await fetch('/data');
                const data = await response.json();
                
                updateDisplay({
                    microplasticStatus: data.microplasticStatus || "Not Detected",
                    ldrValue: data.ldrValue || 0,
                    tdsValue: data.tdsValue || 0,
                    ecValue: data.ecValue || 0,
                    statusClass: getStatusClass(data.microplasticStatus)
                });
            } catch (error) {
                console.error('Error fetching data:', error);
            }
        }

        function updateDisplay(data) {
            currentData = { ...data, timestamp: new Date() };
            
            // Update microplastic status
            microplasticStatusEl.textContent = data.microplasticStatus;
            microplasticStatusEl.className = `data-value ${getStatusClass(data.microplasticStatus)}`;
            
            // Update sensor values
            ldrValueEl.textContent = data.ldrValue;
            tdsValueEl.textContent = `${data.tdsValue.toFixed(2)} ppm`;
            ecValueEl.textContent = `${data.ecValue.toFixed(2)} uS/cm`;
            
            // Add log entry if data changed significantly
            if (hasDataChanged()) {
                addLogEntry();
                previousData = { ...currentData };
            }
        }

        function hasDataChanged() {
            return (
                currentData.microplasticStatus !== previousData.microplasticStatus ||
                Math.abs(currentData.ldrValue - previousData.ldrValue) > 100 ||
                Math.abs(currentData.tdsValue - previousData.tdsValue) > 10 ||
                Math.abs(currentData.ecValue - previousData.ecValue) > 5
            );
        }

        function addLogEntry() {
            const logEntry = {
                timestamp: currentData.timestamp,
                data: { ...currentData }
            };
            logEntries.unshift(logEntry);
            updateLogDisplay();
            
            // Keep only last 100 entries
            if (logEntries.length > 100) {
                logEntries = logEntries.slice(0, 100);
            }
        }

        function updateLogDisplay() {
            if (logEntries.length === 0) {
                dataLogEl.innerHTML = '<div class="no-data">No data recorded yet</div>';
                return;
            }
            
            dataLogEl.innerHTML = logEntries.map((entry, index) => `
                <div class="log-entry ${index === 0 ? 'new' : ''}">
                    <div class="log-timestamp">${entry.timestamp.toLocaleTimeString()} - ${entry.timestamp.toLocaleDateString()}</div>
                    <div class="log-data">
                        <span><strong>Microplastic:</strong> ${entry.data.microplasticStatus}</span>
                        <span><strong>LDR:</strong> ${entry.data.ldrValue}</span>
                        <span><strong>TDS:</strong> ${entry.data.tdsValue.toFixed(2)} ppm</span>
                        <span><strong>EC:</strong> ${entry.data.ecValue.toFixed(2)} uS/cm</span>
                    </div>
                </div>
            `).join('');
        }

        function clearLog() {
            if (confirm('Are you sure you want to clear all log entries?')) {
                logEntries = [];
                updateLogDisplay();
            }
        }

        function exportData() {
            if (logEntries.length === 0) {
                alert('No data to export!');
                return;
            }
            
            let csv = 'Timestamp,Microplastic Status,LDR Value,TDS (ppm),EC (uS/cm)\n';
            
            // Export in chronological order (oldest first)
            logEntries.slice().reverse().forEach(entry => {
                csv += `"${entry.timestamp.toLocaleString()}","${entry.data.microplasticStatus}",${entry.data.ldrValue},${entry.data.tdsValue.toFixed(2)},${entry.data.ecValue.toFixed(2)}\n`;
            });
            
            const blob = new Blob([csv], { type: 'text/csv' });
            const url = window.URL.createObjectURL(blob);
            const a = document.createElement('a');
            a.href = url;
            a.download = `microplastic_detector_data_${new Date().toISOString().slice(0,10)}.csv`;
            document.body.appendChild(a);
            a.click();
            document.body.removeChild(a);
            window.URL.revokeObjectURL(url);
        }

        // Initialize the dashboard
        document.addEventListener('DOMContentLoaded', function() {
            // Start fetching data every second
            updateInterval = setInterval(fetchData, 1000);
            
            // Initial data fetch
            fetchData();
            
            console.log('Microplastic Detector Monitor Ready');
        });

        // Clean up interval on page unload
        window.addEventListener('beforeunload', function() {
            if (updateInterval) {
                clearInterval(updateInterval);
            }
        });
    </script>
</body>
</html>
)rawliteral";

// ---------------- SETUP ----------------
void setup() {
  Serial.begin(115200);
  
  // Initialize LCD
  lcd.init();
  lcd.backlight();
  
  // Set ADC attenuation for 3.3V range
  analogReadResolution(12);
  analogSetAttenuation(ADC_11db);
  
  // Welcome message
  lcd.setCursor(0, 0);
  lcd.print("Microplastic");
  lcd.setCursor(0, 1);
  lcd.print("  Detector");
  delay(2000);
  
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Connecting WiFi");
  
  // Connect to WiFi
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
    lcd.setCursor(attempts % 16, 1);
    lcd.print(".");
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi Connected!");
    Serial.print("IP Address: ");
    Serial.println(WiFi.localIP());
    
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("WiFi Connected");
    lcd.setCursor(0, 1);
    lcd.print("IP:");
    lcd.print(WiFi.localIP());
    delay(2000);
  } else {
    Serial.println("\nWiFi Connection Failed!");
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("WiFi Failed!");
    lcd.setCursor(0, 1);
    lcd.print("Check Credentials");
    delay(3000);
  }
  
  lcd.clear();
  
  // Set up web server routes
  server.on("/", HTTP_GET, []() {
    String html = htmlPage;
    html.replace("%IP_ADDRESS%", WiFi.localIP().toString());
    server.send(200, "text/html", html);
  });
  
  server.on("/data", HTTP_GET, []() {
    String json = "{";
    json += "\"microplasticStatus\":\"" + getMicroplasticStatus(ldrValue) + "\",";
    json += "\"ldrValue\":" + String(ldrValue) + ",";
    json += "\"tdsValue\":" + String(tdsValue, 2) + ",";
    json += "\"ecValue\":" + String(ecValue, 2);
    json += "}";
    server.send(200, "application/json", json);
  });
  
  server.begin();
  Serial.println("HTTP server started");
}

// ---------------- FUNCTIONS ----------------
float readTDS() {
  // Read raw ADC value
  tdsRaw = analogRead(TDS_PIN);
  
  // Convert to voltage
  voltage = tdsRaw * (TDS_VREF / ADC_RESOLUTION);
  
  // Simple TDS conversion (adjust calibration as needed)
  // TDS (ppm) = k * voltage
  // Typical conversion factor, calibrate with known solutions
  float kValue = 0.5;  // Adjust based on your sensor calibration
  tdsValue = voltage * kValue * 1000;  // Convert to ppm
  
  // Calculate EC value (TDS to EC approximate conversion)
  // EC = TDS / 0.64 (average conversion factor)
  ecValue = tdsValue / 0.64;
  
  return tdsValue;
}

// Modified function with your specified thresholds
String getMicroplasticStatus(int ldrReading) {
  if (ldrReading <= NO_SAMPLE_THRESHOLD) {           // 0-400
    return "NO SAMPLE";
  } else if (ldrReading <= MICROPLASTIC_THRESHOLD) { // 401-500
    return "NO MICROPLASTIC";
  } else {                                            // 501-4095
    return "MICROPLASTIC";
  }
}

// ---------------- MAIN LOOP ----------------
void loop() {
  // Handle web server clients
  server.handleClient();
  
  // Read LDR value
  ldrValue = analogRead(LDR_PIN);
  
  // Read TDS value and calculate EC
  tdsValue = readTDS();
  
  // Get status based on LDR reading
  String status = getMicroplasticStatus(ldrValue);
  
  // Display on LCD
  lcd.clear();
  
  // Line 1: Status
  lcd.setCursor(0, 0);
  lcd.print(status);
  
  // Line 2: Show TDS value for water quality info
  lcd.setCursor(0, 1);
  if (status == "NO SAMPLE") {
    lcd.print("Insert Sample");
    lastStateNoSample = true;
  } else {
    if (lastStateNoSample) {
      // Clear any residue message from previous state
      lcd.setCursor(0, 1);
      lcd.print("                ");  // Clear line
    }
    lastStateNoSample = false;
    
    // Show TDS for water samples
    lcd.setCursor(0, 1);
    lcd.print("TDS:");
    lcd.print(tdsValue, 0);  // Display integer value
    lcd.print(" ppm");
  }
  
  // Serial Monitor Output
  Serial.println("=======================");
  Serial.print("LDR Value: ");
  Serial.println(ldrValue);
  Serial.print("Status: ");
  Serial.println(status);
  if (status != "NO SAMPLE") {
    Serial.print("TDS Value: ");
    Serial.print(tdsValue, 2);
    Serial.println(" ppm");
    Serial.print("EC Value: ");
    Serial.print(ecValue, 2);
    Serial.println(" uS/cm");
  }
  Serial.println("=======================");
  
  // Adjust delay based on your needs
  delay(1500);  // Update every 1.5 seconds
}