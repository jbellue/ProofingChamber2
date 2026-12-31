#pragma once

// Status page with the firmware upload form, plus the live log viewer. The
// pages use a vintage cartoon theme (cream paper, ink, red and gold) that
// matches the Proofi boot splash. Chamber controls live on the physical
// interface.
static const char kWebPageHtml[] = R"html(<!DOCTYPE html>
<html lang="fr">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Proofi</title>
    <link rel="icon" href="/proofi.svg" type="image/svg+xml">
    <style>
        :root {
            --paper: #f2e1bf;
            --paper-deep: #e6cfa2;
            --cream: #fff8e9;
            --ink: #2b1e17;
            --ink-soft: #604838;
            --red: #b23a2b;
            --red-deep: #8c2b20;
            --gold: #d79b32;
            --green: #4d7248;
            --line: rgba(43, 30, 23, .24);
        }
        * { margin: 0; padding: 0; box-sizing: border-box; }
        html { min-height: 100%; background: var(--ink); }
        body {
            min-height: 100vh;
            padding: 32px 16px 46px;
            color: var(--ink);
            font-family: Georgia, "Times New Roman", Times, serif;
            background-color: var(--paper);
            background-image:
                radial-gradient(ellipse at 50% -10%, rgba(255, 250, 235, .96) 0%, rgba(255, 250, 235, 0) 56%),
                radial-gradient(circle, rgba(43, 30, 23, .065) 0 1px, transparent 1.4px),
                radial-gradient(circle at 80% 90%, rgba(215, 155, 50, .18), transparent 42%);
            background-size: auto, 22px 22px, auto;
            background-attachment: fixed;
            overflow-x: hidden;
        }
        body::before {
            content: "";
            position: fixed;
            inset: 0;
            z-index: 40;
            pointer-events: none;
            opacity: .15;
            mix-blend-mode: multiply;
            background-image: url("data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' width='160' height='160'%3E%3Cfilter id='n'%3E%3CfeTurbulence type='fractalNoise' baseFrequency='0.82' numOctaves='2' stitchTiles='stitch'/%3E%3C/filter%3E%3Crect width='100%25' height='100%25' filter='url(%23n)' opacity='0.55'/%3E%3C/svg%3E");
        }
        body::after {
            content: "";
            position: fixed;
            inset: 0;
            z-index: 41;
            pointer-events: none;
            box-shadow: inset 0 0 110px rgba(43, 30, 23, .18);
        }
        .container {
            position: relative;
            z-index: 1;
            max-width: 700px;
            margin: 0 auto;
        }

        .masthead {
            position: relative;
            display: grid;
            grid-template-columns: minmax(130px, 186px) 1fr;
            align-items: center;
            gap: 10px 16px;
            margin-bottom: 30px;
            padding: 34px 24px 20px 16px;
            border: 3px solid var(--ink);
            border-radius: 30px 30px 24px 24px;
            background:
                radial-gradient(circle at 91% 12%, rgba(215, 155, 50, .22), transparent 27%),
                radial-gradient(circle at 7% 95%, rgba(178, 58, 43, .10), transparent 33%),
                var(--cream);
            box-shadow: 8px 8px 0 var(--ink);
        }
        .masthead::before {
            content: "";
            position: absolute;
            inset: 0 0 auto 0;
            /* The layer is at least as tall as the card's inner top radius (30px
               outer radius - 3px border); otherwise CSS scales the 27px radius
               down to fit the 14px band and the stripe clips short of the curve. */
            height: 27px;
            border-radius: 27px 27px 0 0;
            background:
                linear-gradient(var(--ink), var(--ink)) 0 14px / 100% 2px no-repeat,
                repeating-linear-gradient(90deg, var(--red) 0 14px, var(--cream) 14px 28px) 0 0 / 100% 14px no-repeat;
            pointer-events: none;
        }
        .masthead::after {
            content: "★";
            position: absolute;
            right: 18px;
            bottom: 9px;
            color: var(--red);
            font-size: 1.25rem;
            line-height: 1;
            transform: rotate(14deg);
        }
        .mascot-wrap {
            position: relative;
            display: flex;
            align-items: flex-end;
            justify-content: center;
            min-width: 0;
        }
        .mascot {
            display: block;
            width: 100%;
            max-width: 186px;
            height: auto;
            margin-top: 18px;
            filter: drop-shadow(4px 4px 0 rgba(43, 30, 23, .16));
            animation: bob 4.2s ease-in-out infinite;
        }
        .speech {
            position: absolute;
            top: -6px;
            left: 50%;
            z-index: 2;
            width: max-content;
            max-width: 190px;
            padding: 7px 11px;
            transform: translateX(-50%) rotate(-2deg);
            border: 2.5px solid var(--ink);
            border-radius: 15px;
            background: var(--cream);
            box-shadow: 3px 3px 0 var(--ink);
            font-size: .72rem;
            font-weight: 700;
            line-height: 1.15;
            text-align: center;
        }
        .speech::after {
            content: "";
            position: absolute;
            left: 50%;
            bottom: -9px;
            width: 13px;
            height: 13px;
            transform: translateX(-50%) rotate(45deg);
            border-right: 2.5px solid var(--ink);
            border-bottom: 2.5px solid var(--ink);
            background: var(--cream);
        }
        .speech.pop { animation: pop .32s ease; }
        .title-wrap { min-width: 0; }
        .kicker {
            margin-bottom: 4px;
            color: var(--red);
            font-size: .7rem;
            font-weight: 700;
            letter-spacing: .18em;
            text-transform: uppercase;
        }
        .kicker span { display: inline-block; margin: 0 .25em; transform: translateY(-1px); }
        h1 {
            margin: 0 0 3px -3px;
            color: var(--red);
            font-size: clamp(3.3rem, 13vw, 5.2rem);
            font-style: italic;
            font-weight: 900;
            letter-spacing: -.055em;
            line-height: .86;
            text-shadow: 3px 3px 0 var(--ink), 7px 7px 0 var(--gold);
            transform: rotate(-1.5deg);
            transform-origin: left center;
        }
        .tagline {
            margin-top: 11px;
            color: var(--ink-soft);
            font-size: .82rem;
            font-style: italic;
            line-height: 1.35;
        }

        .card {
            position: relative;
            margin-bottom: 26px;
            padding: 24px 22px;
            border: 3px solid var(--ink);
            border-radius: 22px;
            background: var(--cream);
            box-shadow: 7px 7px 0 var(--ink);
        }
        .card::before {
            content: "";
            position: absolute;
            inset: 6px;
            border: 1px dashed var(--line);
            border-radius: 15px;
            pointer-events: none;
        }
        .ribbon-title {
            position: relative;
            z-index: 1;
            display: inline-flex;
            align-items: center;
            gap: 8px;
            margin: 0 0 18px -4px;
            padding: 6px 16px 5px;
            border: 2.5px solid var(--ink);
            border-radius: 999px;
            background: var(--red);
            box-shadow: 3px 3px 0 var(--ink);
            color: var(--cream);
            font-size: .95rem;
            font-weight: 900;
            letter-spacing: .07em;
            line-height: 1.1;
            text-transform: uppercase;
            transform: rotate(-1.2deg);
        }
        .ribbon-title::before,
        .ribbon-title::after {
            content: "✦";
            color: var(--gold);
            font-size: .78em;
        }
        .connection {
            position: relative;
            z-index: 1;
            display: flex;
            align-items: center;
            justify-content: center;
            gap: 9px;
            margin-bottom: 17px;
            padding: 9px 16px;
            border: 2px dashed var(--ink);
            border-radius: 999px;
            background: #fffaf0;
            font-size: .72rem;
            font-weight: 700;
            letter-spacing: .09em;
            line-height: 1.2;
            text-align: center;
            text-transform: uppercase;
        }
        .connection::before {
            content: "";
            flex: 0 0 auto;
            width: 11px;
            height: 11px;
            border: 2px solid var(--ink);
            border-radius: 50%;
            background: var(--red);
        }
        .connection.online {
            border-color: var(--green);
            background: #edf2df;
            color: var(--green);
        }
        .connection.online::before { border-color: var(--green); background: var(--green); }
        .connection.offline::before { animation: blink 1.3s steps(2, jump-none) infinite; }
        .status-grid {
            position: relative;
            z-index: 1;
            display: grid;
            grid-template-columns: 1.15fr .85fr;
            gap: 15px;
        }
        .status-item {
            position: relative;
            display: flex;
            min-height: 132px;
            flex-direction: column;
            align-items: center;
            justify-content: center;
            padding: 15px 12px 12px;
            border: 2px solid var(--ink);
            border-radius: 16px;
            background: #fffaf0;
            box-shadow: 4px 4px 0 rgba(43, 30, 23, .20);
            text-align: center;
        }
        .status-label {
            margin-bottom: 7px;
            color: var(--ink-soft);
            font-size: .64rem;
            font-weight: 700;
            letter-spacing: .17em;
            text-transform: uppercase;
        }
        .status-value { color: var(--ink); font-weight: 900; line-height: 1; }
        .temperature {
            color: var(--red);
            font-size: clamp(2.8rem, 11vw, 4.25rem);
            text-shadow: 3px 3px 0 var(--gold);
            white-space: nowrap;
        }
        #mode {
            display: inline-block;
            padding: 7px 15px 6px;
            border: 2px solid var(--ink);
            border-radius: 999px;
            background: var(--gold);
            box-shadow: 3px 3px 0 var(--ink);
            font-size: 1.12rem;
            font-style: italic;
            transform: rotate(-2deg);
        }
        .timing {
            position: relative;
            z-index: 1;
            display: none;
            margin-top: 16px;
            padding: 12px 15px;
            border: 2px dashed var(--ink);
            border-radius: 13px;
            background: #f0ddb6;
            font-family: "Courier New", Courier, monospace;
            font-size: .79rem;
            font-weight: 700;
            line-height: 1.55;
        }
        .timing div + div { margin-top: 5px; padding-top: 6px; border-top: 1px dotted var(--line); }

        .ota p {
            position: relative;
            z-index: 1;
            margin-bottom: 15px;
            color: var(--ink-soft);
            font-size: .86rem;
            line-height: 1.55;
        }
        .ota code {
            padding: 1px 6px;
            border: 1px solid var(--line);
            border-radius: 5px;
            background: #f0ddb6;
            color: var(--ink);
            font-family: "Courier New", Courier, monospace;
            font-size: .96em;
            font-weight: 700;
        }
        .ota-controls {
            position: relative;
            z-index: 1;
            display: flex;
            flex-wrap: wrap;
            align-items: stretch;
            gap: 12px;
        }
        .file-pick {
            position: relative;
            display: flex;
            flex: 1 1 250px;
            align-items: center;
            gap: 10px;
            min-width: 0;
            padding: 8px 10px;
            overflow: hidden;
            border: 2px dashed var(--ink);
            border-radius: 13px;
            background: #fffaf0;
            cursor: pointer;
        }
        .file-pick:focus-within { outline: 3px solid var(--gold); outline-offset: 2px; }
        .file-pick input[type="file"] {
            position: absolute;
            inset: 0;
            width: 100%;
            height: 100%;
            opacity: 0;
            cursor: pointer;
        }
        .file-pick-button {
            flex: 0 0 auto;
            padding: 7px 11px;
            border: 2px solid var(--ink);
            border-radius: 9px;
            background: var(--gold);
            box-shadow: 2px 2px 0 var(--ink);
            font-size: .74rem;
            font-weight: 900;
            transform: rotate(-.7deg);
        }
        .file-pick-name {
            min-width: 0;
            overflow: hidden;
            color: var(--ink-soft);
            font-family: "Courier New", Courier, monospace;
            font-size: .72rem;
            font-weight: 700;
            text-overflow: ellipsis;
            white-space: nowrap;
        }
        .ota button {
            padding: 10px 18px;
            border: 2.5px solid var(--ink);
            border-radius: 12px;
            background: var(--red);
            box-shadow: 4px 4px 0 var(--ink);
            color: var(--cream);
            font: inherit;
            font-size: .85rem;
            font-weight: 900;
            letter-spacing: .04em;
            text-transform: uppercase;
            cursor: pointer;
            transition: transform .15s ease, box-shadow .15s ease;
        }
        .ota button:hover { transform: translate(-1px, -1px); box-shadow: 5px 5px 0 var(--ink); }
        .ota button:active { transform: translate(3px, 3px); box-shadow: 1px 1px 0 var(--ink); }
        .ota button:disabled { opacity: .62; cursor: wait; transform: none; box-shadow: 3px 3px 0 var(--ink); }
        .ota .progress {
            position: relative;
            z-index: 1;
            height: 16px;
            margin-top: 17px;
            overflow: hidden;
            border: 2px solid var(--ink);
            border-radius: 999px;
            background: #efdcb6;
        }
        .ota .progress-bar {
            height: 100%;
            width: 0;
            background: repeating-linear-gradient(135deg, var(--red) 0 8px, var(--red-deep) 8px 16px);
            transition: width .2s ease;
        }
        .ota-status {
            position: relative;
            z-index: 1;
            min-height: 1.35em;
            margin-top: 10px;
            font-family: "Courier New", Courier, monospace;
            font-size: .78rem;
            font-weight: 700;
            line-height: 1.4;
        }
        .ota-status.error { color: var(--red-deep); }
        .ota-status.success { color: var(--green); }
        .note {
            position: relative;
            z-index: 1;
            max-width: 540px;
            margin: 28px auto 0;
            color: var(--ink-soft);
            font-size: .8rem;
            line-height: 1.65;
            text-align: center;
        }
        .note a {
            color: var(--red);
            font-weight: 900;
            text-decoration: none;
            border-bottom: 2px dotted var(--red);
        }
        .note a:hover { color: var(--ink); border-color: var(--ink); }

        @keyframes bob {
            0%, 100% { transform: translateY(0) rotate(-.4deg); }
            50% { transform: translateY(-5px) rotate(.5deg); }
        }
        @keyframes wave {
            0%, 100% { transform: rotate(-5deg); }
            50% { transform: rotate(7deg); }
        }
        @keyframes twinkle {
            0%, 100% { opacity: .35; transform: scale(.85); }
            50% { opacity: 1; transform: scale(1.08); }
        }
        @keyframes blink {
            0%, 49% { opacity: 1; }
            50%, 100% { opacity: .25; }
        }
        @keyframes pop {
            0% { transform: translateX(-50%) rotate(-2deg) scale(.9); }
            55% { transform: translateX(-50%) rotate(1deg) scale(1.06); }
            100% { transform: translateX(-50%) rotate(-2deg) scale(1); }
        }
        @media (max-width: 620px) {
            body { padding: 24px 12px 36px; }
            .masthead {
                grid-template-columns: 1fr;
                justify-items: center;
                gap: 6px;
                padding: 32px 16px 20px;
                text-align: center;
            }
            .masthead::after { display: none; }
            .mascot-wrap { width: min(170px, 58vw); }
            .speech { top: -8px; max-width: 175px; }
            .title-wrap { width: 100%; }
            .kicker { font-size: .64rem; letter-spacing: .14em; }
            h1 { margin-left: 0; transform-origin: center; font-size: clamp(3rem, 19vw, 4.3rem); }
            .tagline { margin-top: 9px; }
            .card { padding: 22px 15px; box-shadow: 5px 5px 0 var(--ink); }
            .ribbon-title { margin-left: 0; font-size: .8rem; }
            .status-grid { grid-template-columns: 1fr; }
            .status-item { min-height: 112px; }
            .temperature { font-size: clamp(3rem, 19vw, 4.1rem); }
            .ota button { flex: 1 1 100%; }
            .note { font-size: .76rem; }
        }
        @media (prefers-reduced-motion: reduce) {
            *, *::before, *::after {
                animation-duration: .001ms !important;
                animation-iteration-count: 1 !important;
                scroll-behavior: auto !important;
            }
        }
    </style>
