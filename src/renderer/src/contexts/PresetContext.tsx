import React, { createContext, useState, useEffect, ReactNode } from 'react';
import { Preset } from '../types';
import { v4 as uuidv4 } from 'uuid';

interface PresetContextType {
    presets: Preset[];
    setPresets: React.Dispatch<React.SetStateAction<Preset[]>>;
}

export const PresetContext = createContext<PresetContextType | undefined>(undefined);

interface PresetProviderProps {
    children: ReactNode;
}

export const PresetProvider: React.FC<PresetProviderProps> = ({ children }) => {
    // Lazy initialization - only runs once on mount
    const [presets, setPresets] = useState<Preset[]>(() => {
        const saved = localStorage.getItem('folder-manager-presets');
        if (saved !== null) {
            // If key exists, use it (even if empty array)
            return JSON.parse(saved);
        } else {
            // Only create default preset if localStorage key doesn't exist
            const defaultPreset: Preset = {
                id: uuidv4(),
                name: 'Preset Web Básico',
                structure: [
                    { id: uuidv4(), name: 'src', type: 'folder', children: [] },
                    { id: uuidv4(), name: 'public', type: 'folder', children: [] },
                ]
            };
            return [defaultPreset];
        }
    });

    // Save to localStorage whenever presets change
    useEffect(() => {
        localStorage.setItem('folder-manager-presets', JSON.stringify(presets));
    }, [presets]);

    return (
        <PresetContext.Provider value={{ presets, setPresets }}>
            {children}
        </PresetContext.Provider>
    );
};
