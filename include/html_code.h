#pragma once

const char html_code[] PROGMEM = R"=====(
<!DOCTYPE html>
<html lang="de">
<head>
<script src="/settings.js"></script>
    <meta charset="utf-8">
    <meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover">
    <meta name="theme-color" content="#101816">
    <meta name="apple-mobile-web-app-capable" content="yes">
    <meta name="apple-mobile-web-app-title" content="GPS Speedometer">
    <meta name="apple-mobile-web-app-status-bar-style" content="black">
    <meta name="color-scheme" content="dark">
    <link rel="apple-touch-icon" sizes="180x180" href="/apple-touch-icon.png?v=503bf8de">
    <link rel="icon" type="image/png" sizes="180x180" href="/favicon.png?v=503bf8de">
    <title>GPS Speedometer</title>
    <style>
        :root { color-scheme: dark; --bg:#101816; --panel:#19231f; --line:#2a3730; --text:#f1f5ef; --muted:#9ba99f; --accent:#b9f578; --warn:#f0c47c; }
        * { box-sizing:border-box; }
        body { margin:0; background:var(--bg); color:var(--text); font-family:-apple-system,BlinkMacSystemFont,"Segoe UI",sans-serif; -webkit-font-smoothing:antialiased; }
        button { font:inherit; touch-action:manipulation; -webkit-tap-highlight-color:transparent; cursor:pointer; }
        button:focus-visible { outline:3px solid var(--warn); outline-offset:4px; }
        button:disabled { cursor:default; opacity:.45; }
        .app { width:100%; max-width:520px; margin:auto; padding:calc(24px + env(safe-area-inset-top,0px)) max(20px,env(safe-area-inset-right,0px)) calc(20px + env(safe-area-inset-bottom,0px)) max(20px,env(safe-area-inset-left,0px)); }
        header { display:flex; flex-wrap:nowrap; align-items:center; justify-content:space-between; gap:12px; margin-bottom:28px; }
        .header-status { display:flex; flex-direction:column; align-items:center; gap:8px; flex-shrink:0; margin-left:auto; position:relative; top:8px; }
        .battery { display:flex; align-items:center; gap:6px; color:var(--accent); font-size:12px; font-variant-numeric:tabular-nums; white-space:nowrap; }
        .battery svg { width:27px; height:15px; transform:scaleX(-1); }
        .battery.low { color:var(--warn); }
        .battery.critical { color:#efaa8b; }
        .battery.unknown { color:var(--muted); }
        .brand { display:flex; align-items:center; gap:10px; }
        .brandmark { display:block; flex-shrink:0; width:40px; height:40px; object-fit:cover; border-radius:11px; }
        h1 { font-size:18px; letter-spacing:-.6px; margin:0; font-weight:750; }
        .eyebrow { font-size:10px; letter-spacing:1.8px; text-transform:uppercase; color:var(--muted); }
        .brand .eyebrow { margin-top:4px; font-size:9px; letter-spacing:1.2px; }
        .badge { display:inline-flex; align-items:center; gap:6px; padding:7px 10px; border:1px solid var(--line); border-radius:30px; font-size:11px; white-space:nowrap; color:var(--warn); }
        .dot { width:6px; height:6px; border-radius:50%; background:currentColor; flex-shrink:0; }
        .badge.connected { color:var(--accent); }
        .instrument { text-align:center; }
        .dial { position:relative; width:min(100%,320px); aspect-ratio:1; margin:14px auto -8px; }
        .dial svg { width:100%; height:100%; overflow:visible; }
        .dial-track { fill:none; stroke:var(--line); stroke-width:4; }
        .dial-ticks { fill:none; stroke:#52614f; stroke-width:10; stroke-dasharray:1 9; }
        .dial-accent { fill:none; stroke:var(--accent); stroke-width:4; stroke-linecap:round; }
        .dial-center { position:absolute; inset:0; display:flex; flex-direction:column; justify-content:center; align-items:center; padding-bottom:1px; }
        .speed { font-size:clamp(66px,22vw,94px); line-height:1.05; font-weight:700; letter-spacing:-6px; font-variant-numeric:tabular-nums; }
        .unit { color:var(--muted); font-size:13px; letter-spacing:2px; margin-top:10px; }
        .dial-caption { position:absolute; bottom:24px; width:100%; color:var(--accent); font-size:11px; letter-spacing:.5px; }
        .dial-caption.unavailable { color:var(--warn); }
        .metrics { display:grid; grid-template-columns:repeat(3,minmax(0,1fr)); border-top:1px solid var(--line); border-bottom:1px solid var(--line); padding:17px 0; margin:0 0 22px; }
        .metric { text-align:center; min-width:0; padding:0 4px; }
        .metric-icon { display:block; width:20px; height:20px; margin:0 auto 9px; color:var(--muted); }
        .metric-icon svg { display:block; width:100%; height:100%; }
        .integrity-icon { display:inline-flex; width:15px; height:15px; flex-shrink:0; margin-right:6px; }
        .integrity-icon svg { width:100%; height:100%; }
        .quality-score { display:inline-flex; align-items:center; }
        .quality-unknown { display:flex; align-items:center; }
        .metric + .metric { border-left:1px solid var(--line); }
        .metric-value { font-size:18px; font-weight:600; font-variant-numeric:tabular-nums; line-height:1.4; }
        .metric-label { margin-top:4px; font-size:10px; color:var(--muted); }
        .maximum { background:var(--panel); border:1px solid var(--line); border-radius:22px; padding:20px; }
        .card-top { display:flex; align-items:center; justify-content:space-between; gap:12px; }
        .card-top .eyebrow { font-size:10px; letter-spacing:1.3px; }
        .small-icon { color:var(--accent); width:22px; height:22px; }
        .observed-peak { margin:12px 0 18px; padding:14px 0 0; border-top:1px dashed var(--line); }
        .observed-heading { display:flex; justify-content:space-between; align-items:center; gap:12px; font-size:12px; color:var(--muted); }
        .observed-value { color:var(--warn); font-size:22px; font-weight:650; font-variant-numeric:tabular-nums; }
        .observed-value small { font-size:11px; font-weight:400; margin-left:5px; color:var(--muted); }
        .observed-tag { display:block; margin-top:5px; font-size:10px; color:var(--warn); }
        .history .observed-peak { grid-column:1/-1; margin:0 0 8px; width:100%; }
        .peak-grid { display:grid; grid-template-columns:minmax(0,1fr) minmax(0,1fr); gap:18px; margin-bottom:18px; }
        .peak-column { min-width:0; }
        .peak-grid .observed-peak { border:0; padding:0; margin:0; }
        .peak-grid .observed-heading { display:block; }
        .peak-grid .observed-value { display:block; margin:10px 0 16px; font-size:40px; line-height:1.15; letter-spacing:-1.5px; }
        .peak-grid .quality-score { flex-wrap:wrap; gap:3px; }
        .peak-grid .quality-factors { grid-template-columns:1fr; overflow-wrap:anywhere; }
        .peak-heading { display:flex; align-items:center; gap:3px; min-height:44px; font-size:10px; font-weight:400; line-height:normal; letter-spacing:1.3px; text-transform:uppercase; color:var(--muted); }
        .peak-info { position:relative; flex-shrink:0; text-transform:none; letter-spacing:normal; }
        .peak-info summary { display:grid; place-items:center; width:30px; height:44px; cursor:pointer; list-style:none; color:var(--muted); }
        .peak-info summary::-webkit-details-marker { display:none; }
        .peak-info summary span { display:grid; place-items:center; width:15px; height:15px; border:1px solid currentColor; border-radius:50%; font:11px serif; }
        .peak-info p { position:absolute; right:0; top:30px; z-index:5; width:190px; padding:12px; background:var(--panel); border:1px solid var(--line); border-radius:10px; font-size:12px; line-height:1.5; box-shadow:0 8px 24px #0006; }
        .peak-column:first-child .peak-info p { left:-70px; right:auto; }
        .maximum-reading { display:flex; align-items:baseline; gap:8px; margin:10px 0 16px; }
        #maxValue { font-size:40px; line-height:1.15; font-weight:650; letter-spacing:-1.5px; font-variant-numeric:tabular-nums; }
        .maximum-unit { color:var(--muted); font-size:13px; }
        #confirmStatus { margin:0 0 14px; font-size:12px; line-height:1.5; color:var(--muted); }
        #confirmStatus:empty { display:none; }
        .primary { display:flex; align-items:center; justify-content:space-between; gap:12px; width:100%; min-height:52px; padding:14px 17px; border:0; border-radius:13px; background:var(--accent); color:#172310; font-size:14px; font-weight:700; transition:transform .15s,background .15s; }
        .primary:active:not(:disabled) { transform:scale(.98); }
        .primary svg { width:18px; height:18px; flex-shrink:0; }
        .history { margin-top:27px; }
        .section-title { display:flex; align-items:center; justify-content:space-between; margin-bottom:12px; }
        h2 { margin:0; font-size:16px; font-weight:650; letter-spacing:-.3px; }
        #measurementCount { color:var(--muted); font-size:11px; }
        ul { list-style:none; margin:0; padding:0; }
        .history li { display:grid; grid-template-columns:1fr auto; align-items:center; gap:4px 12px; padding:14px 0 8px; border-bottom:1px solid var(--line); }
        .measurement-label { display:flex; align-items:center; gap:12px; color:var(--muted); font-size:12px; }
        .measurement-index { width:27px; font-size:11px; font-variant-numeric:tabular-nums; color:#748376; }
        .measurement-value { font-size:17px; font-weight:600; font-variant-numeric:tabular-nums; white-space:nowrap; }
        .measurement-value small { font-size:10px; font-weight:400; color:var(--muted); margin-left:5px; }
        .measurement-value.invalid { font-size:12px; color:var(--warn); }
        .quality { grid-column:1/-1; color:var(--accent); font-size:11px; }
        .quality.medium { color:var(--warn); }
        .quality.low { color:#efaa8b; }
        .quality summary { min-height:44px; display:flex; align-items:center; justify-content:space-between; gap:8px; cursor:pointer; list-style:none; touch-action:manipulation; }
        .quality summary::-webkit-details-marker { display:none; }
        .quality summary::after { content:'+'; font-size:17px; color:var(--muted); }
        .quality[open] summary::after { content:'−'; }
        .quality summary:focus-visible { outline:2px solid var(--accent); outline-offset:3px; border-radius:4px; }
        .quality-score { font-variant-numeric:tabular-nums; font-weight:650; }
        .quality-factors { margin:0 0 10px; display:grid; grid-template-columns:1fr 1fr; gap:10px; padding:12px; background:#ffffff04; border:1px solid var(--line); border-radius:10px; }
        .quality-factors dt { color:var(--muted); font-size:10px; margin-bottom:4px; }
        .quality-factors dd { margin:0; color:var(--text); font-size:12px; font-variant-numeric:tabular-nums; }
        .quality-unknown { grid-column:1/-1; margin:5px 0 8px; color:var(--muted); font-size:10px; }
        #maxQuality { margin:0 0 8px; }
        .empty { padding:22px 0; color:var(--muted); font-size:12px; line-height:1.6; text-align:center; }
        footer { display:flex; align-items:center; justify-content:space-between; gap:8px; margin-top:24px; color:var(--muted); font-size:10px; }
        .device { display:flex; align-items:center; gap:6px; }
        .device svg { width:13px; height:13px; }
        .refresh { padding:12px 0 12px 12px; background:transparent; border:0; color:var(--muted); font-size:11px; min-height:44px; }
        .diagnostic-link { border:0; background:transparent; color:var(--muted); min-height:44px; padding:8px 0; font-size:11px; }
        .footer-actions { flex-wrap:wrap; justify-content:flex-end; }
        .diagnostic-card { background:var(--panel); border:1px solid var(--line); border-radius:18px; padding:18px; margin:12px 0; }
        .diagnostic-row { display:flex; justify-content:space-between; gap:16px; padding:14px 0; border-bottom:1px solid var(--line); font-size:14px; }
        .diagnostic-row:last-child { border-bottom:0; }
        .diagnostic-rate { color:var(--accent); font-variant-numeric:tabular-nums; white-space:nowrap; }
        .diagnostic-note { color:var(--muted); font-size:12px; line-height:1.6; }
        .footer-actions { display:flex; align-items:center; gap:12px; }
        .language-toggle { display:inline-flex; align-items:center; gap:5px; border:0; background:transparent; color:var(--muted); font-size:10px; min-width:44px; min-height:44px; padding:8px 0; }
        .language-toggle .selected { color:var(--text); font-weight:650; }
        .language-toggle .separator { opacity:.35; }
        .refresh span { margin-right:5px; }
        .preview-banner { display:flex; align-items:center; justify-content:center; flex-wrap:wrap; gap:6px 12px; padding:10px 16px; background:#293521; border-bottom:1px solid #45593a; color:var(--accent); font-size:10px; }
        .preview-banner button { border:1px solid #5e794d; color:var(--accent); background:transparent; border-radius:8px; min-height:32px; padding:6px 10px; font-size:10px; }

        #recordCount { color:var(--muted); font-size:11px; }
        .record-action,.text-button { color:var(--accent); border:1px solid var(--line); border-radius:10px; background:transparent; min-height:44px; padding:10px 12px; font-size:12px; }
        #velocityListUl .record-action { grid-column:1; align-self:center; }
        .history-delete { grid-column:2; justify-self:end; align-self:center; width:44px; height:44px; display:grid; place-items:center; padding:0; margin-bottom:8px; border:0; border-radius:10px; background:transparent; color:var(--muted); }
        .history-delete svg { width:18px; height:18px; }
        .history-delete:hover { color:var(--accent); background:var(--line); }
        .record-action { grid-column:1/-1; justify-self:start; margin-bottom:8px; }
        .record-title { font-size:14px; font-weight:600; overflow-wrap:anywhere; min-width:0; }
        .record-meta { grid-column:1/-1; font-size:11px; color:var(--muted); overflow-wrap:anywhere; }
        .measurement-label { min-width:0; overflow-wrap:anywhere; }
        dialog { color:var(--text); background:var(--panel); border:1px solid var(--line); border-radius:22px; padding:24px; width:calc(100% - 32px); max-width:440px; max-height:calc(100dvh - 32px); overflow:auto; }
        dialog::backdrop { background:#050a08bf; backdrop-filter:blur(5px); }
        dialog label { display:block; margin:18px 0 7px; font-size:12px; color:var(--muted); }
        dialog input, dialog select, #otaPassword { display:block; width:100%; min-width:0; min-height:48px; padding:12px; border:1px solid #465447; border-radius:10px; background:var(--bg); color:var(--text); font:inherit; font-size:16px; }
        dialog select { display:inline-block; appearance:none; -webkit-appearance:none; padding-right:38px; background-image:url("data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 16 16' fill='none' stroke='%239ba99f' stroke-width='1.8' stroke-linecap='round' stroke-linejoin='round'%3E%3Cpath d='m4 6 4 4 4-4'/%3E%3C/svg%3E"); background-repeat:no-repeat; background-position:right 12px center; background-size:16px 16px; }
        dialog select::picker-icon { display:none; }
        dialog input:focus, dialog select:focus, #otaPassword:focus { outline:2px solid var(--accent); outline-offset:2px; }
        .vehicle-combo { position:relative; }
        #recordVehicle { padding-right:48px; }
        .vehicle-toggle { position:absolute; top:1px; bottom:1px; right:1px; width:46px; display:grid; place-items:center; padding:0; border:0; border-radius:0 9px 9px 0; background:transparent; color:var(--muted); touch-action:manipulation; }
        .vehicle-toggle:hover, .vehicle-toggle:focus-visible { color:var(--accent); }
        .vehicle-toggle:focus-visible { outline:2px solid var(--accent); outline-offset:-2px; }
        .vehicle-toggle svg { width:16px; height:16px; transition:transform .15s; }
        .vehicle-toggle[aria-expanded="true"] svg { transform:rotate(180deg); }
        .vehicle-menu { position:absolute; left:0; right:0; top:calc(100% + 4px); z-index:20; padding:4px; border:1px solid #465447; border-radius:10px; background:var(--bg); box-shadow:0 12px 28px #00000080; }
        .vehicle-menu[hidden] { display:none; }
        .vehicle-option { display:flex; align-items:center; justify-content:space-between; width:100%; min-height:44px; padding:10px 12px; border:0; border-radius:8px; background:transparent; color:var(--text); font:inherit; font-size:15px; text-align:left; }
        .vehicle-option:hover, .vehicle-option:focus-visible { background:var(--line); color:var(--accent); outline:none; }
        .vehicle-option[aria-selected="true"] { color:var(--accent); font-weight:600; }
        .vehicle-option[aria-selected="true"]::after { content:'✓'; font-size:13px; }
        .ota-progress { display:flex; align-items:center; gap:10px; margin-top:12px; }
        .ota-progress[hidden] { display:none; }
        .ota-progress-track { position:relative; flex:1; height:10px; border-radius:999px; background:var(--bg); border:1px solid var(--line); overflow:hidden; }
        .ota-progress-fill { height:100%; width:0%; border-radius:999px; background:var(--accent); transition:width .18s ease; }
        .ota-progress-track.indeterminate .ota-progress-fill { position:absolute; width:40%; animation:ota-indeterminate 1.2s ease-in-out infinite; }
        .ota-progress-text { min-width:38px; text-align:right; font-size:12px; font-variant-numeric:tabular-nums; color:var(--accent); white-space:nowrap; }
        .ota-progress-text:empty { display:none; }
        @keyframes ota-indeterminate { 0% { left:-40%; } 100% { left:100%; } }
        #recordSpeed { font-size:12px; white-space:nowrap; color:var(--accent); }
        .form-error { color:var(--warn); font-size:12px; line-height:1.5; }
        .form-error:empty { display:none; }
        #recordSubmit { margin-top:24px; justify-content:center; }
        .editor-actions { display:flex; justify-content:space-between; gap:12px; margin-top:12px; }
        .danger { color:#efaa8b; }
        .telemetry { background:var(--panel); border:1px solid var(--line); border-radius:22px; padding:20px; margin-top:22px; }
        .telemetry-head { display:flex; align-items:center; justify-content:space-between; gap:10px; flex-wrap:wrap; margin-bottom:12px; }
        .telemetry-head .eyebrow { font-size:10px; letter-spacing:1.3px; }
        .telemetry-sub { font-size:11px; color:var(--muted); font-variant-numeric:tabular-nums; margin-top:3px; }
        .target-pills { display:inline-flex; align-items:center; gap:2px; padding:2px; background:var(--bg); border:1px solid var(--line); border-radius:10px; }
        .target-pill { min-width:34px; min-height:28px; padding:4px 8px; border:0; border-radius:7px; background:transparent; color:var(--muted); font-size:11px; font-weight:600; font-variant-numeric:tabular-nums; }
        .target-pill.active { background:var(--line); color:var(--accent); }
        .telemetry-runs { display:flex; align-items:center; gap:6px; overflow-x:auto; padding-bottom:2px; margin-bottom:10px; scrollbar-width:none; }
        .telemetry-runs::-webkit-scrollbar { display:none; }
        .run-pill { flex-shrink:0; min-height:28px; padding:4px 10px; border:1px solid var(--line); border-radius:999px; background:var(--bg); color:var(--muted); font-size:11px; font-variant-numeric:tabular-nums; white-space:nowrap; }
        .run-pill.active { border-color:var(--accent); color:var(--accent); background:#b9f57814; }
        .telemetry-chart { position:relative; background:var(--bg); border:1px solid var(--line); border-radius:16px; padding:8px 6px 4px; overflow:hidden; }
        .telemetry-chart.clickable { cursor:pointer; transition:border-color .15s; }
        .telemetry-chart.clickable:hover { border-color:#445c4e; }
        .telemetry-chart.clickable:focus-visible { outline:2px solid var(--accent); outline-offset:2px; }
        .telemetry-chart svg { display:block; width:100%; height:auto; overflow:visible; }
        .telemetry-empty { position:absolute; inset:0; display:grid; place-items:center; padding:16px; text-align:center; color:var(--muted); font-size:12px; pointer-events:none; }
        .graph-open-bar { display:flex; align-items:center; justify-content:space-between; gap:8px; margin-top:9px; }
        .pause-btn { display:inline-flex; align-items:center; gap:5px; min-height:30px; padding:4px 11px; border:1px solid var(--line); border-radius:999px; background:var(--bg); color:var(--text); font-size:11px; font-weight:600; }
        .pause-btn.paused { border-color:var(--warn); color:var(--warn); background:#f0c47c18; }
        .graph-open-btn { display:inline-flex; align-items:center; gap:5px; min-height:30px; padding:4px 11px; border:1px solid var(--line); border-radius:999px; background:var(--bg); color:var(--accent); font-size:11px; font-weight:600; margin-left:auto; }
        .graph-open-btn:hover { border-color:var(--accent); }
        .telemetry-legend { display:flex; flex-wrap:wrap; align-items:center; gap:6px 14px; margin-top:10px; font-size:10px; color:var(--muted); }
        .legend-item { display:inline-flex; align-items:center; gap:5px; }
        .legend-swatch { width:8px; height:8px; border-radius:50%; flex-shrink:0; }
        .legend-diamond { width:7px; height:7px; transform:rotate(45deg); flex-shrink:0; }
        .telemetry-stats { display:grid; grid-template-columns:repeat(2,minmax(0,1fr)); gap:10px; margin-top:14px; }
        .stat-tile { display:flex; flex-direction:column; min-width:0; background:var(--bg); border:1px solid var(--line); border-radius:14px; padding:12px 13px; }
        .stat-tile.stat-wide { grid-column:1/-1; }
        .stat-top { display:flex; align-items:baseline; justify-content:space-between; gap:8px; flex-wrap:wrap; }
        .stat-note { font-size:10px; color:var(--muted); font-variant-numeric:tabular-nums; }
        .stat-label { font-size:9.5px; letter-spacing:.5px; text-transform:uppercase; color:var(--muted); }
        .stat-tile:not(.stat-wide) .stat-label { min-height:24px; }
        .stat-value { margin-top:5px; font-size:20px; line-height:1.2; font-weight:650; font-variant-numeric:tabular-nums; color:var(--text); }
        .stat-value.accent { color:var(--accent); }
        .stat-value.warn { color:var(--warn); }
        .stat-value.decel { color:#efaa8b; }
        .stat-meta { display:flex; flex-wrap:wrap; align-items:center; gap:3px 5px; margin-top:5px; font-size:10.5px; line-height:1.3; color:var(--muted); font-variant-numeric:tabular-nums; }
        .stat-range { flex-basis:100%; font-size:10px; color:var(--muted); }
        .stat-badge { display:inline-block; padding:1px 6px; border-radius:6px; font-size:10px; font-weight:600; }
        .stat-badge.measured { background:#b9f57822; color:var(--accent); }
        .stat-badge.estimated { background:#f0c47c24; color:var(--warn); }
        .graph-toolbar { display:flex; align-items:center; justify-content:space-between; gap:8px; margin:10px 0; }
        .zoom-controls { display:inline-flex; align-items:center; gap:2px; margin-left:auto; padding:2px; background:var(--panel); border:1px solid var(--line); border-radius:10px; }
        .zoom-btn { min-width:30px; min-height:28px; padding:3px 8px; border:0; border-radius:7px; background:transparent; color:var(--text); font-size:13px; font-weight:650; font-variant-numeric:tabular-nums; }
        .zoom-btn.zoom-reset { font-size:11px; color:var(--accent); min-width:38px; }
        .graph-detail-chart { touch-action:none; user-select:none; -webkit-user-select:none; cursor:crosshair; }
        .graph-minimap { margin-top:8px; background:var(--bg); border:1px solid var(--line); border-radius:12px; padding:4px 6px; touch-action:none; user-select:none; -webkit-user-select:none; cursor:grab; }
        .graph-minimap svg { display:block; width:100%; height:auto; }
        .graph-inspector { display:grid; grid-template-columns:repeat(3,minmax(0,1fr)); gap:8px; margin-top:10px; background:var(--panel); border:1px solid var(--line); border-radius:14px; padding:11px 12px; }
        .inspector-item { min-width:0; }
        .inspector-item .eyebrow { display:block; font-size:9px; letter-spacing:1px; margin-bottom:3px; }
        .inspector-item strong { display:block; font-size:14px; font-weight:650; font-variant-numeric:tabular-nums; color:var(--text); white-space:nowrap; overflow:hidden; text-overflow:ellipsis; }
        .inspector-sub { display:block; font-size:10.5px; color:var(--muted); font-variant-numeric:tabular-nums; margin-top:2px; }
        .graph-hint { margin:8px 0 12px; font-size:11px; text-align:center; }
        [hidden] { display:none!important; }
        @media (min-width:700px) { .app { padding-top:36px; } }
        @media (max-width:350px) { .app { padding-left:16px; padding-right:16px; } h1 { font-size:16px; } .badge { font-size:10px; padding:7px 8px; } .brandmark { width:34px; height:34px; border-radius:9px; } .dial-caption { bottom:19px; } .telemetry { padding:16px; } .stat-tile { padding:10px; } .stat-value { font-size:17px; } }
        @media (prefers-reduced-motion:reduce) { * { transition:none!important; } }
    </style>
</head>
<body>
<main class="app">
    <header>
        <div class="brand"><img class="brandmark" src="/apple-touch-icon.png?v=503bf8de" width="40" height="40" alt=""><div><h1>GPS Speedometer</h1><div class="eyebrow">RC Performance Tracker</div></div></div>
        <div class="header-status">
        <div class="badge" id="connectionBadge" role="status"><span class="dot"></span><span id="connectionText" data-i18n="Verbinde …">Verbinde …</span></div>
        <div class="battery unknown" id="batteryIndicator" role="img" aria-label="Akku: —"><span id="batteryPercent">— %</span><svg viewBox="0 0 29 16" aria-hidden="true"><rect x="1" y="1" width="24" height="14" rx="3" fill="none" stroke="currentColor" stroke-width="1.5"/><path d="M27 5v6" stroke="currentColor" stroke-width="2" stroke-linecap="round"/><rect id="batteryFill" x="4" y="4" width="0" height="8" rx="1" fill="currentColor"/></svg></div>
        </div>
    </header>
    <div id="speedometerView">
    <section class="instrument" data-i18n-aria="Aktuelle Geschwindigkeit" aria-label="Aktuelle Geschwindigkeit">
        <div class="eyebrow" data-i18n="Geschwindigkeit">Geschwindigkeit</div>
        <div class="dial">
            <svg viewBox="0 0 320 320" aria-hidden="true">
                <circle class="dial-track" cx="160" cy="160" r="143" stroke-dasharray="674 899" transform="rotate(135 160 160)"/>
                <circle class="dial-ticks" cx="160" cy="160" r="130" stroke-dashoffset="0"/>
                <path fill="var(--bg)" d="M160 160 L45 320 H275 Z"/>
                <path class="dial-accent" d="M58.9 261.1 A143 143 0 0 1 58.9 58.9"/>
            </svg>
            <div class="dial-center"><span class="speed" id="currentVelocity" data-i18n-aria="Geschwindigkeit in Kilometer pro Stunde" aria-label="Geschwindigkeit in Kilometer pro Stunde">—</span><span class="unit">km/h</span></div>
            <div class="dial-caption unavailable" id="gpsStatus" role="status" data-i18n="GPS nicht bereit">GPS nicht bereit</div>
        </div>
    </section>
    <section class="metrics" data-i18n-aria="GPS- und Gerätestatus" aria-label="GPS- und Gerätestatus">
        <div class="metric"><span class="metric-icon"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.5" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><g transform="rotate(-38 12 12)"><rect x="9" y="8" width="6" height="8" rx="1.5"/><path d="M3 9h6v6H3zm12 0h6v6h-6M12 4v4m0 8v4"/></g><path d="M16 3a6 6 0 0 1 5 5M17 6a3 3 0 0 1 1 1"/></svg></span><div class="metric-value" id="sats">—</div><div class="metric-label" data-i18n="Satelliten">Satelliten</div></div>
        <div class="metric"><span class="metric-icon"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.5" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><circle cx="12" cy="12" r="7.5"/><path d="M12 2v3m0 14v3M2 12h3m14 0h3m-10-1 2 2 4-4"/></svg></span><div class="metric-value" id="fix">—</div><div class="metric-label" data-i18n="Positions-Fix">Positions-Fix</div></div>
        <div class="metric"><span class="metric-icon"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.5" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><circle cx="12" cy="12" r="8.5"/><path d="M12 7v5l3 2"/></svg></span><div class="metric-value" id="time">00:00</div><div class="metric-label" data-i18n="Laufzeit">Laufzeit</div></div>
    </section>
    <section class="maximum" data-i18n-aria="Höchstgeschwindigkeit der laufenden Messung" aria-label="Höchstgeschwindigkeit der laufenden Messung">
        <div class="peak-grid" id="peakGrid">
        <div class="peak-column">
        <div class="peak-heading"><span data-i18n="Geprüftes Maximum">Geprüftes Maximum</span><details class="peak-info"><summary aria-label="Info"><span aria-hidden="true">i</span></summary><p data-i18n="Höchste Geschwindigkeit innerhalb der GPS-Qualitätsgrenzen.">Höchste Geschwindigkeit innerhalb der GPS-Qualitätsgrenzen.</p></details></div>
        <div class="maximum-reading"><span id="maxValue">—</span><span class="maximum-unit" id="maxUnit">km/h</span></div>
        <div id="maxQuality" hidden></div>
        </div>
        <div id="observedMaximum" class="peak-column" hidden></div>
        </div>
        <p id="confirmStatus" role="status"></p>
        <button class="primary" id="btn1" type="button" disabled><span id="actionLabel">Speichern &amp; neu starten</span><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" aria-hidden="true"><path d="M5 12h14m-5-5 5 5-5 5"/></svg></button>
    </section>
    <section class="telemetry" id="telemetrySection" aria-labelledby="telemetryTitle">
        <div class="telemetry-head">
            <div>
                <div class="eyebrow" id="telemetryTitle" data-i18n="Geschwindigkeitsverlauf">Geschwindigkeitsverlauf</div>
                <div class="telemetry-sub" id="telemetryMeta">—</div>
            </div>
            <div class="target-pills" id="telemetryTargetPills" role="group" data-i18n-aria="Zielgeschwindigkeit" aria-label="Zielgeschwindigkeit">
                <button class="target-pill" id="targetBtn50" type="button" data-target="50">50</button>
                <button class="target-pill active" id="targetBtn80" type="button" data-target="80" aria-pressed="true">80</button>
                <button class="target-pill" id="targetBtn100" type="button" data-target="100">100</button>
            </div>
        </div>
        <div class="telemetry-runs" id="telemetryRunBar" role="tablist" data-i18n-aria="Laufauswahl" aria-label="Laufauswahl" hidden></div>
        <div class="telemetry-chart clickable" id="telemetryChart" role="button" tabindex="0" data-i18n-aria="Analyse & Zoom öffnen" aria-label="Analyse & Zoom öffnen">
            <svg id="telemetrySvg" viewBox="0 0 440 228" role="img" data-i18n-aria="Geschwindigkeitsverlauf" aria-label="Geschwindigkeitsverlauf"></svg>
            <div class="telemetry-empty" id="telemetryEmpty" data-i18n="Warte auf Geschwindigkeitsdaten …">Warte auf Geschwindigkeitsdaten …</div>
        </div>
        <div class="graph-open-bar">
            <button class="pause-btn" id="telemetryPauseBtn" type="button">Pausieren</button>
            <button class="graph-open-btn" id="graphOpenBtn" type="button" data-i18n="Analyse & Zoom →">Analyse &amp; Zoom →</button>
        </div>
        <div class="telemetry-legend" id="telemetryLegend">
            <span class="legend-item"><span class="legend-swatch" style="background:var(--accent)"></span><span id="legendSprintLabel">0–80 km/h</span></span>
            <span class="legend-item"><span class="legend-swatch" style="background:var(--warn)"></span><span id="legendBrakeLabel">80–0 km/h</span></span>
            <span class="legend-item"><span class="legend-diamond" style="background:var(--accent)"></span><span id="legendAccelTitle" data-i18n="Max. Beschleunigung">Max. Beschleunigung</span></span>
            <span class="legend-item"><span class="legend-diamond" style="background:#efaa8b"></span><span id="legendDecelTitle" data-i18n="Max. Verzögerung">Max. Verzögerung</span></span>
        </div>
        <div class="telemetry-stats">
            <div class="stat-tile stat-wide">
                <div class="stat-top"><span class="stat-label" id="zeroToPeakLabel">0 → Max</span><span class="stat-note" id="zeroToPeakTolerance" data-i18n="Stillstand ≤ 1,8 km/h">Stillstand ≤ 1,8 km/h</span></div>
                <div class="stat-value" id="zeroToPeakValue">—</div>
                <div class="stat-meta" id="zeroToPeakMeta">—</div>
            </div>
            <div class="stat-tile">
                <div class="stat-label" id="accelMaxTitle" data-i18n="Max. Beschleunigung">Max. Beschleunigung</div>
                <div class="stat-value accent" id="accelMaxValue">—</div>
                <div class="stat-meta" id="accelMaxMeta">—</div>
            </div>
            <div class="stat-tile">
                <div class="stat-label" id="decelMaxTitle" data-i18n="Max. Verzögerung">Max. Verzögerung</div>
                <div class="stat-value decel" id="decelMaxValue">—</div>
                <div class="stat-meta" id="decelMaxMeta">—</div>
            </div>
            <div class="stat-tile">
                <div class="stat-label" id="sprintLabel">0–80 km/h</div>
                <div class="stat-value" id="sprintValue">—</div>
                <div class="stat-meta" id="sprintMeta">—</div>
            </div>
            <div class="stat-tile">
                <div class="stat-label" id="brakeLabel">80–0 km/h</div>
                <div class="stat-value" id="brakeValue">—</div>
                <div class="stat-meta" id="brakeMeta">—</div>
            </div>
        </div>
    </section>
    <section class="history" aria-labelledby="historyTitle">
        <div class="section-title"><h2 id="historyTitle" data-i18n="Deine Messungen">Deine Messungen</h2><span id="measurementCount">0 Einträge</span></div>
        <p class="empty" id="emptyHistory" data-i18n="Keine Messungen">Keine Messungen</p>
        <ul id="velocityListUl"></ul>
    </section>
    <section class="history" aria-labelledby="recordsTitle">
        <div class="section-title"><h2 id="recordsTitle" data-i18n="Rekorde">Rekorde</h2><span id="recordCount">0 / 20</span></div>
        <p class="empty" id="emptyRecords" data-i18n="Keine Rekorde">Keine Rekorde</p>
        <p id="recordStorageStatus" class="form-error" role="status"></p>
        <button id="recordInitialize" class="record-action" type="button" hidden data-i18n="Rekordspeicher initialisieren">Rekordspeicher initialisieren</button>
        <ul id="recordList"></ul>
    </section>
    <dialog id="confirmDialog" aria-labelledby="confirmTitle" aria-describedby="confirmMessage">
        <div class="section-title"><h2 id="confirmTitle"></h2></div>
        <p id="confirmMessage" class="diagnostic-note"></p>
        <button class="primary" id="confirmAccept" type="button"></button>
        <div class="editor-actions"><button id="confirmCancel" class="text-button" type="button" data-i18n="Abbrechen">Abbrechen</button></div>
    </dialog>
    <dialog id="recordDialog" aria-labelledby="recordEditorTitle">
        <form id="recordForm">
            <div class="section-title"><h2 id="recordEditorTitle" data-i18n="Rekord sichern">Rekord sichern</h2><span id="recordSpeed"></span></div>
            <label for="recordName" data-i18n="Name">Name</label><input id="recordName" name="name" required maxlength="80" autocomplete="off" data-i18n-placeholder="High-Speed-Rekord" placeholder="High-Speed-Rekord">
            <label for="recordVehicle" data-i18n="Fahrzeug">Fahrzeug</label><div class="vehicle-combo" id="recordVehicleCombo"><input id="recordVehicle" name="vehicle" maxlength="48" autocomplete="off" role="combobox" aria-autocomplete="list" aria-expanded="false" aria-controls="recordVehicleMenu" data-i18n-placeholder="Mein RC-Auto" placeholder="Mein RC-Auto"><button id="recordVehicleToggle" class="vehicle-toggle" type="button" data-i18n-aria="Fahrzeugauswahl" aria-label="Fahrzeugauswahl" aria-expanded="false" aria-controls="recordVehicleMenu"><svg viewBox="0 0 16 16" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path d="m4 6 4 4 4-4"/></svg></button><div id="recordVehicleMenu" class="vehicle-menu" role="listbox" hidden></div></div>
            <label for="recordDate" data-i18n="Datum">Datum</label><input id="recordDate" name="date" type="date" required min="2000-01-01" max="9999-12-31">
            <p id="recordError" class="form-error" role="status"></p>
            <button class="primary" id="recordSubmit" type="submit" data-i18n="Dauerhaft speichern">Dauerhaft speichern</button>
            <div class="editor-actions"><button id="recordCancel" class="text-button" type="button" data-i18n="Abbrechen">Abbrechen</button><button id="recordDelete" class="text-button danger" type="button" hidden data-i18n="Rekord löschen">Rekord löschen</button></div>
        </form>
    </dialog>

    </div>
    <section id="graphView" hidden aria-labelledby="graphViewTitle">
        <button class="diagnostic-link" id="graphBack" type="button">← <span data-i18n="Zurück">Zurück</span></button>
        <div class="telemetry-head">
            <div>
                <h2 id="graphViewTitle" data-i18n="Verlaufsanalyse">Verlaufsanalyse</h2>
                <div class="telemetry-sub" id="graphViewMeta">—</div>
            </div>
            <div class="target-pills" id="graphTargetPills" role="group" data-i18n-aria="Zielgeschwindigkeit" aria-label="Zielgeschwindigkeit">
                <button class="target-pill" id="graphTargetBtn50" type="button">50</button>
                <button class="target-pill active" id="graphTargetBtn80" type="button" aria-pressed="true">80</button>
                <button class="target-pill" id="graphTargetBtn100" type="button">100</button>
            </div>
        </div>
        <div class="telemetry-runs" id="graphRunBar" role="tablist" data-i18n-aria="Laufauswahl" aria-label="Laufauswahl" hidden></div>
        <div class="graph-toolbar">
            <button class="pause-btn" id="graphPauseBtn" type="button">Pausieren</button>
            <span class="zoom-controls">
                <button class="zoom-btn" id="zoomOutBtn" type="button" data-i18n-aria="Herauszoomen" aria-label="Herauszoomen">−</button>
                <button class="zoom-btn zoom-reset" id="zoomResetBtn" type="button" data-i18n-aria="Zoom zurücksetzen" aria-label="Zoom zurücksetzen">1×</button>
                <button class="zoom-btn" id="zoomInBtn" type="button" data-i18n-aria="Hineinzoomen" aria-label="Hineinzoomen">+</button>
            </span>
        </div>
        <div class="telemetry-chart graph-detail-chart" id="graphDetailChart">
            <svg id="graphDetailSvg" viewBox="0 0 440 252" role="img" data-i18n-aria="Detailansicht Geschwindigkeitsverlauf" aria-label="Detailansicht Geschwindigkeitsverlauf"></svg>
            <div class="telemetry-empty" id="graphDetailEmpty" data-i18n="Warte auf Geschwindigkeitsdaten …">Warte auf Geschwindigkeitsdaten …</div>
        </div>
        <div class="graph-minimap" id="graphMinimapWrap" hidden>
            <svg id="graphMinimapSvg" viewBox="0 0 440 44" aria-hidden="true"></svg>
        </div>
        <div class="graph-inspector" id="graphInspector">
            <div class="inspector-item"><span class="eyebrow" data-i18n="Zeitpunkt">Zeitpunkt</span><strong id="inspectTime">—</strong></div>
            <div class="inspector-item"><span class="eyebrow" data-i18n="Geschwindigkeit">Geschwindigkeit</span><strong id="inspectSpeed">—</strong></div>
            <div class="inspector-item"><span class="eyebrow" data-i18n="Beschleunigung">Beschleunigung</span><strong id="inspectAccel">—</strong><span class="inspector-sub" id="inspectAccelG"></span></div>
        </div>
        <p class="diagnostic-note graph-hint" id="graphTouchHint" data-i18n="Tippen oder ziehen zum Messen · Zwei Finger zum Zoomen · Übersicht ziehen zum Verschieben">Tippen oder ziehen zum Messen · Zwei Finger zum Zoomen · Übersicht ziehen zum Verschieben</p>
        <div class="telemetry-stats">
            <div class="stat-tile stat-wide">
                <div class="stat-top"><span class="stat-label" id="graphZeroToPeakLabel">0 → Max</span><span class="stat-note" id="graphZeroToPeakTolerance" data-i18n="Stillstand ≤ 1,8 km/h">Stillstand ≤ 1,8 km/h</span></div>
                <div class="stat-value" id="graphZeroToPeakValue">—</div>
                <div class="stat-meta" id="graphZeroToPeakMeta">—</div>
            </div>
            <div class="stat-tile">
                <div class="stat-label" id="graphAccelMaxTitle" data-i18n="Max. Beschleunigung">Max. Beschleunigung</div>
                <div class="stat-value accent" id="graphAccelMaxValue">—</div>
                <div class="stat-meta" id="graphAccelMaxMeta">—</div>
            </div>
            <div class="stat-tile">
                <div class="stat-label" id="graphDecelMaxTitle" data-i18n="Max. Verzögerung">Max. Verzögerung</div>
                <div class="stat-value decel" id="graphDecelMaxValue">—</div>
                <div class="stat-meta" id="graphDecelMaxMeta">—</div>
            </div>
            <div class="stat-tile">
                <div class="stat-label" id="graphSprintLabel">0–80 km/h</div>
                <div class="stat-value" id="graphSprintValue">—</div>
                <div class="stat-meta" id="graphSprintMeta">—</div>
            </div>
            <div class="stat-tile">
                <div class="stat-label" id="graphBrakeLabel">80–0 km/h</div>
                <div class="stat-value" id="graphBrakeValue">—</div>
                <div class="stat-meta" id="graphBrakeMeta">—</div>
            </div>
        </div>
    </section>
    <section id="diagnosticsView" hidden aria-labelledby="diagnosticsTitle">
        <button class="diagnostic-link" id="diagnosticsBack" type="button">← <span data-i18n="Zurück">Zurück</span></button>
        <div class="section-title"><h2 id="diagnosticsTitle" data-i18n="GPS-Diagnose">GPS-Diagnose</h2><span id="diagnosticsMode" class="eyebrow"></span></div>
        <p class="diagnostic-note" data-i18n="Empfangene Messzeitpunkte pro Sekunde · Fenster: 10 s">Empfangene Messzeitpunkte pro Sekunde · Fenster: 10 s</p>
        <div class="diagnostic-card">
            <h2 id="deviceLanguageTitle" data-i18n="Standardsprache dieses Geräts">Standardsprache dieses Geräts</h2>
            <select id="deviceLanguage" class="text-button" aria-labelledby="deviceLanguageTitle"><option value="de">Deutsch</option><option value="en">English</option></select>
            <button id="deviceLanguageSave" class="record-action" type="button" data-i18n="Als Gerätestandard speichern">Als Gerätestandard speichern</button>
            <p id="deviceLanguageStatus" class="form-error" role="status"></p>
        </div>
        <div class="diagnostic-card">
            <div class="diagnostic-row"><span data-i18n="Akkuspannung">Akkuspannung</span><span id="batteryVoltage" class="diagnostic-rate">—</span></div>
            <div class="diagnostic-row"><span data-i18n="ADC roh / geglättet">ADC roh / geglättet</span><span id="batteryAdc" class="diagnostic-rate">—</span></div>
        </div>
        <div class="diagnostic-card">
            <div class="diagnostic-row"><span>RMC</span><span id="diagRmc" class="diagnostic-rate">—</span></div>
            <div class="diagnostic-row"><span>UBX-NAV-PVT</span><span id="diagPvt" class="diagnostic-rate">—</span></div>
            <div class="diagnostic-row"><span>GGA</span><span id="diagGga" class="diagnostic-rate">—</span></div>
            <div class="diagnostic-row"><span data-i18n="Gemeinsam">Gemeinsam</span><span id="diagPaired" class="diagnostic-rate">—</span></div>
            <div class="diagnostic-row"><span data-i18n="Qualifiziert">Qualifiziert</span><span id="diagQualified" class="diagnostic-rate">—</span></div>
        </div>
        <div class="diagnostic-card">
            <div class="diagnostic-row"><span data-i18n="Geschwindigkeitsunsicherheit">Geschwindigkeitsunsicherheit</span><span id="diagAccuracy" class="diagnostic-rate">—</span></div>
            <div class="diagnostic-row"><span data-i18n="sAcc-Grenze">sAcc-Grenze</span><span id="diagAccuracyLimit" class="diagnostic-rate">1,80 km/h</span></div>
            <div class="diagnostic-row"><span data-i18n="Rekordprüfung">Rekordprüfung</span><span id="diagBasis" class="diagnostic-rate">—</span></div>
            <div class="diagnostic-row"><span>HDOP</span><span id="diagHdop" class="diagnostic-rate">—</span></div>
            <div class="diagnostic-row" id="diagHdopLimitRow"><span data-i18n="HDOP-Grenze">HDOP-Grenze</span><span id="diagHdopLimit" class="diagnostic-rate">≤ 2,00</span></div>
            <div class="diagnostic-row" id="diagDataAgeRow" hidden><span data-i18n="GPS-Datenalter seit Empfang">GPS-Datenalter seit Empfang</span><span id="diagDataAge" class="diagnostic-rate"></span></div>
            <div class="diagnostic-row"><span data-i18n="RMC-Datenalter">RMC-Datenalter</span><span id="diagRmcAge" class="diagnostic-rate">—</span></div>
            <div class="diagnostic-row"><span data-i18n="GGA-Datenalter">GGA-Datenalter</span><span id="diagGgaAge" class="diagnostic-rate">—</span></div>
        </div>
        <p id="diagnosticsReason" class="form-error" role="status"></p>
        <p id="diagnosticsUbxHelp" class="diagnostic-note"></p>
        <p class="diagnostic-note" data-i18n="Geschätzte Unsicherheit, keine garantierte Fehlergrenze.">Geschätzte Unsicherheit, keine garantierte Fehlergrenze.</p>
        <p id="diagnosticsStatus" class="diagnostic-note" role="status"></p>
        <p class="diagnostic-note" data-i18n="Gemeinsam: RMC/GGA mit gleichem GPS-Zeitstempel. Qualifiziert: für Rekorde freigegeben.">Gemeinsam: RMC/GGA mit gleichem GPS-Zeitstempel. Qualifiziert: für Rekorde freigegeben.</p>
        <div class="diagnostic-card" style="margin-top:24px">
        <h2 data-i18n="WLAN-Update">WLAN-Update</h2>
        <p class="diagnostic-note" data-i18n="Für 5 Minuten aktivieren. Beim Update startet das Gerät neu; ungesicherte Messungen gehen verloren.">Für 5 Minuten aktivieren. Beim Update startet das Gerät neu; ungesicherte Messungen gehen verloren.</p>
        <label style="display:block;margin-bottom:8px;font-size:12px" for="otaPassword" data-i18n="Update-Passwort">Update-Passwort</label>
        <input id="otaPassword" type="password" minlength="8" maxlength="64" autocomplete="new-password" data-i18n-placeholder="Mindestens 8 Zeichen" placeholder="Mindestens 8 Zeichen">
        <button id="otaToggle" class="record-action" type="button" data-i18n="OTA aktivieren">OTA aktivieren</button>
        <p id="otaStatus" class="diagnostic-note" role="status"></p>
        <div id="otaProgressWrap" class="ota-progress" hidden><div id="otaProgressBar" class="ota-progress-track" role="progressbar" aria-valuemin="0" aria-valuemax="100" aria-valuenow="0" data-i18n-aria="Update-Fortschritt" aria-label="Update-Fortschritt"><div id="otaProgressFill" class="ota-progress-fill"></div></div><span id="otaProgressText" class="ota-progress-text"></span></div>
        </div>
    </section>
    <footer><span class="device"><svg viewBox="0 0 16 16" fill="none" stroke="currentColor" stroke-width="1.2" aria-hidden="true"><rect x="4" y="4" width="8" height="8" rx="1"/><path d="M6 1v3m4-3v3M6 12v3m4-3v3M1 6h3m-3 4h3m8-4h3m-3 4h3"/></svg>ESP8266 · Hardware GPS</span><span class="footer-actions"><button class="diagnostic-link" id="diagnosticsOpen" type="button" data-i18n="Diagnose">Diagnose</button><button class="language-toggle" id="languageToggle" type="button" aria-label="Switch to English"><span id="langDe" class="selected" lang="de">DE</span><span class="separator" aria-hidden="true">/</span><span id="langEn" lang="en">EN</span></button><button class="refresh" id="refreshBtn" type="button"><span aria-hidden="true">↻</span><span data-i18n="Neu laden">Neu laden</span></button></span></footer>
</main>
<script>
(() => {
    'use strict';
    const $ = id => document.getElementById(id);
    let websocket, reconnectTimer, responseTimer, lastMessage = 0;
    let pending = false, connected = false, gpsFix = false, latestSpeed = null;
    let hasObservedMaximum=false;
    const observedHistory=new Map(), historySources=new Set();
    let velocityCounter = 0, hasRunMaximum = false, lastRunPayload = null;
    let observedPeakSpeed=null;
    const LIVE_VIEW_WINDOW_MS=60000, GAP_BREAK_MS=1500;
    const STANDSTILL_NOISE_KMH=1.8, STANDSTILL_BAND_KMH=2.5;
    let currentRunSamples=[], pendingRunTrace=null, telemetryFixLost=false, lastUptimeSeconds=null;
    let telemetryTargetSpeed=80, selectedTraceId='live';
    let graphViewOpen=false, graphPaused=false, pausedSamples=null, zoomStart=0, zoomEnd=1, inspectedTimeMs=null;
    const archivedRunTraces=new Map(), historyOrder=new Map();
    function updatePeakVisibility() {
        const checked=lastRunPayload ? parsePeak(lastRunPayload) : null;
        const show=observedPeakSpeed!==null && (!checked || number(observedPeakSpeed)!==number(checked.speed));
        $('observedMaximum').hidden=!show;
        $('peakGrid').style.gridTemplateColumns=show ? 'minmax(0,1fr) minmax(0,1fr)' : 'minmax(0,1fr)';
    }

    let language=window.rcDefaultLanguage==='en'?'en':'de';
    let deviceLanguage=language;
    const english={"Pausieren":"Pause","Fortsetzen":"Resume","Pausiert":"Paused","Jetzt":"Now","Standard-Fahrzeug / freie Eingabe":"Preset vehicle / custom entry","Fahrzeugauswahl":"Vehicle preset","Geschwindigkeitsverlauf":"Speed profile","Live":"Live","Aktueller Lauf":"Current run","Zielgeschwindigkeit":"Target speed","Laufauswahl":"Run selection","Warte auf Geschwindigkeitsdaten …":"Waiting for speed data …","Max. Beschleunigung":"Max acceleration","Max. Verzögerung":"Max deceleration","Gemessen":"Measured","Geschätzt":"Estimated","Warte auf Beschleunigung":"Waiting for acceleration","Warte auf Bremsung":"Waiting for braking","Analyse & Zoom öffnen":"Open analysis & zoom","Zum Vergrößern antippen":"Tap to zoom & inspect","Analyse & Zoom →":"Analysis & zoom →","Stillstand ≤ 1,8 km/h":"Standstill ≤ 1.8 km/h","Verlaufsanalyse":"Speed analysis","Abschnitt fokussieren":"Focus section","Gesamt":"Full","Herauszoomen":"Zoom out","Zoom zurücksetzen":"Reset zoom","Hineinzoomen":"Zoom in","Detailansicht Geschwindigkeitsverlauf":"Detailed speed profile","Zeitpunkt":"Time","Beschleunigung":"Acceleration","Tippen oder ziehen zum Messen · Zwei Finger zum Zoomen · Übersicht ziehen zum Verschieben":"Tap or drag to inspect · Pinch to zoom · Drag overview to pan","Start ~":"Launch ~","Akku":"Battery","Akkuspannung":"Battery voltage","ADC roh / geglättet":"ADC raw / filtered","Standardsprache dieses Geräts":"Device default language","Sprache beim Öffnen":"Language when opening","Als Gerätestandard speichern":"Save as device default","Gerätesprache gespeichert":"Device language saved","GPS-Datenalter seit Empfang":"GPS data age since reception","Diese Messung aus dem temporären Verlauf löschen?":"Delete this measurement from temporary history?","Aus Verlauf löschen":"Delete from history","Rekordspeicher initialisieren":"Initialize record storage","EEPROM-Inhalt nicht lesbar. Initialisieren überschreibt bisherige Rekorddaten. Fortfahren?":"EEPROM contents unreadable. Initialization overwrites existing record data. Continue?","WLAN-Update":"Wi-Fi update","Update-Passwort":"Update password","Update-Fortschritt":"Update progress","Update abgeschlossen – Gerät startet neu …":"Update complete – device restarting …","Mindestens 8 Zeichen":"At least 8 characters","OTA aktivieren":"Enable OTA","OTA deaktivieren":"Disable OTA","Update läuft …":"Updating …","OTA aus":"OTA off","OTA bereit":"OTA ready","Update fehlgeschlagen":"Update failed","Passwort: 8–64 Zeichen ohne Leerzeichen (ASCII).":"Password: 8–64 characters without spaces (ASCII).","Für 5 Minuten aktivieren. Beim Update startet das Gerät neu; ungesicherte Messungen gehen verloren.":"Enable for 5 minutes. Updating restarts the device; unsaved measurements will be lost.","Höchste Geschwindigkeit innerhalb der GPS-Qualitätsgrenzen.":"Highest speed within the GPS quality limits.","Höchste gemessene Geschwindigkeit mit gültigem Fix, auch außerhalb der Qualitätsgrenzen.":"Highest measured speed with a valid fix, including samples outside the quality limits.","Geprüftes Maximum": "Qualified maximum", "Gemessene Spitze": "Observed peak", "Ohne Qualitätsfilter": "Without quality filter", "Ungeprüfter Run": "Unqualified run", "Ungeprüfte Messung kann nicht als Rekord gespeichert werden": "Unqualified measurement cannot be saved as a record", "Run beenden & neu starten": "End run & start new run", "Punkte": "points", "Paketfrische": "Packet freshness","Genaue Geschwindigkeit simulieren":"Simulate accurate speed","Hohe Geschwindigkeitsunsicherheit simulieren":"Simulate high speed uncertainty","UBX-Ausfall simulieren":"Simulate missing UBX","UBX einschalten":"Enable UBX","Geschwindigkeitsunsicherheit": "Speed uncertainty", "sAcc-Grenze": "sAcc limit", "Rekordprüfung": "Record check", "sAcc nicht verfügbar · UBX-NAV-PVT aktivieren": "sAcc unavailable · enable UBX-NAV-PVT", "sAcc über Grenzwert": "sAcc above limit", "sAcc-Daten älter als 500 ms": "sAcc data older than 500 ms", "Geschätzte Unsicherheit, keine garantierte Fehlergrenze.": "Estimated uncertainty, not a guaranteed error bound.", "HDOP-Ersatzprüfung": "HDOP fallback", "UBX-NAV-PVT fehlt. Zum Aktivieren GPS-RX mit einem Konfigurationsgerät verbinden.": "UBX-NAV-PVT missing. To enable it, connect GPS RX to a configuration device.","HDOP-Grenze": "HDOP limit", "RMC-Datenalter": "RMC data age", "GGA-Datenalter": "GGA data age", "GPS-Qualität unzureichend": "GPS quality insufficient", "GPS-Daten fehlen": "GPS data missing", "GPS-Daten älter als 500 ms": "GPS data older than 500 ms", "Kein gültiger Positions-Fix": "No valid position fix", "Weniger als 6 Satelliten": "Fewer than 6 satellites", "HDOP fehlt oder ist ungültig": "HDOP missing or invalid", "HDOP über 2,00": "HDOP above 2.00", "Warte auf passendes RMC/GGA-Paar": "Waiting for a matching RMC/GGA pair", "GPS-Messung freigegeben": "GPS measurement qualified","Zurück": "Back", "GPS-Diagnose": "GPS diagnostics", "Diagnose": "Diagnostics", "Gemeinsam": "Paired", "Qualifiziert": "Qualified", "Empfangene Messzeitpunkte pro Sekunde · Fenster: 10 s": "Received measurement epochs per second · Window: 10 s", "Gemeinsam: RMC/GGA mit gleichem GPS-Zeitstempel. Qualifiziert: für Rekorde freigegeben.": "Paired: RMC/GGA with the same GPS timestamp. Qualified: eligible for records.", "Sammle Daten …": "Collecting data …", "Gemessen am ESP": "Measured by ESP", "Simulation": "Simulation", "Verbindung zum Gerät unterbrochen": "Device disconnected", "Live · 10-s-Mittelwert": "Live · 10 s average","GPS-Integrität":"GPS integrity","Geschwindigkeit":"Speed","Aktuelle Geschwindigkeit":"Current speed","Geschwindigkeit in Kilometer pro Stunde":"Speed in kilometres per hour","GPS- und Gerätestatus":"GPS and device status","Satelliten":"Satellites","Positions-Fix":"Position fix","Laufzeit":"Uptime","Höchstgeschwindigkeit der laufenden Messung":"Top speed of the current run","Aktuelles Maximum":"Current maximum","Deine Messungen":"Your measurements","Keine Messungen":"No measurements","Rekorde":"Records","Keine Rekorde":"No records","Name":"Name","Fahrzeug":"Vehicle","Datum":"Date","High-Speed-Rekord":"High-speed record","Mein RC-Auto":"My RC car","Dauerhaft speichern":"Save permanently","Abbrechen":"Cancel","Rekord löschen":"Delete record","Endgültig löschen":"Delete permanently","Rekord sichern":"Save record","Rekord bearbeiten":"Edit record","Als Rekord sichern":"Save as record","Bearbeiten":"Edit","Messung":"Measurement","Wird gespeichert …":"Saving …","Speichern & neu starten":"Save & start new run","Neu laden":"Reload","Verbunden":"Connected","Verbinde …":"Connecting …","GPS nicht bereit":"GPS not ready","GPS-Signal aktiv":"GPS signal active","Verbindung zum Gerät unterbrochen":"Device disconnected","Verbindung unterbrochen":"Connection lost","Keine Antwort":"No response","Keine Antwort – Rekordliste nach Verbindung prüfen":"No response – check records after reconnecting","Keine gültige Messung":"No valid measurement","Rekordspeicher nicht verfügbar":"Record storage unavailable","Speichern fehlgeschlagen":"Could not save","Rekordspeicher voll":"Record storage full","Bitte Name, Fahrzeug und Datum prüfen":"Please check name, vehicle and date","Messung nicht mehr verfügbar":"Measurement no longer available","Datenalter":"Data age","Stabilität":"Stability","Ja":"Yes","Nein":"No","Lokale Vorschau · Simulierte GPS-Daten · ":"Local preview · Simulated GPS data · ","GPS-Ausfall simulieren":"Simulate GPS loss","GPS-Signal einschalten":"Restore GPS signal","Guten Empfang simulieren":"Simulate good reception","Schlechten Empfang simulieren":"Simulate poor reception","Grenzwertigen Empfang beenden":"End marginal reception","Grenzwertigen Empfang simulieren":"Simulate marginal reception","WLAN-Ausfall simulieren":"Simulate Wi-Fi loss","WLAN wiederherstellen":"Restore Wi-Fi","ESP neu starten":"Restart ESP","ESP startet …":"ESP restarting …"};
    const t=key => language==='en' ? (english[key] ?? key) : key;
    const locale=()=>language==='en' ? 'en-GB' : 'de-DE';
    function tr(node,key) { node.setAttribute('data-i18n',key); node.textContent=t(key); }
    function numeric(value,digits=1) {
        const node=document.createElement('span');
        node.setAttribute('data-number',String(value)); node.setAttribute('data-digits',String(digits));
        node.textContent=Number(value).toLocaleString(locale(),{minimumFractionDigits:digits,maximumFractionDigits:digits});
        return node;
    }
    function dated(value) {
        const node=document.createElement('span'); node.setAttribute('data-date',value); node.textContent=formatDate(value); return node;
    }
    function formatDate(value) {
        if (language==='de') return value.split('-').reverse().join('.');
        const [y,m,d]=value.split('-').map(Number);
        return new Date(y,m-1,d).toLocaleDateString('en-GB',{day:'numeric',month:'short',year:'numeric'});
    }
    function measurementCount() {
        $('measurementCount').textContent=velocityCounter+(language==='en' ? (velocityCounter===1 ? ' entry' : ' entries') : (velocityCounter===1 ? ' Eintrag' : ' Einträge'));
    }
    let batterySnapshot=null;
    function renderBattery() {
        const data=connected ? batterySnapshot : null;
        const valid=data && data.valid;
        $('batteryPercent').textContent=valid ? data.percent+' %' : '— %';
        $('batteryFill').setAttribute('width',valid ? String(18*data.percent/100) : '0');
        $('batteryIndicator').className='battery'+(!valid ? ' unknown' : data.percent<=10 ? ' critical' : data.percent<=20 ? ' low' : '');
        $('batteryIndicator').setAttribute('aria-label',t('Akku')+': '+(valid ? data.percent+' %' : '—'));
        $('batteryVoltage').textContent=data ? data.voltage.toLocaleString(locale(),{minimumFractionDigits:3,maximumFractionDigits:3})+' V' : '—';
        $('batteryAdc').textContent=data ? data.raw+' / '+data.filteredRaw.toLocaleString(locale(),{maximumFractionDigits:1}) : '—';
    }
    let diagnosticSnapshot=null;
    const rejectionLabels={accuracyHigh:'sAcc über Grenzwert',accuracyStale:'sAcc-Daten älter als 500 ms',missing:'GPS-Daten fehlen',stale:'GPS-Daten älter als 500 ms',fix:'Kein gültiger Positions-Fix',satellites:'Weniger als 6 Satelliten',hdopMissing:'HDOP fehlt oder ist ungültig',hdopHigh:'HDOP über 2,00',pair:'Warte auf passendes RMC/GGA-Paar',ready:'GPS-Messung freigegeben'};
    function renderDiagnostics() {
        const available=connected && diagnosticSnapshot;
        ['diagRmc','diagGga','diagPaired','diagQualified'].forEach((id,index)=>{
            $(id).textContent=available && diagnosticSnapshot.ready ? number(diagnosticSnapshot.rates[index])+' Hz' : '—';
        });
        $('diagPvt').textContent=available && diagnosticSnapshot.ready && diagnosticSnapshot.rates.length>4 ? number(diagnosticSnapshot.rates[4])+' Hz' : '—';
        const dataAge=available ? diagnosticSnapshot.dataAge : null;
        $('diagDataAgeRow').hidden=!Number.isFinite(dataAge) || dataAge<0;
        $('diagDataAge').textContent=Number.isFinite(dataAge) && dataAge>=0 ? Math.round(dataAge)+' ms' : '';
        const accuracy=available ? diagnosticSnapshot.speedAccuracy : null;
        $('diagAccuracy').textContent=Number.isFinite(accuracy) && accuracy>=0 ? (accuracy*3.6).toLocaleString(locale(),{minimumFractionDigits:2,maximumFractionDigits:2})+' km/h' : '—';
        $('diagAccuracyLimit').textContent=(1.8).toLocaleString(locale(),{minimumFractionDigits:2,maximumFractionDigits:2})+' km/h';
        tr($('diagBasis'),available ? (diagnosticSnapshot.basis==='sAcc' ? 'sAcc' : 'HDOP-Ersatzprüfung') : '');
        tr($('diagnosticsUbxHelp'),available && diagnosticSnapshot.basis!=='sAcc' ? 'UBX-NAV-PVT fehlt. Zum Aktivieren GPS-RX mit einem Konfigurationsgerät verbinden.' : '');
        $('diagHdop').textContent=available && Number.isFinite(diagnosticSnapshot.hdop) && diagnosticSnapshot.hdop>0 ? diagnosticSnapshot.hdop.toLocaleString(locale(),{minimumFractionDigits:2,maximumFractionDigits:2}) : '—';
        $('diagHdopLimitRow').hidden=available && diagnosticSnapshot.basis==='sAcc';
        $('diagHdopLimit').textContent='≤ '+(2).toLocaleString(locale(),{minimumFractionDigits:2,maximumFractionDigits:2});
        ['diagRmcAge','diagGgaAge'].forEach((id,i)=>{
            const age=available ? diagnosticSnapshot[i===0?'rmcAge':'ggaAge'] : null;
            $(id).textContent=Number.isFinite(age) && age>=0 ? Math.round(age)+' ms' : '—';
        });
        tr($('diagnosticsReason'),available ? (rejectionLabels[diagnosticSnapshot.reason] || '') : '');
        $('diagnosticsReason').style.color=available && diagnosticSnapshot.reason==='ready' ? 'var(--accent)' : '';
        tr($('diagnosticsMode'),available ? (diagnosticSnapshot.simulated ? 'Simulation' : 'Gemessen am ESP') : '');
        tr($('diagnosticsStatus'),!connected ? 'Verbindung zum Gerät unterbrochen' : !available || !diagnosticSnapshot.ready ? 'Sammle Daten …' : 'Live · 10-s-Mittelwert');
    }
    function showDiagnostics(show) {
        graphViewOpen=false;
        $('speedometerView').hidden=show;
        $('graphView').hidden=true;
        $('diagnosticsView').hidden=!show;
        $('diagnosticsOpen').hidden=show;
        (show ? $('diagnosticsBack') : $('diagnosticsOpen')).focus({preventScroll:show});
        if (show) window.scrollTo({top:0,left:0,behavior:'instant'});
    }
    function showGraphView(show) {
        graphViewOpen=show;
        $('speedometerView').hidden=show;
        $('diagnosticsView').hidden=true;
        $('graphView').hidden=!show;
        $('diagnosticsOpen').hidden=false;
        if (show) {
            renderGraphView();
            $('graphBack').focus({preventScroll:true});
            window.scrollTo({top:0,left:0,behavior:'instant'});
        } else {
            $('graphOpenBtn').focus({preventScroll:true});
        }
    }
    $('diagnosticsOpen').addEventListener('click',()=>showDiagnostics(true));
    $('diagnosticsBack').addEventListener('click',()=>showDiagnostics(false));
    $('graphBack').addEventListener('click',()=>showGraphView(false));
    $('graphOpenBtn').addEventListener('click',()=>showGraphView(true));
    $('telemetryChart').addEventListener('click',()=>showGraphView(true));
    $('telemetryChart').addEventListener('keydown',event=>{
        if (event.key==='Enter' || event.key===' ') { event.preventDefault(); showGraphView(true); }
    });
    function applyLanguage() {
        document.documentElement.lang=language;
        document.querySelectorAll('[data-i18n]').forEach(node=>{ node.textContent=t(node.getAttribute('data-i18n')); });
        document.querySelectorAll('[data-i18n-aria]').forEach(node=>{ node.setAttribute('aria-label',t(node.getAttribute('data-i18n-aria'))); });
        document.querySelectorAll('[data-i18n-placeholder]').forEach(node=>{ node.setAttribute('placeholder',t(node.getAttribute('data-i18n-placeholder'))); });
        document.querySelectorAll('[data-number]').forEach(node=>{
            const digits=Number(node.getAttribute('data-digits'));
            node.textContent=Number(node.getAttribute('data-number')).toLocaleString(locale(),{minimumFractionDigits:digits,maximumFractionDigits:digits});
        });
        document.querySelectorAll('[data-date]').forEach(node=>{ node.textContent=formatDate(node.getAttribute('data-date')); });
        $('langDe').classList.toggle('selected',language==='de');
        $('langEn').classList.toggle('selected',language==='en');
        $('languageToggle').setAttribute('aria-label',language==='de' ? 'Switch to English' : 'Auf Deutsch wechseln');
        measurementCount();
        if (connected) renderSpeed();
        else tr($('gpsStatus'),'Verbindung zum Gerät unterbrochen');
        const peak=lastRunPayload ? parsePeak(lastRunPayload) : null;
        $('maxValue').textContent=peak ? number(peak.speed) : '—';
        renderDiagnostics();renderBattery();renderTelemetry();
        window.dispatchEvent(new Event('languagechange'));
    }
    let otaState={active:false,busy:false,progress:null,seconds:0,error:''}, otaRestarting=false;
    function renderOta() {
        $('otaToggle').disabled=!connected || otaState.busy;
        $('otaPassword').disabled=otaState.active || !connected;
        tr($('otaToggle'),otaState.active ? 'OTA deaktivieren' : 'OTA aktivieren');
        const restarting=!otaState.error && (otaRestarting || (otaState.busy && otaState.progress===100));
        const message=otaState.error ? (otaState.error==='password' ? 'Passwort: 8–64 Zeichen ohne Leerzeichen (ASCII).' : 'Update fehlgeschlagen') : restarting ? 'Update abgeschlossen – Gerät startet neu …' : otaState.busy ? 'Update läuft …' : otaState.active ? 'OTA bereit' : 'OTA aus';
        tr($('otaStatus'),message);
        if(otaState.active && !otaState.busy && !otaState.error)$('otaStatus').append(' · '+otaState.seconds+' s');
        const showProgress=connected && otaState.busy && !otaState.error;
        $('otaProgressWrap').hidden=!showProgress;
        if (showProgress) {
            const hasProgress=Number.isFinite(otaState.progress);
            $('otaProgressBar').classList.toggle('indeterminate',!hasProgress);
            if (hasProgress) {
                $('otaProgressBar').setAttribute('aria-valuenow',String(otaState.progress));
                $('otaProgressFill').style.width=otaState.progress+'%';
                $('otaProgressText').textContent=otaState.progress+' %';
            } else {
                $('otaProgressBar').removeAttribute('aria-valuenow');
                $('otaProgressFill').style.width='40%';
                $('otaProgressText').textContent='';
            }
        } else {
            $('otaProgressBar').classList.toggle('indeterminate',false);
            $('otaProgressBar').setAttribute('aria-valuenow','0');
            $('otaProgressFill').style.width='0%';
            $('otaProgressText').textContent='';
        }
    }
    $('otaToggle').addEventListener('click',()=>{
        if(!connected || otaState.busy)return;
        if(otaState.active)sendCommand('OTADisable');
        else {
            const password=$('otaPassword').value || '';
            if(!/^[!-~]{8,64}$/.test(password)){otaState.error='password';renderOta();return;}
            websocket.send('OTAEnable|'+password);$('otaPassword').value='';
        }
    });
    window.addEventListener('languagechange',renderOta);
    window.rcSpeedI18n={t};

    const number = value => Number(value).toLocaleString(locale(), {minimumFractionDigits:1, maximumFractionDigits:1});
    const temporaryRows = new Map();
    const historyDeleteButtons = new Map();
    let records = [], recordWritable = false, recordLimit = 20;
    let recordRecoverable = false;
    let confirmationAction=null;
    function confirmAction(title,message,accept,action) {
        if ($('confirmDialog').open) return;
        tr($('confirmTitle'),title); tr($('confirmMessage'),message); tr($('confirmAccept'),accept);
        confirmationAction=action; $('confirmDialog').showModal(); $('confirmCancel').focus();
    }
    $('confirmCancel').addEventListener('click',()=>{ confirmationAction=null; $('confirmDialog').close(); });
    $('confirmDialog').addEventListener('cancel',()=>{ confirmationAction=null; });
    $('confirmDialog').addEventListener('close',()=>{ confirmationAction=null; });
    $('confirmAccept').addEventListener('click',()=>{
        const action=confirmationAction; confirmationAction=null; $('confirmDialog').close();
        if (connected && !otaState.busy && action) action();
    });
    $('recordInitialize').addEventListener('click', () => {
        if (!connected || !recordRecoverable || recordPending) return;
        confirmAction('Rekordspeicher initialisieren','EEPROM-Inhalt nicht lesbar. Initialisieren überschreibt bisherige Rekorddaten. Fortfahren?','Rekordspeicher initialisieren',()=>{
            if (recordRecoverable && !recordPending) { editing=null; sendRecord('RecordInitialize',['ERASE']); }
        });
    });
    let editing = null, recordPending = null, recordTimer, deleteConfirm = false;
    const recordErrors = {unqualified:"Ungeprüfte Messung kann nicht als Rekord gespeichert werden",storage:'Rekordspeicher nicht verfügbar', write:'Speichern fehlgeschlagen', full:'Rekordspeicher voll', invalid:'Bitte Name, Fahrzeug und Datum prüfen', missing:'Messung nicht mehr verfügbar'};
    function refreshTemporaryRows() {
        historyDeleteButtons.forEach(button => { button.disabled=!connected || otaState.busy; });
        $('recordInitialize').hidden = !recordRecoverable;
        $('recordInitialize').disabled = !connected || !!recordPending;
        temporaryRows.forEach(({title, button}, source) => {
            const record = records.find(item => item.source === source);
            if (record) { title.removeAttribute('data-i18n'); title.textContent=record.name; } else tr(title,'Messung');
            tr(button,record ? 'Rekord bearbeiten' : 'Als Rekord sichern');
            button.disabled = !connected || !recordWritable || (!record && records.length >= recordLimit);
        });
    }
    function renderRecords() {
        $('recordList').textContent = '';
        $('emptyRecords').hidden = records.length > 0;
        $('recordCount').textContent = records.length + ' / ' + recordLimit;
        records.slice().sort((a,b) => b.speed-a.speed).forEach(record => {
            const row = document.createElement('li');
            const title = document.createElement('span'); title.className='record-title'; title.textContent=record.name;
            const speed = document.createElement('span'); speed.className='measurement-value'; speed.append(numeric(record.speed));
            const unit = document.createElement('small'); unit.textContent='km/h'; speed.append(unit);
            const meta = document.createElement('span'); meta.className='record-meta';
            meta.append(record.vehicle ? record.vehicle+' · ' : '',dated(record.date));
            const edit = document.createElement('button'); edit.type='button'; edit.className='record-action'; tr(edit,'Bearbeiten');
            edit.disabled = !connected || !recordWritable;
            edit.addEventListener('click', () => openRecord(record, true));
            row.append(title, speed, meta, qualityElement(record.quality), edit);
            $('recordList').append(row);
        });
        refreshTemporaryRows();
    }
    const PRESET_VEHICLES = ['REELY Stagger Theo', 'REELY Stagger Mathias'];
    function syncVehicleMenuSelection() {
        const current = $('recordVehicle').value.trim();
        vehicleOptionButtons.forEach((opt, i) => {
            opt.setAttribute('aria-selected', String(PRESET_VEHICLES[i] === current));
        });
    }
    function setVehicleMenuOpen(open) {
        const next = !!open && !$('recordVehicle').disabled;
        $('recordVehicleMenu').hidden = !next;
        $('recordVehicle').setAttribute('aria-expanded', String(next));
        $('recordVehicleToggle').setAttribute('aria-expanded', String(next));
        if (next) syncVehicleMenuSelection();
    }
    function selectVehiclePreset(name) {
        $('recordVehicle').value = name;
        syncVehicleMenuSelection();
        setVehicleMenuOpen(false);
        $('recordVehicle').focus();
    }
    const vehicleOptionButtons = PRESET_VEHICLES.map(name => {
        const opt = document.createElement('button');
        opt.type = 'button';
        opt.className = 'vehicle-option';
        opt.setAttribute('role', 'option');
        opt.setAttribute('aria-selected', 'false');
        opt.textContent = name;
        opt.addEventListener('click', () => selectVehiclePreset(name));
        $('recordVehicleMenu').append(opt);
        return opt;
    });
    $('recordVehicleToggle').addEventListener('click', event => {
        event?.stopPropagation?.();
        setVehicleMenuOpen($('recordVehicleMenu').hidden);
    });
    $('recordVehicle').addEventListener('input', () => {
        syncVehicleMenuSelection();
        if (!$('recordVehicleMenu').hidden) setVehicleMenuOpen(false);
    });
    $('recordVehicle').addEventListener('click', () => {
        if (!$('recordVehicleMenu').hidden) setVehicleMenuOpen(false);
    });
    $('recordVehicleCombo').addEventListener('keydown', event => {
        if (event.key === 'Escape' && !$('recordVehicleMenu').hidden) {
            event.preventDefault();
            event.stopPropagation();
            setVehicleMenuOpen(false);
            $('recordVehicle').focus();
        } else if (event.key === 'ArrowDown' && $('recordVehicleMenu').hidden && (event.target === $('recordVehicle') || event.target === $('recordVehicleToggle'))) {
            event.preventDefault();
            setVehicleMenuOpen(true);
            vehicleOptionButtons[0]?.focus?.();
        } else if ((event.key === 'ArrowDown' || event.key === 'ArrowUp') && !$('recordVehicleMenu').hidden) {
            const index = vehicleOptionButtons.indexOf(event.target);
            if (index !== -1) {
                event.preventDefault();
                if (event.key === 'ArrowUp' && index === 0) { setVehicleMenuOpen(false); $('recordVehicle').focus(); }
                else vehicleOptionButtons[(index + (event.key === 'ArrowDown' ? 1 : -1) + vehicleOptionButtons.length) % vehicleOptionButtons.length]?.focus?.();
            }
        }
    });
    document.addEventListener('click', event => {
        if ($('recordVehicleMenu').hidden) return;
        const combo = $('recordVehicleCombo');
        if (typeof combo.contains === 'function' && combo.contains(event.target)) return;
        setVehicleMenuOpen(false);
    });
    function openRecord(value, existing = false) {
        if (!connected || !recordWritable || recordPending) return;
        const record = existing ? value : records.find(item => item.source === value.source);
        editing = record ? {id:record.id} : {source:value.source};
        deleteConfirm=false;
        tr($('recordEditorTitle'),record ? 'Rekord bearbeiten' : 'Rekord sichern');
        $('recordSpeed').textContent=''; $('recordSpeed').append(numeric(value.speed),' km/h');
        $('recordName').value = record ? record.name : '';
        $('recordVehicle').value = record ? record.vehicle : '';
        setVehicleMenuOpen(false);
        syncVehicleMenuSelection();
        const today = new Date();
        $('recordDate').value = record ? record.date : today.getFullYear()+'-'+String(today.getMonth()+1).padStart(2,'0')+'-'+String(today.getDate()).padStart(2,'0');
        $('recordDelete').hidden = !record;
        tr($('recordDelete'),'Rekord löschen');
        tr($('recordError'),'');
        $('recordDialog').showModal();
        $('recordName').focus();
    }
    function recordBusy(busy) {
        $('recordInitialize').disabled = busy || !connected;
        if (busy) setVehicleMenuOpen(false);
        ['recordSubmit','recordDelete','recordCancel','recordName','recordVehicle','recordVehicleToggle','recordDate'].forEach(id => { $(id).disabled=busy; });
        tr($('recordSubmit'),busy ? 'Wird gespeichert …' : 'Dauerhaft speichern');
    }
    function recordFailed(error) {
        clearTimeout(recordTimer); recordPending=null; recordBusy(false);
        tr($('recordError'),error);
        if (!editing) tr($('recordStorageStatus'),error);
    }
    function sendRecord(command, fields) {
        if (!connected || recordPending) return;
        const request=Date.now().toString(36)+'-'+Math.random().toString(36).slice(2,10);
        recordPending=request; recordBusy(true); tr($('recordError'),'');
        if (!sendCommand([command,request,...fields].map(encodeURIComponent).join('|'))) {
            recordFailed('Verbindung unterbrochen'); return;
        }
        recordTimer=setTimeout(() => recordFailed('Keine Antwort – Rekordliste nach Verbindung prüfen'),5000);
    }
    $('recordForm').addEventListener('submit', event => {
        event.preventDefault();
        if (!editing || recordPending) return;
        setVehicleMenuOpen(false);
        const name=$('recordName').value.trim(), vehicle=$('recordVehicle').value.trim(), date=$('recordDate').value;
        const utf8Length = value => unescape(encodeURIComponent(value)).length;
        if (!name || utf8Length(name)>80 || utf8Length(vehicle)>48 || !/^\d{4}-\d{2}-\d{2}$/.test(date)) {
            tr($('recordError'),recordErrors.invalid); return;
        }
        sendRecord(editing.id ? 'RecordUpdate' : 'RecordSave',[String(editing.id || editing.source),name,vehicle,date]);
    });
    $('recordCancel').addEventListener('click', () => { if (!recordPending) { setVehicleMenuOpen(false); $('recordDialog').close(); } });
    $('recordDialog').addEventListener('cancel', event => {
        if (recordPending) { event.preventDefault(); return; }
        if (!$('recordVehicleMenu').hidden) { event.preventDefault(); setVehicleMenuOpen(false); }
    });
    $('recordDelete').addEventListener('click', () => {
        if (!editing?.id || recordPending) return;
        if (!deleteConfirm) { deleteConfirm=true; tr($('recordDelete'),'Endgültig löschen'); return; }
        sendRecord('RecordDelete',[String(editing.id)]);
    });

    function buttonState() {
        $('btn1').disabled = !connected || otaState.busy || pending || (!hasRunMaximum && !hasObservedMaximum);
        tr($('actionLabel'),pending ? 'Wird gespeichert …' : hasRunMaximum ? 'Speichern & neu starten' : hasObservedMaximum ? 'Run beenden & neu starten' : 'Speichern & neu starten');
    }
    function connectionState(value) {
        connected = value;
        if (!value) { diagnosticSnapshot=null;batterySnapshot=null; }
        renderBattery();
        renderDiagnostics();renderOta();
        $('connectionBadge').classList.toggle('connected', value);
        tr($('connectionText'),value ? 'Verbunden' : 'Verbinde …');
        if (!value) {otaState={active:false,busy:false,progress:null,seconds:0,error:''};
            hasRunMaximum = false;hasObservedMaximum=false;observedPeakSpeed=null;
            $('peakGrid').style.gridTemplateColumns='minmax(0,1fr)';
            $('observedMaximum').textContent='';$('observedMaximum').hidden=true;
            lastRunPayload = null;
            $('maxValue').textContent = '—';
            $('maxQuality').textContent = '';
            $('maxQuality').hidden = true;
            gpsFix = false;
            latestSpeed = null;
            $('currentVelocity').textContent = '—';
            $('sats').textContent = '—';
            tr($('fix'),'—');
            tr($('gpsStatus'),'Verbindung zum Gerät unterbrochen');
            $('gpsStatus').classList.add('unavailable');
            clearTimeout(responseTimer);
            if (pending) tr($('confirmStatus'),'Verbindung unterbrochen');
            pending = false;
            telemetryFixLost = true;
            pendingRunTrace = null;
        }
        if (!value && recordPending) recordFailed('Verbindung unterbrochen');
        renderRecords();
        buttonState();
    }
    function renderSpeed() {
        const valid = latestSpeed !== null && gpsFix;
        $('currentVelocity').textContent = valid ? number(latestSpeed) : '—';
        if (valid && Number.isFinite(diagnosticSnapshot?.speedAccuracy) && diagnosticSnapshot.speedAccuracy>=0) {
            $('gpsStatus').removeAttribute('data-i18n');
            $('gpsStatus').textContent=t('Geschwindigkeitsunsicherheit')+' '+(diagnosticSnapshot.speedAccuracy*3.6).toLocaleString(locale(),{minimumFractionDigits:2,maximumFractionDigits:2})+' km/h';
        } else tr($('gpsStatus'),valid ? 'GPS-Signal aktiv' : gpsFix ? 'GPS-Qualität unzureichend' : 'GPS nicht bereit');
        $('gpsStatus').classList.toggle('unavailable', !valid || (Number.isFinite(diagnosticSnapshot?.speedAccuracy) && diagnosticSnapshot.speedAccuracy>0.5));
    }
    function fmtNum(value,digits=1) {
        return Number(value).toLocaleString(locale(),{minimumFractionDigits:digits,maximumFractionDigits:digits});
    }
    function pushTelemetryPoint(now,speed,allowStepAnchor=true) {
        if (!Number.isFinite(speed) || speed<0) return;
        const len=currentRunSamples.length;
        if (len>0 && !telemetryFixLost) {
            const prev=currentRunSamples[len-1];
            if (now<prev.t) return;
            if (now===prev.t) { prev.v=speed; return; }
            if (allowStepAnchor && now-prev.t>250 && now-prev.t<=15000 && Math.abs(speed-prev.v)>0.05) {
                currentRunSamples.push({t:now-100,v:prev.v});
            }
        }
        telemetryFixLost=false;
        currentRunSamples.push({t:now,v:speed});
    }
    function findMeasuredSprint(samples,targetSpeed) {
        const START=STANDSTILL_BAND_KMH;
        let launchIdx=-1,best=null;
        for (let i=0;i<samples.length;++i) {
            if (i>0 && samples[i].t-samples[i-1].t>GAP_BREAK_MS) launchIdx=-1;
            const v=samples[i].v;
            if (v<=START) { launchIdx=i; continue; }
            if (launchIdx>=0 && v>=targetSpeed) {
                let idx=launchIdx;
                if (samples[idx].v>STANDSTILL_NOISE_KMH && idx>0 && samples[idx].t-samples[idx-1].t<=350 && samples[idx-1].v<=STANDSTILL_NOISE_KMH) --idx;
                const p0=samples[idx],p1=samples[idx+1];
                const stationaryNoise=p0.v<=STANDSTILL_NOISE_KMH && (idx===0 || samples[idx-1].v<=START);
                let tStart=p0.t;
                if (!stationaryNoise && p0.v>0.1 && p1 && p1.v>p0.v) {
                    const slope=(p1.v-p0.v)/Math.max(1,p1.t-p0.t);
                    tStart=p0.t-Math.min(250,p0.v/slope);
                }
                const q0=samples[i-1],q1=samples[i];
                const frac=q1.v>q0.v ? Math.max(0,Math.min(1,(targetSpeed-q0.v)/(q1.v-q0.v))) : 1;
                const tEnd=q0.t+frac*(q1.t-q0.t);
                const dur=(tEnd-tStart)/1000;
                if (dur>=0.25) {
                    const cand={mode:'measured',duration:dur,tStart,vStart:stationaryNoise?p0.v:0,tEnd,vEnd:targetSpeed,avgAccel:(targetSpeed/3.6)/dur};
                    if (!best || cand.duration<best.duration) best=cand;
                }
                launchIdx=-1;
            }
        }
        return best;
    }
    function findEstimatedSprint(samples,targetSpeed) {
        const segments=[];
        let segStart=0,segPeak=0;
        function pushSeg(s,p) {
            if (p<=s) return;
            let startT=samples[s].t,startV=samples[s].v;
            let endT=samples[p].t,endV=samples[p].v;
            if (endV>targetSpeed) {
                for (let k=s+1;k<=p;++k) {
                    if (samples[k].v>=targetSpeed) {
                        const a=samples[k-1],b=samples[k];
                        const f=b.v>a.v ? Math.max(0,Math.min(1,(targetSpeed-a.v)/(b.v-a.v))) : 1;
                        endT=a.t+f*(b.t-a.t); endV=targetSpeed; break;
                    }
                }
            }
            const dv=endV-startV,dt=(endT-startT)/1000;
            if (dv>=10 && dt>=0.3) segments.push({startT,startV,endT,endV,dv,avgAccel:(dv/3.6)/dt});
        }
        for (let i=1;i<samples.length;++i) {
            if (samples[i].t-samples[i-1].t>GAP_BREAK_MS) {
                pushSeg(segStart,segPeak); segStart=segPeak=i;
            } else if (samples[i].v>=samples[segPeak].v) {
                if (samples[segPeak].v-samples[segStart].v<2 && samples[i].v<=samples[segStart].v+0.5) {
                    segStart=segPeak=i;
                } else segPeak=i;
            } else if (samples[i].v<samples[segPeak].v-3) {
                pushSeg(segStart,segPeak); segStart=segPeak=i;
            } else if (samples[segPeak].v-samples[segStart].v<1.5 && samples[i].v<=samples[segStart].v+0.5) {
                segStart=segPeak=i;
            }
        }
        pushSeg(segStart,segPeak);
        if (!segments.length) return null;
        segments.sort((a,b)=>(Math.abs(b.dv-a.dv)>5 ? b.dv-a.dv : b.avgAccel-a.avgAccel));
        const best=segments[0];
        return {mode:'estimated',duration:(targetSpeed/3.6)/best.avgAccel,tStart:best.startT,vStart:best.startV,tEnd:best.endT,vEnd:best.endV,avgAccel:best.avgAccel};
    }
    function findMeasuredBrake(samples,targetSpeed) {
        const STOP=STANDSTILL_BAND_KMH;
        let highIdx=-1,best=null;
        for (let i=0;i<samples.length;++i) {
            if (i>0 && samples[i].t-samples[i-1].t>GAP_BREAK_MS) highIdx=-1;
            const v=samples[i].v;
            if (v>=targetSpeed) { highIdx=i; continue; }
            if (highIdx>=0 && v<=STOP) {
                const p0=samples[highIdx],p1=samples[highIdx+1];
                let tStart=p0.t;
                if (p1 && p0.v>p1.v) {
                    const frac=Math.max(0,Math.min(1,(p0.v-targetSpeed)/(p0.v-p1.v)));
                    tStart=p0.t+frac*(p1.t-p0.t);
                }
                const q0=samples[i-1],q1=samples[i];
                let tEnd=q1.t;
                if (q1.v>STANDSTILL_NOISE_KMH && q0 && q0.v>q1.v) {
                    const slope=(q0.v-q1.v)/Math.max(1,q1.t-q0.t);
                    tEnd=q1.t+Math.min(250,q1.v/slope);
                }
                const dur=(tEnd-tStart)/1000;
                if (dur>=0.25) {
                    const cand={mode:'measured',duration:dur,tStart,vStart:targetSpeed,tEnd,vEnd:0,avgAccel:(targetSpeed/3.6)/dur};
                    if (!best || cand.duration<best.duration) best=cand;
                }
                highIdx=-1;
            }
        }
        return best;
    }
    function findEstimatedBrake(samples,targetSpeed) {
        const segments=[];
        let segStart=0,segLow=0;
        function pushSeg(s,l) {
            if (l<=s) return;
            let startT=samples[s].t,startV=samples[s].v;
            let endT=samples[l].t,endV=samples[l].v;
            if (startV>targetSpeed) {
                for (let k=s+1;k<=l;++k) {
                    if (samples[k].v<=targetSpeed) {
                        const a=samples[k-1],b=samples[k];
                        const f=a.v>b.v ? Math.max(0,Math.min(1,(a.v-targetSpeed)/(a.v-b.v))) : 0;
                        startT=a.t+f*(b.t-a.t); startV=targetSpeed; break;
                    }
                }
            }
            const dv=startV-endV,dt=(endT-startT)/1000;
            if (dv>=10 && dt>=0.3) segments.push({startT,startV,endT,endV,dv,avgAccel:(dv/3.6)/dt});
        }
        for (let i=1;i<samples.length;++i) {
            if (samples[i].t-samples[i-1].t>GAP_BREAK_MS) {
                pushSeg(segStart,segLow); segStart=segLow=i;
            } else if (samples[i].v<=samples[segLow].v) {
                if (samples[segStart].v-samples[segLow].v<2 && samples[i].v>=samples[segStart].v-0.5) {
                    segStart=segLow=i;
                } else segLow=i;
            } else if (samples[i].v>samples[segLow].v+3) {
                pushSeg(segStart,segLow); segStart=segLow=i;
            } else if (samples[segStart].v-samples[segLow].v<1.5 && samples[i].v>=samples[segStart].v-0.5) {
                segStart=segLow=i;
            }
        }
        pushSeg(segStart,segLow);
        if (!segments.length) return null;
        segments.sort((a,b)=>(Math.abs(b.dv-a.dv)>5 ? b.dv-a.dv : b.avgAccel-a.avgAccel));
        const best=segments[0];
        return {mode:'estimated',duration:(targetSpeed/3.6)/best.avgAccel,tStart:best.startT,vStart:best.startV,tEnd:best.endT,vEnd:best.endV,avgAccel:best.avgAccel};
    }
    function findZeroToPeak(samples,peakSpeed,peakIndex) {
        if (!samples || samples.length<2 || peakIndex<=0 || peakSpeed<10) return null;
        let lowestSeen=samples[peakIndex].v, launchIdx=-1;
        for (let i=peakIndex;i>0;--i) {
            if (samples[i].t-samples[i-1].t>GAP_BREAK_MS) break;
            const vPrev=samples[i-1].v;
            if (vPrev>lowestSeen+3.0) break;
            if (vPrev<lowestSeen) lowestSeen=vPrev;
            if (vPrev<=STANDSTILL_BAND_KMH) {
                launchIdx=i-1;
                if (samples[launchIdx].v>STANDSTILL_NOISE_KMH && launchIdx>0 &&
                    samples[launchIdx].t-samples[launchIdx-1].t<=350 && samples[launchIdx-1].v<=STANDSTILL_NOISE_KMH) {
                    launchIdx--;
                }
                break;
            }
        }
        if (launchIdx>=0) {
            const p0=samples[launchIdx],p1=samples[launchIdx+1];
            const stationaryNoise=p0.v<=STANDSTILL_NOISE_KMH && (launchIdx===0 || samples[launchIdx-1].v<=STANDSTILL_BAND_KMH);
            let tStart=p0.t;
            if (!stationaryNoise && p0.v>0.1 && p1 && p1.v>p0.v) {
                const slope=(p1.v-p0.v)/Math.max(1,p1.t-p0.t);
                tStart=p0.t-Math.min(250,p0.v/slope);
            }
            const tEnd=samples[peakIndex].t;
            const dur=(tEnd-tStart)/1000;
            const effStart=stationaryNoise?0:(p0.v>0.1?0:p0.v);
            if (peakSpeed-p0.v>=10 && dur>=0.25) {
                return {mode:'measured',duration:dur,tStart,vStart:p0.v,tEnd,vEnd:peakSpeed,avgAccel:((peakSpeed-effStart)/3.6)/dur,standstillNoise:stationaryNoise && p0.v>0.05};
            }
        }
        return findEstimatedSprint(samples.slice(0,peakIndex+1),peakSpeed);
    }
    function sampleAccelAt(samples,i) {
        if (!samples || samples.length<2 || i<0 || i>=samples.length) return null;
        let j=i,k=i;
        while (j>0 && samples[i].t-samples[j].t<180 && samples[j].t-samples[j-1].t<=GAP_BREAK_MS) --j;
        while (k<samples.length-1 && samples[k].t-samples[i].t<180 && samples[k+1].t-samples[k].t<=GAP_BREAK_MS) ++k;
        const dt=(samples[k].t-samples[j].t)/1000;
        if (k>j && dt>=0.15 && dt<=2.0) return (samples[k].v-samples[j].v)/3.6/dt;
        return null;
    }
    function analyzeTelemetry(samples,targetSpeed) {
        if (!samples || samples.length<2) {
            return {count:samples?samples.length:0,duration:0,peakSpeed:samples?.[0]?.v??0,peakIndex:samples?.length?0:-1,maxAccel:null,maxDecel:null,sprint:null,brake:null,zeroToPeak:null};
        }
        let peakSpeed=0,peakIndex=0;
        for (let i=0;i<samples.length;++i) {
            if (samples[i].v>=peakSpeed) { peakSpeed=samples[i].v; peakIndex=i; }
        }
        let maxAccel=null,maxDecel=null;
        for (let i=0;i<samples.length;++i) {
            const a=sampleAccelAt(samples,i);
            if (a===null) continue;
            if (a>0.25 && (!maxAccel || a>maxAccel.a)) maxAccel={a,t:samples[i].t,v:samples[i].v,index:i};
            if (a<-0.25 && (!maxDecel || a<maxDecel.a)) maxDecel={a,t:samples[i].t,v:samples[i].v,index:i};
        }
        const sprint=findMeasuredSprint(samples,targetSpeed) || findEstimatedSprint(samples,targetSpeed);
        const brake=findMeasuredBrake(samples,targetSpeed) || findEstimatedBrake(samples,targetSpeed);
        const zeroToPeak=findZeroToPeak(samples,peakSpeed,peakIndex);
        const duration=Math.max(0,(samples[samples.length-1].t-samples[0].t)/1000);
        return {count:samples.length,duration,peakSpeed,peakIndex,maxAccel,maxDecel,sprint,brake,zeroToPeak};
    }
    function renderRunBar(bar) {
        const entries=[...archivedRunTraces.entries()];
        bar.textContent='';
        if (!entries.length) { bar.hidden=true; return; }
        bar.hidden=false;
        const makePill=(id,text)=>{
            const btn=document.createElement('button');
            btn.type='button';
            btn.className='run-pill'+(selectedTraceId===id?' active':'');
            btn.setAttribute('role','tab');
            btn.setAttribute('aria-selected',selectedTraceId===id?'true':'false');
            btn.textContent=text;
            btn.addEventListener('click',()=>{
                selectedTraceId=id; graphPaused=false; pausedSamples=null; zoomStart=0; zoomEnd=1; inspectedTimeMs=null;
                renderTelemetry();
            });
            return btn;
        };
        bar.append(makePill('live',t('Live')));
        entries.slice().reverse().forEach(([source,trace])=>{
            const num=historyOrder.get(source);
            const prefix=num ? '#'+String(num).padStart(2,'0') : t('Messung');
            bar.append(makePill(source,prefix+' · '+fmtNum(trace.peakSpeed,1)+' km/h'));
        });
    }
    function renderTelemetryRunBar() {
        if (selectedTraceId!=='live' && !archivedRunTraces.has(selectedTraceId)) selectedTraceId='live';
        renderRunBar($('telemetryRunBar'));
        renderRunBar($('graphRunBar'));
    }
    function buildTelemetrySvg(svgEl,emptyEl,samples,analysis,targetSpeed,opts) {
        const W=440,H=opts.height||228,padL=34,padR=28,padT=40,padB=24;
        const plotW=W-padL-padR, plotH=H-padT-padB;
        const prefix=opts.compact?'tel':'gr';
        const gradId=prefix+'Grad', clipId=prefix+'Clip';
        const yMax=Math.ceil(Math.max(targetSpeed*1.1,analysis.peakSpeed*1.05,40)/20)*20;
        const yOf=v=>padT+(1-Math.max(0,Math.min(yMax,v))/yMax)*plotH;
        const step=yMax<=60?20:yMax<=100?25:yMax<=160?40:50;
        let svg=`<defs><linearGradient id="${gradId}" x1="0" y1="0" x2="0" y2="1"><stop offset="0%" stop-color="#b9f578" stop-opacity="0.25"/><stop offset="100%" stop-color="#b9f578" stop-opacity="0"/></linearGradient><clipPath id="${clipId}"><rect x="${padL}" y="${padT}" width="${plotW}" height="${plotH}"/></clipPath></defs>`;
        for (let v=0;v<=yMax;v+=step) {
            const y=yOf(v).toFixed(1);
            svg+=`<line x1="${padL}" y1="${y}" x2="${W-padR}" y2="${y}" stroke="${v===0?'#394940':'#233029'}" stroke-width="1"/>`;
            svg+=`<text x="${padL-6}" y="${(Number(y)+3.5).toFixed(1)}" text-anchor="end" fill="#748376" font-size="10">${v}</text>`;
        }
        const yTarget=yOf(targetSpeed);
        svg+=`<line x1="${padL}" y1="${yTarget.toFixed(1)}" x2="${W-padR}" y2="${yTarget.toFixed(1)}" stroke="#52614f" stroke-width="1" stroke-dasharray="4 4"/>`;
        svg+=`<text x="${W-padR+5}" y="${(yTarget+3.5).toFixed(1)}" text-anchor="start" fill="#9ba99f" font-size="9.5">${targetSpeed}</text>`;
        if (!samples || samples.length<2) {
            svgEl.innerHTML=svg;
            emptyEl.hidden=false;
            return;
        }
        emptyEl.hidden=true;
        const t0=samples[0].t, tLast=samples[samples.length-1].t, viewStart=opts.viewStartMs, viewEnd=opts.viewEndMs;
        const viewSpan=Math.max(200,viewEnd-viewStart);
        const xOf=t=>padL+((t-viewStart)/viewSpan)*plotW;
        const inView=t=>t>=viewStart-50 && t<=viewEnd+50;
        const xDecimals=viewSpan<15000?1:0;
        [[0,0],[0.5,0.5],[1,1]].forEach(([frac],idx)=>{
            const tickMs=viewStart+frac*viewSpan;
            const sec=opts.isLive ? (tickMs-tLast)/1000 : Math.max(0,(tickMs-t0)/1000);
            const x=(padL+frac*plotW).toFixed(1);
            const anchor=idx===0?'start':idx===2?'end':'middle';
            const absSec=Math.abs(sec);
            const label=absSec<0.05 ? (opts.isLive && idx===2 ? t('Jetzt') : '0 s') : (sec<0?'−':'')+fmtNum(absSec,xDecimals)+' s';
            svg+=`<text x="${x}" y="${H-6}" text-anchor="${anchor}" fill="#748376" font-size="10">${label}</text>`;
        });
        let lineD='', areaD='', segPts=[];
        const baseY=yOf(0).toFixed(1);
        const flushSeg=()=>{
            if (!segPts.length) return;
            lineD+='M'+segPts.map(p=>p[0]+','+p[1]).join('L');
            if (segPts.length>=2) areaD+='M'+segPts[0][0]+','+baseY+'L'+segPts.map(p=>p[0]+','+p[1]).join('L')+'L'+segPts[segPts.length-1][0]+','+baseY+'Z';
            segPts=[];
        };
        for (let i=0;i<samples.length;++i) {
            const t=samples[i].t;
            if (t<viewStart-2000 && i+1<samples.length && samples[i+1].t<viewStart-2000) continue;
            if (t>viewEnd+2000 && i>0 && samples[i-1].t>viewEnd+2000) break;
            if (i>0 && t-samples[i-1].t>GAP_BREAK_MS) flushSeg();
            segPts.push([xOf(t).toFixed(1),yOf(samples[i].v).toFixed(1)]);
        }
        flushSeg();
        let inner='';
        if (!opts.compact && analysis.zeroToPeak && !analysis.sprint) {
            const x1=xOf(analysis.zeroToPeak.tStart), x2=xOf(analysis.zeroToPeak.tEnd);
            inner+=`<rect x="${x1.toFixed(1)}" y="${padT}" width="${Math.max(2,x2-x1).toFixed(1)}" height="${plotH}" fill="rgba(241,245,239,0.08)"/>`;
            inner+=`<line x1="${x1.toFixed(1)}" y1="${padT}" x2="${x1.toFixed(1)}" y2="${baseY}" stroke="rgba(241,245,239,0.4)" stroke-width="1" stroke-dasharray="3 3"/>`;
            inner+=`<line x1="${x2.toFixed(1)}" y1="${padT}" x2="${x2.toFixed(1)}" y2="${baseY}" stroke="rgba(241,245,239,0.4)" stroke-width="1" stroke-dasharray="3 3"/>`;
        }
        if (analysis.sprint) {
            const x1=xOf(analysis.sprint.tStart), x2=xOf(analysis.sprint.tEnd);
            inner+=`<rect x="${x1.toFixed(1)}" y="${padT}" width="${Math.max(2,x2-x1).toFixed(1)}" height="${plotH}" fill="rgba(185,245,120,0.10)"/>`;
            inner+=`<line x1="${x1.toFixed(1)}" y1="${padT}" x2="${x1.toFixed(1)}" y2="${baseY}" stroke="rgba(185,245,120,0.45)" stroke-width="1" stroke-dasharray="3 3"/>`;
            inner+=`<line x1="${x2.toFixed(1)}" y1="${padT}" x2="${x2.toFixed(1)}" y2="${baseY}" stroke="rgba(185,245,120,0.45)" stroke-width="1" stroke-dasharray="3 3"/>`;
        }
        if (analysis.brake) {
            const x1=xOf(analysis.brake.tStart), x2=xOf(analysis.brake.tEnd);
            inner+=`<rect x="${x1.toFixed(1)}" y="${padT}" width="${Math.max(2,x2-x1).toFixed(1)}" height="${plotH}" fill="rgba(240,196,124,0.10)"/>`;
            inner+=`<line x1="${x1.toFixed(1)}" y1="${padT}" x2="${x1.toFixed(1)}" y2="${baseY}" stroke="rgba(240,196,124,0.45)" stroke-width="1" stroke-dasharray="3 3"/>`;
            inner+=`<line x1="${x2.toFixed(1)}" y1="${padT}" x2="${x2.toFixed(1)}" y2="${baseY}" stroke="rgba(240,196,124,0.45)" stroke-width="1" stroke-dasharray="3 3"/>`;
        }
        if (areaD) inner+=`<path d="${areaD}" fill="url(#${gradId})"/>`;
        if (lineD) inner+=`<path d="${lineD}" fill="none" stroke="#b9f578" stroke-width="2.3" stroke-linecap="round" stroke-linejoin="round"/>`;
        svg+=`<g clip-path="url(#${clipId})">${inner}</g>`;
        if (analysis.peakIndex>=0 && analysis.peakSpeed>0 && inView(samples[analysis.peakIndex].t)) {
            const px=xOf(samples[analysis.peakIndex].t).toFixed(1), py=yOf(analysis.peakSpeed).toFixed(1);
            svg+=`<circle cx="${px}" cy="${py}" r="3.2" fill="#f1f5ef" stroke="#b9f578" stroke-width="1.5"/>`;
        }
        if (analysis.maxAccel && inView(analysis.maxAccel.t)) {
            const ax=xOf(analysis.maxAccel.t), ay=yOf(analysis.maxAccel.v), d=4.5;
            svg+=`<polygon points="${ax.toFixed(1)},${(ay-d).toFixed(1)} ${(ax+d).toFixed(1)},${ay.toFixed(1)} ${ax.toFixed(1)},${(ay+d).toFixed(1)} ${(ax-d).toFixed(1)},${ay.toFixed(1)}" fill="#b9f578" stroke="#101816" stroke-width="1.4"/>`;
        }
        if (analysis.maxDecel && inView(analysis.maxDecel.t)) {
            const dx=xOf(analysis.maxDecel.t), dy=yOf(analysis.maxDecel.v), d=4.5;
            svg+=`<polygon points="${dx.toFixed(1)},${(dy-d).toFixed(1)} ${(dx+d).toFixed(1)},${dy.toFixed(1)} ${dx.toFixed(1)},${(dy+d).toFixed(1)} ${(dx-d).toFixed(1)},${dy.toFixed(1)}" fill="#efaa8b" stroke="#101816" stroke-width="1.4"/>`;
        }
        let sprintBadgeBox=null;
        if (analysis.sprint && analysis.sprint.tEnd>=viewStart && analysis.sprint.tStart<=viewEnd) {
            const sp=analysis.sprint;
            const x1=xOf(sp.tStart), y1=yOf(sp.vStart), x2=xOf(sp.tEnd), y2=yOf(sp.vEnd);
            if (inView(sp.tStart)) svg+=`<circle cx="${x1.toFixed(1)}" cy="${y1.toFixed(1)}" r="4" fill="#101816" stroke="#b9f578" stroke-width="2"/>`;
            if (inView(sp.tEnd)) svg+=`<circle cx="${x2.toFixed(1)}" cy="${y2.toFixed(1)}" r="4" fill="#101816" stroke="#b9f578" stroke-width="2"/>`;
            const label=`0–${targetSpeed}: ${sp.mode==='estimated'?'~':''}${fmtNum(sp.duration,2)} s`;
            const bw=Math.max(76,label.length*5.8+14);
            const cx=Math.max(padL+bw/2+2,Math.min(W-padR-bw/2-2,(x1+x2)/2));
            const cy=11;
            sprintBadgeBox={cx,bw,cy};
            svg+=`<rect x="${(cx-bw/2).toFixed(1)}" y="${(cy-9).toFixed(1)}" width="${bw.toFixed(1)}" height="17" rx="5" fill="#19231f" fill-opacity="0.95" stroke="#b9f578" stroke-opacity="0.7" stroke-width="1"/>`;
            svg+=`<text x="${cx.toFixed(1)}" y="${(cy+3).toFixed(1)}" text-anchor="middle" fill="#b9f578" font-size="9.5" font-weight="600">${label}</text>`;
        }
        if (analysis.brake && analysis.brake.tEnd>=viewStart && analysis.brake.tStart<=viewEnd) {
            const br=analysis.brake;
            const x1=xOf(br.tStart), y1=yOf(br.vStart), x2=xOf(br.tEnd), y2=yOf(br.vEnd);
            if (inView(br.tStart)) svg+=`<circle cx="${x1.toFixed(1)}" cy="${y1.toFixed(1)}" r="4" fill="#101816" stroke="#f0c47c" stroke-width="2"/>`;
            if (inView(br.tEnd)) svg+=`<circle cx="${x2.toFixed(1)}" cy="${y2.toFixed(1)}" r="4" fill="#101816" stroke="#f0c47c" stroke-width="2"/>`;
            const label=`${targetSpeed}–0: ${br.mode==='estimated'?'~':''}${fmtNum(br.duration,2)} s`;
            const bw=Math.max(76,label.length*5.8+14);
            const cx=Math.max(padL+bw/2+2,Math.min(W-padR-bw/2-2,(x1+x2)/2));
            const overlaps=sprintBadgeBox && Math.abs(cx-sprintBadgeBox.cx)<(bw+sprintBadgeBox.bw)/2+6;
            const cy=overlaps ? 29 : 11;
            svg+=`<rect x="${(cx-bw/2).toFixed(1)}" y="${(cy-9).toFixed(1)}" width="${bw.toFixed(1)}" height="17" rx="5" fill="#19231f" fill-opacity="0.95" stroke="#f0c47c" stroke-opacity="0.7" stroke-width="1"/>`;
            svg+=`<text x="${cx.toFixed(1)}" y="${(cy+3).toFixed(1)}" text-anchor="middle" fill="#f0c47c" font-size="9.5" font-weight="600">${label}</text>`;
        }
        if (!opts.compact && opts.inspectedSample && inView(opts.inspectedSample.t)) {
            const ix=xOf(opts.inspectedSample.t).toFixed(1), iy=yOf(opts.inspectedSample.v).toFixed(1);
            svg+=`<line x1="${ix}" y1="${padT}" x2="${ix}" y2="${baseY}" stroke="#f1f5ef" stroke-opacity="0.5" stroke-width="1.1"/>`;
            svg+=`<circle cx="${ix}" cy="${iy}" r="4.8" fill="#101816" stroke="#f1f5ef" stroke-width="2.2"/>`;
        }
        svgEl.innerHTML=svg;
    }
    function renderPhaseStat(valueEl,metaEl,phase,isBrake,emptyKey,samples0T,showTimings) {
        if (!phase) {
            valueEl.textContent='—';
            valueEl.className='stat-value';
            metaEl.textContent=t(emptyKey);
            return;
        }
        valueEl.textContent=(phase.mode==='estimated'?'~':'')+fmtNum(phase.duration,2)+' s';
        valueEl.className='stat-value '+(isBrake?'warn':(phase.mode==='measured'?'accent':'warn'));
        metaEl.textContent='';
        const badge=document.createElement('span');
        badge.className='stat-badge '+phase.mode;
        badge.textContent=t(phase.mode==='measured'?'Gemessen':'Geschätzt');
        const avg=document.createElement('span');
        avg.style.whiteSpace='nowrap';
        avg.textContent='Ø '+(isBrake?'−':'')+fmtNum(phase.avgAccel,1)+' m/s²';
        metaEl.append(badge,avg);
        if (phase.standstillNoise) {
            const startInfo=document.createElement('span');
            startInfo.style.whiteSpace='nowrap';
            startInfo.textContent='· '+t('Start ~')+fmtNum(phase.vStart,1)+' km/h';
            metaEl.append(startInfo);
        } else if (phase.mode==='estimated') {
            const range=document.createElement('span');
            range.style.whiteSpace='nowrap';
            range.textContent='· '+Math.round(phase.vStart)+'–'+Math.round(phase.vEnd)+' km/h';
            metaEl.append(range);
        }
        if (showTimings && Number.isFinite(samples0T)) {
            const span=document.createElement('span');
            span.className='stat-range';
            span.textContent=fmtNum((phase.tStart-samples0T)/1000,1)+' → '+fmtNum((phase.tEnd-samples0T)/1000,1)+' s';
            metaEl.append(span);
        }
    }
    function populateAnalysisStats(prefix,samples,analysis,targetSpeed,showTimings) {
        const el=name=>$(prefix ? prefix+name[0].toUpperCase()+name.slice(1) : name);
        const samples0T=samples?.length ? samples[0].t : null;
        el('zeroToPeakLabel').textContent=analysis.peakSpeed>0
            ? '0 → Max ('+fmtNum(analysis.peakSpeed,1)+' km/h)'
            : '0 → Max';
        el('sprintLabel').textContent='0–'+targetSpeed+' km/h';
        el('brakeLabel').textContent=targetSpeed+'–0 km/h';
        renderPhaseStat(el('zeroToPeakValue'),el('zeroToPeakMeta'),analysis.zeroToPeak,false,'Warte auf Beschleunigung',samples0T,showTimings);
        if (analysis.maxAccel) {
            const a=analysis.maxAccel.a;
            el('accelMaxValue').textContent='+'+fmtNum(a,1)+' m/s²';
            el('accelMaxMeta').textContent=fmtNum(a*3.6,1)+' km/h/s · '+fmtNum(a/9.80665,2)+' g';
        } else {
            el('accelMaxValue').textContent='—';
            el('accelMaxMeta').textContent='—';
        }
        if (analysis.maxDecel) {
            const d=Math.abs(analysis.maxDecel.a);
            el('decelMaxValue').textContent='−'+fmtNum(d,1)+' m/s²';
            el('decelMaxMeta').textContent='−'+fmtNum(d*3.6,1)+' km/h/s · '+fmtNum(d/9.80665,2)+' g';
        } else {
            el('decelMaxValue').textContent='—';
            el('decelMaxMeta').textContent='—';
        }
        renderPhaseStat(el('sprintValue'),el('sprintMeta'),analysis.sprint,false,'Warte auf Beschleunigung',samples0T,showTimings);
        renderPhaseStat(el('brakeValue'),el('brakeMeta'),analysis.brake,true,'Warte auf Bremsung',samples0T,showTimings);
    }
    function activeTrace() {
        const isLive=selectedTraceId==='live';
        const archived=!isLive ? archivedRunTraces.get(selectedTraceId) : null;
        const liveNow=isLive || !archived;
        const samples=liveNow ? (graphPaused && pausedSamples ? pausedSamples : currentRunSamples) : archived.samples;
        const analysis=analyzeTelemetry(samples,telemetryTargetSpeed);
        const num=!isLive ? historyOrder.get(selectedTraceId) : null;
        const traceLabel=liveNow ? t('Aktueller Lauf') : ((num?'#'+String(num).padStart(2,'0'):t('Messung')));
        return {samples,analysis,traceLabel,isLive:liveNow};
    }
    function traceWindow(samples,isLive,maxWindowMs=0) {
        if (!samples || samples.length<2) return {startMs:0,endMs:5000,spanMs:5000};
        const t0=samples[0].t, tLast=samples[samples.length-1].t;
        const fullSpan=Math.max(5000,tLast-t0);
        const spanMs=maxWindowMs>0 ? Math.min(fullSpan,maxWindowMs) : fullSpan;
        return isLive ? {startMs:tLast-spanMs,endMs:tLast,spanMs} : {startMs:t0,endMs:t0+spanMs,spanMs};
    }
    function setZoomRange(s,e) {
        const {samples}=activeTrace();
        const spanMs=samples.length>=2 ? Math.max(5000,samples[samples.length-1].t-samples[0].t) : 5000;
        const minSpan=Math.min(1,Math.max(0.04,1500/spanMs));
        const span=Math.max(minSpan,Math.min(1,e-s));
        let ns=Math.max(0,Math.min(1-span,s)), ne=ns+span;
        zoomStart=ns; zoomEnd=ne;
    }
    function zoomBy(factor,anchorFrac=0.5) {
        const curSpan=zoomEnd-zoomStart;
        const {samples}=activeTrace();
        const spanMs=samples.length>=2 ? Math.max(5000,samples[samples.length-1].t-samples[0].t) : 5000;
        const minSpan=Math.min(1,Math.max(0.04,1500/spanMs));
        const nextSpan=Math.max(minSpan,Math.min(1,curSpan/factor));
        const center=zoomStart+anchorFrac*curSpan;
        setZoomRange(center-anchorFrac*nextSpan,center+(1-anchorFrac)*nextSpan);
        renderGraphView();
    }
    function toggleGraphPause() {
        const {isLive}=activeTrace();
        if (!isLive) return;
        graphPaused=!graphPaused;
        pausedSamples=graphPaused ? currentRunSamples.slice() : null;
        renderTelemetry();
    }
    function renderPauseButton(btn,isLive) {
        btn.hidden=!isLive;
        btn.classList.toggle('paused',graphPaused && isLive);
        btn.textContent=graphPaused && isLive ? '▶ '+t('Fortsetzen') : '⏸ '+t('Pausieren');
    }
    function nearestSampleIndex(samples,targetT) {
        if (!samples.length) return -1;
        let lo=0,hi=samples.length-1;
        while (lo<hi) {
            const mid=(lo+hi)>>1;
            if (samples[mid].t<targetT) lo=mid+1; else hi=mid;
        }
        if (lo>0 && Math.abs(samples[lo-1].t-targetT)<Math.abs(samples[lo].t-targetT)) return lo-1;
        return lo;
    }
    function renderGraphMinimap(samples,peakSpeed,isLive) {
        const wrap=$('graphMinimapWrap');
        const span=zoomEnd-zoomStart;
        if (!samples || samples.length<2 || span>=0.99) { wrap.hidden=true; return; }
        wrap.hidden=false;
        const W=440,H=44,padL=34,padR=28,padT=5,padB=5;
        const plotW=W-padL-padR, plotH=H-padT-padB;
        const win=traceWindow(samples,isLive);
        const yMax=Math.max(telemetryTargetSpeed*1.1,peakSpeed*1.05,40);
        const xOf=t=>padL+Math.max(0,Math.min(1,(t-win.startMs)/win.spanMs))*plotW;
        const yOf=v=>padT+(1-Math.max(0,Math.min(yMax,v))/yMax)*plotH;
        let d='';
        const step=Math.max(1,Math.floor(samples.length/300));
        for (let i=0;i<samples.length;i+=step) {
            d+=(i===0 || samples[i].t-samples[Math.max(0,i-step)].t>GAP_BREAK_MS?'M':'L')+xOf(samples[i].t).toFixed(1)+','+yOf(samples[i].v).toFixed(1);
        }
        if ((samples.length-1)%step!==0) {
            const last=samples[samples.length-1];
            d+='L'+xOf(last.t).toFixed(1)+','+yOf(last.v).toFixed(1);
        }
        const x1=padL+zoomStart*plotW, x2=padL+zoomEnd*plotW;
        let svg=`<path d="${d}" fill="none" stroke="#52614f" stroke-width="1.4"/>`;
        svg+=`<rect x="${padL}" y="${padT}" width="${Math.max(0,x1-padL).toFixed(1)}" height="${plotH}" fill="rgba(16,24,22,0.72)"/>`;
        svg+=`<rect x="${x2.toFixed(1)}" y="${padT}" width="${Math.max(0,padL+plotW-x2).toFixed(1)}" height="${plotH}" fill="rgba(16,24,22,0.72)"/>`;
        svg+=`<rect x="${x1.toFixed(1)}" y="${padT}" width="${Math.max(6,x2-x1).toFixed(1)}" height="${plotH}" rx="4" fill="rgba(185,245,120,0.12)" stroke="#b9f578" stroke-width="1.4"/>`;
        $('graphMinimapSvg').innerHTML=svg;
    }
    function renderGraphView() {
        [50,80,100].forEach(v=>{
            const btn=$('graphTargetBtn'+v);
            btn.classList.toggle('active',telemetryTargetSpeed===v);
            btn.setAttribute('aria-pressed',telemetryTargetSpeed===v?'true':'false');
        });
        const {samples,analysis,traceLabel,isLive}=activeTrace();
        const pausedTag=isLive && graphPaused ? ' · '+t('Pausiert') : '';
        $('graphViewMeta').textContent=samples.length>=2
            ? traceLabel+pausedTag+' · '+fmtNum(analysis.duration,1)+' s · '+samples.length+' '+t('Punkte')+' · '+fmtNum(analysis.peakSpeed,1)+' km/h'
            : traceLabel+pausedTag;
        renderPauseButton($('graphPauseBtn'),isLive);
        const zoomSpan=Math.max(0.04,zoomEnd-zoomStart);
        $('zoomResetBtn').textContent=zoomSpan>=0.99 ? '1×' : fmtNum(1/zoomSpan,1)+'×';
        $('zoomOutBtn').disabled=zoomSpan>=0.99;
        $('zoomInBtn').disabled=zoomSpan<=0.045;
        let viewStartMs=0, viewEndMs=5000, inspectedSample=null, inspectIdx=-1;
        if (samples.length>=2) {
            const win=traceWindow(samples,isLive);
            viewStartMs=win.startMs+zoomStart*win.spanMs;
            viewEndMs=win.startMs+zoomEnd*win.spanMs;
            const targetT=inspectedTimeMs!==null ? Math.max(samples[0].t,Math.min(samples[samples.length-1].t,inspectedTimeMs)) : (analysis.peakIndex>=0 ? samples[analysis.peakIndex].t : samples[samples.length-1].t);
            inspectIdx=nearestSampleIndex(samples,targetT);
            if (inspectIdx>=0) inspectedSample=samples[inspectIdx];
        }
        buildTelemetrySvg($('graphDetailSvg'),$('graphDetailEmpty'),samples,analysis,telemetryTargetSpeed,{height:252,viewStartMs,viewEndMs,inspectedSample,isLive,compact:false});
        renderGraphMinimap(samples,analysis.peakSpeed,isLive);
        if (inspectedSample && samples.length>=2) {
            const relSec=isLive ? (inspectedSample.t-samples[samples.length-1].t)/1000 : Math.max(0,(inspectedSample.t-samples[0].t)/1000);
            $('inspectTime').textContent=Math.abs(relSec)<0.005 ? '0,00 s' : (relSec<0?'−':'')+fmtNum(Math.abs(relSec),2)+' s';
            $('inspectSpeed').textContent=fmtNum(inspectedSample.v,1)+' km/h';
            const a=sampleAccelAt(samples,inspectIdx);
            $('inspectAccel').textContent=a===null ? '—' : (a>=0?'+':'−')+fmtNum(Math.abs(a),1)+' m/s²';
            $('inspectAccelG').textContent=a===null ? '' : fmtNum(Math.abs(a)/9.80665,2)+' g';
        } else {
            $('inspectTime').textContent='—';
            $('inspectSpeed').textContent='—';
            $('inspectAccel').textContent='—';
            $('inspectAccelG').textContent='';
        }
        populateAnalysisStats('graph',samples,analysis,telemetryTargetSpeed,true);
    }
    function renderTelemetry() {
        [50,80,100].forEach(v=>{
            const btn=$('targetBtn'+v);
            btn.classList.toggle('active',telemetryTargetSpeed===v);
            btn.setAttribute('aria-pressed',telemetryTargetSpeed===v?'true':'false');
        });
        renderTelemetryRunBar();
        const {samples,analysis,traceLabel,isLive}=activeTrace();
        const pausedTag=isLive && graphPaused ? ' · '+t('Pausiert') : '';
        $('telemetryMeta').textContent=samples.length>=2
            ? traceLabel+pausedTag+' · '+fmtNum(analysis.duration,1)+' s · '+fmtNum(analysis.peakSpeed,1)+' km/h'
            : traceLabel+pausedTag;
        renderPauseButton($('telemetryPauseBtn'),isLive);
        $('legendSprintLabel').textContent='0–'+telemetryTargetSpeed+' km/h';
        $('legendBrakeLabel').textContent=telemetryTargetSpeed+'–0 km/h';
        const win=traceWindow(samples,isLive,isLive?LIVE_VIEW_WINDOW_MS:0);
        buildTelemetrySvg($('telemetrySvg'),$('telemetryEmpty'),samples,analysis,telemetryTargetSpeed,{height:228,viewStartMs:win.startMs,viewEndMs:win.endMs,isLive,compact:true});
        populateAnalysisStats('',samples,analysis,telemetryTargetSpeed,false);
        if (graphViewOpen) renderGraphView();
    }
    [50,80,100].forEach(v=>{
        $('targetBtn'+v).addEventListener('click',()=>{ telemetryTargetSpeed=v; renderTelemetry(); });
        $('graphTargetBtn'+v).addEventListener('click',()=>{ telemetryTargetSpeed=v; renderTelemetry(); });
    });
    $('telemetryPauseBtn').addEventListener('click',toggleGraphPause);
    $('graphPauseBtn').addEventListener('click',toggleGraphPause);
    $('zoomInBtn').addEventListener('click',()=>zoomBy(1.6));
    $('zoomOutBtn').addEventListener('click',()=>zoomBy(1/1.6));
    $('zoomResetBtn').addEventListener('click',()=>{ zoomStart=0; zoomEnd=1; renderGraphView(); });
    function clientPlotFrac(el,clientX) {
        const rect=el.getBoundingClientRect?.();
        if (!rect || rect.width<=0) return null;
        const svgX=((clientX-rect.left)/rect.width)*440;
        return Math.max(0,Math.min(1,(svgX-34)/378));
    }
    function inspectAtClientX(clientX) {
        const {samples,isLive}=activeTrace();
        if (samples.length<2) return;
        const frac=clientPlotFrac($('graphDetailChart'),clientX);
        if (frac===null) return;
        const win=traceWindow(samples,isLive);
        const viewStart=win.startMs+zoomStart*win.spanMs, viewSpan=(zoomEnd-zoomStart)*win.spanMs;
        const idx=nearestSampleIndex(samples,viewStart+frac*viewSpan);
        if (idx>=0) { inspectedTimeMs=samples[idx].t; renderGraphView(); }
    }
    let mouseInspecting=false, pinchState=null, minimapDragging=false;
    $('graphDetailChart').addEventListener('mousedown',e=>{ mouseInspecting=true; inspectAtClientX(e.clientX); });
    window.addEventListener('mousemove',e=>{ if (mouseInspecting && graphViewOpen) inspectAtClientX(e.clientX); });
    window.addEventListener('mouseup',()=>{ mouseInspecting=false; minimapDragging=false; });
    $('graphDetailChart').addEventListener('wheel',e=>{
        if (!graphViewOpen) return;
        e.preventDefault();
        const frac=clientPlotFrac($('graphDetailChart'),e.clientX) ?? 0.5;
        zoomBy(e.deltaY<0 ? 1.25 : 1/1.25, frac);
    },{passive:false});
    $('graphDetailChart').addEventListener('touchstart',e=>{
        if (e.touches.length===2) {
            e.preventDefault();
            const [a,b]=e.touches;
            const dist=Math.hypot(b.clientX-a.clientX,b.clientY-a.clientY);
            const anchor=clientPlotFrac($('graphDetailChart'),(a.clientX+b.clientX)/2) ?? 0.5;
            pinchState={dist:Math.max(10,dist),start:zoomStart,end:zoomEnd,anchor};
        } else if (e.touches.length===1) {
            pinchState=null;
            e.preventDefault();
            inspectAtClientX(e.touches[0].clientX);
        }
    },{passive:false});
    $('graphDetailChart').addEventListener('touchmove',e=>{
        if (e.touches.length===2 && pinchState) {
            e.preventDefault();
            const [a,b]=e.touches;
            const dist=Math.hypot(b.clientX-a.clientX,b.clientY-a.clientY);
            const scale=dist/pinchState.dist;
            const {samples}=activeTrace();
            const spanMs=samples.length>=2 ? Math.max(5000,samples[samples.length-1].t-samples[0].t) : 5000;
            const minSpan=Math.min(1,Math.max(0.04,1500/spanMs));
            const curSpan=pinchState.end-pinchState.start;
            const nextSpan=Math.max(minSpan,Math.min(1,curSpan/scale));
            const center=pinchState.start+pinchState.anchor*curSpan;
            setZoomRange(center-pinchState.anchor*nextSpan,center+(1-pinchState.anchor)*nextSpan,'custom');
            renderGraphView();
        } else if (e.touches.length===1 && !pinchState) {
            e.preventDefault();
            inspectAtClientX(e.touches[0].clientX);
        }
    },{passive:false});
    $('graphDetailChart').addEventListener('touchend',e=>{ if (e.touches.length<2) pinchState=null; });
    function panMinimapAt(clientX) {
        const frac=clientPlotFrac($('graphMinimapWrap'),clientX);
        if (frac===null) return;
        const span=zoomEnd-zoomStart;
        setZoomRange(frac-span/2,frac+span/2,'custom');
        renderGraphView();
    }
    $('graphMinimapWrap').addEventListener('mousedown',e=>{ minimapDragging=true; panMinimapAt(e.clientX); });
    window.addEventListener('mousemove',e=>{ if (minimapDragging && graphViewOpen) panMinimapAt(e.clientX); });
    $('graphMinimapWrap').addEventListener('touchstart',e=>{ if (e.touches.length===1) { e.preventDefault(); panMinimapAt(e.touches[0].clientX); } },{passive:false});
    $('graphMinimapWrap').addEventListener('touchmove',e=>{ if (e.touches.length===1) { e.preventDefault(); panMinimapAt(e.touches[0].clientX); } },{passive:false});
    function parsePeak(payload) {
        const fields = payload.split('|');
        if (!fields[0].trim()) return null;
        const speed = Number(fields[0]);
        if (!Number.isFinite(speed) || speed < 0) return null;
        let quality = null;
        if ((fields.length === 6 || fields.length === 7 || fields.length === 8) && fields.slice(1,6).every(v => v.trim() && Number.isFinite(Number(v)))) {
            const [score, sats, hdop, age, stable] = fields.slice(1,6).map(Number);
            const accuracy=fields.length===8 && fields[7].trim() && Number.isFinite(Number(fields[7])) ? Number(fields[7]) : null;
            const accepted=fields.length===8 ? accuracy!==null && accuracy>=0 && accuracy<=0.5 && hdop>=0 : hdop>0 && hdop<=2;
            if (Number.isInteger(score) && score >= 0 && score <= 100 && Number.isInteger(sats) && sats >= 6 && sats <= 99 && accepted && age >= 0 && age <= 500 && stable >= 0 && stable <= 2000) {
                quality = {score, sats, hdop, age, stable};
                if(accuracy!==null) quality.speedAccuracy=accuracy;
            }
        }
        const source=(fields.length===7 || fields.length===8) && /^[a-f0-9]{16}:[1-9][0-9]*$/.test(fields[6]) ? fields[6] : null;
        return {speed, quality, source};
    }
    function integrityLabel(node,score) {
        const icon=document.createElement('span'); icon.className='integrity-icon';
        icon.innerHTML='<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.5" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><path d="M12 3 4.5 6v5.5c0 4.2 3.1 7.4 7.5 9.5 4.4-2.1 7.5-5.3 7.5-9.5V6L12 3Z"/><path d="m8.5 12 2.3 2.3 4.7-4.8"/></svg>';
        const title=document.createElement('span'); tr(title,'GPS-Integrität');
        const value=document.createElement('span'); value.textContent=' '+score+'/100'; value.style.whiteSpace='pre';
        node.append(icon,title,value);
    }
    function observedElement(peak,main=false,infoOpen=false) {
        const box=document.createElement('div');box.className='observed-peak';
        const heading=document.createElement('div');heading.className='observed-heading';
        const label=document.createElement('span');tr(label,'Gemessene Spitze');
        const value=document.createElement('span');value.className='observed-value';value.append(numeric(peak.speed));
        const unit=document.createElement('small');unit.textContent='km/h';value.append(unit);
        const title=document.createElement('div');title.className='peak-heading';
        const info=document.createElement('details');info.className='peak-info';
        if(main){info.id='observedPeakInfo';info.open=infoOpen;}
        const trigger=document.createElement('summary');trigger.setAttribute('aria-label','Info');trigger.innerHTML='<span aria-hidden="true">i</span>';
        const explanation=document.createElement('p');tr(explanation,'Höchste gemessene Geschwindigkeit mit gültigem Fix, auch außerhalb der Qualitätsgrenzen.');
        info.append(trigger,explanation);title.append(label,info);heading.append(title,value);
        box.append(heading,qualityElement(peak.sats>0?peak:null));return box;
    }
    function qualityElement(q) {
        if (!q) {
            const unknown = document.createElement('p');
            unknown.className = 'quality-unknown';
            integrityLabel(unknown,'—');
            return unknown;
        }
        const details = document.createElement('details');
        details.className = 'quality' + (q.score >= 85 ? '' : q.score >= 65 ? ' medium' : ' low');
        const summary = document.createElement('summary');
        const label = document.createElement('span');
        label.className = 'quality-score';
        integrityLabel(label,q.score);
        summary.append(label);
        const factors = document.createElement('dl');
        factors.className = 'quality-factors';
        const entries = [['Satelliten', q.sats], ['HDOP', q.hdop>0 ? numeric(q.hdop,2) : '—'], ['Stabilität', q.stable]];
        if(Number.isFinite(q.speedAccuracy) && q.speedAccuracy>=0) entries.unshift(['Geschwindigkeitsunsicherheit',numeric(q.speedAccuracy*3.6,2)]);
        if (!(Number.isFinite(q.speedAccuracy) && q.speedAccuracy>=0)) entries.splice(entries.length-1,0,['Datenalter', Math.round(q.age)+' ms']);
        entries.forEach(([name, value]) => {
            const item = document.createElement('div'), term = document.createElement('dt'), description = document.createElement('dd');
            tr(term,name);
            if (name==='Stabilität') description.append(value>=2000 ? '≥ ' : '',numeric(value/1000),' s');
            else { description.append(value); if(name==='Geschwindigkeitsunsicherheit') description.append(' km/h'); }
            item.append(term, description);
            factors.append(item);
        });
        details.append(summary, factors);
        return details;
    }
    function addVelocity(peak) {
        const {speed, quality} = peak;
        if (peak.source && historySources.has(peak.source)) return;
        if(peak.source) historySources.add(peak.source);
        const raw=peak.source?observedHistory.get(peak.source):null;
        const qualified=raw?.qualified!==false;
        velocityCounter++;
        if (peak.source) historyOrder.set(peak.source, velocityCounter);
        const row = document.createElement('li');
        const label = document.createElement('span');
        label.className = 'measurement-label';
        const index = document.createElement('span');
        index.className = 'measurement-index';
        index.textContent = String(velocityCounter).padStart(2, '0');
        const title=document.createElement('span'); tr(title,qualified?'Messung':'Ungeprüfter Run');
        label.append(index,title);
        const reading = document.createElement('span');
        reading.className = 'measurement-value';
        reading.append(numeric(speed));
        {
            const unit = document.createElement('small');
            unit.textContent = 'km/h';
            reading.append(unit);
        }
        row.append(label,reading,qualityElement(qualified?quality:(raw?.sats>0?raw:null)));
        if(qualified && raw && raw.speed>speed) row.append(observedElement(raw));
        if (peak.source && quality && qualified) {
            const button=document.createElement('button'); button.type='button'; button.className='record-action';
            button.addEventListener('click',()=>openRecord(peak));
            row.append(button); temporaryRows.set(peak.source,{title,button});
            refreshTemporaryRows();
        }
        if (peak.source) {
            const remove=document.createElement('button'); remove.type='button'; remove.className='history-delete';
            remove.setAttribute('data-i18n-aria','Aus Verlauf löschen');
            remove.setAttribute('aria-label',t('Aus Verlauf löschen'));
            remove.innerHTML='<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.7" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path d="M3 6h18M9 6V4h6v2M5 6l1 14h12l1-14M10 10v6m4-6v6"/></svg>';
            remove.disabled=!connected || otaState.busy;
            remove.addEventListener('click',()=>{
                if (!connected || otaState.busy) return;
                confirmAction('Aus Verlauf löschen','Diese Messung aus dem temporären Verlauf löschen?','Aus Verlauf löschen',()=>{
                    if(sendCommand('HistoryDelete|'+peak.source)) remove.disabled=true;
                });
            });
            row.append(remove); historyDeleteButtons.set(peak.source,remove);
        }
        $('velocityListUl').prepend(row);
        $('emptyHistory').hidden = true;
        measurementCount();
        renderTelemetryRunBar();
    }
    function receive(data) {
        if (typeof data !== 'string') return;
        lastMessage = Date.now();
        const split = data.indexOf('_');
        const type = data.slice(0, split), value = data.slice(split + 1);
        if(type==='deviceLanguage') {
            try {const settings=JSON.parse(value);if(settings.language!=='de' && settings.language!=='en')return;
                deviceLanguage=settings.language; $('deviceLanguage').value=deviceLanguage;
                clearTimeout(deviceLanguageTimer); $('deviceLanguageSave').disabled=!connected;
                tr($('deviceLanguageStatus'),settings.ok ? (deviceLanguagePending?'Gerätesprache gespeichert':''):'Speichern fehlgeschlagen');deviceLanguagePending=false;
            } catch(_){}
        } else if(type==='battery') {
            try {
                const data=JSON.parse(value);
                if(typeof data.valid!=='boolean' || !Number.isFinite(data.voltage) || data.voltage<0 || data.voltage>6 ||
                    !Number.isInteger(data.percent) || data.percent<0 || data.percent>100 ||
                    !Number.isInteger(data.raw) || data.raw<0 || data.raw>1023 ||
                    !Number.isFinite(data.filteredRaw) || data.filteredRaw<0 || data.filteredRaw>1023)return;
                batterySnapshot=data;renderBattery();
            } catch(_){}
        } else if(type==='historyDeleted') {
            velocityCounter=0;
            temporaryRows.clear(); historyDeleteButtons.clear(); observedHistory.clear(); historySources.clear(); historyOrder.clear();
            if (value) archivedRunTraces.delete(value);
            if (selectedTraceId===value) { selectedTraceId='live'; graphPaused=false; pausedSamples=null; zoomStart=0; zoomEnd=1; inspectedTimeMs=null; }
            $('velocityListUl').textContent=''; $('emptyHistory').hidden=false; measurementCount();
            renderTelemetry();
            sendCommand('VelocityListRequest');
        } else if(type==='ota') {try { const status=JSON.parse(value);if(typeof status.active!=='boolean' || typeof status.busy!=='boolean' || !Number.isFinite(status.seconds))return;const progress=Number.isFinite(status.progress)?Math.max(0,Math.min(100,Math.round(status.progress))):null;otaRestarting=!status.error && progress===100;otaState={...status,progress};renderOta();buttonState();}catch(_){}
        } else if(type==='runObserved' || type==='observedHistory') {
            try {
                const peak=JSON.parse(value);
                if(peak!==null && (!Number.isFinite(peak.speed) || peak.speed<0))return;
                if(type==='runObserved') {
                    hasObservedMaximum=!!peak;observedPeakSpeed=peak ? peak.speed : null;
                    const infoOpen=$('observedPeakInfo')?.open===true;
                    $('observedMaximum').textContent='';$('observedMaximum').hidden=!peak;
                    if(peak)$('observedMaximum').append(observedElement(peak,true,infoOpen));
                    updatePeakVisibility();
                    buttonState();
                } else if(peak && typeof peak.source==='string') observedHistory.set(peak.source,peak);
            } catch(_) {}
        } else if (type === 'diag') {
            try {
                const snapshot=JSON.parse(value);
                if (!Array.isArray(snapshot.rates) || (snapshot.rates.length!==4 && snapshot.rates.length!==5) || !snapshot.rates.every(v=>Number.isFinite(v) && v>=0)) return;
                diagnosticSnapshot=snapshot; renderDiagnostics(); renderSpeed();
            } catch (_) {}
        } else if (type === 'records') {
            try {
                const snapshot=JSON.parse(value);
                if (!Array.isArray(snapshot.items)) return;
                records=snapshot.items; recordWritable=snapshot.writable===true; recordLimit=snapshot.limit;
                recordRecoverable=snapshot.recoverable===true;
                tr($('recordStorageStatus'),recordWritable ? '' : recordErrors.storage);
                renderRecords();
            } catch (_) {}
        } else if (type === 'recordResult') {
            try {
                const result=JSON.parse(value);
                if (result.request!==recordPending) return;
                clearTimeout(recordTimer); recordPending=null; recordBusy(false);
                if (result.ok) $('recordDialog').close();
                else {
                    const error=recordErrors[result.error] || 'Speichern fehlgeschlagen';
                    tr($('recordError'),error);
                    if (!editing) tr($('recordStorageStatus'),error);
                }
            } catch (_) {}
        } else if (type === 'time') {
            const seconds = Number(value);
            if (!Number.isFinite(seconds) || seconds < 0) return;
            if (lastUptimeSeconds!==null && seconds<lastUptimeSeconds) {
                currentRunSamples=[]; archivedRunTraces.clear(); historyOrder.clear(); pendingRunTrace=null; selectedTraceId='live'; telemetryFixLost=false;
                graphPaused=false; pausedSamples=null; zoomStart=0; zoomEnd=1; inspectedTimeMs=null;
                renderTelemetry();
            }
            lastUptimeSeconds=seconds;
            const h = Math.floor(seconds / 3600), m = Math.floor(seconds / 60) % 60, s = seconds % 60;
            $('time').textContent = (h ? String(h).padStart(2,'0') + ':' : '') + String(m).padStart(2,'0') + ':' + String(s).padStart(2,'0');
            if (gpsFix && latestSpeed!==null && currentRunSamples.length>0 && !telemetryFixLost) {
                const now=Date.now();
                if (now-currentRunSamples[currentRunSamples.length-1].t>=950) {
                    pushTelemetryPoint(now,latestSpeed,false);
                    if (selectedTraceId==='live' && !graphPaused) renderTelemetry();
                }
            }
        } else if (type === 'sats') {
            $('sats').textContent = /^\d+$/.test(value) ? value : '—';
        } else if (type === 'fix') {
            const nextFix = value === 'Ja';
            if (!nextFix) telemetryFixLost = true;
            else if (!gpsFix && latestSpeed!==null && currentRunSamples.length===0) {
                pushTelemetryPoint(Date.now(),latestSpeed,false);
                if (selectedTraceId==='live') renderTelemetry();
            }
            gpsFix = nextFix;
            tr($('fix'),gpsFix ? 'Ja' : value === 'Nein' ? 'Nein' : '—');
            renderSpeed();
        } else if (type === 'curVelocity') {
            const valid = Number.isFinite(Number(value)) && Number(value) >= 0;
            latestSpeed = valid ? Number(value) : null;
            if (valid && gpsFix) {
                pushTelemetryPoint(Date.now(),latestSpeed,true);
                if (selectedTraceId==='live') renderTelemetry();
            }
            renderSpeed();
        } else if (type === 'runMax') {
            if (value !== lastRunPayload) {
                lastRunPayload = value;
                const peak = parsePeak(value);
                hasRunMaximum = !!peak;
                $('maxValue').textContent = peak ? number(peak.speed) : '—';
                $('maxQuality').textContent = '';
                $('maxQuality').hidden = !peak;
                if (peak) $('maxQuality').append(qualityElement(peak.quality));
            }
            buttonState();
            updatePeakVisibility();
        } else if (type === 'velocity') {
            clearTimeout(responseTimer);
            pending = false;
            const peak = parsePeak(value);
            tr($('confirmStatus'),peak ? '' : 'Keine gültige Messung');
            if (peak) {
                const trace=(pendingRunTrace && pendingRunTrace.length) ? pendingRunTrace : currentRunSamples.slice();
                if (peak.source && trace.length) archivedRunTraces.set(peak.source,{samples:trace,peakSpeed:peak.speed});
                currentRunSamples=[]; telemetryFixLost=false;
                if (selectedTraceId==='live') { graphPaused=false; pausedSamples=null; zoomStart=0; zoomEnd=1; inspectedTimeMs=null; }
                addVelocity(peak);
                renderTelemetry();
            }
            pendingRunTrace=null;
            buttonState();
        } else if (type === 'velList') {
            const peak = parsePeak(value);
            if (peak) addVelocity(peak);
        }
    }
    const CONNECT_TIMEOUT_MS = 4000, STALE_CONNECTION_MS = 6000, RETRY_MS = 2000;
    let connectTimer, attemptStarted = 0, pageSuspended = false;
    function disposeSocket() {
        clearTimeout(connectTimer);
        const old = websocket;
        websocket = null;
        if (old) {
            // Late callbacks from an obsolete connection cannot alter the UI.
            old.onopen = old.onmessage = old.onclose = old.onerror = null;
            try { old.close(); } catch (_) {}
        }
    }
    function retryConnection(delay = RETRY_MS) {
        clearTimeout(reconnectTimer);
        reconnectTimer = null;
        disposeSocket();
        connectionState(false);
        if (!pageSuspended) reconnectTimer = setTimeout(connect, delay);
    }
    function sendCommand(message) {
        if (!websocket || websocket.readyState !== 1) {
            retryConnection();
            return false;
        }
        try {
            websocket.send(message);
            return true;
        } catch (_) {
            retryConnection();
            return false;
        }
    }
    function connect() {
        clearTimeout(reconnectTimer);
        reconnectTimer = null;
        if (pageSuspended) return;
        disposeSocket();
        connectionState(false);
        attemptStarted = Date.now();
        const scheme = location.protocol === 'https:' ? 'wss://' : 'ws://';
        let socket;
        try { socket = new WebSocket(scheme + location.hostname + ':81'); }
        catch (_) { retryConnection(); return; }
        websocket = socket;
        connectTimer = setTimeout(() => {
            if (websocket === socket && socket.readyState !== 1) retryConnection();
        }, CONNECT_TIMEOUT_MS);
        socket.onopen = () => {
            if (websocket !== socket) return;
            clearTimeout(connectTimer);
            lastMessage = Date.now();
            connectionState(true);
            tr($('confirmStatus'),'');
            velocityCounter = 0;
            temporaryRows.clear();historyDeleteButtons.clear();observedHistory.clear();historySources.clear();historyOrder.clear();
            $('velocityListUl').textContent = '';
            $('emptyHistory').hidden = false;
            measurementCount();
            // Only read state on reconnect. Never repeat an uncertain save/reset.
            sendCommand('VelocityListRequest');
        };
        socket.onmessage = event => {
            if (websocket === socket && socket.readyState === 1) receive(event.data);
        };
        socket.onclose = socket.onerror = () => {
            if (websocket === socket) retryConnection();
        };
    }
    function resumeConnection(force = false) {
        if (document.hidden) return;
        pageSuspended = false;
        const now = Date.now();
        if (!force && websocket && (
            (websocket.readyState === 0 && now - attemptStarted < CONNECT_TIMEOUT_MS) ||
            (websocket.readyState === 1 && now - lastMessage <= STALE_CONNECTION_MS))) return;
        retryConnection(0);
    }
    $('btn1').addEventListener('click', () => {
        if (!connected || pending || (!hasRunMaximum && !hasObservedMaximum) || websocket.readyState !== 1) return;
        pending = true;
        pendingRunTrace = currentRunSamples.slice();
        tr($('confirmStatus'),'');
        if (!sendCommand('VelocityCaptureAndReset')) { pendingRunTrace = null; return; }
        responseTimer = setTimeout(() => {
            pending = false;
            pendingRunTrace = null;
            tr($('confirmStatus'),'Keine Antwort');
            buttonState();
        }, 5000);
        buttonState();
    });
    $('refreshBtn').addEventListener('click', () => location.reload());
    setInterval(() => {
        if (pageSuspended) return;
        const now = Date.now();
        if (websocket && (
            (websocket.readyState === 0 && now - attemptStarted >= CONNECT_TIMEOUT_MS) ||
            (websocket.readyState === 1 && now - lastMessage > STALE_CONNECTION_MS) ||
            websocket.readyState >= 2)) retryConnection();
        else if (!websocket && !reconnectTimer) retryConnection(0);
    }, 1000);
    document.addEventListener('visibilitychange', () => {
        if (!document.hidden) resumeConnection();
    });
    window.addEventListener('online', () => resumeConnection(true));
    window.addEventListener('focus', () => resumeConnection());
    window.addEventListener('pageshow', event => resumeConnection(!!event.persisted));
    window.addEventListener('pagehide', () => {
        pageSuspended = true;
        clearTimeout(reconnectTimer);
        reconnectTimer = null;
        disposeSocket();
        connectionState(false);
    });
    let deviceLanguagePending=false,deviceLanguageTimer;
    $('deviceLanguage').value=deviceLanguage;
    $('deviceLanguageSave').addEventListener('click',()=>{
        if(!connected || otaState.busy || deviceLanguagePending)return;
        deviceLanguagePending=true;$('deviceLanguageSave').disabled=true;tr($('deviceLanguageStatus'),'');
        if(!sendCommand('DeviceLanguage|'+$('deviceLanguage').value)){deviceLanguagePending=false;return;}
        deviceLanguageTimer=setTimeout(()=>{deviceLanguagePending=false;$('deviceLanguageSave').disabled=!connected;tr($('deviceLanguageStatus'),'Keine Antwort');},5000);
    });
    $('languageToggle').addEventListener('click',()=>{
        language=language==='de' ? 'en' : 'de';
        applyLanguage();
    });
    applyLanguage();
    connect();
})();
</script>
</body>
</html>
)=====";
