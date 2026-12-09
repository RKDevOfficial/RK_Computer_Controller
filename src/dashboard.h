#pragma once

const char DASHBOARD[] PROGMEM = R"RKPC(
<!doctype html>
<html lang="en">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>RK Computer Controller</title>
<style>
  * {
    box-sizing: border-box;
  }

  body {
    margin: 0;
    background: radial-gradient(ellipse at top left, #233e72, transparent 55%), #0d1728;
    color: #edf3ff;
    font: 16px system-ui, -apple-system, sans-serif;
    min-height: 100vh;
  }

  main {
    max-width: 880px;
    margin: auto;
    padding: 24px;
  }

  header,
  .panel {
    background: rgba(27, 44, 70, .76);
    border: 1px solid #405575;
    border-radius: 20px;
    padding: 22px;
    box-shadow: 0 15px 35px #0002;
    backdrop-filter: blur(16px);
  }

  header {
    display: flex;
    align-items: center;
    gap: 14px;
  }

  .logo {
    display: grid;
    place-items: center;
    background: #497bed;
    color: white;
    font-weight: 800;
    width: 50px;
    height: 50px;
    border-radius: 15px;
    flex-shrink: 0;
  }

  h1,
  h2,
  p {
    margin: 0;
  }

  h1 {
    font-size: 23px;
  }

  h2 {
    font-size: 18px;
    margin-bottom: 14px;
  }

  .muted {
    color: #adbfdb;
    font-size: 13px;
    margin-top: 5px;
  }

  .status {
    margin-left: auto;
    font-size: 12px;
    color: #ffcd85;
    text-align: right;
  }

  .status.on {
    color: #7ce4b5;
  }

  .panel {
    margin-top: 16px;
  }

  .pair {
    display: flex;
    gap: 10px;
    margin-top: 14px;
  }

  input,
  button {
    font: inherit;
    color: inherit;
    border: 1px solid #4a6389;
    border-radius: 12px;
    padding: 14px;
    background: #16263d;
  }

  input {
    min-width: 0;
    flex: 1;
  }

  button {
    cursor: pointer;
    min-height: 48px;
    font-weight: 600;
    touch-action: manipulation;
  }

  button:hover {
    background: #2e4a76;
  }

  button:focus-visible,
  input:focus-visible {
    outline: 3px solid #90b4ff;
    outline-offset: 2px;
  }

  button:disabled {
    opacity: .45;
    cursor: not-allowed;
  }

  .primary {
    background: #416fe1;
    border-color: #668af0;
  }

  .grid {
    display: grid;
    grid-template-columns: repeat(3, 1fr);
    gap: 10px;
  }

  .grid.two {
    grid-template-columns: repeat(2, 1fr);
  }

  .symbol {
    display: block;
    font-size: 25px;
    margin-bottom: 7px;
  }

  .info {
    display: flex;
    justify-content: space-between;
    gap: 12px;
    flex-wrap: wrap;
    color: #adbfdb;
    font-size: 14px;
  }

  #result {
    color: #edf3ff;
    margin-top: 12px;
    overflow-wrap: anywhere;
  }

  footer {
    text-align: center;
    color: #a9bad4;
    font-size: 12px;
    padding: 25px 0;
  }

  @media (max-width: 480px) {
    main {
      padding: 12px;
    }

    header,
    .panel {
      padding: 16px;
    }

    h1 {
      font-size: 19px;
    }

    .grid button {
      font-size: 13px;
      padding: 12px 5px;
    }
  }
</style>
</head>
<body>
<main>
  <header>
    <div class="logo">RK</div>
    <div>
      <h1>RK Computer Controller</h1>
      <p class="muted">Windows remote workspace</p>
    </div>
    <span class="status" id="connection">Not paired</span>
  </header>

  <section class="panel">
    <h2>Pair your remote</h2>
    <p class="muted">Enter the PIN shown in the ESP32 Serial Monitor. Keep the Python controller running on your computer.</p>
    <form id="pair" class="pair">
      <input id="pin" aria-label="Pairing PIN" placeholder="8-character PIN" maxlength="8"
             autocomplete="off" type="password" required>
      <button class="primary">Pair</button>
    </form>
  </section>

  <section class="panel">
    <h2>Audio controls</h2>
    <div class="grid">
      <button data-action="volume_down" disabled><span class="symbol">−</span>Volume down</button>
      <button data-action="mute" disabled><span class="symbol">×</span>Mute / unmute</button>
      <button data-action="volume_up" disabled><span class="symbol">+</span>Volume up</button>
    </div>
  </section>

  <section class="panel">
    <h2>Media playback</h2>
    <div class="grid">
      <button data-action="previous_track" disabled><span class="symbol">⏮</span>Previous</button>
      <button data-action="play_pause" disabled><span class="symbol">⏯</span>Play / pause</button>
      <button data-action="next_track" disabled><span class="symbol">⏭</span>Next</button>
    </div>
  </section>

  <section class="panel">
    <h2>Presentation remote</h2>
    <div class="grid two">
      <button data-action="previous_slide" disabled><span class="symbol">←</span>Previous slide</button>
      <button data-action="next_slide" disabled><span class="symbol">→</span>Next slide</button>
    </div>
    <p class="muted">Start PowerPoint slide show on the PC and keep it in the foreground.</p>
  </section>

  <section class="panel">
    <h2>Connection activity</h2>
    <div class="info">
      <span>Connected Wi-Fi devices: <strong id="devices">—</strong></span>
      <span>Local network · HTTP</span>
    </div>
    <p id="result" role="status" aria-live="polite">Pair to begin.</p>
  </section>

  <footer>RK Computer Controller · Powered by ESP32</footer>
</main>

<script>
  const $ = id => document.getElementById(id);
  let pin = '';
  let online = false;
  let busy = false;
  let sending = false;
  let updating = false;

  function controls() {
    document.querySelectorAll('[data-action]').forEach(button => {
      button.disabled = !online || busy || sending;
    });
  }

  async function api(path, body) {
    const options = {
      headers: { 'X-RK-PIN': pin },
      cache: 'no-store'
    };

    if (body) {
      options.method = 'POST';
      options.body = new URLSearchParams(body);
    }

    const response = await fetch(path, options);
    const data = await response.json();
    if (!response.ok) {
      throw new Error(data.error || 'Request failed');
    }
    return data;
  }

  async function refresh() {
    if (!pin || updating) return;
    updating = true;

    try {
      const status = await api('/api/status');
      online = status.online;
      busy = status.busy;
      $('connection').textContent = online ? 'PC online' : 'PC offline';
      $('connection').className = online ? 'status on' : 'status';
      $('devices').textContent = status.devices;
      $('result').textContent = status.result;
    } catch (error) {
      online = false;
      $('connection').textContent = 'Not connected';
      $('connection').className = 'status';
      $('result').textContent = error.message;
    } finally {
      updating = false;
      controls();
    }
  }

  $('pair').addEventListener('submit', async event => {
    event.preventDefault();
    pin = $('pin').value.trim().toUpperCase();
    $('pin').value = '';
    await refresh();
  });

  document.querySelectorAll('[data-action]').forEach(button => {
    button.addEventListener('click', async () => {
      if (sending || busy || !online) return;
      sending = true;
      controls();

      try {
        await api('/api/command', { action: button.dataset.action });
        busy = true;
        $('result').textContent = 'Command queued';
      } catch (error) {
        $('result').textContent = error.message;
      } finally {
        sending = false;
        controls();
      }
    });
  });

  async function loop() {
    await refresh();
    setTimeout(loop, 700);
  }

  loop();
</script>
</body>
</html>
)RKPC";
