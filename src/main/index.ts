import { app, shell, BrowserWindow, ipcMain, dialog } from 'electron'
import { join } from 'path'
import { electronApp, optimizer, is } from '@electron-toolkit/utils'
import * as fs from 'fs'
import * as path from 'path'
import { execSync } from 'child_process'

// ============================================================
// PORTABLE MODE DETECTION
// ============================================================
// Detect if running as portable and redirect data paths
// This MUST run before app.whenReady()
if (process.env.PORTABLE_EXECUTABLE_DIR) {
  const portableDataPath = path.join(process.env.PORTABLE_EXECUTABLE_DIR, 'FolderManager_Data')
  
  // Ensure the portable data directory exists
  if (!fs.existsSync(portableDataPath)) {
    fs.mkdirSync(portableDataPath, { recursive: true })
  }
  
  // Force Electron to save all data in the portable directory
  app.setPath('userData', portableDataPath)
  app.setPath('sessionData', portableDataPath)
  app.setPath('temp', path.join(portableDataPath, 'temp'))
  app.setPath('cache', path.join(portableDataPath, 'cache'))
  
  console.log('🎒 Running in PORTABLE mode')
  console.log('📁 Data directory:', portableDataPath)
}
// ============================================================

let mainWindow: BrowserWindow | null = null

const gotTheLock = app.requestSingleInstanceLock()

