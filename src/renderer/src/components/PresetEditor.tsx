import { useState } from 'react';
import { motion } from 'framer-motion';
import { Folder, Save, Plus, Trash2, Edit2 } from 'lucide-react';
import { Preset, FolderStructure } from '../types';
import { FolderTreeItem } from './FolderTreeItem';
import { v4 as uuidv4 } from 'uuid';
import { Toast } from './Toast';
import { usePresets } from '../hooks/usePresets';

export const PresetEditor = () => {
    const { presets, setPresets } = usePresets();
    const [selectedPresetId, setSelectedPresetId] = useState<string | null>(null);
    const [isEditing, setIsEditing] = useState(false);
    const [showToast, setShowToast] = useState(false);

    const activePreset = presets.find(p => p.id === selectedPresetId);

    const handleCreatePreset = () => {
        const newPreset: Preset = {
            id: uuidv4(),
            name: 'Nuevo Preset',
            structure: [
                { id: uuidv4(), name: 'root', type: 'folder', children: [] }
            ]
        };
        setPresets([...presets, newPreset]);
        setSelectedPresetId(newPreset.id);
        setIsEditing(true); // Immediately edit new preset
    };

    const handleDeletePreset = (id: string, e: React.MouseEvent) => {
        e.stopPropagation();
        const newPresets = presets.filter(p => p.id !== id);
        setPresets(newPresets);
        if (selectedPresetId === id) {
            setSelectedPresetId(newPresets.length > 0 ? newPresets[0].id : null);
            setIsEditing(false);
        }
    };

    const handleSave = () => {
        setIsEditing(false);
        setShowToast(true);
    };

    const updateActivePreset = (updates: Partial<Preset>) => {
        if (!activePreset) return;

        const updatedPresets = presets.map(p => {
            if (p.id === activePreset.id) {
                return { ...p, ...updates };
            }
            return p;
        });
        setPresets(updatedPresets);
    };

    const handleNameChange = (name: string) => {
        if (!activePreset) return;
        updateActivePreset({ name });
    };

    // Tree Manipulation Helpers
    const findNodeAndExecute = (
        nodes: FolderStructure[],
        targetId: string,
        action: (node: FolderStructure, parent: FolderStructure | null, index: number) => void,
        parent: FolderStructure | null = null
    ): boolean => {
        for (let i = 0; i < nodes.length; i++) {
            if (nodes[i].id === targetId) {
                action(nodes[i], parent, i);
                return true;
            }
            if (nodes[i].children) {
                if (findNodeAndExecute(nodes[i].children!, targetId, action, nodes[i])) return true;
            }
        }
        return false;
    };

    const handleUpdateNode = (id: string, newName: string) => {
        if (!activePreset) return;
        const newStructure = JSON.parse(JSON.stringify(activePreset.structure)); // Deep copy

        findNodeAndExecute(newStructure, id, (node) => {
            node.name = newName;
        });

        updateActivePreset({ structure: newStructure });
    };

    const handleAddNode = (parentId: string, type: 'folder' | 'file') => {
        if (!activePreset) return;
        const newStructure = JSON.parse(JSON.stringify(activePreset.structure));

        const newNode: FolderStructure = {
            id: uuidv4(),
            name: type === 'folder' ? 'Nueva Carpeta' : 'Nuevo Archivo',
            type,
            children: type === 'folder' ? [] : undefined
        };

        findNodeAndExecute(newStructure, parentId, (node) => {
            if (!node.children) node.children = [];
            node.children.push(newNode);
        });

        updateActivePreset({ structure: newStructure });
    };

    const handleDeleteNode = (id: string) => {
        if (!activePreset) return;
        const newStructure = JSON.parse(JSON.stringify(activePreset.structure));

        // Handle root level deletion
        const rootIndex = newStructure.findIndex((n: FolderStructure) => n.id === id);
        if (rootIndex !== -1) {
            newStructure.splice(rootIndex, 1);
        } else {
            findNodeAndExecute(newStructure, id, (_node, parent, index) => {
                if (parent && parent.children) {
                    parent.children.splice(index, 1);
                }
            });
        }

        updateActivePreset({ structure: newStructure });
    };

    return (
        <div className="flex flex-col lg:flex-row h-full gap-4 min-w-0 relative">
            <Toast
                message="Preset guardado correctamente"
                isVisible={showToast}
                onClose={() => setShowToast(false)}
            />

            {/* Left Panel: Preset List */}
            <div className="w-full lg:w-1/3 flex flex-col gap-4 min-w-0 flex-shrink-0">
                <div className="flex items-center justify-between flex-shrink-0">
                    <h2 className="text-lg font-semibold text-white/90">Presets</h2>
                    <motion.button
                        whileHover={{ scale: 1.1 }}
                        whileTap={{ scale: 0.9 }}
                        onClick={handleCreatePreset}
                        className="p-2 rounded-lg bg-blue-500/20 text-blue-300 hover:bg-blue-500/30 hover:text-white transition-all shadow-[0_0_10px_rgba(59,130,246,0.2)] hover:shadow-[0_0_15px_rgba(59,130,246,0.4)] cursor-pointer"
                        title="Crear Nuevo Preset"
                    >
                        <Plus size={18} />
                    </motion.button>
                </div>

                <div className="flex-1 overflow-y-auto space-y-2 pr-2 min-h-0">
                    {presets.map(preset => (
                        <div
                            key={preset.id}
                            onClick={() => {
                                setSelectedPresetId(preset.id);
                                setIsEditing(false); // Reset to preview mode when switching
                            }}
                            className={`p-4 rounded-xl border cursor-pointer transition-all duration-200 group relative ${selectedPresetId === preset.id
                                ? 'bg-skin-panel/80 border-blue-500/50 shadow-lg shadow-blue-500/10'
                                : 'bg-skin-panel border-white/5 hover:bg-skin-panel/80 hover:border-white/10'
                                }`}
                        >
                            <div className="flex items-center gap-3">
                                <div className={`p-2 rounded-lg ${selectedPresetId === preset.id ? 'bg-blue-500/20 text-blue-300' : 'bg-skin-panel text-white/40 group-hover:text-white/60'}`}>
                                    <Folder size={20} />
                                </div>
                                <div className="flex-1 min-w-0">
                                    <h3 className="font-medium text-white/90 truncate">{preset.name}</h3>
                                </div>
                                <button
                                    onClick={(e) => handleDeletePreset(preset.id, e)}
                                    className="opacity-0 group-hover:opacity-100 p-1.5 hover:bg-red-500/20 hover:text-red-400 rounded transition-all"
                                    title="Eliminar Preset"
                                >
                                    <Trash2 size={14} />
                                </button>
                            </div>
                        </div>
                    ))}
                </div>
            </div>

            {/* Right Panel: Editor/Preview */}
            <div className="flex-1 flex flex-col bg-skin-panel rounded-xl border border-white/10 overflow-hidden backdrop-blur-md min-w-0">
                {activePreset ? (
                    <>
                        {/* Header */}
                        <div className="p-6 border-b border-white/10 flex items-center justify-between bg-skin-panel flex-shrink-0 gap-4">
                            <div className="flex-1 min-w-0">
                                {isEditing ? (
                                    <>
                                        <label className="block text-xs text-white/40 uppercase tracking-wider font-medium mb-1 truncate">Nombre del Preset</label>
                                        <input
                                            type="text"
                                            value={activePreset.name}
                                            onChange={(e) => handleNameChange(e.target.value)}
                                            className="bg-transparent text-xl font-bold text-white focus:outline-none focus:ring-0 w-full placeholder-white/20 border-b border-transparent focus:border-blue-500/50 transition-colors truncate"
                                            placeholder="Nombre del Preset"
                                        />
                                    </>
                                ) : (
                                    <h2 className="text-2xl font-bold text-white truncate">{activePreset.name}</h2>
                                )}
                            </div>

                            {isEditing ? (
                                <motion.button
                                    whileHover={{ scale: 1.05 }}
                                    whileTap={{ scale: 0.95 }}
                                    transition={{ type: "spring", stiffness: 400, damping: 17 }}
                                    onClick={handleSave}
                                    className="flex-shrink-0 flex items-center gap-2 px-4 py-2 rounded-lg bg-green-500/20 text-green-300 hover:bg-green-500/30 hover:text-white transition-all shadow-[0_0_10px_rgba(34,197,94,0.2)] hover:shadow-[0_0_15px_rgba(34,197,94,0.4)] font-medium cursor-pointer"
                                >
                                    <Save size={16} />
                                    <span className="hidden sm:inline">Guardar Cambios</span>
                                </motion.button>
                            ) : (
                                <motion.button
                                    whileHover={{ scale: 1.05 }}
                                    whileTap={{ scale: 0.95 }}
                                    transition={{ type: "spring", stiffness: 400, damping: 17 }}
                                    onClick={() => setIsEditing(true)}
                                    className="flex-shrink-0 flex items-center gap-2 px-4 py-2 rounded-lg bg-blue-500/20 text-blue-300 hover:bg-blue-500/30 hover:text-white transition-all font-medium cursor-pointer"
                                >
                                    <Edit2 size={16} />
                                    <span className="hidden sm:inline">Editar Preset</span>
                                </motion.button>
                            )}
                        </div>

                        {/* Content */}
                        <div className="flex-1 overflow-y-auto p-6 space-y-8 min-h-0">

                            {/* Structure Visualizer */}
                            <div className="flex-1 flex flex-col min-h-[400px]">
                                <div className="flex items-center justify-between mb-4">
                                    <label className="block text-sm text-white/60">Estructura de Carpetas</label>
                                </div>

                                <div className={`flex-1 bg-black/20 rounded-xl border border-white/10 p-4 overflow-auto min-h-0 ${!isEditing ? 'opacity-80 pointer-events-none' : ''}`}>
                                    {activePreset.structure.map(item => (
                                        <FolderTreeItem
                                            key={item.id}
                                            item={item}
                                            onUpdate={handleUpdateNode}
                                            onAdd={handleAddNode}
                                            onDelete={handleDeleteNode}
                                        />
                                    ))}

                                    {/* Add Root Button */}
                                    {isEditing && (
                                        <button
                                            onClick={() => {
                                                const newStructure = [...activePreset.structure];
                                                newStructure.push({
                                                    id: uuidv4(),
                                                    name: 'Nueva Carpeta Raíz',
                                                    type: 'folder',
                                                    children: []
                                                });
                                                updateActivePreset({ structure: newStructure });
                                            }}
                                            className="mt-2 flex items-center gap-2 px-3 py-2 rounded-lg text-sm text-white/40 hover:text-white hover:bg-skin-panel transition-colors w-full"
                                        >
                                            <Plus size={14} />
                                            <span>Añadir Carpeta Raíz</span>
                                        </button>
                                    )}
                                </div>
                            </div>
                        </div>
                    </>
                ) : (
                    <div className="flex-1 flex flex-col items-center justify-center text-white/30 gap-4 p-6 text-center">
                        <Folder size={48} className="opacity-20" />
                        <p>Selecciona un preset para ver detalles</p>
                        <motion.button
                            whileHover={{ scale: 1.05 }}
                            whileTap={{ scale: 0.95 }}
                            transition={{ type: "spring", stiffness: 400, damping: 17 }}
                            onClick={handleCreatePreset}
                            className="px-6 py-2 rounded-lg bg-blue-500/20 text-blue-300 hover:bg-blue-500/30 hover:text-white transition-all cursor-pointer"
                        >
                            Crear Nuevo Preset
                        </motion.button>
                    </div>
                )}
            </div>
        </div>
    );
};
