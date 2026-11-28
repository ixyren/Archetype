import { Palette, Download, Upload, Check } from 'lucide-react';
import { motion } from 'framer-motion';
import { useTheme } from '../hooks/useTheme';
import { useNotification } from '../hooks/useNotification';
import { usePresets } from '../hooks/usePresets';
import { usePreferences } from '../contexts/PreferencesContext';
import { useRef } from 'react';
import { Preset } from '../types';

export const SettingsView = () => {
    const { theme, setTheme } = useTheme();
    const { showToast, showConfirm } = useNotification();
    const { presets, setPresets } = usePresets();
    const { showPathColumn, setShowPathColumn } = usePreferences();
    const fileInputRef = useRef<HTMLInputElement>(null);

    const handleExportPresets = () => {
        if (presets.length === 0) {
            showToast('No hay presets para exportar', 'error');
            return;
        }

        const dataStr = JSON.stringify(presets, null, 2);
        const dataBlob = new Blob([dataStr], { type: 'application/json' });
        const url = URL.createObjectURL(dataBlob);

        const link = document.createElement('a');
        link.href = url;
        link.download = 'presets-backup.json';
        document.body.appendChild(link);
        link.click();
        document.body.removeChild(link);
        URL.revokeObjectURL(url);

        showToast('Presets exportados correctamente', 'success');
    };

    const handleImportPresets = () => {
        fileInputRef.current?.click();
    };

    const handleFileSelect = (event: React.ChangeEvent<HTMLInputElement>) => {
        const file = event.target.files?.[0];
        if (!file) return;

        const reader = new FileReader();
        reader.onload = (e) => {
            try {
                const importedPresets: Preset[] = JSON.parse(e.target?.result as string);

                if (!Array.isArray(importedPresets)) {
                    showToast('El archivo no contiene un formato válido de presets', 'error');
                    return;
                }

                // Check for duplicates
                const duplicateNames = importedPresets
                    .filter(imported => presets.some(existing => existing.name === imported.name))
                    .map(p => p.name);

                const performImport = () => {
                    // Merge presets (imported ones replace existing ones with same name)
                    const mergedPresets = [...presets];
                    importedPresets.forEach(imported => {
                        const existingIndex = mergedPresets.findIndex(p => p.name === imported.name);
                        if (existingIndex !== -1) {
                            mergedPresets[existingIndex] = imported;
                        } else {
                            mergedPresets.push(imported);
                        }
                    });

                    setPresets(mergedPresets);
                    showToast('Presets importados correctamente', 'success');

                    // Reset file input
                    if (fileInputRef.current) fileInputRef.current.value = '';
                };

                if (duplicateNames.length > 0) {
                    showConfirm(
                        'Confirmar Importación',
                        `Los presets importados con los siguientes nombres sobrescribirán los actuales:\n\n${duplicateNames.join(', ')}\n\n¿Desea continuar?`,
                        performImport
                    );
                } else {
                    performImport();
                }

            } catch (error) {
                showToast('Error al leer el archivo. Asegúrate de que sea un JSON válido', 'error');
                console.error(error);
            }
        };

        reader.readAsText(file);
    };

    return (
        <div className="flex-1 overflow-y-auto p-8 max-w-4xl mx-auto w-full">
            <h2 className="text-3xl font-bold text-white/90 mb-8">Ajustes</h2>

            {/* Section 1: Appearance */}
            <div className="bg-skin-panel rounded-xl border border-white/10 p-6 mb-6 backdrop-blur-md">
                <div className="flex items-center gap-3 mb-4">
                    <Palette className="text-primary" size={24} />
                    <h3 className="text-xl font-semibold text-white/90">Apariencia</h3>
                </div>

                <div className="space-y-4">
                    <div>
                        <label className="block text-sm text-white/60 mb-3">Tema de la Interfaz</label>
                        <div className="grid grid-cols-1 md:grid-cols-2 gap-4">

                            {/* Default Theme Card */}
                            <motion.button
                                whileHover={{ scale: 1.02 }}
                                whileTap={{ scale: 0.98 }}
                                onClick={() => setTheme('default')}
                                className={`relative p-6 rounded-xl border-2 transition-all duration-200 text-left cursor-pointer ${theme === 'default'
                                    ? 'border-blue-500 bg-blue-500/10'
                                    : 'border-white/10 bg-skin-panel hover:bg-skin-panel/80'
                                    }`}
                            >
                                {theme === 'default' && (
                                    <div className="absolute top-3 right-3 w-6 h-6 rounded-full bg-blue-500 flex items-center justify-center">
                                        <Check size={14} className="text-white" />
                                    </div>
                                )}
                                <div className="text-3xl mb-2">🌌</div>
                                <h4 className="text-lg font-semibold text-white mb-1">Original</h4>
                                <p className="text-sm text-white/60">
                                    Gradientes vibrantes y efectos glassmorphism
                                </p>
                            </motion.button>

                            {/* Minimal Theme Card */}
                            <motion.button
                                whileHover={{ scale: 1.02 }}
                                whileTap={{ scale: 0.98 }}
                                onClick={() => setTheme('minimal')}
                                className={`relative p-6 rounded-xl border-2 transition-all duration-200 text-left cursor-pointer ${theme === 'minimal'
                                    ? 'border-zinc-400 bg-zinc-400/10'
                                    : 'border-white/10 bg-skin-panel hover:bg-skin-panel/80'
                                    }`}
                            >
                                {theme === 'minimal' && (
                                    <div className="absolute top-3 right-3 w-6 h-6 rounded-full bg-zinc-400 flex items-center justify-center">
                                        <Check size={14} className="text-zinc-900" />
                                    </div>
                                )}
                                <div className="text-3xl mb-2">🌑</div>
                                <h4 className="text-lg font-semibold text-white mb-1">Minimal</h4>
                                <p className="text-sm text-white/60">
                                    Modo oscuro puro, sin gradientes
                                </p>
                            </motion.button>

                        </div>
                    </div>

                    {/* Path Column Toggle */}
                    <div className="pt-4 border-t border-white/5">
                        <div className="flex items-center justify-between">
                            <div>
                                <h4 className="text-base font-medium text-white/90">Mostrar columna de ruta en vista de lista</h4>
                                <p className="text-sm text-white/40 mt-1">
                                    Si está desactivado, la ruta se mostrará como un tooltip al hacer clic en el nombre.
                                </p>
                            </div>
                            <button
                                onClick={() => setShowPathColumn(!showPathColumn)}
                                className={`relative inline-flex h-6 w-11 items-center rounded-full transition-colors duration-200 focus:outline-none focus:ring-2 focus:ring-blue-500 focus:ring-offset-2 focus:ring-offset-gray-900 ${showPathColumn ? 'bg-blue-600' : 'bg-white/10'
                                    }`}
                            >
                                <span
                                    className={`${showPathColumn ? 'translate-x-6' : 'translate-x-1'
                                        } inline-block h-4 w-4 transform rounded-full bg-white transition-transform duration-200`}
                                />
                            </button>
                        </div>
                    </div>
                </div>
            </div>

            {/* Section 2: Data Management */}
            <div className="bg-skin-panel rounded-xl border border-white/10 p-6 mb-6 backdrop-blur-md">
                <div className="flex items-center gap-3 mb-4">
                    <Download className="text-primary" size={24} />
                    <h3 className="text-xl font-semibold text-white/90">Gestión de Datos</h3>
                </div>

                <div className="space-y-4">
                    <div>
                        <label className="block text-sm text-white/60 mb-2">Presets</label>
                        <div className="flex gap-3">
                            <motion.button
                                whileHover={{ scale: 1.05 }}
                                whileTap={{ scale: 0.95 }}
                                transition={{ type: "spring", stiffness: 400, damping: 17 }}
                                onClick={handleExportPresets}
                                className="flex items-center gap-2 px-4 py-2 rounded-lg bg-skin-panel border border-white/10 hover:bg-skin-panel/80 text-white transition-colors cursor-pointer"
                            >
                                <Download size={18} />
                                <span>Exportar Presets</span>
                            </motion.button>

                            <motion.button
                                whileHover={{ scale: 1.05 }}
                                whileTap={{ scale: 0.95 }}
                                transition={{ type: "spring", stiffness: 400, damping: 17 }}
                                onClick={handleImportPresets}
                                className="flex items-center gap-2 px-4 py-2 rounded-lg bg-skin-panel border border-white/10 hover:bg-skin-panel/80 text-white transition-colors cursor-pointer"
                            >
                                <Upload size={18} />
                                <span>Importar Presets</span>
                            </motion.button>

                            <input
                                ref={fileInputRef}
                                type="file"
                                accept=".json"
                                onChange={handleFileSelect}
                                className="hidden"
                            />
                        </div>
                        <p className="text-white/40 text-xs mt-2">
                            Exporta tus presets para hacer una copia de seguridad o importa presets desde un archivo JSON.
                        </p>
                    </div>
                </div>
            </div>

            {/* Section 3: Footer (Credits) */}
            <div className="mt-12 pt-6 border-t border-white/5 text-center">
                <p className="text-white/30 text-sm">
                    Folder Manager creada por <span className="text-white/40 font-medium">Javier Medina</span>
                </p>
            </div>
        </div>
    );
};