if (!gotTheLock) {
  app.quit()
} else {
  app.on('second-instance', (_event, _commandLine, _workingDirectory) => {
    // Alguien intentó abrir una segunda instancia, enfocamos nuestra ventana principal
    if (mainWindow) {
      if (mainWindow.isMinimized()) mainWindow.restore()
      mainWindow.focus()
    }
  })

  function createWindow(): void {
    // Create the browser window.
    mainWindow = new BrowserWindow({
      width: 900,
      height: 670,
      show: false,
      autoHideMenuBar: true,
      frame: false, // Frameless window
      transparent: false, // Disable transparency to restore native resize handles on Windows
      backgroundColor: '#0f172a', // Match the slate-900 background to prevent white flash
      icon: join(process.cwd(), 'icons/icon.png'), // Application icon from root
      webPreferences: {
        preload: join(__dirname, '../preload/index.js'),
        sandbox: false
      }
    })

    mainWindow.on('ready-to-show', () => {
      if (mainWindow) mainWindow.show()
    })

    mainWindow.webContents.setWindowOpenHandler((details) => {
      shell.openExternal(details.url)
      return { action: 'deny' }
    })

    // IPC Handlers for Window Controls
    ipcMain.on('minimize-window', () => {
      mainWindow?.minimize()
    })

    ipcMain.on('maximize-window', () => {
      if (mainWindow?.isMaximized()) {
        mainWindow.unmaximize()
      } else {
        mainWindow?.maximize()
      }
    })

    ipcMain.on('close-window', () => {
      mainWindow?.close()
    })

    // IPC Handler for File Dialog
    ipcMain.handle('dialog:openDirectory', async () => {
      if (!mainWindow) return null
      const { canceled, filePaths } = await dialog.showOpenDialog(mainWindow, {
        properties: ['openDirectory']
      })
      if (canceled) {
        return null
      } else {
        return filePaths[0]
      }
    })

    // IPC Handler for Opening Folder in Explorer
    ipcMain.handle('shell:openPath', async (_event, path: string) => {
      return await shell.openPath(path)
    })

    // IPC Handler for Creating Folder Structure
    ipcMain.handle('fs:createStructure', async (_event, basePath: string, structure: any[]) => {
      try {
        // Recursive function to create folders and files
        const createNodes = (currentPath: string, nodes: any[]) => {
          for (const node of nodes) {
            const nodePath = path.join(currentPath, node.name)
            
            if (node.type === 'folder') {
              // Create folder
              fs.mkdirSync(nodePath, { recursive: true })
              
              // Recursively create children if they exist
              if (node.children && node.children.length > 0) {
                createNodes(nodePath, node.children)
              }
            } else if (node.type === 'file') {
              // Create empty file
              fs.writeFileSync(nodePath, '', 'utf-8')
            }
          }
        }

        // Create the base directory first
        fs.mkdirSync(basePath, { recursive: true })
        
        // Create the structure inside the base directory
        createNodes(basePath, structure)
        
        return { success: true }
      } catch (error) {
        console.error('Error creating structure:', error)
        return { success: false, error: (error as Error).message }
      }
    })

    // IPC Handler for Deleting Folder
    ipcMain.handle('fs:deleteFolder', async (_event, folderPath: string) => {
      try {
        // Check if path exists
        if (fs.existsSync(folderPath)) {
          // Delete folder recursively
          fs.rmSync(folderPath, { recursive: true, force: true })
          return { success: true }
        } else {
          return { success: false, error: 'La carpeta no existe' }
        }
      } catch (error) {
        console.error('Error deleting folder:', error)
        return { success: false, error: (error as Error).message }
      }
    })

    // IPC Handler for Updating Project Status in .fm_config.json
    ipcMain.handle('fs:updateProjectStatus', async (_event, folderPath: string, status: string) => {
      try {
        const configPath = path.join(folderPath, '.fm_config.json')
        
        // Protocolo de Seguridad para Windows (Archivos Ocultos)
        if (process.platform === 'win32' && fs.existsSync(configPath)) {
          try {
            // Paso A: Intentar quitar atributo oculto
            execSync(`attrib -h "${configPath}"`, { windowsHide: true })
          } catch (e) {
            // Ignorar error si el archivo no estaba oculto o no existe aún
          }
        }

        // Leer configuración existente para preservar createdAt
        let config: any = {
          status: status,
          createdAt: Date.now()
        }

        if (fs.existsSync(configPath)) {
          try {
            const existingContent = fs.readFileSync(configPath, 'utf-8')
            const existingConfig = JSON.parse(existingContent)
            config.createdAt = existingConfig.createdAt || Date.now()
          } catch (e) {
            console.warn('Error reading existing config, creating new one')
          }
        }

        // Paso B: Escribir el archivo
        fs.writeFileSync(configPath, JSON.stringify(config, null, 2), 'utf-8')

        // Paso C: Volver a ocultarlo (Windows)
        if (process.platform === 'win32') {
          try {
            execSync(`attrib +h "${configPath}"`, { windowsHide: true })
          } catch (e) {
            console.warn('Error hiding config file:', e)
          }
        }

        return { success: true }
      } catch (error) {
        console.error('Error updating project status:', error)
        return { success: false, error: (error as Error).message }
      }
    })

    // IPC Handler for Scanning Directory for Projects (with Auto-Repair)
    ipcMain.handle('fs:scanDirectory', async (_event, basePath: string) => {
      try {
        // Check if path exists
        if (!fs.existsSync(basePath)) {
          return { success: false, error: 'La ruta no existe', projects: [] }
        }

        // Read directory contents
        const entries = fs.readdirSync(basePath, { withFileTypes: true })
        
        // Filter only directories and validate pattern: 00001_ProjectName
        const projectPattern = /^(\d{5})_(.+)$/
        const projects: any[] = []

        for (const entry of entries) {
          if (entry.isDirectory()) {
            const match = entry.name.match(projectPattern)
            if (match) {
              const id = match[1] // 5 digits
              const name = match[2] // Rest of the name
              const fullPath = path.join(basePath, entry.name)
              const configPath = path.join(fullPath, '.fm_config.json')

              let status = 'document'
              let createdAt = new Date().toISOString()

              // Check if config file exists
              if (fs.existsSync(configPath)) {
                try {
                  // Unhide file to read it (Windows)
                  if (process.platform === 'win32') {
                    try {
                      execSync(`attrib -h "${configPath}"`, { windowsHide: true })
                    } catch (e) { }
                  }

                  const configData = JSON.parse(fs.readFileSync(configPath, 'utf-8'))
                  status = configData.status || 'document'
                  createdAt = configData.createdAt ? new Date(configData.createdAt).toISOString() : createdAt

                  // Re-hide file (Windows)
                  if (process.platform === 'win32') {
                    try {
                      execSync(`attrib +h "${configPath}"`, { windowsHide: true })
                    } catch (e) { }
                  }
                } catch (e) {
                  console.warn(`Could not read config for ${entry.name}, using defaults`)
                }
              } else {
                // AUTO-REPAIR: Create missing config file
                try {
                  const defaultConfig = {
                    status: 'document',
                    createdAt: Date.now()
                  }
                  
                  fs.writeFileSync(configPath, JSON.stringify(defaultConfig, null, 2), 'utf-8')
                  
                  // Hide the file (Windows)
                  if (process.platform === 'win32') {
                    try {
                      execSync(`attrib +h "${configPath}"`, { windowsHide: true })
                    } catch (e) { }
                  }
                } catch (e) {
                  console.warn(`Could not auto-create config for ${entry.name}`)
                }
              }

              projects.push({
                id,
                name,
                path: fullPath,
                status,
                createdAt,
                presetId: '' // No preset ID for scanned projects
              })
            }
          }
        }

        return { success: true, projects }
      } catch (error) {
        console.error('Error scanning directory:', error)
        return { success: false, error: (error as Error).message, projects: [] }
      }
    })

    // HMR for renderer base on electron-vite cli.
    // Load the remote URL for development or the local html file for production.
    if (is.dev && process.env['ELECTRON_RENDERER_URL']) {
      mainWindow?.loadURL(process.env['ELECTRON_RENDERER_URL'])
    } else {
      mainWindow?.loadFile(join(__dirname, '../renderer/index.html'))
    }
  }

  // This method will be called when Electron has finished
  // initialization and is ready to create browser windows.
  // Some APIs can only be used after this event occurs.
  app.whenReady().then(() => {
    // Set app user model id for windows
    electronApp.setAppUserModelId('com.electron')

    // Default open or close DevTools by F12 in development
    // and ignore CommandOrControl + R in production.
    // see https://github.com/alex8088/electron-toolkit/tree/master/packages/utils
    app.on('browser-window-created', (_, window) => {
      optimizer.watchWindowShortcuts(window)
    })

    // IPC test
    ipcMain.on('ping', () => console.log('pong'))

    createWindow()

    app.on('activate', function () {
      // On macOS it's common to re-create a window in the app when the
      // dock icon is clicked and there are no other windows open.
      if (BrowserWindow.getAllWindows().length === 0) createWindow()
    })
  })

  // Quit when all windows are closed, except on macOS. There, it's common
  // for applications and their menu bar to stay active until the user quits
  // explicitly with Cmd + Q.
  app.on('window-all-closed', () => {
    if (process.platform !== 'darwin') {
      app.quit()
    }
  })
}
