#ifndef WEB_STYLES_H
#define WEB_STYLES_H

#include <Arduino.h>

// CSS content as PROGMEM string to save RAM
const char CSS_STYLES[] PROGMEM = R"rawliteral(
* {
    margin: 0;
    padding: 0;
    box-sizing: border-box;
}

body {
    font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, Oxygen, Ubuntu, Cantarell, sans-serif;
    background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
    min-height: 100vh;
    color: #333;
    -webkit-font-smoothing: antialiased;
    -moz-osx-font-smoothing: grayscale;
    touch-action: manipulation;
}

.container {
    max-width: 800px;
    margin: 0 auto;
    padding: 15px;
}

header {
    text-align: center;
    margin-bottom: 25px;
    padding: 10px 0;
}

header h1 {
    color: white;
    font-size: 2.2em;
    margin-bottom: 15px;
    text-shadow: 2px 2px 4px rgba(0,0,0,0.3);
    font-weight: 700;
}

.header-controls {
    display: flex;
    justify-content: center;
    align-items: center;
    gap: 15px;
    flex-wrap: wrap;
}

.status {
    padding: 10px 20px;
    border-radius: 25px;
    font-weight: 600;
    display: inline-block;
    font-size: 0.95em;
    min-width: 120px;
}

.action-btn {
    background: rgba(255, 255, 255, 0.2);
    border: 2px solid rgba(255, 255, 255, 0.3);
    color: white;
    border-radius: 50%;
    width: 45px;
    height: 45px;
    font-size: 1.2em;
    text-decoration: none;
    transition: all 0.3s ease;
    display: flex;
    align-items: center;
    justify-content: center;
    backdrop-filter: blur(10px);
    -webkit-backdrop-filter: blur(10px);
}

.action-btn:hover {
    background: rgba(255, 255, 255, 0.3);
    transform: scale(1.05);
}

.refresh-btn {
    background: rgba(255, 255, 255, 0.2);
    border: 2px solid rgba(255, 255, 255, 0.3);
    color: white;
    border-radius: 50%;
    width: 45px;
    height: 45px;
    font-size: 1.2em;
    cursor: pointer;
    transition: all 0.3s ease;
    display: flex;
    align-items: center;
    justify-content: center;
    backdrop-filter: blur(10px);
    -webkit-backdrop-filter: blur(10px);
}

.refresh-btn:hover {
    background: rgba(255, 255, 255, 0.3);
    transform: scale(1.05);
}

.refresh-btn:active {
    transform: scale(0.95);
}

@keyframes spin {
    from { transform: rotate(0deg); }
    to { transform: rotate(360deg); }
}

.status.connected {
    background-color: #4CAF50;
    color: white;
    box-shadow: 0 4px 12px rgba(76, 175, 80, 0.3);
}

.status.error {
    background-color: #f44336;
    color: white;
    box-shadow: 0 4px 12px rgba(244, 67, 54, 0.3);
}

.last-update {
    font-size: 0.8em;
    color: rgba(255, 255, 255, 0.7);
    margin-top: 2px;
    font-weight: 300;
    text-align: center;
}

.main-display {
    display: flex;
    gap: 15px;
    margin-bottom: 25px;
    align-items: stretch;
    flex-wrap: wrap;
}

.pm-card {
    background: white;
    border-radius: 20px;
    padding: 25px 20px;
    box-shadow: 0 10px 30px rgba(0,0,0,0.15);
    text-align: center;
    flex: 1;
    min-width: 160px;
    transition: transform 0.2s ease;
}

.pm-card:active {
    transform: scale(0.98);
}

