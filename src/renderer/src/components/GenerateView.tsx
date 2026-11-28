import { useState, useEffect } from 'react';
import { motion } from 'framer-motion';
import { Save, ArrowLeft, Edit, AlertCircle, ChevronDown } from 'lucide-react';
import { Preset, Project, FolderStructure } from '../types';
import { FolderTreeItem } from './FolderTreeItem';

interface GenerateViewProps {
    presets: Preset[];
    projects: Project[];
    onGenerate: (project: Project) => void;
    onCancel: () => void;
    onNavigateToEditor: () => void;
}

type NamingStyle = 'lowercase' | 'UPPERCASE' | 'CamelCase' | 'TitleCase';

const formatProjectName = (name: string, style: NamingStyle, useUnderscores: boolean): string => {
    if (!name) return '';

    let formatted = name.trim();

    switch (style) {
        case 'lowercase':
            formatted = formatted.toLowerCase();
            break;
        case 'UPPERCASE':
            formatted = formatted.toUpperCase();
            break;
        case 'CamelCase':
            formatted = formatted
                .split(/\s+/)
                .map(word => word.charAt(0).toUpperCase() + word.slice(1).toLowerCase())
                .join('');
            return formatted; // CamelCase never uses underscores
        case 'TitleCase':
            formatted = formatted
                .split(/\s+/)
                .map(word => word.charAt(0).toUpperCase() + word.slice(1).toLowerCase())
                .join(' ');
            break;
    }

    // Apply underscores if enabled (CamelCase already returned above)
    if (useUnderscores) {
        formatted = formatted.replace(/\s+/g, '_');
    }

    return formatted;
};