</head>
<body>
    <div class="container">
        <header class="masthead">
            <div class="mascot-wrap">
                <div id="speech" class="speech" aria-hidden="true">Un p'tit coup de main ?</div>
                <img class="mascot" src="/proofi.svg" alt="" width="143" height="162">
            </div>
            <div class="title-wrap">
                <p class="kicker"><span>★</span> Chambre de pousse <span>★</span></p>
                <h1>Proofi</h1>
                <p class="tagline">De la pâte plein les pattes !</p>
            </div>
        </header>

        <section class="card">
            <h2 class="ribbon-title">Statut</h2>
            <div id="connection" class="connection offline" aria-live="polite">Connexion…</div>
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
        </section>

        <section class="card ota">
            <h2 class="ribbon-title">Mise à jour du firmware</h2>
            <p>Envoyez un fichier <code>firmware.bin</code> compilé pour cette carte.
               L'appareil redémarre à la fin du transfert. Ne coupez pas l'alimentation
               pendant la mise à jour.</p>
            <form id="otaForm" class="ota-controls">
                <label class="file-pick" for="otaFile">
                    <input type="file" id="otaFile" accept=".bin,application/octet-stream" required>
                    <span class="file-pick-button" aria-hidden="true">Choisir un firmware…</span>
                    <span id="fileName" class="file-pick-name">Aucun fichier</span>
                </label>
                <button type="submit" id="otaButton">Mettre à jour</button>
            </form>
            <div class="progress"><div id="otaProgress" class="progress-bar"></div></div>
            <div id="otaStatus" class="ota-status" aria-live="polite"></div>
        </section>

        <p class="note"><a href="/logs" title="Derniers logs de l'appareil">Logs</a></p>
    </div>
    <script>
        let socket = null;
        let proofingStartTime = null;
        let coolingEndTime = null;
        let timingInterval = null;
        let online = false;
        let currentMode = null;
        const speech = document.getElementById('speech');
        const modeLabels = { heating: 'En pousse', cooling: 'Au frais', off: 'Repos' };

        function formatTime(seconds) {
            const total = Math.max(0, Math.floor(seconds));
            const hrs = Math.floor(total / 3600);
            const mins = Math.floor((total % 3600) / 60);
            const secs = total % 60;
            if (hrs > 0) return `${hrs}h ${mins}m ${secs}s`;
            if (mins > 0) return `${mins}m ${secs}s`;
            return `${secs}s`;
        }

        function updateSpeech() {
            let text = "Un p'tit coup de main ?";
            if (online) {
                if (currentMode === 'heating') text = 'Ça pousse !';
                else if (currentMode === 'cooling') text = 'Au frais !';
                else if (currentMode === 'off') text = 'On se repose…';
                else text = "V'là l'Proofi !";
            }
            if (speech && speech.textContent !== text) {
                speech.classList.remove('pop');
                void speech.offsetWidth;
                speech.textContent = text;
                speech.classList.add('pop');
            }
        }

        function setConnection(isOnline) {
            const el = document.getElementById('connection');
            el.className = `connection ${isOnline ? 'online' : 'offline'}`;
            el.textContent = isOnline ? 'Connecté' : 'Connexion…';
            online = isOnline;
            updateSpeech();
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
                currentMode = data.mode;
                document.getElementById('mode').textContent =
                    modeLabels[data.mode] || data.mode.charAt(0).toUpperCase() + data.mode.slice(1);
                updateSpeech();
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
        const fileName = document.getElementById('fileName');

        function setOtaFileName() {
            const file = otaFile.files[0];
            fileName.textContent = file ? file.name : 'Aucun fichier';
        }

        otaFile.addEventListener('change', setOtaFileName);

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
                    setOtaFileName();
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
</html>
)html";