.pm-card.primary {
    background: linear-gradient(135deg, #ff6b6b, #ee5a24);
    color: white;
    transform: scale(1.05);
    box-shadow: 0 15px 35px rgba(255, 107, 107, 0.4);
}

.pm-card.primary:active {
    transform: scale(1.02);
}

.pm-card h2, .pm-card h3 {
    margin-bottom: 12px;
    font-size: 1.1em;
    font-weight: 600;
    letter-spacing: 0.5px;
}

.pm-card .value {
    font-size: 2.8em;
    font-weight: 800;
    line-height: 1;
    margin-bottom: 5px;
}

.pm-card .unit {
    font-size: 0.55em;
    opacity: 0.8;
    font-weight: 500;
}

.aqi-info {
    flex: 1;
    text-align: center;
    color: white;
    padding: 10px;
    min-width: 200px;
}

.aqi-level {
    font-size: 1.6em;
    font-weight: 700;
    margin-bottom: 8px;
    text-shadow: 1px 1px 2px rgba(0,0,0,0.2);
}

.aqi-description {
    font-size: 1em;
    opacity: 0.95;
    line-height: 1.3;
    font-weight: 500;
}

.data-grid {
    display: grid;
    grid-template-columns: repeat(auto-fit, minmax(160px, 1fr));
    gap: 15px;
    margin-bottom: 25px;
}

.particles-section {
    background: white;
    border-radius: 20px;
    padding: 25px 20px;
    box-shadow: 0 10px 30px rgba(0,0,0,0.15);
    margin-bottom: 20px;
}

.particles-section h3 {
    text-align: center;
    margin-bottom: 20px;
    color: #333;
    font-size: 1.2em;
    font-weight: 600;
}

.particles-grid {
    display: grid;
    grid-template-columns: repeat(auto-fit, minmax(100px, 1fr));
    gap: 12px;
}

.particle-item {
    text-align: center;
    padding: 18px 12px;
    background: #f8f9fa;
    border-radius: 15px;
    border: 2px solid #e9ecef;
    transition: all 0.2s ease;
}

.particle-item:active {
    transform: scale(0.95);
    background: #e9ecef;
}

.particle-size {
    display: block;
    font-size: 0.85em;
    color: #666;
    margin-bottom: 8px;
    font-weight: 500;
}

.particle-count {
    display: block;
    font-size: 1.3em;
    font-weight: 700;
    color: #333;
    line-height: 1;
}

footer {
    text-align: center;
    color: white;
    opacity: 0.8;
    margin-top: 30px;
    padding: 15px 0;
    font-size: 0.9em;
}

@media (max-width: 768px) {
    .container {
        padding: 12px;
    }
    
    header h1 {
        font-size: 1.8em;
        margin-bottom: 12px;
    }
    
    .header-controls {
        gap: 12px;
    }

    .action-btn, .refresh-btn {
        width: 40px;
        height: 40px;
        font-size: 1.1em;
    }
    
    .main-display {
        flex-direction: column;
        gap: 12px;
        margin-bottom: 20px;
    }
    
    .pm-card.primary {
        transform: none;
        order: -1;
    }
    
    .pm-card {
        padding: 20px 15px;
        min-width: unset;
    }
    
    .pm-card .value {
        font-size: 2.5em;
    }
    
    .aqi-info {
        min-width: unset;
        padding: 15px;
    }
    
    .aqi-level {
        font-size: 1.4em;
    }
    
    .aqi-description {
        font-size: 0.95em;
    }
    
    .data-grid {
        grid-template-columns: repeat(2, 1fr);
        gap: 12px;
        margin-bottom: 20px;
    }
    
    .particles-section {
        padding: 20px 15px;
    }
    
    .particles-grid {
        grid-template-columns: repeat(3, 1fr);
        gap: 10px;
    }
    
    .particle-item {
        padding: 15px 8px;
    }
    
    .particle-size {
        font-size: 0.8em;
        margin-bottom: 6px;
    }
    
    .particle-count {
        font-size: 1.2em;
    }
}

@media (max-width: 480px) {
    .container {
        padding: 10px;
    }
    
    header {
        margin-bottom: 20px;
    }
    
    header h1 {
        font-size: 1.6em;
    }
    
    .status {
        padding: 8px 16px;
        font-size: 0.9em;
        min-width: 100px;
    }
    
    .pm-card .value {
        font-size: 2.2em;
    }
    
    .particles-grid {
        grid-template-columns: repeat(2, 1fr);
    }
    
    .particle-item {
        padding: 12px 6px;
    }
    
    .particle-size {
        font-size: 0.75em;
    }
    
    .particle-count {
        font-size: 1.1em;
    }
}

/* Environmental Data Section */
.environmental-section {
    margin: 25px 0;
}

.environmental-section h3 {
    color: white;
    margin-bottom: 15px;
    font-size: 1.2em;
    text-align: center;
    text-shadow: 0 2px 4px rgba(0,0,0,0.3);
}

.env-grid {
    display: grid;
    grid-template-columns: repeat(auto-fit, minmax(160px, 1fr));
    gap: 15px;
}

.env-card {
    background: rgba(255, 255, 255, 0.95);
    border-radius: 15px;
    padding: 20px;
    text-align: center;
    box-shadow: 0 8px 32px rgba(0,0,0,0.1);
    backdrop-filter: blur(10px);
    border: 1px solid rgba(255,255,255,0.2);
    transition: all 0.3s ease;
}

.env-card:hover {
    transform: translateY(-5px);
    box-shadow: 0 12px 40px rgba(0,0,0,0.15);
}

.env-card h4 {
    font-size: 0.9em;
    color: #666;
    margin-bottom: 10px;
    font-weight: 600;
}

.env-card .value {
    font-size: 1.8em;
    font-weight: 700;
    color: #333;
}

.env-card .unit {
    font-size: 0.7em;
    color: #888;
    font-weight: 400;
}

@media (max-width: 600px) {
    .env-grid {
        grid-template-columns: repeat(2, 1fr);
        gap: 12px;
    }

    .env-card {
        padding: 15px;
    }

    .env-card .value {
        font-size: 1.5em;
    }
}

@media (hover: none) and (pointer: coarse) {
    .pm-card, .particle-item, .env-card {
        cursor: default;
    }

    .pm-card:hover, .particle-item:hover, .env-card:hover {
        transform: none;
    }
}
)rawliteral";

#endif // WEB_STYLES_H