export const GenerateView = ({ presets, projects, onGenerate, onCancel, onNavigateToEditor }: GenerateViewProps) => {
    const [name, setName] = useState('');
    const [projectId, setProjectId] = useState('');
    const [targetPath, setTargetPath] = useState('');
    const [selectedPresetId, setSelectedPresetId] = useState<string>('');
    const [namingStyle, setNamingStyle] = useState<NamingStyle>('TitleCase');
    const [useUnderscores, setUseUnderscores] = useState(false);

    useEffect(() => {
        // Calculate next sequential ID
        let nextId = 1;
        if (projects.length > 0) {
            const maxId = projects.reduce((max, p) => {
                const num = parseInt(p.id, 10);
                return !isNaN(num) && num > max ? num : max;
            }, 0);
            nextId = maxId + 1;
        }

        // Format as 00001
        const formattedId = nextId.toString().padStart(5, '0');
        setProjectId(formattedId);

        // Select first preset by default if available
        if (presets.length > 0) {
            setSelectedPresetId(presets[0].id);
        }
    }, [presets, projects]);

    const formattedName = formatProjectName(name, namingStyle, useUnderscores);

    const getPreviewStructure = (): FolderStructure[] => {
        const selectedPreset = presets.find(p => p.id === selectedPresetId);
        if (!selectedPreset || !formattedName || !projectId) return [];

        // Deep clone the structure
        const clonedStructure = JSON.parse(JSON.stringify(selectedPreset.structure)) as FolderStructure[];

        // Replace the first root folder name with ID_FormattedName
        if (clonedStructure.length > 0 && clonedStructure[0].type === 'folder') {
            clonedStructure[0].name = `${projectId}_${formattedName}`;
        }

        return clonedStructure;
    };

    const handleGenerate = async () => {
        if (!formattedName || !selectedPresetId) return;

        const selectedPreset = presets.find(p => p.id === selectedPresetId);
        if (!selectedPreset) return;

        // Calculate the root folder name: ID_FormattedName
        const rootFolderName = `${projectId}_${formattedName}`;

        // Build the full path for the project
        const basePath = targetPath || 'C:/Projects';
        const fullPath = basePath.endsWith('\\') || basePath.endsWith('/')
            ? basePath + rootFolderName
            : basePath + '/' + rootFolderName;

        try {
            // Deep clone the preset structure
            const structureCopy: FolderStructure[] = JSON.parse(JSON.stringify(selectedPreset.structure));

            // Modify the root folder name to use ID_FormattedName format
            if (structureCopy.length > 0 && structureCopy[0].type === 'folder') {
                structureCopy[0].name = rootFolderName;
            }

            // Create the folder structure on disk
            const result = await window.electronAPI.createStructure(basePath, structureCopy);

            if (!result.success) {
                console.error('Error creating structure:', result.error);
                alert('Error al crear las carpetas en el disco: ' + (result.error || 'Error desconocido'));
                return;
            }

            // Create the .fm_config.json file with initial 'pending' status
            try {
                await window.electronAPI.updateProjectStatusFile(fullPath, 'pending');
            } catch (configError) {
                console.warn('Could not create config file:', configError);
                // Continue anyway, the file will be auto-created on scan
            }

            // If successful, save the project
            const newProject: Project = {
                id: projectId,
                name: formattedName,
                path: fullPath,
                status: 'pending', // Start with pending status
                createdAt: new Date().toISOString(),
                presetId: selectedPresetId
            };

            onGenerate(newProject);
        } catch (error) {
            console.error('Error in handleGenerate:', error);
            alert('Error al crear las carpetas en el disco');
        }
    };

    const handleBrowse = async () => {
        try {
            const path = await window.electronAPI.selectFolder();
            if (path) {
                setTargetPath(path);
            }
        } catch (error) {
            console.error("Error selecting folder:", error);
        }
    };

    // Empty state when no presets exist
    if (presets.length === 0) {
        return (
            <div className="flex-1 flex flex-col p-8 max-w-3xl mx-auto w-full overflow-y-auto">
                <div className="flex items-center gap-4 mb-8">
                    <button
                        onClick={onCancel}
                        className="p-2 rounded-lg hover:bg-skin-panel text-white/60 hover:text-white transition-colors"
                    >
                        <ArrowLeft size={20} />
                    </button>
                    <h2 className="text-2xl font-bold text-white/90">Generar Nuevo Proyecto</h2>
                </div>

                <div className="flex-1 flex flex-col items-center justify-center text-center space-y-6">
                    <div className="w-20 h-20 rounded-full bg-yellow-500/10 border-2 border-yellow-500/30 flex items-center justify-center">
                        <AlertCircle className="text-yellow-500" size={40} />
                    </div>
                    <div className="space-y-2">
                        <h3 className="text-xl font-semibold text-white/90">⚠️ No existen presets</h3>
                        <p className="text-white/60 max-w-md">
                            Primero debes crear una plantilla en el Editor para poder generar proyectos.
                        </p>
                    </div>
                    <motion.button
                        whileHover={{ scale: 1.05 }}
                        whileTap={{ scale: 0.95 }}
                        transition={{ type: "spring", stiffness: 400, damping: 17 }}
                        onClick={onNavigateToEditor}
                        className="flex items-center gap-2 px-6 py-3 rounded-xl bg-blue-600 text-white shadow-lg shadow-blue-600/20 hover:bg-blue-500 transition-colors cursor-pointer"
                    >
                        <Edit size={20} />
                        <span className="font-medium">Ir al Editor de Presets</span>
                    </motion.button>
                </div>
            </div>
        );
    }

    const previewStructure = getPreviewStructure();

    return (
        <div className="flex-1 overflow-y-auto h-full">
            <div className="p-8 max-w-6xl mx-auto w-full pb-10">
                <div className="flex items-center gap-4 mb-8">
                    <button
                        onClick={onCancel}
                        className="p-2 rounded-lg hover:bg-skin-panel text-white/60 hover:text-white transition-colors"
                    >
                        <ArrowLeft size={20} />
                    </button>
                    <h2 className="text-2xl font-bold text-white/90">Generar Nuevo Proyecto</h2>
                </div>

                <div className="grid grid-cols-1 lg:grid-cols-2 gap-6">
                    {/* Left Panel: Configuration */}
                    <div className="bg-skin-panel rounded-xl border border-white/10 p-8 space-y-6 backdrop-blur-md">
                        <h3 className="text-lg font-semibold text-white/90 mb-4">Configuración</h3>

                        {/* Preset Selection */}
                        <div>
                            <label className="block text-sm text-white/60 mb-2">Seleccionar Preset</label>
                            <div className="relative">
                                <select
                                    value={selectedPresetId}
                                    onChange={(e) => setSelectedPresetId(e.target.value)}
                                    className="w-full appearance-none bg-black/20 border border-white/10 rounded-lg pl-4 pr-10 py-3 text-white focus:outline-none focus:border-blue-500/50 transition-colors cursor-pointer"
                                >
                                    {presets.map(preset => (
                                        <option key={preset.id} value={preset.id} style={{ backgroundColor: '#1f2937', color: 'white' }}>
                                            {preset.name}
                                        </option>
                                    ))}
                                </select>
                                <ChevronDown className="absolute right-4 top-1/2 -translate-y-1/2 text-white/40 pointer-events-none" size={18} />
                            </div>
                        </div>

                        {/* Project Name */}
                        <div>
                            <label className="block text-sm text-white/60 mb-2">Nombre del Proyecto</label>
                            <input
                                type="text"
                                value={name}
                                onChange={(e) => setName(e.target.value)}
                                className="w-full bg-black/20 border border-white/10 rounded-lg px-4 py-3 text-white focus:outline-none focus:border-blue-500/50 transition-colors"
                                placeholder="Ej: Mi Nueva App"
                            />
                        </div>

                        {/* Naming Options */}
                        <div className="space-y-4 pt-4 border-t border-white/10">
                            <h4 className="text-sm font-medium text-white/80">Opciones de Formato</h4>

                            {/* Style Selector */}
                            <div>
                                <label className="block text-sm text-white/60 mb-2">Estilo de Texto</label>
                                <div className="relative">
                                    <select
                                        value={namingStyle}
                                        onChange={(e) => setNamingStyle(e.target.value as NamingStyle)}
                                        className="w-full appearance-none bg-black/20 border border-white/10 rounded-lg pl-4 pr-10 py-3 text-white focus:outline-none focus:border-blue-500/50 transition-colors cursor-pointer"
                                    >
                                        <option value="lowercase" style={{ backgroundColor: '#1f2937', color: 'white' }}>lowercase (todo minúsculas)</option>
                                        <option value="UPPERCASE" style={{ backgroundColor: '#1f2937', color: 'white' }}>UPPERCASE (TODO MAYÚSCULAS)</option>
                                        <option value="CamelCase" style={{ backgroundColor: '#1f2937', color: 'white' }}>CamelCase (SinEspacios)</option>
                                        <option value="TitleCase" style={{ backgroundColor: '#1f2937', color: 'white' }}>Title Case (Con Espacios)</option>
                                    </select>
                                    <ChevronDown className="absolute right-4 top-1/2 -translate-y-1/2 text-white/40 pointer-events-none" size={18} />
                                </div>
                            </div>

                            {/* Underscore Toggle */}
                            <div className="flex items-center gap-3">
                                <input
                                    type="checkbox"
                                    id="useUnderscores"
                                    checked={useUnderscores}
                                    onChange={(e) => setUseUnderscores(e.target.checked)}
                                    disabled={namingStyle === 'CamelCase'}
                                    className="w-4 h-4 rounded border-white/10 bg-black/20 text-blue-600 focus:ring-blue-500/50 disabled:opacity-50 disabled:cursor-not-allowed"
                                />
                                <label
                                    htmlFor="useUnderscores"
                                    className={`text-sm ${namingStyle === 'CamelCase' ? 'text-white/30' : 'text-white/70'}`}
                                >
                                    Reemplazar espacios con guiones bajos (_)
                                </label>
                            </div>

                            {/* Preview of formatted name */}
                            {formattedName && (
                                <div className="mt-2 p-3 bg-blue-500/10 border border-blue-500/30 rounded-lg">
                                    <p className="text-xs text-blue-300/70 mb-1">Vista previa del nombre:</p>
                                    <p className="text-sm font-mono text-blue-300">{projectId}_{formattedName}</p>
                                </div>
                            )}
                        </div>

                        {/* Project ID and Path */}
                        <div className="space-y-4 pt-4 border-white/10">
                            <div>
                                <label className="block text-sm text-white/60 mb-2">ID del Proyecto</label>
                                <input
                                    type="text"
                                    value={projectId}
                                    onChange={(e) => setProjectId(e.target.value)}
                                    className="w-full bg-black/20 border border-white/10 rounded-lg px-4 py-3 text-white focus:outline-none focus:border-blue-500/50 transition-colors font-mono"
                                />
                            </div>

                            <div>
                                <label className="block text-sm text-white/60 mb-2">Ruta de Destino</label>
                                <div className="flex gap-2">
                                    <input
                                        type="text"
                                        value={targetPath}
                                        onChange={(e) => setTargetPath(e.target.value)}
                                        className="flex-1 bg-black/20 border border-white/10 rounded-lg px-4 py-3 text-white focus:outline-none focus:border-blue-500/50 transition-colors"
                                        placeholder="Seleccionar carpeta..."
                                    />
                                    <motion.button
                                        whileHover={{ scale: 1.05 }}
                                        whileTap={{ scale: 0.95 }}
                                        transition={{ type: "spring", stiffness: 400, damping: 17 }}
                                        onClick={handleBrowse}
                                        className="px-6 py-3 rounded-lg bg-skin-panel border border-white/10 hover:bg-white/20 hover:shadow-lg text-white/70 hover:text-white transition-colors duration-200 font-medium cursor-pointer"
                                    >
                                        Examinar
                                    </motion.button>
                                </div>
                            </div>
                        </div>

                        <div className="pt-6 border-t border-white/10 flex justify-end">
                            <motion.button
                                whileHover={{ scale: 1.05 }}
                                whileTap={{ scale: 0.95 }}
                                transition={{ type: "spring", stiffness: 400, damping: 17 }}
                                onClick={handleGenerate}
                                disabled={!formattedName || !selectedPresetId}
                                className="flex items-center gap-2 px-8 py-3 rounded-xl bg-blue-600 text-white shadow-lg shadow-blue-600/20 hover:bg-blue-500 transition-colors disabled:opacity-50 disabled:cursor-not-allowed cursor-pointer"
                            >
                                <Save size={20} />
                                <span className="font-medium">Generar Estructura</span>
                            </motion.button>
                        </div>
                    </div>

                    {/* Right Panel: Preview */}
                    <div className="bg-skin-panel rounded-xl border border-white/10 p-8 backdrop-blur-md">
                        <h3 className="text-lg font-semibold text-white/90 mb-4">Vista Previa de Estructura</h3>

                        {previewStructure.length > 0 ? (
                            <div className="bg-black/20 rounded-xl border border-white/10 p-4 overflow-auto max-h-[600px]">
                                {previewStructure.map(item => (
                                    <FolderTreeItem
                                        key={item.id}
                                        item={item}
                                        onUpdate={() => { }}
                                        onAdd={() => { }}
                                        onDelete={() => { }}
                                        readOnly={true}
                                    />
                                ))}
                            </div>
                        ) : (
                            <div className="flex items-center justify-center h-64 text-white/30">
                                <p>Ingresa un nombre para ver la vista previa</p>
                            </div>
                        )}
                    </div>
                </div>
            </div>
        </div>
    );
};
