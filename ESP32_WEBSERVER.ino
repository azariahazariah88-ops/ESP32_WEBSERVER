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
// HTML, CSS, AND JS (100% OFFLINE, PERFECT ALIGNMENT)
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

        input[type=number]::-webkit-inner-spin-button, 
        input[type=number]::-webkit-outer-spin-button { -webkit-appearance: none; margin: 0; }
        input[type=number] { -moz-appearance: textfield; }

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

        .glass-panel {
            flex-grow: 1; height: calc(100vh - 32px); background: rgba(255, 255, 255, 0.7);
            backdrop-filter: blur(25px) saturate(200%); -webkit-backdrop-filter: blur(25px) saturate(200%);
            border-radius: 24px; border: 1px solid rgba(255, 255, 255, 0.9);
            box-shadow: 0 10px 40px rgba(0, 0, 0, 0.06); display: flex; flex-direction: column; overflow: hidden;
            position: relative;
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

        .view-wrapper { position: relative; flex-grow: 1; overflow: hidden; }
        .view-content {
            position: absolute; top: 0; left: 0; right: 0; bottom: 0;
            padding: 20px 32px; display: flex; flex-direction: column;
            opacity: 0; visibility: hidden; transform: scale(0.97) translateY(20px);
            transition: opacity 0.4s ease, transform 0.5s cubic-bezier(0.16, 1, 0.3, 1), visibility 0.5s;
            overflow-y: auto; overflow-x: hidden; scrollbar-width: none; 
        }
        .view-content::-webkit-scrollbar { display: none; }
        .view-content.active { opacity: 1; visibility: visible; transform: scale(1) translateY(0); z-index: 5; }

        .chart-grid { display: grid; grid-template-columns: 1fr 1fr; gap: 20px; width: 100%; align-content: start; }
        
        #max-backdrop {
            position: absolute; top: 0; left: 0; width: 100%; height: 100%;
            background: rgba(0, 0, 0, 0.4); backdrop-filter: blur(8px); -webkit-backdrop-filter: blur(8px);
            z-index: 100; opacity: 0; pointer-events: none; transition: opacity 0.3s ease;
        }
        #max-backdrop.active { opacity: 1; pointer-events: auto; }

        .chart-card {
            background: #fff; border-radius: 12px; padding: 20px;
            box-shadow: 0 4px 15px rgba(0,0,0,0.03); border: 1px solid rgba(0,0,0,0.08);
            display: flex; flex-direction: column; z-index: 10; position: relative;
            min-width: 0; min-height: 0; 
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
        
        .edit-btn, .analyze-btn { display: none; } 
        .chart-card.is-maximized .edit-btn, .chart-card.is-maximized .analyze-btn { display: flex; } 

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

        .channel-setup {
            display: flex; flex-direction: column; align-items: center; justify-content: center;
            background: #fafafa; border-radius: 8px; border: 1px dashed #ccc; padding: 30px 20px; flex-grow: 1;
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

        .live-edit-panel {
            position: absolute; top: 70px; right: 20px; background: rgba(255, 255, 255, 0.95);
            backdrop-filter: blur(15px); border: 1px solid rgba(0,0,0,0.1); border-radius: 12px;
            padding: 15px; box-shadow: 0 10px 30px rgba(0,0,0,0.15); z-index: 50;
            display: flex; flex-direction: column; width: 250px; gap: 8px;
        }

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

        .subgroup-toggle {
            display: inline-flex; flex-direction: row; position: relative; background: rgba(0, 0, 0, 0.04); border-radius: 20px; padding: 4px;
            box-shadow: inset 0 2px 4px rgba(0,0,0,0.05), 0 1px 2px rgba(255,255,255,0.9); border: 1px solid rgba(255, 255, 255, 0.4); width: 140px; height: 32px;
        }
        .subgroup-lens {
            position: absolute; top: 3px; left: 4px; width: 44px; height: 24px; border-radius: 16px; background: rgba(245, 245, 247, 0.9);
            backdrop-filter: blur(15px); -webkit-backdrop-filter: blur(15px); box-shadow: 0 2px 8px rgba(0, 0, 0, 0.08), inset 0 2px 4px rgba(255, 255, 255, 0.8);
            border: 1px solid rgba(255, 255, 255, 0.6); transition: transform 0.2s cubic-bezier(0.4, 0.0, 0.2, 1); z-index: 0;
        }
        .subgroup-toggle[data-val="5"] .subgroup-lens { transform: translateX(0px); }
        .subgroup-toggle[data-val="10"] .subgroup-lens { transform: translateX(44px); }
        .subgroup-toggle[data-val="25"] .subgroup-lens { transform: translateX(88px); }

        /* --- THE NEW HARDWARE-ACCELERATED WRAPPER --- */
        .chart-body-wrapper {
            flex-grow: 1; width: 100%; height: 100%; position: relative; 
            overflow: hidden !important; 
            border: 1px solid transparent; 
        }
        .chart-card.is-maximized .chart-body-wrapper {
            overflow-x: auto !important; overflow-y: hidden !important; 
            border: none; border-radius: 8px; background: #fff; padding-right: 20px;
            padding-bottom: 40px; /* Space for scrollbar */
        }
        
        /* SLEEK, SLIM, NON-BLOCKING SCROLLBAR */
        .chart-body-wrapper::-webkit-scrollbar { height: 4px; }
        .chart-body-wrapper::-webkit-scrollbar-track { background: rgba(0, 0, 0, 0.02); margin-left: 90px; margin-right: 40px; border-radius: 10px; }
        .chart-body-wrapper::-webkit-scrollbar-thumb { background: rgba(0, 0, 0, 0.2); border-radius: 10px; }
        .chart-body-wrapper::-webkit-scrollbar-thumb:hover { background: rgba(0, 0, 0, 0.4); }

        .sync-width-container {
            display: flex; flex-direction: column; width: max-content; min-width: 100%; height: 100%;
        }

        /* --- SPLIT DUAL CANVAS LAYOUT --- */
        .canvas-flex-row {
            display: flex; position: relative; width: 100%; height: 260px; flex-shrink: 0;
        }
        .chart-card.is-maximized .canvas-flex-row {
            flex-grow: 1; height: 350px; min-height: 350px;
        }
        
        .y-axis-container {
            position: sticky; left: 0; width: 80px; min-width: 80px; height: 100%; 
            background: #fff; z-index: 10;
        }
        .data-axis-container {
            flex-grow: 1; height: 100%; position: relative; background: #fff;
        }

        canvas { display: block; height: 100%; width: 100%; }
        
        /* --- ULTRA-COMPACT DATA TABLE --- */
        .max-table-container { 
            display: none; width: max-content; flex-shrink: 0; background: #fff; margin-bottom: 22px;
        }
        .chart-card.is-maximized .max-table-container { display: block; }

        .max-data-table { 
            border-collapse: separate; border-spacing: 0; font-size: 13px; white-space: nowrap; 
            background: #fff; table-layout: fixed; border-top: 1px solid #dce0e4; margin: 0; padding: 0;
        }
        
        .max-data-table th, .max-data-table td { 
            border-right: 1px solid #dce0e4; border-bottom: 1px solid #dce0e4; 
            padding: 0; text-align: center; color: #333; height: 24px; background: #fff;
            box-sizing: border-box; 
        }
        .max-data-table th { background: #eef2f6; font-weight: 700; color: #1d1d1f; }
        
        /* Table Row Header permanently matches Y-axis width */
        .max-data-table .row-header { 
            background: #eef2f6; font-weight: 700; color: #1d1d1f; 
            position: sticky; left: 0; z-index: 10; border-right: 2px solid #cbd5e1; border-left: 1px solid #dce0e4;
            width: 80px; min-width: 80px; max-width: 80px; text-align: right; padding-right: 10px;
        }

        /* LOADING ANIMATION OVERLAY */
        .chart-loading {
            position: absolute; top: 0; left: 0; right: 0; bottom: 0; display: flex; justify-content: center; align-items: center;
            background: rgba(255, 255, 255, 0.95); color: #007aff; font-weight: 600; font-size: 15px; opacity: 0; pointer-events: none; transition: opacity 0.2s ease; z-index: 50; border-radius: 12px;
        }
        .chart-loading.active { opacity: 1; pointer-events: auto; }
        @keyframes spin { 100% { transform: rotate(360deg); } }

        .no-data-msg { width: 100%; text-align: center; font-size: 18px; color: #888; margin-top: 50px; grid-column: span 2; }

        /* --- MAIN LIVE TABLE --- */
        .filter-bar { padding: 0 0 15px 0; display: flex; gap: 10px; flex-shrink: 0; }
        .filter-btn { background: rgba(255, 255, 255, 0.5); border: 1px solid rgba(0,0,0,0.05); padding: 8px 20px; border-radius: 20px; font-size: 13px; font-weight: 600; cursor: pointer; }
        .filter-btn.active { background: #fff; color: #007aff; border: 1px solid #007aff; }
        
        .table-wrapper { flex-grow: 1; overflow-y: auto; scrollbar-width: none; -ms-overflow-style: none; }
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

        /* --- ANALYZE MODAL --- */
        .analyze-modal {
            position: absolute; top: 0; left: 0; right: 0; bottom: 0;
            background: #f8fafc; z-index: 2000; display: none;
            flex-direction: column; opacity: 0; transition: opacity 0.3s ease;
            overflow-y: auto; overflow-x: hidden; border-radius: 12px;
            scrollbar-width: none;
        }
        .analyze-modal::-webkit-scrollbar { display: none; }
        .analyze-modal.active { display: flex; opacity: 1; }
        .analyze-header {
            padding: 15px 20px; background: #fff; border-bottom: 1px solid #e2e8f0;
            display: flex; justify-content: space-between; align-items: center;
            position: sticky; top: 0; z-index: 10; box-shadow: 0 2px 4px rgba(0,0,0,0.02);
        }
        .analyze-header h3 { font-size: 20px; font-weight: 700; color: #1e293b; margin: 0; }
        .analyze-close-btn {
            background: #fff; border: 1px solid #cbd5e1; border-radius: 6px; padding: 6px 12px;
            font-weight: 600; color: #475569; cursor: pointer; transition: all 0.2s;
        }
        .analyze-close-btn:hover { background: #f1f5f9; color: #0f172a; }
        
        .analyze-content { padding: 20px; display: flex; flex-direction: column; gap: 20px; }
        
        .analyze-card {
            background: #fff; border-radius: 8px; border: 1px solid #e2e8f0;
            box-shadow: 0 4px 6px -1px rgba(0,0,0,0.05); padding: 15px; overflow-x: auto;
        }
        .analyze-card-title { font-size: 14px; font-weight: 700; color: #334155; margin-bottom: 12px; text-transform: uppercase; display: flex; justify-content: space-between;}
        
        .spc-grid { display: grid; grid-template-columns: repeat(5, 1fr); gap: 10px; }
        .spc-kpi { display: flex; flex-direction: column; background: #f8fafc; padding: 10px; border-radius: 6px; border: 1px solid #f1f5f9; }
        .spc-kpi-lbl { font-size: 11px; font-weight: 600; color: #64748b; }
        .spc-kpi-val { font-size: 16px; font-weight: 700; color: #0f172a; margin-top: 4px; }
        
        .analyze-table { width: 100%; border-collapse: collapse; font-size: 12px; min-width: 600px; }
        .analyze-table th, .analyze-table td { border: 1px solid #e2e8f0; padding: 8px; text-align: center; }
        .analyze-table th { background: #f1f5f9; font-weight: 600; color: #334155; }
        .analyze-table tr:nth-child(even) { background: #f8fafc; }
        
        .analyze-charts-row { display: flex; gap: 20px; flex-wrap: wrap; }
        .analyze-chart-box { flex: 1; min-width: 400px; background: #fff; border-radius: 8px; border: 1px solid #e2e8f0; padding: 10px; display: flex; flex-direction: column; }
        .analyze-chart-box canvas { width: 100%; height: 250px; flex-grow: 1; }
    </style>
</head>
<body>

<div class="sidebar">
    <div class="glass-toggle-container">
        <div class="active-lens" id="activeLens"></div>
        <button class="pill-btn active" id="btn-live" onclick="switchView('live')">Live<br>Data</button>
        <button class="pill-btn" id="btn-chart" onclick="switchView('chart')">Run<br>Chart</button>
    </div>
</div>

<div class="glass-panel">
    <div class="header">
        <h2>Airguage Data</h2>
        <div class="live-status" id="statusPill">
            <div class="dot ready" id="statusDot"></div>
            <span id="statusText">Ready</span>
        </div>
    </div>
    
    <div class="view-wrapper">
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

        <div class="view-content" id="view-chart">
            <div id="max-backdrop" onclick="closeAllMaximized()"></div>
            <div class="chart-grid" id="chartDashboard">
                <div class="no-data-msg" id="no-data-msg">Waiting for live data to arrive...</div>
            </div>
        </div>
    </div>
</div>

<script>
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

    let lastData = ""; let streamTimeout = null;
    let globalSerialCount = 0; 
    let channelSerialCounts = {}; 
    let channelCompCounts = {}; 
    let channelConfigs = {}; 
    let historyData = {};    
    
    const MAX_POINTS = 50; 
    let currentFilter = 'All'; let knownChannels = [];
    let isTransitioning = false; 
    let animationFrames = {};

    function animateNewData(ch) {
        const duration = 400; 
        const startTime = performance.now();
        const scrollArea = document.getElementById('scroll-area-' + ch);
        
        forceCanvasRedraw(ch, 0.0, true); 
        
        const startScroll = scrollArea ? scrollArea.scrollLeft : 0;
        const targetScroll = scrollArea ? scrollArea.scrollWidth : 0;
        const scrollChange = targetScroll - startScroll;

        if (animationFrames[ch]) cancelAnimationFrame(animationFrames[ch]);

        function step(currentTime) {
            const elapsed = currentTime - startTime;
            let progress = Math.min(elapsed / duration, 1);
            const ease = 1 - Math.pow(1 - progress, 3);
            
            forceCanvasRedraw(ch, ease, false); 
            
            if (scrollArea && scrollChange > 0) {
                scrollArea.scrollLeft = startScroll + (scrollChange * ease);
            }

            if (progress < 1) {
                animationFrames[ch] = requestAnimationFrame(step);
            }
        }
        animationFrames[ch] = requestAnimationFrame(step);
    }

    function rebuildFilterBar() {
        let bar = document.getElementById('filterBar');
        if(!bar) return;
        let html = `<button class="filter-btn ${currentFilter === 'All' ? 'active' : ''}" id="btn-All" onclick="setFilter('All')">All Channels</button>`;
        knownChannels.forEach(ch => {
            html += `<button class="filter-btn ${currentFilter === ch ? 'active' : ''}" id="btn-${ch}" onclick="setFilter('${ch}')">CH ${ch}</button>`;
        });
        bar.innerHTML = html;
    }

    window.setFilter = function(filterVal) {
        currentFilter = filterVal;
        rebuildFilterBar();
        let rows = document.getElementById('tableBody').querySelectorAll('tr');
        rows.forEach(tr => {
            if (filterVal === 'All' || tr.dataset.channel === filterVal) {
                tr.style.display = '';
                let snoCell = tr.querySelector('.sno');
                if (snoCell) {
                    snoCell.innerText = (filterVal === 'All') ? tr.dataset.globalSno : tr.dataset.channelSno;
                }
            } else {
                tr.style.display = 'none';
            }
        });
    };

    // Fail-safe resize observer
    const canvasObserver = new ResizeObserver(entries => {
        if (isTransitioning) return;
        window.requestAnimationFrame(() => {
            try {
                for (let entry of entries) {
                    const container = entry.target;
                    const canvas = container.querySelector('canvas');
                    if(!canvas) continue;
                    
                    const ch = canvas.id.split('-').pop();
                    if (channelConfigs[ch] && channelConfigs[ch].isSet && historyData[ch]) {
                        forceCanvasRedraw(ch);
                    }
                }
            } catch(e) { console.error(e); }
        });
    });

    // Failsafe Wrapper for Chart Card Creation
    function createChartCard(ch, meanVal) {
        try {
            const noDataMsg = document.getElementById('no-data-msg');
            if(noDataMsg) noDataMsg.style.display = 'none';
            
            const grid = document.getElementById('chartDashboard');
            if(!grid) return;
            
            const card = document.createElement('div');
            card.className = 'chart-card';
            card.id = 'card-' + ch;
            card.style.order = parseInt(ch, 10) || 0;
            
            let suggestUsl = (meanVal + 0.013).toFixed(3);
            let suggestLsl = (meanVal - 0.015).toFixed(3);

            card.innerHTML = `
                <div class="chart-loading" id="loading-${ch}">
                    <svg width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.5" stroke-linecap="round" stroke-linejoin="round" style="animation: spin 1s linear infinite; margin-right: 8px;">
                        <line x1="12" y1="2" x2="12" y2="6"></line><line x1="12" y1="18" x2="12" y2="22"></line>
                        <line x1="4.93" y1="4.93" x2="7.76" y2="7.76"></line><line x1="16.24" y1="16.24" x2="19.07" y2="19.07"></line>
                        <line x1="2" y1="12" x2="6" y2="12"></line><line x1="18" y1="12" x2="22" y2="12"></line>
                        <line x1="4.93" y1="19.07" x2="7.76" y2="16.24"></line><line x1="16.24" y1="7.76" x2="19.07" y2="4.93"></line>
                    </svg>
                    Resizing...
                </div>
                
                <div class="chart-header">
                    <div class="top-left-group">
                        <div class="header-tag-group"><div class="tag-dark">CH</div><div class="tag-light">${ch}</div></div>
                        <div class="latest-group"><div class="tag-green">Latest</div><div class="val-green" id="latest-${ch}">--.----</div></div>
                    </div>
                    <div style="display: flex; gap: 8px;">
                        <button class="analyze-btn max-btn" id="analyze-btn-${ch}" onclick="openAnalyzePage('${ch}')" title="Analyze SPC">
                            <svg width="18" height="18" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round">
                                <line x1="18" y1="20" x2="18" y2="10"></line>
                                <line x1="12" y1="20" x2="12" y2="4"></line>
                                <line x1="6" y1="20" x2="6" y2="14"></line>
                            </svg>
                        </button>
                        <button class="edit-btn" id="edit-btn-${ch}" onclick="toggleLiveEdit('${ch}')" title="Edit Parameters">
                            <svg width="18" height="18" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round">
                                <path d="M11 4H4a2 2 0 0 0-2 2v14a2 2 0 0 0 2 2h14a2 2 0 0 0 2-2v-7"></path>
                                <path d="M18.5 2.5a2.121 2.121 0 0 1 3 3L12 15l-4 1 1-4 9.5-9.5z"></path>
                            </svg>
                        </button>
                        <button class="max-btn" id="max-btn-${ch}" onclick="toggleMaximize('${ch}')">
                            <svg width="18" height="18" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.5" stroke-linecap="round" stroke-linejoin="round" id="max-icon-${ch}">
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
                        <div class="mini-toggle" id="live-toggle-ctype-${ch}" data-val="Hole">
                            <div class="mini-lens"></div>
                            <button class="mini-pill active" onclick="selectLiveType('${ch}', 'Hole')">Hole</button>
                            <button class="mini-pill" onclick="selectLiveType('${ch}', 'Shaft')">Shaft</button>
                        </div>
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

                <!-- UNIFIED SCROLL WRAPPER -->
                <div class="chart-body-wrapper" id="scroll-area-${ch}" style="display:none;">
                    <div class="sync-width-container" id="sync-width-${ch}" style="opacity: 1; transition: opacity 0.2s ease;">
                        
                        <!-- DUAL CANVAS ARCHITECTURE -->
                        <div class="canvas-flex-row" id="canvas-row-${ch}">
                            <div class="y-axis-container">
                                <canvas id="canvas-y-${ch}"></canvas>
                            </div>
                            <div class="data-axis-container">
                                <canvas id="canvas-data-${ch}"></canvas>
                            </div>
                        </div>
                        
                        <div class="max-table-container" id="table-container-${ch}">
                            <table class="max-data-table" id="max-table-${ch}"></table>
                        </div>
                    </div>
                </div>
                
                <div id="analyze-modal-${ch}" class="analyze-modal">
                    <div class="analyze-header">
                        <div style="display: flex; align-items: center; gap: 15px;">
                            <h3>📊 SPC Analysis - CH ${ch}</h3>
                        </div>
                        <button class="analyze-close-btn" onclick="closeAnalyzePage('${ch}')">Close</button>
                    </div>
                    <div class="analyze-content" id="analyze-content-${ch}">
                        <!-- Content generated dynamically -->
                    </div>
                </div>
            `;
            
            grid.appendChild(card);
            
            const cCont = card.querySelector('.canvas-flex-row');
            if(cCont) canvasObserver.observe(cCont);
            
        } catch(e) {
            console.error("Failed to render Chart Card:", e);
        }
    }

    window.selectLiveType = function(ch, type) {
        const container = document.getElementById('live-toggle-ctype-' + ch);
        container.dataset.val = type;
        const btns = container.querySelectorAll('.mini-pill');
        if (type === 'Hole') { btns[0].classList.add('active'); btns[1].classList.remove('active'); } 
        else { btns[0].classList.remove('active'); btns[1].classList.add('active'); }
    };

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
            selectLiveType(ch, channelConfigs[ch].ctype || 'Hole');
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
        const ctype = document.getElementById('live-toggle-ctype-' + ch).dataset.val;

        channelConfigs[ch].cust = cust;
        channelConfigs[ch].item = item;
        channelConfigs[ch].mach = mach;
        channelConfigs[ch].usl = usl;
        channelConfigs[ch].lsl = lsl;
        channelConfigs[ch].ctype = ctype;



        document.getElementById('live-edit-' + ch).style.display = 'none';
        forceCanvasRedraw(ch);
    };

    window.saveChannelConfig = function(ch) {
        const cust = document.getElementById('cust-' + ch).value;
        const item = document.getElementById('item-' + ch).value;
        const mach = document.getElementById('mach-' + ch).value;
        const usl = parseFloat(document.getElementById('usl-' + ch).value);
        const lsl = parseFloat(document.getElementById('lsl-' + ch).value);
        const ctype = document.getElementById('toggle-ctype-' + ch).dataset.val;

        if (isNaN(usl) || isNaN(lsl)) {
            alert("Please enter valid numeric values for USL and LSL.");
            return;
        }

        channelConfigs[ch].cust = cust;
        channelConfigs[ch].item = item;
        channelConfigs[ch].mach = mach;
        channelConfigs[ch].usl = usl;
        channelConfigs[ch].lsl = lsl;
        channelConfigs[ch].ctype = ctype;
        channelConfigs[ch].isSet = true;



        document.getElementById('setup-' + ch).style.display = 'none';
        document.getElementById('scroll-area-' + ch).style.display = 'block';

        forceCanvasRedraw(ch);
    };

    // --- SMOOTH & SAFE JAVASCRIPT MAXIMIZE ANIMATION ---
    window.toggleMaximize = function(ch) {
        if (isTransitioning) return;
        isTransitioning = true;
        
        try {
            const card = document.getElementById('card-' + ch);
            const icon = document.getElementById('max-icon-' + ch);
            const backdrop = document.getElementById('max-backdrop');
            const viewContent = document.getElementById('view-chart');
            const editPanel = document.getElementById('live-edit-' + ch);
            const loader = document.getElementById('loading-' + ch);
            const isMaximized = card.classList.contains('is-maximized');

            if (!isMaximized) {
                closeAllMaximized();

                if(loader) loader.classList.add('active');

                const startTop = card.offsetTop; 
                const startLeft = card.offsetLeft;
                const startWidth = card.offsetWidth; 
                const startHeight = card.offsetHeight;

                const placeholder = document.createElement('div');
                placeholder.id = 'placeholder-' + ch; 
                placeholder.className = 'chart-card-placeholder';
                placeholder.style.width = startWidth + 'px'; 
                placeholder.style.height = startHeight + 'px';
                placeholder.style.order = card.style.order;
                card.parentNode.insertBefore(placeholder, card);

                card.style.position = 'absolute'; 
                card.style.top = startTop + 'px'; 
                card.style.left = startLeft + 'px';
                card.style.width = startWidth + 'px'; 
                card.style.height = startHeight + 'px';
                card.style.margin = '0'; 
                card.style.transition = 'none';

                card.offsetHeight; // Reflow

                card.classList.add('is-maximized');
                card.style.transition = 'all 0.5s cubic-bezier(0.2, 0.8, 0.2, 1)';
                backdrop.classList.add('active');
                
                card.style.top = (viewContent.scrollTop + 20) + 'px';
                card.style.left = '20px';
                card.style.width = (viewContent.clientWidth - 40) + 'px';
                card.style.height = (viewContent.clientHeight - 40) + 'px';

                viewContent.style.overflow = 'hidden'; 
                icon.innerHTML = `<path d="M8 3v3a2 2 0 0 1-2 2H3m18 0h-3a2 2 0 0 1-2-2V3m0 18v-3a2 2 0 0 1 2-2h3M3 16h3a2 2 0 0 0 2 2h3"/>`;

                setTimeout(() => { 
                    try {
                        forceCanvasRedraw(ch);
                        setTimeout(() => {
                            const scrollArea = document.getElementById('scroll-area-' + ch);
                            if(scrollArea) scrollArea.scrollLeft = scrollArea.scrollWidth;
                        }, 10);
                    } finally {
                        if(loader) loader.classList.remove('active');
                        isTransitioning = false; 
                    }
                }, 550);

            } else {
                if(editPanel) editPanel.style.display = 'none';
                if(loader) loader.classList.add('active');

                const placeholder = document.getElementById('placeholder-' + ch);
                backdrop.classList.remove('active');
                card.classList.remove('is-maximized');
                
                card.style.transition = 'all 0.35s cubic-bezier(0.25, 1, 0.5, 1)';
                
                let pTop = 0, pLeft = 0, pWidth = 400, pHeight = 300;
                if (placeholder) {
                    pTop = placeholder.offsetTop; pLeft = placeholder.offsetLeft;
                    pWidth = placeholder.offsetWidth; pHeight = placeholder.offsetHeight;
                }
                
                card.style.top = pTop + 'px'; card.style.left = pLeft + 'px';
                card.style.width = pWidth + 'px'; card.style.height = pHeight + 'px';

                icon.innerHTML = `<path d="M8 3H5a2 2 0 0 0-2 2v3m18 0V5a2 2 0 0 0-2-2h-3m0 18h3a2 2 0 0 0 2-2v-3M3 16v3a2 2 0 0 0 2 2h3"/>`;

                setTimeout(() => {
                    try {
                        card.style.position = ''; card.style.top = ''; card.style.left = ''; 
                        card.style.width = ''; card.style.height = ''; card.style.margin = ''; card.style.transition = '';
                        if (placeholder) placeholder.remove();
                        viewContent.style.overflow = 'auto'; 
                        
                        forceCanvasRedraw(ch);
                        setTimeout(() => {
                            const scrollArea = document.getElementById('scroll-area-' + ch);
                            if(scrollArea) scrollArea.scrollLeft = scrollArea.scrollWidth;
                        }, 10);
                    } finally {
                        if(loader) loader.classList.remove('active');
                        isTransitioning = false;
                    }
                }, 400);
            }
        } catch(e) {
            console.error(e);
            isTransitioning = false;
        }
    };

    window.closeAllMaximized = function() {
        if(isTransitioning) return;
        document.querySelectorAll('.chart-card.is-maximized').forEach(card => {
            const ch = card.id.split('-')[1];
            toggleMaximize(ch);
        });
    };

    // --- ZERO-LAG MATHEMATICAL REDRAW ---
    function forceCanvasRedraw(ch, animProgress = 1.0, rebuildTable = true) {
        try {
            if (!channelConfigs[ch] || !channelConfigs[ch].isSet || !historyData[ch]) return;
            
            const card = document.getElementById('card-' + ch);
            const yCanvas = document.getElementById('canvas-y-' + ch);
            const dataCanvas = document.getElementById('canvas-data-' + ch);
            const rowCont = document.getElementById('canvas-row-' + ch);
            const scrollArea = document.getElementById('scroll-area-' + ch);
            const syncWidthCont = document.getElementById('sync-width-' + ch);
            
            if(!card || !yCanvas || !dataCanvas || !rowCont || !scrollArea || !syncWidthCont) return;
            
            const isMax = card.classList.contains('is-maximized');
            
            syncWidthCont.style.width = '100%';
            const viewW = scrollArea.clientWidth;
            if(viewW < 50) return; 
            
            const dataArr = isMax ? historyData[ch] : historyData[ch].slice(-5);
            const pointsPerView = isMax ? 10 : 5;
            const totalCols = Math.max(pointsPerView, dataArr.length);
            
            const padL = 80; 
            const rightPad = 0; 
            const paddingSideSpace = isMax ? 40 : 0; 
            
            const visibleDataW = viewW - paddingSideSpace - padL - rightPad;
            const intervalW = Math.max(visibleDataW / Math.max(pointsPerView - 1, 1), 60); 
            
            let dataReqWidth = totalCols * intervalW;

            const h = rowCont.clientHeight || 260;

            yCanvas.width = padL; 
            yCanvas.height = h;
            yCanvas.style.width = padL + 'px';
            yCanvas.style.height = h + 'px';

            dataCanvas.width = dataReqWidth; 
            dataCanvas.height = h;
            dataCanvas.style.width = dataReqWidth + 'px';
            dataCanvas.style.height = h + 'px';

            syncWidthCont.style.width = (padL + dataReqWidth + rightPad) + 'px';

            drawYAxisNative(yCanvas.id, channelConfigs[ch], dataArr);
            drawDataNative(dataCanvas.id, dataArr, channelConfigs[ch], intervalW, totalCols, isMax, animProgress);

            if (isMax && rebuildTable) {
                const maxTable = document.getElementById('max-table-' + ch);
                if (maxTable) {
                    maxTable.style.width = (padL + dataReqWidth) + 'px';
                    
                    let thHTML = '', rHTML = '', tHTML = '', dHTML = '', oHTML = '';
                    let colWidth = intervalW + 'px';
                    let inlineStyle = `style="width:${colWidth}; min-width:${colWidth}; max-width:${colWidth}; box-sizing:border-box;"`;

                    for(let i=0; i<totalCols; i++) {
                        if (i < dataArr.length) {
                            let d = dataArr[i];
                            thHTML += `<th ${inlineStyle}>${d.sno}</th>`;
                            rHTML += `<td ${inlineStyle}>${d.res.toFixed(4)}</td>`;
                            tHTML += `<td ${inlineStyle}>${d.time}</td>`;
                            dHTML += `<td ${inlineStyle}>${d.date}</td>`;
                            oHTML += `<td ${inlineStyle}>${d.offset}</td>`;
                        } else {
                            thHTML += `<th ${inlineStyle}>${i+1}</th>`;
                            rHTML += `<td ${inlineStyle}>-</td>`;
                            tHTML += `<td ${inlineStyle}>-</td>`;
                            dHTML += `<td ${inlineStyle}>-</td>`;
                            oHTML += `<td ${inlineStyle}>-</td>`;
                        }
                    }

                    let headerStyle = `style="width:${padL}px; min-width:${padL}px; max-width:${padL}px; box-sizing:border-box; left:0; position:sticky; z-index:10; background:#fff; border-right:1px solid #dce0e4;"`;

                    maxTable.innerHTML = `
                        <tr><th class="row-header" ${headerStyle}>S.No</th>${thHTML}</tr>
                        <tr><td class="row-header" ${headerStyle}>Reading</td>${rHTML}</tr>
                        <tr><td class="row-header" ${headerStyle}>Time</td>${tHTML}</tr>
                        <tr><td class="row-header" ${headerStyle}>Date</td>${dHTML}</tr>
                        <tr><td class="row-header" ${headerStyle}>Offset</td>${oHTML}</tr>
                    `;
                }
            }
        } catch(e) {
            console.error("Redraw Error:", e);
        }
    }

    // --- DRAW FIXED Y-AXIS (EXCESS REMOVED FOR PERFECT 'L') ---
    function drawYAxisNative(canvasId, limits, dataArrFull) {
        const canvas = document.getElementById(canvasId);
        const ctx = canvas.getContext('2d');
        const w = canvas.width; const h = canvas.height;
        ctx.clearRect(0,0,w,h);
        ctx.fillStyle = '#ffffff'; ctx.fillRect(0,0,w,h);

        const currentMean = dataArrFull.length > 0 ? dataArrFull[dataArrFull.length - 1].mean : 0;
        const padT = 40; const padB = 55;
        const drawH = h - padT - padB;

        const range = limits.usl - limits.lsl;
        const viewMax = limits.usl + (range * 0.2);
        const viewMin = limits.lsl - (range * 0.2);
        function getY(val) { return padT + drawH - ((val - viewMin) / (viewMax - viewMin)) * drawH; }

        const yUSL = getY(limits.usl); const yMean = getY(currentMean); const yLSL = getY(limits.lsl);

        // PERFECT L-SHAPE VERTICAL LINE
        ctx.beginPath(); ctx.strokeStyle = '#333333'; ctx.lineWidth = 2;
        ctx.moveTo(w - 1, padT - 10); ctx.lineTo(w - 1, padT + drawH);
        ctx.stroke();

        ctx.textAlign = 'right'; ctx.textBaseline = 'middle';
        ctx.font = `600 14px -apple-system, BlinkMacSystemFont, sans-serif`;
        
        ctx.fillStyle = '#333333'; ctx.fillText(limits.usl.toFixed(3), w - 10, yUSL);
        ctx.fillStyle = '#007aff'; ctx.fillText(currentMean.toFixed(3), w - 10, yMean);
        ctx.fillStyle = '#333333'; ctx.fillText(limits.lsl.toFixed(3), w - 10, yLSL);
    }

    // --- DRAW SCROLLING DATA ---
    function drawDataNative(canvasId, dataArrFull, limits, intervalW, totalCols, isMax, animProgress = 1.0) {
        const canvas = document.getElementById(canvasId);
        const ctx = canvas.getContext('2d');
        const w = canvas.width; const h = canvas.height;
        ctx.clearRect(0,0,w,h);

        const currentMean = dataArrFull.length > 0 ? dataArrFull[dataArrFull.length - 1].mean : 0;
        const padT = 40; const padB = 55;
        const drawH = h - padT - padB;

        const range = limits.usl - limits.lsl;
        const viewMax = limits.usl + (range * 0.2);
        const viewMin = limits.lsl - (range * 0.2);
        function getY(val) { return padT + drawH - ((val - viewMin) / (viewMax - viewMin)) * drawH; }

        const yUSL = getY(limits.usl); const yMean = getY(currentMean); const yLSL = getY(limits.lsl);

        let topBg, botBg;
        if (limits.ctype === 'Shaft') {
            topBg = 'rgba(255, 204, 0, 0.04)'; // Orange
            botBg = 'rgba(255, 59, 48, 0.04)'; // Red
        } else {
            topBg = 'rgba(255, 59, 48, 0.04)'; // Red
            botBg = 'rgba(255, 204, 0, 0.04)'; // Orange
        }
        let midBg = 'rgba(0, 122, 255, 0.04)'; // Blue

        ctx.fillStyle = topBg; ctx.fillRect(0, padT, w, yUSL - padT);
        ctx.fillStyle = midBg; ctx.fillRect(0, yUSL, w, yLSL - yUSL);
        ctx.fillStyle = botBg; ctx.fillRect(0, yLSL, w, (padT + drawH) - yLSL);

        let topLine = limits.ctype === 'Shaft' ? '#ffcc00' : '#ff3b30';
        let bottomLine = limits.ctype === 'Shaft' ? '#ff3b30' : '#ffcc00';

        // PERFECT L-SHAPE HORIZONTAL LINE
        ctx.beginPath(); ctx.strokeStyle = '#333333'; ctx.lineWidth = 2;
        ctx.moveTo(0, padT + drawH); ctx.lineTo(w, padT + drawH);
        ctx.stroke();

        ctx.strokeStyle = '#eeeeee'; ctx.setLineDash([5, 5]);
        for(let i=0; i<=totalCols; i++) {
            let staticX = (i * intervalW);
            ctx.beginPath(); ctx.moveTo(staticX, padT); ctx.lineTo(staticX, padT + drawH); ctx.stroke();
        }
        ctx.setLineDash([]);

        ctx.beginPath(); ctx.strokeStyle = topLine; ctx.lineWidth = 1.5;
        ctx.moveTo(0, yUSL); ctx.lineTo(w, yUSL); ctx.stroke();
        ctx.beginPath(); ctx.strokeStyle = '#007aff'; ctx.lineWidth = 1.5;
        ctx.moveTo(0, yMean); ctx.lineTo(w, yMean); ctx.stroke();
        ctx.beginPath(); ctx.strokeStyle = bottomLine; ctx.lineWidth = 1.5;
        ctx.moveTo(0, yLSL); ctx.lineTo(w, yLSL); ctx.stroke();

        const drawCrispText = (text, x, y, color, size="13px", weight="600") => {
            ctx.textAlign = 'center'; ctx.textBaseline = 'middle';
            ctx.font = `${weight} ${size} -apple-system, BlinkMacSystemFont, sans-serif`;
            if (color === '#00a651') ctx.font = `700 15px -apple-system, BlinkMacSystemFont, sans-serif`;
            ctx.lineJoin = 'round'; ctx.lineWidth = 3; ctx.strokeStyle = 'rgba(255, 255, 255, 0.9)';
            ctx.strokeText(text, x, y); ctx.fillStyle = color; ctx.fillText(text, x, y);
        };

        if(dataArrFull.length > 0) {
            ctx.beginPath(); ctx.strokeStyle = '#00a651'; ctx.lineWidth = 3; ctx.lineJoin = 'round';
            for(let i=0; i<dataArrFull.length; i++) {
                let x = (i * intervalW) + (intervalW / 2);
                let y = getY(dataArrFull[i].res);
                
                let isLastPoint = (i === dataArrFull.length - 1) && dataArrFull.length > 1;
                if (isLastPoint && animProgress < 1.0) {
                    let prevX = ((i-1) * intervalW) + (intervalW / 2);
                    let prevY = getY(dataArrFull[i-1].res);
                    x = prevX + (x - prevX) * animProgress;
                    y = prevY + (y - prevY) * animProgress;
                }

                if(i === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y);
            }
            ctx.stroke();

            for(let i=0; i<totalCols; i++) {
                let x = (i * intervalW) + (intervalW / 2);
                if (i < dataArrFull.length) {
                    let y = getY(dataArrFull[i].res);
                    let isLastPoint = (i === dataArrFull.length - 1) && dataArrFull.length > 1;
                    
                    let drawX = x;
                    let drawY = y;
                    
                    if (isLastPoint && animProgress < 1.0) {
                        let prevX = ((i-1) * intervalW) + (intervalW / 2);
                        let prevY = getY(dataArrFull[i-1].res);
                        drawX = prevX + (x - prevX) * animProgress;
                        drawY = prevY + (y - prevY) * animProgress;
                    }

                    ctx.beginPath(); ctx.fillStyle = '#00a651'; ctx.arc(drawX, drawY, 6, 0, 2 * Math.PI); ctx.fill();
                    
                    ctx.globalAlpha = isLastPoint ? Math.max(0, (animProgress - 0.2) * 1.25) : 1.0;
                    drawCrispText(dataArrFull[i].res.toFixed(4), drawX, drawY - 20, '#00a651');
                    
                    ctx.globalAlpha = isLastPoint ? animProgress : 1.0;
                    drawCrispText(dataArrFull[i].sno, x, padT + drawH + 20, '#555555');
                    ctx.globalAlpha = 1.0;
                } else {
                    drawCrispText((i+1).toString(), x, padT + drawH + 20, '#999999');
                }
            }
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
    // SPC ANALYSIS LOGIC
    // ==========================================
    const spcConstants = {
        2:  {d2: 1.128, A2: 1.880, D3: 0.000, D4: 3.268},
        3:  {d2: 1.693, A2: 1.023, D3: 0.000, D4: 2.574},
        4:  {d2: 2.059, A2: 0.729, D3: 0.000, D4: 2.282},
        5:  {d2: 2.326, A2: 0.577, D3: 0.000, D4: 2.114},
        10: {d2: 3.078, A2: 0.308, D3: 0.223, D4: 1.777},
        25: {d2: 3.931, A2: 0.153, D3: 0.459, D4: 1.541}
    };

    function calculateSPC(values, n = 5, usl = 0, lsl = 0) {
        if (!values || values.length < n) return null;
        
        let subgroups = [];
        for (let i = 0; i <= values.length - n; i += n) {
            subgroups.push(values.slice(i, i + n));
        }
        if (subgroups.length === 0) return null;

        let xbars = [];
        let ranges = [];
        
        subgroups.forEach(group => {
            let sum = 0;
            let min = group[0];
            let max = group[0];
            group.forEach(val => {
                sum += val;
                if (val < min) min = val;
                if (val > max) max = val;
            });
            xbars.push(sum / n);
            ranges.push(max - min);
        });

        let xbarbar = xbars.reduce((a,b) => a+b, 0) / xbars.length;
        let rbar = ranges.reduce((a,b) => a+b, 0) / ranges.length;

        const c = spcConstants[n] || spcConstants[5];
        let ucl_x = xbarbar + c.A2 * rbar;
        let lcl_x = xbarbar - c.A2 * rbar;
        let ucl_r = c.D4 * rbar;
        let lcl_r = c.D3 * rbar;
        
        let sigma = rbar / c.d2;
        
        let cp = null, cpk = null;
        if (usl !== lsl && sigma > 0) {
            cp = (usl - lsl) / (6 * sigma);
            let cpk_u = (usl - xbarbar) / (3 * sigma);
            let cpk_l = (xbarbar - lsl) / (3 * sigma);
            cpk = Math.min(cpk_u, cpk_l);
        }

        let totalSum = 0;
        values.forEach(v => totalSum += v);
        let overallMean = totalSum / values.length;
        
        let varianceSum = 0;
        values.forEach(v => { varianceSum += Math.pow(v - overallMean, 2); });
        let stdDev = Math.sqrt(varianceSum / (values.length - 1));
        
        let pp = null, ppk = null;
        if (usl !== lsl && stdDev > 0) {
            pp = (usl - lsl) / (6 * stdDev);
            let ppk_u = (usl - overallMean) / (3 * stdDev);
            let ppk_l = (overallMean - lsl) / (3 * stdDev);
            ppk = Math.min(ppk_u, ppk_l);
        }

        return {
            xbars, ranges, xbarbar, rbar, 
            ucl_x, lcl_x, ucl_r, lcl_r, 
            sigma, cp, cpk, stdDev, pp, ppk
        };
    }

    window.selectSubgroupN = function(ch, n) {
        if (!window.currentAnalyzeN) window.currentAnalyzeN = {};
        window.currentAnalyzeN[ch] = n;
        openAnalyzePage(ch);
    };

    window.openAnalyzePage = function(ch) {
        if (isTransitioning) return;
        
        const modal = document.getElementById('analyze-modal-' + ch);
        const content = document.getElementById('analyze-content-' + ch);
        if (!modal || !content) return;
        
        const config = channelConfigs[ch];
        const dataArrFull = historyData[ch];
        if (!config || !config.isSet || !dataArrFull || dataArrFull.length === 0) {
            alert("No data or configuration available for this channel.");
            return;
        }

        const values = dataArrFull.map(d => d.res);
        const n = window.currentAnalyzeN && window.currentAnalyzeN[ch] ? window.currentAnalyzeN[ch] : 5; 
        const spc = calculateSPC(values, n, config.usl, config.lsl);
        
        if (!spc) {
            content.innerHTML = `<div style="padding: 20px; color: #dc2626; font-weight: 600;">Not enough data to perform SPC analysis for Subgroup N=${n} (minimum ${n} points required). You only have ${values.length}.</div>`;
            modal.classList.add('active');
            return;
        }

        let html = `
            <div class="analyze-card">
                <div class="analyze-card-title"><span>Process Information</span> <span>CH ${ch}</span></div>
                <div style="display:flex; justify-content:space-between; font-size:13px; color:#334155; padding: 5px 0;">
                    <div><b>Customer:</b> ${config.cust || '--'}</div>
                    <div><b>Item:</b> ${config.item || '--'}</div>
                    <div><b>Machine:</b> ${config.mach || '--'}</div>
                    <div><b>USL:</b> ${config.usl.toFixed(4)}</div>
                    <div><b>LSL:</b> ${config.lsl.toFixed(4)}</div>
                </div>
            </div>
            
            <div class="analyze-card">
                <div class="analyze-card-title">Process Capability</div>
                <div class="spc-grid">
                    <div class="spc-kpi"><span class="spc-kpi-lbl">Cp</span><span class="spc-kpi-val">${spc.cp ? spc.cp.toFixed(3) : '--'}</span></div>
                    <div class="spc-kpi"><span class="spc-kpi-lbl">Cpk</span><span class="spc-kpi-val ${spc.cpk < 1 ? 'red' : (spc.cpk >= 1.33 ? 'green' : 'orange')}">${spc.cpk ? spc.cpk.toFixed(3) : '--'}</span></div>
                    <div class="spc-kpi"><span class="spc-kpi-lbl">Pp</span><span class="spc-kpi-val">${spc.pp ? spc.pp.toFixed(3) : '--'}</span></div>
                    <div class="spc-kpi"><span class="spc-kpi-lbl">Ppk</span><span class="spc-kpi-val">${spc.ppk ? spc.ppk.toFixed(3) : '--'}</span></div>
                    <div class="spc-kpi"><span class="spc-kpi-lbl">Est. Sigma (σ)</span><span class="spc-kpi-val">${spc.sigma.toFixed(5)}</span></div>
                </div>
            </div>
            
            <div class="analyze-card">
                <div class="analyze-card-title" style="display:flex; align-items:center; justify-content:space-between; margin-bottom:15px;">
                    <span>Data Collection</span>
                    <div style="display:flex; align-items:center; gap:10px;">
                        <span style="font-size:12px; font-weight:600; color:#64748b; text-transform:none;">Subgroup Size (n)</span>
                        <div class="subgroup-toggle" data-val="${n}">
                            <div class="subgroup-lens"></div>
                            <button class="mini-pill ${n===5 ? 'active' : ''}" onclick="selectSubgroupN('${ch}', 5)">5</button>
                            <button class="mini-pill ${n===10 ? 'active' : ''}" onclick="selectSubgroupN('${ch}', 10)">10</button>
                            <button class="mini-pill ${n===25 ? 'active' : ''}" onclick="selectSubgroupN('${ch}', 25)">25</button>
                        </div>
                    </div>
                </div>
                <div style="overflow-x:auto;">
                    <table class="analyze-table">
                        <thead>
                            <tr>
                                <th>Group</th>
                                ${Array.from({length: n}, (_, i) => `<th>X${i+1}</th>`).join('')}
                                <th>Mean (X̄)</th>
                                <th>Range (R)</th>
                            </tr>
                        </thead>
                        <tbody>
                            ${spc.xbars.map((xbar, i) => {
                                let rowVals = values.slice(i*n, i*n + n);
                                let cells = rowVals.map(v => `<td>${v.toFixed(4)}</td>`).join('');
                                for(let j=rowVals.length; j<n; j++) cells += `<td>-</td>`;
                                
                                return `<tr>
                                    <td><b>${i+1}</b></td>
                                    ${cells}
                                    <td style="background:#f1f5f9; font-weight:bold;">${xbar.toFixed(4)}</td>
                                    <td style="background:#f1f5f9; font-weight:bold;">${spc.ranges[i].toFixed(4)}</td>
                                </tr>`;
                            }).join('')}
                        </tbody>
                    </table>
                </div>
            </div>
            
            <div class="analyze-charts-row">
                <div class="analyze-chart-box">
                    <div class="analyze-card-title">X-Bar Chart (Mean)</div>
                    <canvas id="canvas-xbar-${ch}"></canvas>
                </div>
                <div class="analyze-chart-box">
                    <div class="analyze-card-title">R-Bar Chart (Range)</div>
                    <canvas id="canvas-rbar-${ch}"></canvas>
                </div>
            </div>
        `;
        
        content.innerHTML = html;
        modal.classList.add('active');
        
        setTimeout(() => {
            drawSPCChart('canvas-xbar-' + ch, spc.xbars, spc.xbarbar, spc.ucl_x, spc.lcl_x, 'X-Bar');
            drawSPCChart('canvas-rbar-' + ch, spc.ranges, spc.rbar, spc.ucl_r, spc.lcl_r, 'R-Bar');
        }, 150);
    };

    window.closeAnalyzePage = function(ch) {
        const modal = document.getElementById('analyze-modal-' + ch);
        if (modal) modal.classList.remove('active');
    };

    function drawSPCChart(canvasId, data, center, ucl, lcl, label) {
        const canvas = document.getElementById(canvasId);
        if (!canvas) return;
        const ctx = canvas.getContext('2d');
        const rect = canvas.getBoundingClientRect();
        canvas.width = rect.width * 2;
        canvas.height = rect.height * 2;
        ctx.scale(2, 2);
        const w = rect.width;
        const h = rect.height;
        
        ctx.clearRect(0,0,w,h);
        
        const padT = 30, padB = 30, padL = 50, padR = 20;
        const drawW = w - padL - padR;
        const drawH = h - padT - padB;
        
        let min = Math.min(...data, lcl || center);
        let max = Math.max(...data, ucl || center);
        let range = max - min;
        if (range === 0) range = 0.1;
        min -= range * 0.1;
        max += range * 0.1;
        
        const getY = (val) => padT + drawH - ((val - min) / (max - min)) * drawH;
        const getX = (idx) => padL + (idx + 0.5) * (drawW / data.length);
        
        ctx.fillStyle = '#f8fafc'; ctx.fillRect(padL, padT, drawW, drawH);
        ctx.strokeStyle = '#e2e8f0'; ctx.lineWidth = 1;
        ctx.beginPath();
        for (let i = 0; i <= 4; i++) {
            let y = padT + (i/4)*drawH;
            ctx.moveTo(padL, y); ctx.lineTo(w - padR, y);
            
            let val = max - (i/4)*(max-min);
            ctx.fillStyle = '#64748b'; ctx.font = '10px sans-serif'; ctx.textAlign = 'right'; ctx.textBaseline = 'middle';
            ctx.fillText(val.toFixed(4), padL - 5, y);
        }
        ctx.stroke();
        
        ctx.lineWidth = 1.5; ctx.setLineDash([5,5]);
        
        ctx.strokeStyle = '#16a34a';
        ctx.beginPath(); ctx.moveTo(padL, getY(center)); ctx.lineTo(w - padR, getY(center)); ctx.stroke();
        
        ctx.strokeStyle = '#dc2626';
        if(ucl !== null) { ctx.beginPath(); ctx.moveTo(padL, getY(ucl)); ctx.lineTo(w - padR, getY(ucl)); ctx.stroke(); }
        
        ctx.strokeStyle = '#ea580c';
        if(lcl !== null) { ctx.beginPath(); ctx.moveTo(padL, getY(lcl)); ctx.lineTo(w - padR, getY(lcl)); ctx.stroke(); }
        
        ctx.setLineDash([]);
        
        ctx.strokeStyle = '#0f172a'; ctx.lineWidth = 2;
        ctx.beginPath();
        data.forEach((val, i) => {
            let x = getX(i); let y = getY(val);
            if(i === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y);
        });
        ctx.stroke();
        
        data.forEach((val, i) => {
            let x = getX(i); let y = getY(val);
            ctx.beginPath();
            ctx.arc(x, y, 4, 0, Math.PI * 2);
            if ((ucl !== null && val > ucl) || (lcl !== null && val < lcl)) {
                ctx.fillStyle = '#dc2626';
            } else {
                ctx.fillStyle = '#3b82f6';
            }
            ctx.fill(); ctx.stroke();
        });
    }

    // ==========================================
    // FETCH LOOP
    // ==========================================
    setInterval(function() {
        fetch('/data?t=' + new Date().getTime())
        .then(response => response.text())
        .then(data => {
            data = data.trim();
            if(!data) return;
            let lines = data.split('\n');
            lines.forEach(line => {
                line = line.trim();
                if(line && line.startsWith('*') && line.endsWith('#')) {
                    if (line !== lastData) {
                        lastData = line;
                    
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
                        let fmtDate = dateStr.substring(0,2) + "/" + dateStr.substring(2,4) + "/" + dateStr.substring(4,6);

                        let parsedMean = parseFloat(mean);
                        let resFloat = parseFloat(result);

                        if (!channelConfigs[channel]) {
                            channelConfigs[channel] = { 
                                isSet: false, usl: 0, lsl: 0, cust: "", item: "", mach: "", ctype: ""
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

                        let resObj = { 
                            res: resFloat, sno: currentChannelSno, mean: parsedMean, 
                            channel: channel, time: fmtTime, date: fmtDate, offset: offset 
                        };
                        
                        if(historyData[channel].length >= MAX_POINTS) {
                            historyData[channel].shift();
                        }
                        historyData[channel].push(resObj);

                        let latestEl = document.getElementById('latest-' + channel);
                        if(latestEl) latestEl.innerText = result;

                        if(!isTransitioning) {
                            animateNewData(channel);
                        }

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
                        if(tbody.children.length > 1000) { tbody.removeChild(tbody.lastChild); }
                    }
                }
            }
            });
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
void handleRoot() { server.send_P(200, "text/html", dashboardPage); }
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
    
    while (WiFi.status() != WL_CONNECTED) { 
        delay(500); 
        Serial.print(".");
    }
    Serial.println("\nWi-Fi connected!");
    Serial.print("ESP32 IP Address: ");
    Serial.println(WiFi.localIP()); 

    server.on("/", handleRoot);
    server.on("/data", handleData); 
    server.begin();
    Serial.println("Web server started!");
}

void loop() {
    if (WiFi.status() != WL_CONNECTED) {
        static unsigned long lastWifiCheck = 0;
        if (millis() - lastWifiCheck > 5000) {
            Serial.println("Wi-Fi connection lost. Reconnecting...");
            WiFi.disconnect();
            WiFi.reconnect();
            lastWifiCheck = millis();
        }
    }

    server.handleClient();
    while (Serial2.available()) {
        char c = Serial2.read();
        static String serialBuffer = "";
        serialBuffer += c;
        if (c == '#') {
            int startIdx = serialBuffer.indexOf('*');
            if (startIdx != -1) { 
                if (currentSensorData.length() > 0) currentSensorData += "\n";
                currentSensorData += serialBuffer.substring(startIdx);
                if (currentSensorData.length() > 20000) currentSensorData = "";
            } 
            serialBuffer = ""; 
        } else if (serialBuffer.length() > 100) { serialBuffer = ""; }
    }
}