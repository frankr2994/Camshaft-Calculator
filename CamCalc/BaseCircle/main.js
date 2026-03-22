const { app, BrowserWindow } = require('electron');
const path = require('path');

function createWindow() {
  const win = new BrowserWindow({
    width: 1200,
    height: 900,
    webPreferences: {
      nodeIntegration: false,
      contextIsolation: true,
      preload: path.join(__dirname, 'src', 'js', 'preload.js') // Not absolutely necessary for this simple app but good practice
    },
    icon: path.join(__dirname, 'src', 'assets', 'icon.png') // I'll add an icon later if possible
  });

  win.loadFile(path.join(__dirname, 'src', 'index.html'));
  
  // Optional: Remove menu bar
  // win.setMenuBarVisibility(false);
}

app.whenReady().then(() => {
  createWindow();

  app.on('activate', function () {
    if (BrowserWindow.getAllWindows().length === 0) createWindow();
  });
});

app.on('window-all-closed', function () {
  if (process.platform !== 'darwin') app.quit();
});
