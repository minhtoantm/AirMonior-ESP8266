#ifndef WEB_CONTENT_H
#define WEB_CONTENT_H

#include <Arduino.h>

// HTML content as PROGMEM strings to save RAM
const char HTML_PAGE[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
    <title>Air Quality Monitor</title>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no">
    <meta name="apple-mobile-web-app-capable" content="yes">
    <meta name="apple-mobile-web-app-status-bar-style" content="black-translucent">
    <meta name="apple-mobile-web-app-title" content="Air Monitor">
    <meta name="theme-color" content="#667eea">
    <link rel="stylesheet" href="/style.css">
    <script>
        function updateData() {
            fetch('/data')
                .then(response => response.json())
                .then(data => {
                    if (data.valid) {
                        document.getElementById('pm1-0').textContent = data.pm1_0;
                        document.getElementById('pm2-5').textContent = data.pm2_5;
                        document.getElementById('pm10').textContent = data.pm10;
                        document.getElementById('particles-0-3').textContent = data.particles_0_3;
                        document.getElementById('particles-0-5').textContent = data.particles_0_5;
                        document.getElementById('particles-1-0').textContent = data.particles_1_0;
                        document.getElementById('particles-2-5').textContent = data.particles_2_5;
                        document.getElementById('particles-5-0').textContent = data.particles_5_0;
                        document.getElementById('particles-10').textContent = data.particles_10;

                        // Update BME280 data if available
                        if (data.bme280_valid) {
                            document.getElementById('temperature').textContent = data.temperature.toFixed(1);
                            document.getElementById('humidity').textContent = data.humidity.toFixed(1);
                            document.getElementById('pressure').textContent = data.pressure.toFixed(1);
                        } else {
                            document.getElementById('temperature').textContent = '--';
                            document.getElementById('humidity').textContent = '--';
                            document.getElementById('pressure').textContent = '--';
                        }

                        // Update CO2 data if available
                        if (data.co2_valid) {
                            document.getElementById('co2-ppm').textContent = data.co2_ppm;
                        } else {
                            document.getElementById('co2-ppm').textContent = '--';
                        }

                        document.getElementById('status').textContent = 'Connected';
                        document.getElementById('status').className = 'status connected';

                        // Update last update time
                        const now = new Date();
                        const timeString = now.toLocaleTimeString();
                        document.getElementById('last-update').textContent = 'Last updated: ' + timeString;

                        updateAirQuality(data.pm2_5);
                    } else {
                        document.getElementById('status').textContent = 'Sensor Error';
                        document.getElementById('status').className = 'status error';
                    }
                })
                .catch(error => {
                    document.getElementById('status').textContent = 'Connection Error';
                    document.getElementById('status').className = 'status error';
                });
        }
        
        function updateAirQuality(pm25) {
            let level, color, description;
            if (pm25 <= 12) {
                level = 'Good';
                color = '#00e400';
                description = 'Air quality is satisfactory';
            } else if (pm25 <= 35) {
                level = 'Moderate';
                color = '#ffff00';
                description = 'Air quality is acceptable';
            } else if (pm25 <= 55) {
                level = 'Unhealthy for Sensitive Groups';
                color = '#ff7e00';
                description = 'Sensitive people may experience symptoms';
            } else if (pm25 <= 150) {
                level = 'Unhealthy';
                color = '#ff0000';
                description = 'Everyone may experience symptoms';
            } else if (pm25 <= 250) {
                level = 'Very Unhealthy';
                color = '#8f3f97';
                description = 'Health alert: everyone may experience serious effects';
            } else {
                level = 'Hazardous';
                color = '#7e0023';
                description = 'Emergency conditions: entire population affected';
            }
            
            document.getElementById('aqi-level').textContent = level;
            document.getElementById('aqi-level').style.color = color;
            document.getElementById('aqi-description').textContent = description;
        }
        
        function manualRefresh() {
            document.getElementById('refresh-btn').innerHTML = '&#128260;';
            document.getElementById('refresh-btn').style.animation = 'spin 1s linear';
            updateData();
            setTimeout(() => {
                document.getElementById('refresh-btn').innerHTML = '&#8635;';
                document.getElementById('refresh-btn').style.animation = 'none';
            }, 1000);
        }
        
        setInterval(updateData, 3000);
        window.onload = updateData;
        
        document.addEventListener('DOMContentLoaded', function() {
            let lastTouchEnd = 0;
            document.addEventListener('touchend', function (event) {
                let now = (new Date()).getTime();
                if (now - lastTouchEnd <= 300) {
                    event.preventDefault();
                }
                lastTouchEnd = now;
            }, false);
        });
    </script>
</head>
<body>
    <div class="container">
        <header>
            <h1>&#127788; Air Quality Monitor</h1>
            <div class="header-controls">
                <div id="status" class="status">Connecting...</div>
                <div id="last-update" class="last-update">Last updated: --</div>
                <a href="/config" class="action-btn" title="Configuration" style="background: #667eea;">⚙️</a>
                <button id="refresh-btn" class="refresh-btn" onclick="manualRefresh()" title="Refresh Data">&#8635;</button>
            </div>
        </header>
        
        <div class="main-display">
            <div class="pm-card primary">
                <h2>PM2.5</h2>
                <div class="value"><span id="pm2-5">--</span> <span class="unit">&#181;g/m&#179;</span></div>
            </div>
            
            <div class="aqi-info">
                <div id="aqi-level" class="aqi-level">--</div>
                <div id="aqi-description" class="aqi-description">Waiting for data...</div>
            </div>
        </div>
        
        <div class="data-grid">
            <div class="pm-card">
                <h3>PM1.0</h3>
                <div class="value"><span id="pm1-0">--</span> <span class="unit">&#181;g/m&#179;</span></div>
            </div>
            
            <div class="pm-card">
                <h3>PM10</h3>
                <div class="value"><span id="pm10">--</span> <span class="unit">&#181;g/m&#179;</span></div>
            </div>
        </div>
        
        <div class="particles-section">
            <h3>Particle Count (per 0.1L air)</h3>
            <div class="particles-grid">
                <div class="particle-item">
                    <span class="particle-size">&gt;0.3&#181;m</span>
                    <span id="particles-0-3" class="particle-count">--</span>
                </div>
                <div class="particle-item">
                    <span class="particle-size">&gt;0.5&#181;m</span>
                    <span id="particles-0-5" class="particle-count">--</span>
                </div>
                <div class="particle-item">
                    <span class="particle-size">&gt;1.0&#181;m</span>
                    <span id="particles-1-0" class="particle-count">--</span>
                </div>
                <div class="particle-item">
                    <span class="particle-size">&gt;2.5&#181;m</span>
                    <span id="particles-2-5" class="particle-count">--</span>
                </div>
                <div class="particle-item">
                    <span class="particle-size">&gt;5.0&#181;m</span>
                    <span id="particles-5-0" class="particle-count">--</span>
                </div>
                <div class="particle-item">
                    <span class="particle-size">&gt;10&#181;m</span>
                    <span id="particles-10" class="particle-count">--</span>
                </div>
            </div>
        </div>

        <!-- Environmental Data Section -->
        <div class="environmental-section">
            <h3>Environmental Conditions</h3>
            <div class="env-grid">
                <div class="env-card">
                    <h4>🌡️ Temperature</h4>
                    <div class="value"><span id="temperature">--</span> <span class="unit">°C</span></div>
                </div>
                <div class="env-card">
                    <h4>💧 Humidity</h4>
                    <div class="value"><span id="humidity">--</span> <span class="unit">%</span></div>
                </div>
                <div class="env-card">
                    <h4>📊 Pressure</h4>
                    <div class="value"><span id="pressure">--</span> <span class="unit">hPa</span></div>
                </div>
                <div class="env-card">
                    <h4>🌬️ CO2</h4>
                    <div class="value"><span id="co2-ppm">--</span> <span class="unit">ppm</span></div>
                </div>
            </div>
        </div>

        <footer>
            <p>PMS7003 + MH-Z19C + BME280 &#8226; ESP8266 D1 Mini</p>
        </footer>
    </div>
</body>
</html>
)rawliteral";

#endif // WEB_CONTENT_H