static const char kLogPageHtml[] = R"html(<!DOCTYPE html>
<html lang="fr">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Logs - Proofi</title>
    <link rel="icon" href="/proofi.svg" type="image/svg+xml">
    <style>
        :root {
            --paper: #f2e1bf;
            --cream: #fff8e9;
            --ink: #2b1e17;
            --ink-soft: #604838;
            --red: #b23a2b;
            --red-deep: #8c2b20;
            --gold: #d79b32;
            --green: #4d7248;
            --line: rgba(43, 30, 23, .24);
        }
        * { margin: 0; padding: 0; box-sizing: border-box; }
        html { min-height: 100%; background: var(--ink); }
        body {
            min-height: 100vh;
            padding: 32px 16px 46px;
            color: var(--ink);
            font-family: Georgia, "Times New Roman", Times, serif;
            background-color: var(--paper);
            background-image:
                radial-gradient(ellipse at 50% -10%, rgba(255, 250, 235, .96) 0%, rgba(255, 250, 235, 0) 56%),
                radial-gradient(circle, rgba(43, 30, 23, .065) 0 1px, transparent 1.4px),
                radial-gradient(circle at 80% 90%, rgba(215, 155, 50, .18), transparent 42%);
            background-size: auto, 22px 22px, auto;
            background-attachment: fixed;
            overflow-x: hidden;
        }
        body::before {
            content: "";
            position: fixed;
            inset: 0;
            z-index: 40;
            pointer-events: none;
            opacity: .15;
            mix-blend-mode: multiply;
            background-image: url("data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' width='160' height='160'%3E%3Cfilter id='n'%3E%3CfeTurbulence type='fractalNoise' baseFrequency='0.82' numOctaves='2' stitchTiles='stitch'/%3E%3C/filter%3E%3Crect width='100%25' height='100%25' filter='url(%23n)' opacity='0.55'/%3E%3C/svg%3E");
        }
        body::after {
            content: "";
            position: fixed;
            inset: 0;
            z-index: 41;
            pointer-events: none;
            box-shadow: inset 0 0 110px rgba(43, 30, 23, .18);
        }
        .container {
            position: relative;
            z-index: 1;
            max-width: 900px;
            margin: 0 auto;
        }
        .masthead {
            position: relative;
            display: grid;
            grid-template-columns: 1fr 150px;
            align-items: center;
            gap: 16px;
            margin-bottom: 30px;
            padding: 34px 26px 22px;
            border: 3px solid var(--ink);
            border-radius: 30px 30px 24px 24px;
            background:
                radial-gradient(circle at 91% 12%, rgba(215, 155, 50, .22), transparent 27%),
                radial-gradient(circle at 7% 95%, rgba(178, 58, 43, .10), transparent 33%),
                var(--cream);
            box-shadow: 8px 8px 0 var(--ink);
        }
        .masthead::before {
            content: "";
            position: absolute;
            inset: 0 0 auto 0;
            /* The layer is at least as tall as the card's inner top radius (30px
               outer radius - 3px border); otherwise CSS scales the 27px radius
               down to fit the 14px band and the stripe clips short of the curve. */
            height: 27px;
            border-radius: 27px 27px 0 0;
            background:
                linear-gradient(var(--ink), var(--ink)) 0 14px / 100% 2px no-repeat,
                repeating-linear-gradient(90deg, var(--red) 0 14px, var(--cream) 14px 28px) 0 0 / 100% 14px no-repeat;
            pointer-events: none;
        }
        .title-wrap { min-width: 0; }
        .kicker {
            margin-bottom: 4px;
            color: var(--red);
            font-size: .7rem;
            font-weight: 700;
            letter-spacing: .18em;
            text-transform: uppercase;
        }
        .kicker span { display: inline-block; margin: 0 .25em; transform: translateY(-1px); }
        h1 {
            margin: 0 0 3px -3px;
            color: var(--red);
            font-size: clamp(3.2rem, 13vw, 5rem);
            font-style: italic;
            font-weight: 900;
            letter-spacing: -.055em;
            line-height: .86;
            text-shadow: 3px 3px 0 var(--ink), 7px 7px 0 var(--gold);
            transform: rotate(-1.5deg);
            transform-origin: left center;
        }
        .tagline {
            margin-top: 11px;
            color: var(--ink-soft);
            font-size: .82rem;
            font-style: italic;
            line-height: 1.35;
        }
        .reel-wrap { display: flex; justify-content: center; }
        .reel {
            display: block;
            width: 100%;
            max-width: 140px;
            height: auto;
            filter: drop-shadow(4px 4px 0 rgba(43, 30, 23, .22));
        }
        .reel .reel-holes {
            transform-box: view-box;
            transform-origin: 70px 70px;
            animation: spin 22s linear infinite;
        }
        .card {
            position: relative;
            margin-bottom: 26px;
            padding: 22px;
            border: 3px solid var(--ink);
            border-radius: 22px;
            background: var(--cream);
            box-shadow: 7px 7px 0 var(--ink);
        }
        .card::before {
            content: "";
            position: absolute;
            inset: 6px;
            border: 1px dashed var(--line);
            border-radius: 15px;
            pointer-events: none;
        }
        .toolbar {
            position: relative;
            z-index: 1;
            display: flex;
            flex-wrap: wrap;
            align-items: center;
            gap: 11px;
            margin-bottom: 14px;
        }
        .toolbar a, .toolbar button {
            display: inline-flex;
            align-items: center;
            justify-content: center;
            gap: 6px;
            padding: 8px 13px;
            border: 2px solid var(--ink);
            border-radius: 11px;
            background: var(--gold);
            box-shadow: 3px 3px 0 var(--ink);
            color: var(--ink);
            font: inherit;
            font-size: .76rem;
            font-weight: 900;
            letter-spacing: .04em;
            text-decoration: none;
            text-transform: uppercase;
            cursor: pointer;
            transition: transform .15s ease, box-shadow .15s ease;
        }
        .toolbar a:hover, .toolbar button:hover {
            transform: translate(-1px, -1px);
            box-shadow: 4px 4px 0 var(--ink);
        }
        .toolbar a:active, .toolbar button:active {
            transform: translate(2px, 2px);
            box-shadow: 1px 1px 0 var(--ink);
        }
        .meta {
            display: inline-flex;
            align-items: center;
            gap: 8px;
            margin-left: auto;
            padding: 6px 11px;
            border: 2px dashed var(--ink);
            border-radius: 999px;
            background: #fffaf0;
            color: var(--ink-soft);
            font-family: "Courier New", Courier, monospace;
            font-size: .69rem;
            font-weight: 700;
            line-height: 1.25;
        }
        .meta::before {
            content: "";
            flex: 0 0 auto;
            width: 9px;
            height: 9px;
            border: 2px solid var(--ink);
            border-radius: 50%;
            background: var(--green);
        }
        .meta.error { border-color: var(--red); color: var(--red-deep); }
        .meta.error::before { border-color: var(--red); background: var(--red); }
        .logs {
            position: relative;
            z-index: 1;
            width: 100%;
            height: 60vh;
            min-height: 280px;
            padding: 16px;
            overflow: auto;
            border: 3px solid var(--ink);
            border-radius: 15px;
            background:
                repeating-linear-gradient(0deg, rgba(255, 255, 255, .028) 0 1px, transparent 1px 4px),
                #241915;
            box-shadow: 4px 4px 0 var(--gold), inset 0 0 28px rgba(0, 0, 0, .35);
            color: #f6e8cf;
            font: 13px/1.55 "Courier New", Courier, monospace;
            white-space: pre-wrap;
            overflow-wrap: anywhere;
            scrollbar-color: var(--red) #3a2921;
        }
        .logs:focus { outline: 3px solid var(--gold); outline-offset: 3px; }
        .note {
            position: relative;
            z-index: 1;
            max-width: 540px;
            margin: 28px auto 0;
            color: var(--ink-soft);
            font-size: .8rem;
            line-height: 1.65;
            text-align: center;
        }
        .note a {
            color: var(--red);
            font-weight: 900;
            text-decoration: none;
            border-bottom: 2px dotted var(--red);
        }
        .note a:hover { color: var(--ink); border-color: var(--ink); }
        @keyframes spin { to { transform: rotate(360deg); } }
        @media (max-width: 620px) {
            body { padding: 24px 12px 36px; }
            .masthead {
                grid-template-columns: 1fr;
                padding: 32px 16px 20px;
                text-align: center;
            }
            .reel-wrap { display: none; }
            .title-wrap { width: 100%; }
            .kicker { font-size: .64rem; letter-spacing: .14em; }
            h1 { margin-left: 0; transform-origin: center; font-size: clamp(3rem, 19vw, 4.3rem); }
            .tagline { margin-top: 9px; }
            .card { padding: 16px 13px; box-shadow: 5px 5px 0 var(--ink); }
            .meta { margin-left: 0; font-size: .65rem; }
            .logs { height: 58vh; padding: 13px; font-size: 12px; }
            .note { font-size: .76rem; }
        }
        @media (prefers-reduced-motion: reduce) {
            *, *::before, *::after {
                animation-duration: .001ms !important;
                animation-iteration-count: 1 !important;
                scroll-behavior: auto !important;
            }
        }
    </style>
