const {app, BrowserWindow} = require('electron');
const path = require('node:path');
app.whenReady().then(async () => {
  const window = new BrowserWindow({width: 1100, height: 920, backgroundColor:'#eef2ef', webPreferences:{contextIsolation:true, nodeIntegration:false, sandbox:true}});
  window.webContents.setWindowOpenHandler(() => ({action: 'deny'}));
  window.webContents.on('will-navigate', event => event.preventDefault());
  if (process.argv.includes('--dev')) await window.loadURL('http://127.0.0.1:4173');
  else await window.loadFile(path.join(__dirname, 'dist/index.html'));
});
app.on('window-all-closed', () => app.quit());
