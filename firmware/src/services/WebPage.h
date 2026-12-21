#pragma once

// Read-only status page. All controls live on the physical interface.
static const char kWebPageHtml[] = R"html(<!DOCTYPE html>
<html lang="fr">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Proofi</title>
    <style>
        * { margin: 0; padding: 0; box-sizing: border-box; }
        body {
            font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, Arial, sans-serif;
            background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
            min-height: 100vh;
            padding: 20px;
            color: #333;
        }
        .container { max-width: 640px; margin: 0 auto; }
        .header { text-align: center; color: #fff; margin-bottom: 24px; }
        .header h1 { font-size: 2.2em; margin-bottom: 8px; text-shadow: 2px 2px 4px rgba(0,0,0,0.2); }
        .card {
            background: #fff;
            border-radius: 12px;
            padding: 24px;
            box-shadow: 0 10px 30px rgba(0,0,0,0.2);
        }
        .card h2 { font-size: 1.3em; color: #667eea; margin-bottom: 18px; }
        .status-grid {
            display: grid;
            grid-template-columns: repeat(auto-fit, minmax(140px, 1fr));
            gap: 14px;
        }
        .status-item { background: #f8f9fa; padding: 16px; border-radius: 8px; text-align: center; }
        .status-label { font-size: 0.8em; color: #666; margin-bottom: 6px; text-transform: uppercase; letter-spacing: 0.5px; }
        .status-value { font-size: 1.5em; font-weight: 700; color: #667eea; }
        .temperature { font-size: 2em !important; color: #764ba2; }
        .connection { padding: 10px 14px; border-radius: 8px; margin-bottom: 16px; font-size: 0.9em; }
        .connection.online { background: #d4edda; color: #155724; }
        .connection.offline { background: #f8d7da; color: #721c24; }
        .timing { display: none; margin-top: 16px; padding: 14px; background: #f8f9fa; border-radius: 8px; line-height: 1.6; }
        .note { text-align: center; color: #fff; opacity: 0.9; margin-top: 20px; font-size: 0.9em; }
    </style>
</head>
<body>
    <div class="container">
        <div class="header">
            <h1>Proofi</h1>
            <p>État de la chambre de pousse</p>
        </div>
        <div class="card">
            <h2>Statut</h2>
            <div id="connection" class="connection offline">Connexion à l'appareil…</div>
            <div class="status-grid">
                <div class="status-item">
                    <div class="status-label">Température</div>
                    <div id="temperature" class="status-value temperature">--</div>
                </div>
                <div class="status-item">
                    <div class="status-label">Mode</div>
                    <div id="mode" class="status-value">--</div>
                </div>
                <div class="status-item">
                    <div class="status-label">Écran</div>
                    <div id="screen" class="status-value">--</div>
                </div>
            </div>
            <div id="timingInfo" class="timing">
                <div id="proofingTime"></div>
                <div id="coolingTime"></div>
            </div>
        </div>
        <p class="note">Interface de consultation. Les commandes se font sur l'appareil.</p>
    </div>
    <script>
        let socket = null;
        let proofingStartTime = null;
        let coolingEndTime = null;
        let timingInterval = null;

        function formatTime(seconds) {
            const total = Math.max(0, Math.floor(seconds));
            const hrs = Math.floor(total / 3600);
            const mins = Math.floor((total % 3600) / 60);
            const secs = total % 60;
            if (hrs > 0) return `${hrs}h ${mins}m ${secs}s`;
            if (mins > 0) return `${mins}m ${secs}s`;
            return `${secs}s`;
        }

        function setConnection(online) {
            const el = document.getElementById('connection');
            el.className = `connection ${online ? 'online' : 'offline'}`;
            el.textContent = online ? 'Connecté à l\'appareil' : 'Connexion à l\'appareil…';
        }

        function updateTiming() {
            const timingInfo = document.getElementById('timingInfo');
            const proofingTime = document.getElementById('proofingTime');
            const coolingTime = document.getElementById('coolingTime');
            let hasTiming = false;
            const now = Math.floor(Date.now() / 1000);

            if (proofingStartTime) {
                proofingTime.textContent = `Pousse : ${formatTime(now - proofingStartTime)} écoulées`;
                proofingTime.style.display = 'block';
                hasTiming = true;
            } else {
                proofingTime.style.display = 'none';
            }

            if (coolingEndTime) {
                coolingTime.textContent = `Refroidissement : ${formatTime(coolingEndTime - now)} avant le début de la pousse`;
                coolingTime.style.display = 'block';
                hasTiming = true;
            } else {
                coolingTime.style.display = 'none';
            }

            timingInfo.style.display = hasTiming ? 'block' : 'none';
            if (hasTiming && !timingInterval) {
                timingInterval = setInterval(updateTiming, 1000);
            } else if (!hasTiming && timingInterval) {
                clearInterval(timingInterval);
                timingInterval = null;
            }
        }

        function handleState(data) {
            if (data.temperature !== undefined) {
                document.getElementById('temperature').textContent =
                    data.temperature !== null ? data.temperature.toFixed(1) + '°C' : '--';
            }
            if (data.mode !== undefined) {
                document.getElementById('mode').textContent =
                    data.mode.charAt(0).toUpperCase() + data.mode.slice(1);
            }
            if (data.screenName !== undefined) {
                document.getElementById('screen').textContent = data.screenName || '--';
            }
            proofingStartTime = data.proofingStartTime || null;
            coolingEndTime = data.coolingEndTime || null;
            updateTiming();
        }

        function connect() {
            const protocol = window.location.protocol === 'https:' ? 'wss:' : 'ws:';
            socket = new WebSocket(`${protocol}//${window.location.host}/ws`);
            socket.onopen = () => {
                setConnection(true);
            };
            socket.onmessage = (event) => {
                try {
                    handleState(JSON.parse(event.data));
                } catch (error) {
                    console.error('Message invalide', error);
                }
            };
            socket.onerror = () => setConnection(false);
            socket.onclose = () => {
                setConnection(false);
                setTimeout(connect, 2000);
            };
        }

        connect();
    </script>
</body>
</html>)html";
