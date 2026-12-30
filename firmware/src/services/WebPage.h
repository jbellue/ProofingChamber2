#pragma once

// Status page with the firmware upload form and the log viewer. Chamber controls
// live on the physical interface.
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
        .note a { color: #fff; opacity: 0.7; text-decoration: underline; }
        .note a:hover { opacity: 1; }
        .ota { margin-top: 20px; }
        .ota p { color: #666; font-size: 0.9em; line-height: 1.5; margin-bottom: 16px; }
        .ota-controls { display: flex; flex-wrap: wrap; gap: 12px; align-items: center; }
        .ota input[type="file"] {
            flex: 1;
            min-width: 220px;
            padding: 10px;
            border: 1px solid #d0d7de;
            border-radius: 8px;
            background: #f8f9fa;
            color: #333;
        }
        .ota button {
            padding: 10px 18px;
            border: none;
            border-radius: 8px;
            background: #667eea;
            color: #fff;
            font-size: 1em;
            font-weight: 600;
            cursor: pointer;
        }
        .ota button:disabled { opacity: 0.6; cursor: wait; }
        .ota .progress { height: 8px; margin-top: 16px; background: #e9ecef; border-radius: 4px; overflow: hidden; }
        .ota .progress-bar { height: 100%; width: 0; background: #667eea; transition: width 0.2s ease; }
        .ota-status { margin-top: 12px; font-size: 0.9em; min-height: 1.3em; }
        .ota-status.error { color: #721c24; }
        .ota-status.success { color: #155724; }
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
            </div>
            <div id="timingInfo" class="timing">
                <div id="proofingTime"></div>
                <div id="coolingTime"></div>
            </div>
        </div>
        <div class="card ota">
            <h2>Mise à jour du firmware</h2>
            <p>Envoyez un fichier <code>firmware.bin</code> compilé pour cette carte.
               L'appareil redémarre à la fin du transfert. Ne coupez pas l'alimentation
               pendant la mise à jour.</p>
            <form id="otaForm" class="ota-controls">
                <input type="file" id="otaFile" accept=".bin,application/octet-stream" required>
                <button type="submit" id="otaButton">Mettre à jour</button>
            </form>
            <div class="progress"><div id="otaProgress" class="progress-bar"></div></div>
            <div id="otaStatus" class="ota-status"></div>
        </div>
        <p class="note">Interface de consultation. Les réglages se font sur l'appareil,
           la mise à jour du firmware est disponible ci-dessus.
           <a href="/logs" title="Derniers logs de l'appareil">Logs</a></p>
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

        const otaForm = document.getElementById('otaForm');
        const otaFile = document.getElementById('otaFile');
        const otaButton = document.getElementById('otaButton');
        const otaProgress = document.getElementById('otaProgress');
        const otaStatus = document.getElementById('otaStatus');

        function setOtaStatus(text, kind) {
            otaStatus.textContent = text;
            otaStatus.className = 'ota-status' + (kind ? ' ' + kind : '');
        }

        otaForm.addEventListener('submit', (event) => {
            event.preventDefault();
            const file = otaFile.files[0];
            if (!file) return;
            if (!window.confirm(`Envoyer ${file.name} et redémarrer l'appareil ?`)) return;

            const formData = new FormData();
            formData.append('firmware', file);

            const xhr = new XMLHttpRequest();
            xhr.open('POST', '/update');
            otaButton.disabled = true;
            otaProgress.style.width = '0%';
            setOtaStatus('Téléversement en cours…');

            xhr.upload.addEventListener('progress', (e) => {
                if (e.lengthComputable) {
                    otaProgress.style.width = `${Math.round((e.loaded / e.total) * 100)}%`;
                }
            });
            xhr.addEventListener('load', () => {
                if (xhr.status === 200) {
                    otaProgress.style.width = '100%';
                    setOtaStatus('Firmware mis à jour. L\'appareil redémarre…', 'success');
                    otaForm.reset();
                    setTimeout(() => window.location.reload(), 6000);
                } else {
                    setOtaStatus(xhr.responseText || `Échec de la mise à jour (${xhr.status})`, 'error');
                    otaButton.disabled = false;
                    otaProgress.style.width = '0%';
                }
            });
            xhr.addEventListener('error', () => {
                setOtaStatus('Connexion interrompue pendant la mise à jour.', 'error');
                otaButton.disabled = false;
                otaProgress.style.width = '0%';
            });
            xhr.send(formData);
        });

        connect();
    </script>
</body>
</html>)html";

static const char kLogPageHtml[] = R"html(<!DOCTYPE html>
<html lang="fr">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Logs - Proofi</title>
    <style>
        * { box-sizing: border-box; }
        body {
            margin: 0;
            min-height: 100vh;
            padding: 20px;
            font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, Arial, sans-serif;
            background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
            color: #333;
        }
        .container { max-width: 900px; margin: 0 auto; }
        .header { text-align: center; color: #fff; margin-bottom: 20px; }
        .header h1 { font-size: 2em; margin: 0 0 6px; text-shadow: 2px 2px 4px rgba(0,0,0,0.2); }
        .header p { margin: 0; opacity: 0.9; font-size: 0.9em; }
        .card {
            background: #fff;
            border-radius: 12px;
            padding: 20px;
            box-shadow: 0 10px 30px rgba(0,0,0,0.2);
        }
        .toolbar { display: flex; align-items: center; gap: 10px; flex-wrap: wrap; margin-bottom: 12px; }
        .toolbar a, .toolbar button {
            padding: 8px 14px;
            border: 1px solid #d0d7de;
            border-radius: 8px;
            background: #f8f9fa;
            color: #333;
            font: inherit;
            font-size: 0.9em;
            text-decoration: none;
            cursor: pointer;
        }
        .toolbar a:hover, .toolbar button:hover { background: #eef2ff; border-color: #667eea; }
        .meta { margin-left: auto; color: #666; font-size: 0.8em; }
        .meta.error { color: #b42318; }
        .logs {
            height: 65vh;
            min-height: 260px;
            margin: 0;
            padding: 14px;
            overflow: auto;
            border-radius: 8px;
            background: #111827;
            color: #e5e7eb;
            font: 13px/1.45 ui-monospace, SFMono-Regular, Menlo, Consolas, monospace;
            white-space: pre-wrap;
            overflow-wrap: anywhere;
        }
    </style>
</head>
<body>
    <div class="container">
        <div class="header">
            <h1>Logs</h1>
            <p>Derniers messages de l'appareil</p>
        </div>
        <div class="card">
            <div class="toolbar">
                <a href="/">Retour</a>
                <span id="status" class="meta">Chargement…</span>
            </div>
            <pre id="logBox" class="logs" tabindex="0"></pre>
        </div>
    </div>
    <script>
        const logBox = document.getElementById('logBox');
        const status = document.getElementById('status');
        let follow = true;
        let lastSequence = 0;
        let logsSocket = null;

        logBox.addEventListener('scroll', () => {
            follow = logBox.scrollHeight - logBox.scrollTop - logBox.clientHeight < 24;
        });

        function appendRecords(payload) {
            let changed = false;
            const oldScrollTop = logBox.scrollTop;
            for (const record of payload.split('\n')) {
                if (!record) continue;
                const tab = record.indexOf('\t');
                if (tab < 0) continue;
                const sequence = Number(record.slice(0, tab));
                if (!Number.isFinite(sequence) || sequence <= lastSequence) continue;
                lastSequence = sequence;
                logBox.appendChild(document.createTextNode(record.slice(tab + 1) + '\n'));
                changed = true;
            }
            if (changed) {
                if (follow) logBox.scrollTop = logBox.scrollHeight;
                else logBox.scrollTop = oldScrollTop;
            }
        }

        async function loadInitialLogs() {
            try {
                const response = await fetch('/logs.txt?t=' + Date.now(), { cache: 'no-store' });
                if (!response.ok) throw new Error('HTTP ' + response.status);
                const sequenceHeader = response.headers.get('X-Log-Sequence');
                const sequence = Number(sequenceHeader);
                if (sequenceHeader === null || !Number.isFinite(sequence)) {
                    throw new Error('Missing log sequence');
                }
                lastSequence = sequence;
                logBox.textContent = await response.text();
                if (follow) logBox.scrollTop = logBox.scrollHeight;
            } catch (error) {
                lastSequence = 0;
                logBox.textContent = '';
            } finally {
                connectLogs();
            }
        }

        function connectLogs() {
            const protocol = window.location.protocol === 'https:' ? 'wss:' : 'ws:';
            logsSocket = new WebSocket(protocol + '//' + window.location.host +
                '/logs-ws?since=' + lastSequence);
            logsSocket.onopen = () => {
                status.textContent = 'En direct';
                status.classList.remove('error');
            };
            logsSocket.onmessage = (event) => appendRecords(event.data);
            logsSocket.onerror = () => {
                status.textContent = 'Connexion perdue, nouvelle tentative…';
                status.classList.add('error');
            };
            logsSocket.onclose = () => {
                status.textContent = 'Connexion perdue, nouvelle tentative…';
                status.classList.add('error');
                setTimeout(connectLogs, 2000);
            };
        }

        loadInitialLogs();
    </script>
</body>
</html>)html";
