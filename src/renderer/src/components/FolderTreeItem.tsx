import { useState, useRef, useEffect } from 'react';
import { Folder, File, Edit2, Plus, Trash2, Check, X, ChevronRight, ChevronDown } from 'lucide-react';
import { FolderStructure } from '../types';

interface FolderTreeItemProps {
    item: FolderStructure;
    level?: number;
    onUpdate: (id: string, newName: string) => void;
    onAdd: (parentId: string, type: 'folder' | 'file') => void;
    onDelete: (id: string) => void;
    readOnly?: boolean;
}

export const FolderTreeItem = ({ item, level = 0, onUpdate, onAdd, onDelete, readOnly = false }: FolderTreeItemProps) => {
    const [isOpen, setIsOpen] = useState(true);
    const [isEditing, setIsEditing] = useState(false);
    const [editName, setEditName] = useState(item.name);
    const inputRef = useRef<HTMLInputElement>(null);

    // Auto-edit if this is a newly created item
    useEffect(() => {
        if (item.name === 'Nueva Carpeta' || item.name === 'Nuevo Archivo' || item.name === 'Nueva Carpeta Raíz') {
            setIsEditing(true);
        }
    }, [item.name]);

    useEffect(() => {
        if (isEditing && inputRef.current) {
            inputRef.current.focus();
            inputRef.current.select(); // Auto-select all text
        }
    }, [isEditing]);

    const handleSave = () => {
        if (editName.trim()) {
            onUpdate(item.id, editName.trim());
            setIsEditing(false);
        }
    };

    const handleCancel = () => {
        setEditName(item.name);
        setIsEditing(false);
    };

    const handleKeyDown = (e: React.KeyboardEvent) => {
        if (e.key === 'Enter') handleSave();
        if (e.key === 'Escape') handleCancel();
    };

    return (
        <div className="select-none">
            <div
                className={`group flex items-center gap-2 py-1.5 px-2 rounded-lg hover:bg-white/5 transition-colors ${isEditing ? 'bg-white/10' : ''}`}
                style={{ paddingLeft: `${level * 1.5 + 0.5}rem` }}
            >
                {/* Expand/Collapse Icon */}
                {item.type === 'folder' && (item.children?.length ?? 0) > 0 ? (
                    <button
                        onClick={(e) => { e.stopPropagation(); setIsOpen(!isOpen); }}
                        className="text-white/30 hover:text-white transition-colors"
                    >
                        {isOpen ? <ChevronDown size={14} /> : <ChevronRight size={14} />}
                    </button>
                ) : (
                    <span className="w-3.5" />
                )}

                {/* Type Icon */}
                <div className={item.type === 'folder' ? 'text-blue-400/80' : 'text-white/30'}>
                    {item.type === 'folder' ? <Folder size={16} /> : <File size={16} />}
                </div>

                {/* Name or Edit Input */}
                <div className="flex-1 min-w-0">
                    {isEditing ? (
                        <div className="flex items-center gap-1">
                            <input
                                ref={inputRef}
                                type="text"
                                value={editName}
                                onChange={(e) => setEditName(e.target.value)}
                                onKeyDown={handleKeyDown}
                                onFocus={(e) => e.target.select()}
                                autoFocus
                                className="w-full bg-black/20 border border-blue-500/50 rounded px-1.5 py-0.5 text-sm text-white focus:outline-none focus:ring-1 focus:ring-blue-500/50"
                                onClick={(e) => e.stopPropagation()}
                            />
                            <button onClick={handleSave} className="p-1 hover:text-green-400 text-white/40 transition-colors"><Check size={12} /></button>
                            <button onClick={handleCancel} className="p-1 hover:text-red-400 text-white/40 transition-colors"><X size={12} /></button>
                        </div>
                    ) : (
                        <span className="text-sm text-white/80 truncate block">{item.name}</span>
                    )}
                </div>

                {/* Actions (Visible on Hover) */}
                {!isEditing && !readOnly && (
                    <div className="flex items-center gap-1 opacity-0 group-hover:opacity-100 transition-opacity">
                        {item.type === 'folder' && (
                            <button
                                onClick={(e) => { e.stopPropagation(); onAdd(item.id, 'folder'); setIsOpen(true); }}
                                className="p-1 rounded hover:bg-white/10 text-white/40 hover:text-blue-300 transition-colors"
                                title="Add Subfolder"
                            >
                                <Plus size={12} />
                            </button>
                        )}
                        <button
                            onClick={(e) => { e.stopPropagation(); setIsEditing(true); }}
                            className="p-1 rounded hover:bg-white/10 text-white/40 hover:text-yellow-300 transition-colors"
                            title="Rename"
                        >
                            <Edit2 size={12} />
                        </button>
                        <button
                            onClick={(e) => { e.stopPropagation(); onDelete(item.id); }}
                            className="p-1 rounded hover:bg-white/10 text-white/40 hover:text-red-400 transition-colors"
                            title="Delete"
                        >
                            <Trash2 size={12} />
                        </button>
                    </div>
                )}
            </div>

            {/* Children */}
            {isOpen && item.children && (
                <div>
                    {item.children.map(child => (
                        <FolderTreeItem
                            key={child.id}
                            item={child}
                            level={level + 1}
                            onUpdate={onUpdate}
                            onAdd={onAdd}
                            onDelete={onDelete}
                            readOnly={readOnly}
                        />
                    ))}
                </div>
            )}
        </div>
    );
};
