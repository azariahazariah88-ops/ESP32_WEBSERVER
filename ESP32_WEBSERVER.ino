#include <WiFi.h>
#include <WebServer.h>

// =====================================================
// WIFI SETTINGS
// =====================================================
const char* ssid = "Nothing Phone (4a) Pro";
const char* password = "12345678";

// --- STATIC IP CONFIGURATION ---
IPAddress local_IP(10, 115, 228, 50);   
IPAddress gateway(10, 115, 228, 1);     
IPAddress subnet(255, 255, 255, 0);     
IPAddress primaryDNS(8, 8, 8, 8);       
IPAddress secondaryDNS(8, 8, 4, 4);     

WebServer server(80);
String currentSensorData = "";

// =====================================================
// HTML, CSS, AND JS (100% OFFLINE, DYNAMIC CONFIG)
// =====================================================
const char dashboardPage[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>CHERRY_SPC_WEBSERVER</title>
    
    <style>
        * { box-sizing: border-box; margin: 0; padding: 0; font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif; }
        body {
            color: #1d1d1f; height: 100vh; width: 100vw; overflow: hidden;
            display: flex; flex-direction: row; justify-content: center; align-items: flex-start;
            background-color: #f1f2f3; padding: 16px; gap: 16px;
        }

        /* --- REMOVE UP/DOWN ARROWS FROM NUMBER INPUTS --- */
        input[type=number]::-webkit-inner-spin-button, 
        input[type=number]::-webkit-outer-spin-button { -webkit-appearance: none; margin: 0; }
        input[type=number] { -moz-appearance: textfield; }

        /* --- TOP-LEFT SIDEBAR --- */
        .sidebar {
            width: 90px; height: 100%; background: transparent; 
            display: flex; flex-direction: column; align-items: center; justify-content: flex-start;
            padding-top: 20px; flex-shrink: 0;
        }
        
        .glass-toggle-container {
            position: relative; display: inline-flex; flex-direction: column; gap: 4px;
            background: rgba(0, 0, 0, 0.05); border-radius: 50px; padding: 6px;
            box-shadow: inset 0 2px 4px rgba(0,0,0,0.03); z-index: 1; 
        }

        .active-lens {
            position: absolute; top: 6px; left: 6px; width: 70px; height: 70px;
            border-radius: 40px; background: rgba(245, 245, 247, 0.8);
            backdrop-filter: blur(15px); -webkit-backdrop-filter: blur(15px);
            border-top: 1px solid rgba(255, 255, 255, 1); border-left: 1px solid rgba(255, 255, 255, 1);
            border-right: 1px solid rgba(255, 255, 255, 0.3); border-bottom: 1px solid rgba(255, 255, 255, 0.3);
            box-shadow: 0 6px 16px rgba(0, 0, 0, 0.08), inset 0 4px 6px rgba(255, 255, 255, 0.9);
            z-index: 0; 
        }

        @keyframes liquidDown { 0% { top: 6px; height: 70px; } 40% { top: 6px; height: 144px; } 100% { top: 80px; height: 70px; } }
        @keyframes liquidUp { 0% { top: 80px; height: 70px; } 40% { top: 6px; height: 144px; } 100% { top: 6px; height: 70px; } }

        .pill-btn {
            width: 70px; height: 70px; border-radius: 40px; border: none; background: transparent; 
            color: #8e8e93; font-size: 13px; font-weight: 600; cursor: pointer; 
            display: flex; justify-content: center; align-items: center; text-align: center; 
            transition: color 0.3s ease; line-height: 1.2; padding: 10px; position: relative; z-index: 1; 
        }
        .pill-btn:hover { color: #555; }
        .pill-btn.active { color: #111; font-weight: 700; }

        /* --- MAIN FROSTED GLASS CONTAINER --- */
        .glass-panel {
            flex-grow: 1; height: calc(100vh - 32px); background: rgba(255, 255, 255, 0.7);
            backdrop-filter: blur(25px) saturate(200%); -webkit-backdrop-filter: blur(25px) saturate(200%);
            border-radius: 24px; border: 1px solid rgba(255, 255, 255, 0.9);
            box-shadow: 0 10px 40px rgba(0, 0, 0, 0.06); display: flex; flex-direction: column; overflow: hidden;
        }

        .header {
            padding: 24px 32px; border-bottom: 1px solid rgba(0, 0, 0, 0.05);
            display: flex; justify-content: space-between; align-items: center; flex-shrink: 0; z-index: 10; 
        }
        h2 { font-size: 26px; font-weight: 600; letter-spacing: -0.5px; }
        
        .live-status {
            display: flex; align-items: center; font-size: 14px; font-weight: 500;
            color: #555; background: rgba(255, 255, 255, 0.9); padding: 8px 16px; border-radius: 20px;
            box-shadow: 0 2px 10px rgba(0,0,0,0.03); border: 1px solid rgba(0,0,0,0.05);
        }
        .dot { width: 10px; height: 10px; border-radius: 50%; margin-right: 8px; }
        .dot.streaming { background-color: #34c759; box-shadow: 0 0 8px rgba(52, 199, 89, 0.6); animation: pulse 1.5s infinite; }
        .dot.ready { background-color: #86868b; }
        @keyframes pulse { 0% { transform: scale(0.95); opacity: 0.8; } 50% { transform: scale(1.2); opacity: 1; } 100% { transform: scale(0.95); opacity: 0.8; } }

        /* --- FLUID VIEW CONTAINERS --- */
        .view-wrapper { position: relative; flex-grow: 1; overflow: hidden; }
        .view-content {
            position: absolute; top: 0; left: 0; right: 0; bottom: 0;
            padding: 20px 32px; display: flex; flex-direction: column;
            opacity: 0; visibility: hidden; transform: scale(0.97) translateY(20px);
            transition: opacity 0.4s ease, transform 0.5s cubic-bezier(0.16, 1, 0.3, 1), visibility 0.5s;
            overflow-y: auto; overflow-x: hidden;
            scrollbar-width: none; -ms-overflow-style: none;
        }
        .view-content::-webkit-scrollbar { display: none; }
        .view-content.active { opacity: 1; visibility: visible; transform: scale(1) translateY(0); z-index: 5; }

        /* --- CHART LAYOUT --- */
        .chart-grid { display: grid; grid-template-columns: 1fr 1fr; gap: 20px; width: 100%; align-content: start; }
        
        #max-backdrop {
            position: absolute; top: 0; left: 0; width: 100%; height: 100%;
            background: rgba(0, 0, 0, 0.3); backdrop-filter: blur(8px); -webkit-backdrop-filter: blur(8px);
            z-index: 100; opacity: 0; pointer-events: none; transition: opacity 0.4s ease;
        }
        #max-backdrop.active { opacity: 1; pointer-events: auto; }

        .chart-card {
            background: #fff; border-radius: 12px; padding: 20px;
            box-shadow: 0 4px 15px rgba(0,0,0,0.03); border: 1px solid rgba(0,0,0,0.08);
            display: flex; flex-direction: column; z-index: 10; position: relative;
        }

        .chart-card.is-maximized {
            box-shadow: 0 30px 60px rgba(0,0,0,0.2) !important; border: 1px solid rgba(0,0,0,0.05) !important; z-index: 1000 !important; 
        }
        .chart-card-placeholder { background: transparent; border-radius: 12px; pointer-events: none; }

        .chart-header { display: flex; justify-content: space-between; align-items: center; margin-bottom: 20px; flex-shrink: 0; z-index: 20; position: relative; }
        .top-left-group { display: flex; gap: 12px; align-items: center; justify-content: flex-start; flex-wrap: wrap; }

        .max-btn, .edit-btn {
            background: #fff; border: 1px solid #e0e0e0; border-radius: 8px; width: 36px; height: 36px;
            display: flex; align-items: center; justify-content: center; cursor: pointer; color: #555;
            box-shadow: 0 2px 4px rgba(0,0,0,0.04); transition: all 0.2s; flex-shrink: 0;
        }
        .max-btn:hover, .edit-btn:hover { background: #f9f9f9; color: #111; }
        
        .edit-btn { display: none; } 
        .chart-card.is-maximized .edit-btn { display: flex; } 

        /* --- HEADER TAGS --- */
        .header-tag-group { 
            display: inline-flex; align-items: stretch; background: #ffffff; border: 1px solid #e0e0e0; 
            border-radius: 6px; box-shadow: 0 2px 4px rgba(0,0,0,0.04); overflow: hidden; height: 36px; 
        }
        .tag-dark { 
            display: flex; align-items: center; justify-content: center; background: #1d1d1f; color: #ffffff; 
            padding: 0 12px; font-size: 13px; font-weight: 700; letter-spacing: 0.5px; margin: 0;
        }
        .tag-light { 
            display: flex; align-items: center; justify-content: center; padding: 0 12px; 
            font-size: 15px; font-weight: 700; color: #1d1d1f; margin: 0;
        }
        
        .latest-group { 
            display: inline-flex; align-items: stretch; background: #ffffff; border: 2px solid #34c759; 
            border-radius: 6px; overflow: hidden; height: 36px; 
        }
        .tag-green { 
            display: flex; align-items: center; justify-content: center; background: #34c759; color: #fff; 
            padding: 0 12px; font-size: 13px; font-weight: 800; letter-spacing: 0.5px; text-transform: uppercase; margin: 0;
        }
        .val-green { 
            display: flex; align-items: center; justify-content: center; padding: 0 14px; 
            font-size: 18px; font-weight: 800; color: #155724; background: #ffffff; margin: 0;
        }

        /* Setup Overlay */
        .channel-setup {
            display: flex; flex-direction: column; align-items: center; justify-content: center;
            background: #fafafa; border-radius: 8px; border: 1px dashed #ccc; padding: 30px 20px;
        }
        .input-group { display: flex; justify-content: space-between; margin-bottom: 12px; width: 220px; align-items: center; }
        .input-group label { font-size: 14px; color: #444; font-weight: 500; }
        
        .input-group input, .input-group select { 
            width: 120px; padding: 8px 12px; background: rgba(0, 0, 0, 0.04); border: 1px solid rgba(255, 255, 255, 0.4); border-radius: 20px; 
            box-shadow: inset 0 2px 4px rgba(0,0,0,0.05), 0 1px 2px rgba(255,255,255,0.9);
            text-align: center; font-weight: 600; color: #333; transition: all 0.2s ease; outline: none;
        }
        .input-group input:focus, .input-group select:focus { background: rgba(255, 255, 255, 0.9); border: 1px solid #007aff; box-shadow: 0 0 0 3px rgba(0, 122, 255, 0.2); }
        .save-btn { background: #007aff; color: #fff; border: none; padding: 10px 20px; border-radius: 20px; font-weight: 600; cursor: pointer; width: 220px; margin-top: 15px; transition: background 0.2s; }
        .save-btn:hover { background: #005bb5; }

        /* LIVE EDIT PANEL FOR MAXIMIZED VIEW */
        .live-edit-panel {
            position: absolute; top: 70px; right: 20px; background: rgba(255, 255, 255, 0.95);
            backdrop-filter: blur(15px); border: 1px solid rgba(0,0,0,0.1); border-radius: 12px;
            padding: 15px; box-shadow: 0 10px 30px rgba(0,0,0,0.15); z-index: 50;
            display: flex; flex-direction: column; width: 250px; gap: 8px;
        }

        /* GLASS TOGGLE COMP TYPE */
        .mini-toggle {
            display: inline-flex; flex-direction: row; position: relative; background: rgba(0, 0, 0, 0.04); border-radius: 20px; padding: 4px;
            box-shadow: inset 0 2px 4px rgba(0,0,0,0.05), 0 1px 2px rgba(255,255,255,0.9); border: 1px solid rgba(255, 255, 255, 0.4); width: 120px; height: 35px;
        }
        .mini-lens {
            position: absolute; top: 3px; left: 4px; width: 55px; height: 27px; border-radius: 16px; background: rgba(245, 245, 247, 0.9);
            backdrop-filter: blur(15px); -webkit-backdrop-filter: blur(15px); box-shadow: 0 2px 8px rgba(0, 0, 0, 0.08), inset 0 2px 4px rgba(255, 255, 255, 0.8);
            border: 1px solid rgba(255, 255, 255, 0.6); transition: transform 0.2s cubic-bezier(0.4, 0.0, 0.2, 1); z-index: 0;
        }
        .mini-toggle[data-val="Shaft"] .mini-lens { transform: translateX(55px); }
        .mini-pill { flex: 1; border: none; background: transparent; color: #8e8e93; font-size: 13px; font-weight: 600; cursor: pointer; z-index: 1; display: flex; justify-content: center; align-items: center; transition: color 0.3s; padding: 0; }
        .mini-pill.active { color: #111; font-weight: 700; }

        /* --- NATIVE CANVAS & HORIZONTAL SCROLLBAR --- */
        .canvas-container { 
            position: relative; width: 100%; height: 280px; flex-grow: 1; 
            border-radius: 8px; overflow: hidden; 
        } 
        
        .chart-card.is-maximized .canvas-container {
            overflow-x: auto; 
        }

        .canvas-container::-webkit-scrollbar { height: 6px; }
        .canvas-container::-webkit-scrollbar-track { background: transparent; }
        .canvas-container::-webkit-scrollbar-thumb { background: rgba(0, 0, 0, 0.2); border-radius: 6px; }
        .canvas-container::-webkit-scrollbar-thumb:hover { background: rgba(0, 0, 0, 0.4); }

        .chart-loading {
            position: absolute; top: 0; left: 0; width: 100%; height: 100%; display: flex; justify-content: center; align-items: center;
            background: rgba(255, 255, 255, 0.9); color: #007aff; font-weight: 600; font-size: 15px; opacity: 0; pointer-events: none; transition: opacity 0.2s ease; z-index: 5;
        }
        @keyframes spin { 100% { transform: rotate(360deg); } }

        canvas { min-width: 100%; height: 100%; transition: opacity 0.2s ease; position: relative; z-index: 1; display: block; }
        .no-data-msg { width: 100%; text-align: center; font-size: 18px; color: #888; margin-top: 50px; grid-column: span 2; }

        /* --- TABLE --- */
        .filter-bar { padding: 0 0 15px 0; display: flex; gap: 10px; flex-shrink: 0; }
        .filter-btn { background: rgba(255, 255, 255, 0.5); border: 1px solid rgba(0,0,0,0.05); padding: 8px 20px; border-radius: 20px; font-size: 13px; font-weight: 600; cursor: pointer; }
        .filter-btn.active { background: #fff; color: #007aff; border: 1px solid #007aff; }
        
        .table-wrapper { 
            flex-grow: 1; 
            overflow-y: auto; 
            scrollbar-width: none; 
            -ms-overflow-style: none; 
        }
        .table-wrapper::-webkit-scrollbar { display: none; }
        
        table { width: 100%; border-collapse: collapse; text-align: center; min-width: 1000px; }
        th { position: sticky; top: 0; background: rgba(245, 245, 247, 0.95); padding: 16px; font-size: 13px; color: #86868b; border-bottom: 1px solid rgba(0,0,0,0.06); z-index: 2; text-align: center; }
        td { padding: 14px 16px; font-size: 15px; border-bottom: 1px solid rgba(0, 0, 0, 0.04); text-align: center; }
        tr { transition: background 0.2s ease; }
        tr.row-accept { background-color: #ebf7ed !important; }
        tr.row-accept:hover { background-color: #d8eedb !important; }
        tr.row-rework { background-color: #fff4e5 !important; }
        tr.row-rework:hover { background-color: #ffe6c7 !important; }
        tr.row-reject { background-color: #fbebeb !important; }
        tr.row-reject:hover { background-color: #fad1d4 !important; }
        .sno { color: #007aff; font-weight: 600; }
        .type-accept { color: #155724; font-weight: 700; }
        .type-rework { color: #856404; font-weight: 700; }
        .type-reject { color: #721c24; font-weight: 700; }
    </style>
</head>
<body>

<!-- LEFT SIDEBAR -->
<div class="sidebar">
    <div class="glass-toggle-container">
        <div class="active-lens" id="activeLens"></div>
        <button class="pill-btn active" id="btn-live" onclick="switchView('live')">Live<br>Data</button>
        <button class="pill-btn" id="btn-chart" onclick="switchView('chart')">Run<br>Chart</button>
    </div>
</div>

<!-- RIGHT MAIN CONTENT -->
<div class="glass-panel">
    <div class="header">
        <h2>Airguage Data</h2>
        <div class="live-status" id="statusPill">
            <div class="dot ready" id="statusDot"></div>
            <span id="statusText">Ready</span>
        </div>
    </div>
    
    <div class="view-wrapper">
        <!-- VIEW: LIVE DATA -->
        <div class="view-content active" id="view-live">
            <div class="filter-bar" id="filterBar">
                <button class="filter-btn active" id="btn-All" onclick="setFilter('All')">All Channels</button>
            </div>
            <div class="table-wrapper">
                <table id="dataTable">
                    <thead>
                        <tr>
                            <th>S.No</th><th>Time</th><th>Date</th><th>Gauge ID</th>
                            <th>Channel</th><th>Offset</th><th>Mean</th><th>Result</th>
                            <th>Type</th><th>Comp ID</th><th>User ID</th><th>CNC ID</th>
                        </tr>
                    </thead>
                    <tbody id="tableBody"></tbody>
                </table>
            </div>
        </div>

        <!-- VIEW: RUN CHART -->
        <div class="view-content" id="view-chart">
            <div id="max-backdrop" onclick="closeAllMaximized()"></div>
            <div class="chart-grid" id="chartDashboard">
                <div class="no-data-msg" id="no-data-msg">Waiting for live data to arrive...</div>
            </div>
        </div>
    </div>
</div>

<script>
    // --- UI NAVIGATION ---
    let currentActiveView = 'live';
    function switchView(viewName) {
        if (viewName === currentActiveView) return; 
        const lens = document.getElementById('activeLens');
        if (viewName === 'chart') {
            lens.style.animation = 'none'; lens.offsetHeight; 
            lens.style.animation = 'liquidDown 0.5s cubic-bezier(0.4, 0.0, 0.2, 1) forwards';
        } else {
            lens.style.animation = 'none'; lens.offsetHeight; 
            lens.style.animation = 'liquidUp 0.5s cubic-bezier(0.4, 0.0, 0.2, 1) forwards';
        }
        currentActiveView = viewName;
        document.getElementById('btn-live').classList.remove('active');
        document.getElementById('btn-chart').classList.remove('active');
        document.getElementById('btn-' + viewName).classList.add('active');
        document.getElementById('view-live').classList.remove('active');
        document.getElementById('view-chart').classList.remove('active');
        document.getElementById('view-' + viewName).classList.add('active');
        
        if(viewName === 'chart') redrawAllCharts(); 
    }

    // --- STATE ---
    let lastData = ""; let streamTimeout = null;
    let globalSerialCount = 0; 
    let channelSerialCounts = {}; 
    let channelCompCounts = {}; 
    let channelConfigs = {}; 
    let historyData = {};    
    
    const MAX_POINTS = 50; 
    let currentFilter = 'All'; let knownChannels = [];
    let isTransitioning = false; 

    // --- CONTINUOUS RESIZE OBSERVER ---
    const canvasObserver = new ResizeObserver(entries => {
        if (isTransitioning) return; 
        window.requestAnimationFrame(() => {
            for (let entry of entries) {
                const container = entry.target;
                const canvas = container.querySelector('canvas');
                if(!canvas) continue;
                
                const ch = canvas.id.split('-')[1];
                if (channelConfigs[ch] && channelConfigs[ch].isSet && historyData[ch]) {
                    forceCanvasRedraw(ch);
                }
            }
        });
    });

    // --- DYNAMIC CARD GENERATOR ---
    function createChartCard(ch, meanVal) {
        document.getElementById('no-data-msg').style.display = 'none';
        const grid = document.getElementById('chartDashboard');
        const card = document.createElement('div');
        card.className = 'chart-card';
        card.id = 'card-' + ch;
        card.style.order = parseInt(ch, 10);
        
        let suggestUsl = (meanVal + 0.013).toFixed(3);
        let suggestLsl = (meanVal - 0.015).toFixed(3);

        card.innerHTML = `
            <div class="chart-header">
                <div class="top-left-group">
                    <div class="header-tag-group"><div class="tag-dark">CH</div><div class="tag-light">${ch}</div></div>
                    <div class="latest-group"><div class="tag-green">Latest</div><div class="val-green" id="latest-${ch}">--.----</div></div>
                    <div class="header-tag-group" id="head-cust-${ch}" style="display:none;"><div class="tag-dark">CUST</div><div class="tag-light" id="lbl-cust-${ch}"></div></div>
                    <div class="header-tag-group" id="head-item-${ch}" style="display:none;"><div class="tag-dark">ITEM</div><div class="tag-light" id="lbl-item-${ch}"></div></div>
                    <div class="header-tag-group" id="head-mach-${ch}" style="display:none;"><div class="tag-dark">MACH</div><div class="tag-light" id="lbl-mach-${ch}"></div></div>
                </div>
                <div style="display: flex; gap: 8px;">
                    <button class="edit-btn" id="edit-btn-${ch}" onclick="toggleLiveEdit('${ch}')" title="Edit Parameters">
                        <svg width="18" height="18" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round">
                            <path d="M11 4H4a2 2 0 0 0-2 2v14a2 2 0 0 0 2 2h14a2 2 0 0 0 2-2v-7"></path>
                            <path d="M18.5 2.5a2.121 2.121 0 0 1 3 3L12 15l-4 1 1-4 9.5-9.5z"></path>
                        </svg>
                    </button>
                    <button class="max-btn" id="max-btn-${ch}" onclick="toggleMaximize('${ch}')">
                        <svg width="18" height="18" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.5" stroke-linecap="round" stroke-linejoin="round">
                            <path d="M8 3H5a2 2 0 0 0-2 2v3m18 0V5a2 2 0 0 0-2-2h-3m0 18h3a2 2 0 0 0 2-2v-3M3 16v3a2 2 0 0 0 2 2h3"/>
                        </svg>
                    </button>
                </div>
            </div>
            
            <div id="live-edit-${ch}" class="live-edit-panel" style="display:none;">
                <h5 style="margin-bottom: 5px; color: #333; text-transform: uppercase;">Edit Parameters</h5>
                <div class="input-group"><label>Customer:</label> <input type="text" id="live-cust-${ch}"></div>
                <div class="input-group"><label>Item:</label> <input type="text" id="live-item-${ch}"></div>
                <div class="input-group"><label>Machine No:</label> <input type="text" id="live-mach-${ch}"></div>
                <div class="input-group"><label>High (USL):</label> <input type="number" step="0.001" id="live-usl-${ch}"></div>
                <div class="input-group"><label>Low (LSL):</label> <input type="number" step="0.001" id="live-lsl-${ch}"></div>
                <div class="input-group">
                    <label>Comp Type:</label> 
                    <select id="live-ctype-${ch}" style="width:120px; padding:6px; border-radius:12px; border:1px solid #ccc; text-align:center; font-weight:600;">
                        <option value="Hole">Hole</option>
                        <option value="Shaft">Shaft</option>
                    </select>
                </div>
                <button class="save-btn" style="width:100%; margin-top:5px; padding:8px; font-size:13px;" onclick="applyLiveEdit('${ch}')">Update All</button>
            </div>

            <div id="setup-${ch}" class="channel-setup">
                <h4 style="margin-bottom: 10px; color: #333; text-transform: uppercase;">Configure CH ${ch}</h4>
                <p style="font-size: 13px; color: #666; margin-bottom: 20px;">Detected Mean: <strong>${meanVal.toFixed(4)}</strong></p>
                <div style="display: flex; gap: 30px; justify-content: center; flex-wrap: wrap; width: 100%;">
                    <div style="display: flex; flex-direction: column; width: 220px;">
                        <div class="input-group"><label>Customer:</label> <input type="text" id="cust-${ch}" placeholder="e.g. Acme"></div>
                        <div class="input-group"><label>Item:</label> <input type="text" id="item-${ch}" placeholder="e.g. Shaft"></div>
                        <div class="input-group"><label>Machine No:</label> <input type="text" id="mach-${ch}" placeholder="e.g. M-14"></div>
                    </div>
                    <div style="display: flex; flex-direction: column; width: 220px;">
                        <div class="input-group"><label>High (USL):</label> <input type="number" step="0.001" id="usl-${ch}" value="${suggestUsl}"></div>
                        <div class="input-group"><label>Low (LSL):</label> <input type="number" step="0.001" id="lsl-${ch}" value="${suggestLsl}"></div>
                        <div class="input-group">
                            <label>Comp Type:</label> 
                            <div class="mini-toggle" id="toggle-ctype-${ch}" data-val="Hole">
                                <div class="mini-lens"></div>
                                <button class="mini-pill active" onclick="selectType('${ch}', 'Hole')">Hole</button>
                                <button class="mini-pill" onclick="selectType('${ch}', 'Shaft')">Shaft</button>
                            </div>
                        </div>
                    </div>
                </div>
                <button class="save-btn" onclick="saveChannelConfig('${ch}')">Save & Show Graph</button>
            </div>

            <div class="canvas-container" id="canvas-container-${ch}" style="display:none;">
                <div class="chart-loading" id="loading-${ch}">
                    <svg width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.5" stroke-linecap="round" stroke-linejoin="round" style="animation: spin 1s linear infinite; margin-right: 8px;">
                        <line x1="12" y1="2" x2="12" y2="6"></line><line x1="12" y1="18" x2="12" y2="22"></line>
                        <line x1="4.93" y1="4.93" x2="7.76" y2="7.76"></line><line x1="16.24" y1="16.24" x2="19.07" y2="19.07"></line>
                        <line x1="2" y1="12" x2="6" y2="12"></line><line x1="18" y1="12" x2="22" y2="12"></line>
                        <line x1="4.93" y1="19.07" x2="7.76" y2="16.24"></line><line x1="16.24" y1="7.76" x2="19.07" y2="4.93"></line>
                    </svg>
                    Resizing...
                </div>
                <canvas id="canvas-${ch}"></canvas>
            </div>
        `;
        grid.appendChild(card);
        
        const container = card.querySelector('.canvas-container');
        container.addEventListener('scroll', () => {
            if (!isTransitioning && channelConfigs[ch].isSet) {
                requestAnimationFrame(() => {
                    forceCanvasRedraw(ch);
                });
            }
        });
        canvasObserver.observe(container);
    }

    window.selectType = function(ch, type) {
        const container = document.getElementById('toggle-ctype-' + ch);
        container.dataset.val = type;
        const btns = container.querySelectorAll('.mini-pill');
        if (type === 'Hole') { btns[0].classList.add('active'); btns[1].classList.remove('active'); } 
        else { btns[0].classList.remove('active'); btns[1].classList.add('active'); }
    };

    window.toggleLiveEdit = function(ch) {
        const panel = document.getElementById('live-edit-' + ch);
        if (panel.style.display === 'none') {
            document.getElementById('live-cust-' + ch).value = channelConfigs[ch].cust;
            document.getElementById('live-item-' + ch).value = channelConfigs[ch].item;
            document.getElementById('live-mach-' + ch).value = channelConfigs[ch].mach;
            document.getElementById('live-usl-' + ch).value = channelConfigs[ch].usl;
            document.getElementById('live-lsl-' + ch).value = channelConfigs[ch].lsl;
            document.getElementById('live-ctype-' + ch).value = channelConfigs[ch].ctype;
            panel.style.display = 'flex';
        } else {
            panel.style.display = 'none';
        }
    };

    window.applyLiveEdit = function(ch) {
        const cust = document.getElementById('live-cust-' + ch).value;
        const item = document.getElementById('live-item-' + ch).value;
        const mach = document.getElementById('live-mach-' + ch).value;
        const usl = parseFloat(document.getElementById('live-usl-' + ch).value);
        const lsl = parseFloat(document.getElementById('live-lsl-' + ch).value);
        const ctype = document.getElementById('live-ctype-' + ch).value;

        channelConfigs[ch].cust = cust;
        channelConfigs[ch].item = item;
        channelConfigs[ch].mach = mach;
        channelConfigs[ch].usl = usl;
        channelConfigs[ch].lsl = lsl;
        channelConfigs[ch].ctype = ctype;

        if (cust) { document.getElementById('lbl-cust-' + ch).innerText = cust; document.getElementById('head-cust-' + ch).style.display = 'flex'; }
        else { document.getElementById('head-cust-' + ch).style.display = 'none'; }
        if (item) { document.getElementById('lbl-item-' + ch).innerText = item; document.getElementById('head-item-' + ch).style.display = 'flex'; }
        else { document.getElementById('head-item-' + ch).style.display = 'none'; }
        if (mach) { document.getElementById('lbl-mach-' + ch).innerText = mach; document.getElementById('head-mach-' + ch).style.display = 'flex'; }
        else { document.getElementById('head-mach-' + ch).style.display = 'none'; }

        document.getElementById('live-edit-' + ch).style.display = 'none';
        forceCanvasRedraw(ch);
    };

    window.toggleMaximize = function(ch) {
        if (isTransitioning) return;
        const card = document.getElementById('card-' + ch);
        const canvas = document.getElementById('canvas-' + ch);
        const container = document.getElementById('canvas-container-' + ch);
        const loader = document.getElementById('loading-' + ch);
        const btn = document.getElementById('max-btn-' + ch);
        const editPanel = document.getElementById('live-edit-' + ch);
        const viewContent = document.getElementById('view-chart');
        const backdrop = document.getElementById('max-backdrop');
        const isMaximized = card.classList.contains('is-maximized');

        if (!isMaximized) {
            closeAllMaximized();
            isTransitioning = true; 
            if(canvas) canvas.style.opacity = '0';
            if(loader) loader.style.opacity = '1';

            const startTop = card.offsetTop; const startLeft = card.offsetLeft;
            const startWidth = card.offsetWidth; const startHeight = card.offsetHeight;

            const placeholder = document.createElement('div');
            placeholder.id = 'placeholder-' + ch; placeholder.className = 'chart-card-placeholder';
            placeholder.style.width = startWidth + 'px'; placeholder.style.height = startHeight + 'px';
            placeholder.style.order = card.style.order;
            card.parentNode.insertBefore(placeholder, card);

            card.style.position = 'absolute'; card.style.top = startTop + 'px'; card.style.left = startLeft + 'px';
            card.style.width = startWidth + 'px'; card.style.height = startHeight + 'px';
            card.style.margin = '0'; card.style.transition = 'none';

            card.offsetHeight; 

            card.classList.add('is-maximized');
            card.style.transition = 'all 0.5s cubic-bezier(0.2, 0.8, 0.2, 1)';
            backdrop.classList.add('active');
            
            card.style.top = (viewContent.scrollTop + 20) + 'px';
            card.style.left = '20px';
            card.style.width = (viewContent.clientWidth - 40) + 'px';
            card.style.height = (viewContent.clientHeight - 40) + 'px';

            viewContent.style.overflow = 'hidden'; 
            btn.innerHTML = `<svg width="18" height="18" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.5" stroke-linecap="round" stroke-linejoin="round"><path d="M8 3v3a2 2 0 0 1-2 2H3m18 0h-3a2 2 0 0 1-2-2V3m0 18v-3a2 2 0 0 1 2-2h3M3 16h3a2 2 0 0 0 2 2h3"/></svg>`;

            setTimeout(() => { 
                isTransitioning = false; 
                forceCanvasRedraw(ch);
                container.scrollLeft = container.scrollWidth; 
                if(canvas) canvas.style.opacity = '1';
                if(loader) loader.style.opacity = '0';
            }, 500);

        } else {
            isTransitioning = true; 
            if(canvas) canvas.style.opacity = '0';
            if(loader) loader.style.opacity = '1';
            if(editPanel) editPanel.style.display = 'none';

            const placeholder = document.getElementById('placeholder-' + ch);
            backdrop.classList.remove('active');
            card.classList.remove('is-maximized');
            
            card.style.transition = 'all 0.35s cubic-bezier(0.25, 1, 0.5, 1)';
            card.style.top = placeholder.offsetTop + 'px';
            card.style.left = placeholder.offsetLeft + 'px';
            card.style.width = placeholder.offsetWidth + 'px';
            card.style.height = placeholder.offsetHeight + 'px';

            btn.innerHTML = `<svg width="18" height="18" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.5" stroke-linecap="round" stroke-linejoin="round"><path d="M8 3H5a2 2 0 0 0-2 2v3m18 0V5a2 2 0 0 0-2-2h-3m0 18h3a2 2 0 0 0 2-2v-3M3 16v3a2 2 0 0 0 2 2h3"/></svg>`;

            setTimeout(() => {
                card.style.position = ''; card.style.top = ''; card.style.left = ''; 
                card.style.width = ''; card.style.height = ''; card.style.margin = ''; card.style.transition = '';
                if (placeholder) placeholder.remove();
                viewContent.style.overflow = 'auto'; 
                
                isTransitioning = false;
                forceCanvasRedraw(ch);
                if(canvas) canvas.style.opacity = '1';
                if(loader) loader.style.opacity = '0';
            }, 350);
        }
    };

    window.closeAllMaximized = function() {
        if(isTransitioning) return;
        document.querySelectorAll('.chart-card.is-maximized').forEach(card => {
            const ch = card.id.split('-')[1];
            toggleMaximize(ch);
        });
    };

    // --- EXACT PIXEL CALCULATIONS FOR SCROLLING ---
    function forceCanvasRedraw(ch) {
        if (channelConfigs[ch] && channelConfigs[ch].isSet && historyData[ch]) {
            const canvas = document.getElementById('canvas-' + ch);
            const container = document.getElementById('canvas-container-' + ch);
            const isMax = document.getElementById('card-' + ch).classList.contains('is-maximized');
            
            const dataArr = isMax ? historyData[ch] : historyData[ch].slice(-5);
            
            const pointsPerView = isMax ? 10 : 5;
            
            // --- FIX FOR CLIPPED RIGHT DATA POINT ---
            const padL = 80; const padR = 20; const innerPadX = 30; const innerPadRight = 40; 
            
            const visibleDataW = container.clientWidth - padL - padR - innerPadX - innerPadRight;
            const intervalW = visibleDataW / Math.max(pointsPerView - 1, 1);
            
            let reqWidth = container.clientWidth;
            
            if (isMax && dataArr.length > pointsPerView) {
                reqWidth = padL + innerPadX + ((dataArr.length - 1) * intervalW) + innerPadRight + padR;
            }

            const isAtEnd = container.scrollLeft + container.clientWidth >= container.scrollWidth - 20;

            if (Math.abs(canvas.width - reqWidth) > 1 || canvas.height !== container.clientHeight) {
                canvas.width = Math.max(container.clientWidth, reqWidth);
                if (isMax) { canvas.style.width = canvas.width + 'px'; } 
                else { canvas.style.width = '100%'; }
                
                canvas.height = container.clientHeight;
                canvas.style.height = canvas.height + 'px';
                
                if(isMax && isAtEnd) {
                    setTimeout(() => { container.scrollLeft = container.scrollWidth; }, 0);
                }
            }
            
            drawNativeChart(canvas.id, dataArr, channelConfigs[ch], intervalW);
        }
    }

    window.saveChannelConfig = function(ch) {
        let usl = parseFloat(document.getElementById('usl-' + ch).value);
        let lsl = parseFloat(document.getElementById('lsl-' + ch).value);
        let cust = document.getElementById('cust-' + ch).value;
        let item = document.getElementById('item-' + ch).value;
        let mach = document.getElementById('mach-' + ch).value;
        let ctype = document.getElementById('toggle-ctype-' + ch).dataset.val;
        
        channelConfigs[ch] = {
            isSet: true, usl: usl, lsl: lsl, cust: cust, item: item, mach: mach, ctype: ctype,
            animStart: performance.now(), shifted: false
        };

        if (cust) { document.getElementById('lbl-cust-' + ch).innerText = cust; document.getElementById('head-cust-' + ch).style.display = 'flex'; }
        if (item) { document.getElementById('lbl-item-' + ch).innerText = item; document.getElementById('head-item-' + ch).style.display = 'flex'; }
        if (mach) { document.getElementById('lbl-mach-' + ch).innerText = mach; document.getElementById('head-mach-' + ch).style.display = 'flex'; }
        
        document.getElementById('setup-' + ch).style.display = 'none';
        document.getElementById('canvas-container-' + ch).style.display = 'block';
    };

    function setFilter(channel) {
        currentFilter = channel;
        document.querySelectorAll('.filter-btn').forEach(btn => btn.classList.remove('active'));
        document.getElementById('btn-' + channel).classList.add('active');
        
        const rows = document.querySelectorAll('#tableBody tr');
        rows.forEach(row => { 
            if (currentFilter === 'All') {
                row.style.display = ''; row.querySelector('.sno').innerText = row.dataset.globalSno;
            } else if (row.dataset.channel === currentFilter) {
                row.style.display = ''; row.querySelector('.sno').innerText = row.dataset.channelSno;
            } else { row.style.display = 'none'; }
        });
    }

    function rebuildFilterBar() {
        const filterBar = document.getElementById('filterBar');
        filterBar.innerHTML = '<button class="filter-btn ' + (currentFilter === 'All' ? 'active' : '') + '" id="btn-All" onclick="setFilter(\'All\')">All Channels</button>';
        knownChannels.forEach(ch => {
            filterBar.innerHTML += `<button class="filter-btn ${currentFilter === ch ? 'active' : ''}" id="btn-${ch}" onclick="setFilter('${ch}')">CH ${ch}</button>`;
        });
    }

    // ==========================================
    // EXACT CANVAS GRAPH RENDERING (WITH FULL CLEAR LAST VALUE FIX)
    // ==========================================
    function drawNativeChart(canvasId, dataArrFull, limits, intervalW) {
        const canvas = document.getElementById(canvasId);
        if(!canvas) return;
        const ctx = canvas.getContext('2d');
        const w = canvas.width; const h = canvas.height;
        ctx.clearRect(0, 0, w, h);
        
        if(dataArrFull.length === 0) return;

        const container = canvas.parentElement;
        const isMax = canvas.closest('.chart-card').classList.contains('is-maximized');
        const scrollX = isMax ? container.scrollLeft : 0;

        let progress = Math.min((performance.now() - limits.animStart) / 500, 1);
        let ease = 1 - Math.pow(1 - progress, 4); 

        const currentMean = dataArrFull[dataArrFull.length - 1].mean;
        
        // --- FIX FOR RIGHT PAD CLIPPING ---
        const padL = 80; const padR = 20; const padT = 40; const padB = 55; 
        const innerPadX = 30; 
        const drawW = w - padL - padR; const drawH = h - padT - padB;
        
        const shiftX = limits.shifted && !isMax ? intervalW * (1 - ease) : 0; 

        const range = limits.usl - limits.lsl;
        const viewMax = limits.usl + (range * 0.2);
        const viewMin = limits.lsl - (range * 0.2);

        function getY(val) { return padT + drawH - ((val - viewMin) / (viewMax - viewMin)) * drawH; }
        const yUSL = getY(limits.usl); const yMean = getY(currentMean); const yLSL = getY(limits.lsl);

        let colorScrapBg = 'rgba(255, 235, 238, 0.4)'; let colorReworkBg = 'rgba(255, 250, 230, 0.5)'; let colorTolBg = 'rgba(232, 244, 253, 0.4)';    
        let colorScrapLine = '#ff3b30'; let colorReworkLine = '#ffcc00'; 
        let topBg, bottomBg, topLine, bottomLine;

        if (limits.ctype === 'Shaft') {
            topBg = colorReworkBg; bottomBg = colorScrapBg; topLine = colorReworkLine; bottomLine = colorScrapLine;
        } else {
            topBg = colorScrapBg; bottomBg = colorReworkBg; topLine = colorScrapLine; bottomLine = colorReworkLine;
        }

        // BACKGROUND COLOR ZONES (Now spans entirely to drawW)
        ctx.fillStyle = topBg;      ctx.fillRect(padL, padT, drawW, yUSL - padT);
        ctx.fillStyle = colorTolBg; ctx.fillRect(padL, yUSL, drawW, yLSL - yUSL); 
        ctx.fillStyle = bottomBg;   ctx.fillRect(padL, yLSL, drawW, (padT + drawH) - yLSL);

        // X-Axis (Bottom Line)
        ctx.beginPath(); ctx.strokeStyle = '#333333'; ctx.lineWidth = 2;
        ctx.moveTo(padL, padT + drawH); ctx.lineTo(padL + drawW, padT + drawH); 
        ctx.stroke();

        // VERTICAL GRID LINES
        ctx.strokeStyle = '#eeeeee'; ctx.setLineDash([5, 5]);
        for(let i=0; i<dataArrFull.length; i++) {
            let staticX = padL + innerPadX + (i * intervalW) + shiftX;
            ctx.beginPath(); ctx.moveTo(staticX, padT); ctx.lineTo(staticX, padT + drawH); ctx.stroke();
        }
        ctx.setLineDash([]); 

        // LIMIT LINES ACROSS GRAPH (Now spans entirely to drawW)
        ctx.beginPath(); ctx.strokeStyle = topLine; ctx.lineWidth = 1.5;
        ctx.moveTo(padL, yUSL); ctx.lineTo(padL + drawW, yUSL); ctx.stroke();
        ctx.beginPath(); ctx.strokeStyle = '#007aff'; ctx.lineWidth = 1.5;
        ctx.moveTo(padL, yMean); ctx.lineTo(padL + drawW, yMean); ctx.stroke();
        ctx.beginPath(); ctx.strokeStyle = bottomLine; ctx.lineWidth = 1.5;
        ctx.moveTo(padL, yLSL); ctx.lineTo(padL + drawW, yLSL); ctx.stroke();

        const drawCrispText = (text, x, y, align, color, size="14px", weight="600") => {
            ctx.textAlign = align; ctx.textBaseline = 'middle';
            ctx.font = `${weight} ${size} -apple-system, BlinkMacSystemFont, sans-serif`;
            ctx.lineJoin = 'round'; ctx.lineWidth = 3; ctx.strokeStyle = 'rgba(255, 255, 255, 0.9)'; 
            ctx.strokeText(text, x, y); ctx.fillStyle = color; ctx.fillText(text, x, y);   
        };

        ctx.save();
        ctx.beginPath();
        ctx.rect(padL, 0, w - padL, h);
        ctx.clip();

        // DATA LINE
        ctx.beginPath(); ctx.strokeStyle = '#00a651'; ctx.lineWidth = 3; ctx.lineJoin = 'round';
        for(let i=0; i<dataArrFull.length; i++) {
            let x = padL + innerPadX + (i * intervalW) + shiftX;
            let y = getY(dataArrFull[i].res);
            
            if (progress < 1 && i === dataArrFull.length - 1 && (!isMax || limits.shifted)) {
                let prevY = dataArrFull.length > 1 ? getY(dataArrFull[i-1].res) : y;
                y = prevY + (y - prevY) * ease;
            }
            if(i === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y);
        }
        ctx.stroke();

        // DATA POINTS
        for(let i=0; i<dataArrFull.length; i++) {
            let x = padL + innerPadX + (i * intervalW) + shiftX;
            let y = getY(dataArrFull[i].res);
            
            if (progress < 1 && i === dataArrFull.length - 1 && (!isMax || limits.shifted)) {
                let prevY = dataArrFull.length > 1 ? getY(dataArrFull[i-1].res) : y;
                y = prevY + (y - prevY) * ease;
                ctx.globalAlpha = ease; 
            } else { ctx.globalAlpha = 1; }

            ctx.beginPath(); ctx.fillStyle = '#00a651'; ctx.arc(x, y, 6, 0, 2 * Math.PI); ctx.fill();
            drawCrispText(dataArrFull[i].res.toFixed(4), x, y - 20, 'center', '#00a651', '15px', '700');
            drawCrispText(dataArrFull[i].sno, x, padT + drawH + 20, 'center', '#555555', '13px', '600');
        }
        
        ctx.restore(); 
        ctx.globalAlpha = 1;

        // --- STICKY Y-AXIS OVERLAY ---
        ctx.clearRect(scrollX, 0, padL, h); 
        ctx.fillStyle = '#ffffff'; 
        ctx.fillRect(scrollX, 0, padL, h);

        const stickyLineX = scrollX + padL;
        const stickyTextX = scrollX + padL - 10;

        ctx.beginPath(); ctx.strokeStyle = '#333333'; ctx.lineWidth = 2;
        ctx.moveTo(stickyLineX, padT); ctx.lineTo(stickyLineX, padT + drawH); ctx.stroke();

        drawCrispText(limits.usl.toFixed(3), stickyTextX, yUSL, 'right', '#333333', '14px', '600');
        drawCrispText(currentMean.toFixed(3), stickyTextX, yMean, 'right', '#007aff', '14px', '600');
        drawCrispText(limits.lsl.toFixed(3), stickyTextX, yLSL, 'right', '#333333', '14px', '600');

        if (progress < 1 && !isTransitioning) {
            requestAnimationFrame(() => drawNativeChart(canvasId, dataArrFull, limits, intervalW));
        }
    }

    function redrawAllCharts() {
        for (let ch in channelConfigs) {
            if (channelConfigs[ch].isSet && historyData[ch]) {
                forceCanvasRedraw(ch);
            }
        }
    }

    // ==========================================
    // FETCH LOOP
    // ==========================================
    setInterval(function() {
        fetch('/data?t=' + new Date().getTime())
        .then(response => response.text())
        .then(data => {
            data = data.trim();
            if(data && data.startsWith('*') && data.endsWith('#')) {
                if (data !== lastData) {
                    lastData = data;
                    
                    document.getElementById('statusText').innerText = "Data Streaming";
                    document.getElementById('statusDot').className = "dot streaming";
                    clearTimeout(streamTimeout);
                    streamTimeout = setTimeout(() => { 
                        document.getElementById('statusText').innerText = "Ready";
                        document.getElementById('statusDot').className = "dot ready";
                    }, 2500); 

                    let cleanData = data.substring(1, data.length - 1);
                    if(cleanData.length >= 53) {
                        let timeStr = cleanData.substring(0, 6);
                        let dateStr = cleanData.substring(7, 13);
                        let gaugeId = cleanData.substring(13, 16);
                        let channel = cleanData.substring(16, 18);
                        let offset  = cleanData.substring(18, 21);
                        
                        let rawMean   = cleanData.substring(21, 28);
                        let rawResult = cleanData.substring(30, 37);
                        let mean   = rawMean.substring(0, 3) + "." + rawMean.substring(3);
                        let result = rawResult.substring(0, 3) + "." + rawResult.substring(3);
                        let typeVal = cleanData.substring(37, 38); 
                        let userId  = cleanData.substring(48, 51);
                        let cncId   = cleanData.substring(51, 53);
                        let fmtTime = timeStr.substring(0,2) + ":" + timeStr.substring(2,4) + ":" + timeStr.substring(4,6);
                        let fmtDate = dateStr.substring(0,2) + "-" + dateStr.substring(2,4) + "-" + dateStr.substring(4,6);

                        let parsedMean = parseFloat(mean);
                        let resFloat = parseFloat(result);

                        if (!channelConfigs[channel]) {
                            channelConfigs[channel] = { 
                                isSet: false, usl: 0, lsl: 0, cust: "", item: "", mach: "", ctype: "",
                                animStart: performance.now(), shifted: false 
                            };
                            historyData[channel] = [];
                            knownChannels.push(channel); knownChannels.sort(); 
                            rebuildFilterBar(); createChartCard(channel, parsedMean);
                        }

                        if (!channelCompCounts[channel]) channelCompCounts[channel] = 0;
                        channelCompCounts[channel]++;
                        let displayCompId = String(channelCompCounts[channel]).padStart(4, '0');

                        globalSerialCount++;
                        if (!channelSerialCounts[channel]) channelSerialCounts[channel] = 0;
                        channelSerialCounts[channel]++;
                        
                        let currentGlobalSno = globalSerialCount;
                        let currentChannelSno = channelSerialCounts[channel];

                        let resObj = { res: resFloat, sno: currentChannelSno, mean: parsedMean, channel: channel };
                        
                        let shifted = false;
                        if(historyData[channel].length >= MAX_POINTS) {
                            historyData[channel].shift();
                            shifted = true;
                        }
                        historyData[channel].push(resObj);

                        channelConfigs[channel].animStart = performance.now();
                        channelConfigs[channel].shifted = shifted;

                        let latestEl = document.getElementById('latest-' + channel);
                        if(latestEl) latestEl.innerText = result;

                        if(!isTransitioning) forceCanvasRedraw(channel);

                        let rowClass = ""; let typeLabel = ""; let textClass = "";
                        if (typeVal === 'A') { typeLabel = "Accept"; rowClass = "row-accept"; textClass = "type-accept"; } 
                        else if (typeVal === 'B') { typeLabel = "Rework"; rowClass = "row-rework"; textClass = "type-rework"; } 
                        else if (typeVal === 'C') { typeLabel = "Reject"; rowClass = "row-reject"; textClass = "type-reject"; } 
                        else { typeLabel = typeVal; }

                        let tbody = document.getElementById('tableBody');
                        let tr = document.createElement('tr');
                        
                        tr.dataset.channel = channel;
                        tr.dataset.globalSno = currentGlobalSno;
                        tr.dataset.channelSno = currentChannelSno;
                        
                        if(rowClass !== "") { tr.className = rowClass; }
                        
                        let activeSnoToDisplay = (currentFilter === 'All') ? currentGlobalSno : currentChannelSno;
                        if (currentFilter !== 'All' && currentFilter !== channel) { tr.style.display = 'none'; }
                        
                        tr.innerHTML = `
                            <td class="sno">${activeSnoToDisplay}</td>
                            <td>${fmtTime}</td><td>${fmtDate}</td><td>${gaugeId}</td>
                            <td><strong>${channel}</strong></td><td>${offset}</td>
                            <td>${mean}</td><td>${result}</td>
                            <td class="${textClass}">${typeLabel}</td>
                            <td>${displayCompId}</td><td>${userId}</td><td>${cncId}</td>
                        `;
                        tbody.insertBefore(tr, tbody.firstChild);
                        if(tbody.children.length > 60) { tbody.removeChild(tbody.lastChild); }
                    }
                }
            }
        })
        .catch(err => console.log("Fetch error:", err));
    }, 1000); 
</script>
</body>
</html>
)rawliteral";

// =====================================================
// ROUTING HANDLERS
// =====================================================
void handleRoot() { server.send(200, "text/html", dashboardPage); }
void handleData() {
    server.sendHeader("Cache-Control", "no-cache, no-store, must-revalidate");
    server.sendHeader("Pragma", "no-cache");
    server.sendHeader("Expires", "-1");
    server.send(200, "text/plain", currentSensorData);
    currentSensorData = ""; 
}

// =====================================================
// SETUP & LOOP
// =====================================================
void setup() {
    Serial.begin(115200);
    Serial2.begin(9600, SERIAL_8N1, 16, 17); 
    delay(1000);

    WiFi.mode(WIFI_STA);
    if (!WiFi.config(local_IP, gateway, subnet, primaryDNS, secondaryDNS)) { Serial.println("STA Failed"); }

    WiFi.begin(ssid, password);
    Serial.print("Connecting to Wi-Fi");
    while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print(".");}

    server.on("/", handleRoot);
    server.on("/data", handleData); 
    server.begin();
}

void loop() {
    server.handleClient();
    while (Serial2.available()) {
        char c = Serial2.read();
        static String serialBuffer = "";
        serialBuffer += c;
        if (c == '#') {
            int startIdx = serialBuffer.indexOf('*');
            if (startIdx != -1) { currentSensorData = serialBuffer.substring(startIdx); } 
            serialBuffer = ""; 
        } else if (serialBuffer.length() > 100) { serialBuffer = ""; }
    }
}