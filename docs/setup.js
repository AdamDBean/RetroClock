/* RetroClock USB setup. Passwords remain in memory and are never logged. */
(() => {
  const $ = id => document.getElementById(id);
  let port, reader, writer, readLoop, pending = null;
  const status = message => { $('setupStatus').textContent = message; };
  const enabled = value => { $('scanSetup').disabled = !value; $('saveSetup').disabled = !value; $('networks').disabled = !value; };
  const sleep = ms => new Promise(resolve => setTimeout(resolve, ms));
  function received(line) {
    if (!line.startsWith('RC1 ')) return;
    let item;
    try { item = JSON.parse(line.slice(4)); } catch (_) { return; }
    if (!pending) return;
    if (item.type === 'network') { pending.networks.push(item); return; }
    if (item.type === 'error') { const p = pending; pending = null; p.reject(new Error(item.message)); return; }
    if (item.type === pending.type) { const p = pending; pending = null; p.resolve({ ...item, networks: p.networks }); }
  }
  async function readMessages() {
    let buffer = '';
    const decoder = new TextDecoder();
    try {
      while (true) {
        const { value, done } = await reader.read();
        if (done) break;
        buffer += decoder.decode(value, { stream: true });
        let i;
        while ((i = buffer.indexOf('\n')) >= 0) { received(buffer.slice(0, i).replace(/\r$/, '')); buffer = buffer.slice(i + 1); }
        if (buffer.length > 8192) buffer = '';
      }
    } catch (_) { /* Disconnect is handled below. */ }
    finally {
      if (pending) { pending.reject(new Error('USB connection closed.')); pending = null; }
      enabled(false);
    }
  }
  async function command(text, type, timeout = 8000) {
    if (pending) throw new Error('Please wait for the current operation.');
    return new Promise(async (resolve, reject) => {
      const timer = setTimeout(() => { if (pending && pending.resolve === finish) { pending = null; reject(new Error('The clock did not respond. Close the installer, tap RST, and reconnect.')); } }, timeout);
      const finish = value => { clearTimeout(timer); resolve(value); };
      pending = { type, networks: [], resolve: finish, reject: error => { clearTimeout(timer); reject(error); } };
      try { await writer.write(new TextEncoder().encode(text + '\n')); }
      catch (error) { clearTimeout(timer); pending = null; reject(error); }
    });
  }
  async function closePort() {
    try { if (reader) await reader.cancel(); } catch (_) {}
    try { if (readLoop) await readLoop; } catch (_) {}
    try { if (reader) reader.releaseLock(); } catch (_) {}
    try { if (writer) writer.releaseLock(); } catch (_) {}
    try { if (port) await port.close(); } catch (_) {}
    reader = writer = port = readLoop = null;
    enabled(false);
  }
  function hex(value) { return Array.from(new TextEncoder().encode(value), c => c.toString(16).padStart(2, '0')).join(''); }
  function bytes(value) { return new TextEncoder().encode(value).length; }
  $('connectSetup').addEventListener('click', async () => {
    if (!('serial' in navigator)) { status('This browser does not support USB setup. Use desktop Chrome or Edge, or the setup Wi-Fi fallback below.'); return; }
    try {
      if (port) await closePort();
      port = await navigator.serial.requestPort();
      await port.open({ baudRate: 115200 });
      reader = port.readable.getReader(); writer = port.writable.getWriter(); readLoop = readMessages();
      status('Connecting to the clock…');
      await command('RC1 HELLO', 'hello', 12000);
      enabled(true); status('Clock connected. Scan for networks or enter the network name manually.');
    } catch (error) { await closePort(); status('Could not connect: ' + error.message + '\nClose the installer window, tap RST, and try again.'); }
  });
  $('scanSetup').addEventListener('click', async () => {
    try {
      enabled(false); status('Scanning for nearby Wi-Fi networks…');
      const result = await command('RC1 SCAN', 'scanDone', 25000);
      const select = $('networks'); select.replaceChildren(new Option('Enter a network manually below', ''));
      const seen = new Set();
      result.networks.sort((a, b) => b.rssi - a.rssi).forEach(net => {
        if (seen.has(net.ssid)) return; seen.add(net.ssid);
        select.add(new Option(net.ssid + (net.open ? ' (open)' : ''), net.ssid));
      });
      status(seen.size ? 'Choose a network or type its name below.' : 'No networks found. You can enter the network name manually.');
    } catch (error) { status('Scan failed: ' + error.message + '\nYou can enter the network name manually.'); }
    finally { enabled(!!writer); }
  });
  $('networks').addEventListener('change', () => { if ($('networks').value) $('ssid').value = $('networks').value; });
  $('saveSetup').addEventListener('click', async () => {
    const name = $('clockName').value.trim(), ssid = $('ssid').value, password = $('password').value;
    if (!name || bytes(name) > 32 || !ssid || bytes(ssid) > 32 || bytes(password) > 63 || (password && bytes(password) < 8)) {
      status('Enter a clock name and Wi-Fi name (up to 32 bytes each). Passwords must be 8–63 bytes, or blank for an open network.'); return;
    }
    enabled(false);
    try {
      status('Saving settings to the clock…');
      await command('RC1 SET ' + hex(name) + ' ' + hex(ssid) + ' ' + hex(password), 'saved');
      $('password').value = '';
      status('Saved. Waiting for the clock to join Wi-Fi…');
      for (let i = 0; i < 20; i++) {
        await sleep(1500);
        const result = await command('RC1 STATUS', 'status');
        if (result.connected && result.ip) {
          status('Connected! Open http://' + result.ip + ' to set the timezone and finish setup.');
          const link = document.createElement('a'); link.href = 'http://' + result.ip; link.textContent = 'Open clock settings'; link.target = '_blank'; link.rel = 'noopener';
          $('setupStatus').append(document.createElement('br'), link);
          return;
        }
      }
      status('Settings saved, but the clock has not connected yet. Check the network and password, then retry. You can also use the setup Wi-Fi fallback below.');
    } catch (error) { status('Setup did not complete: ' + error.message); }
    finally { enabled(!!writer); }
  });
})();