</head>
<body>
    <div class="container">
        <header class="masthead">
            <div class="title-wrap">
                <p class="kicker"><span>★</span> Journal de bord <span>★</span></p>
                <h1>Logs</h1>
            </div>
            <div class="reel-wrap" aria-hidden="true">
                <svg class="reel" viewBox="0 0 140 140">
                    <circle cx="70" cy="70" r="58" fill="#fffaf0" stroke="#2b1e17" stroke-width="7"/>
                    <circle cx="70" cy="70" r="44" fill="none" stroke="#2b1e17" stroke-width="4"/>
                    <g class="reel-holes" fill="#2b1e17">
                        <circle cx="70" cy="37" r="9"/>
                        <circle cx="101" cy="59" r="9"/>
                        <circle cx="89" cy="96" r="9"/>
                        <circle cx="51" cy="96" r="9"/>
                        <circle cx="39" cy="59" r="9"/>
                    </g>
                    <circle cx="70" cy="70" r="13" fill="#b23a2b" stroke="#2b1e17" stroke-width="5"/>
                    <circle cx="70" cy="70" r="3.5" fill="#fffaf0"/>
                </svg>
            </div>
        </header>

        <section class="card">
            <div class="toolbar">
                <a href="/">&#8592; Retour</a>
                <span id="status" class="meta">Chargement…</span>
            </div>
            <pre id="logBox" class="logs" tabindex="0"></pre>
        </section>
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
</html>
)html";
