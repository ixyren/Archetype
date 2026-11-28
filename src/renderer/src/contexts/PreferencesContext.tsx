import { createContext, useContext, useState, useEffect, ReactNode } from 'react';

interface PreferencesContextType {
    showPathColumn: boolean;
    setShowPathColumn: (show: boolean) => void;
}

const PreferencesContext = createContext<PreferencesContextType | undefined>(undefined);

export const PreferencesProvider = ({ children }: { children: ReactNode }) => {
    const [showPathColumn, setShowPathColumn] = useState(false);

    useEffect(() => {
        const savedShowPath = localStorage.getItem('pref_show_path');
        if (savedShowPath) {
            setShowPathColumn(JSON.parse(savedShowPath));
        }
    }, []);

    useEffect(() => {
        localStorage.setItem('pref_show_path', JSON.stringify(showPathColumn));
    }, [showPathColumn]);

    return (
        <PreferencesContext.Provider value={{ showPathColumn, setShowPathColumn }}>
            {children}
        </PreferencesContext.Provider>
    );
};

export const usePreferences = () => {
    const context = useContext(PreferencesContext);
    if (!context) {
        throw new Error('usePreferences must be used within a PreferencesProvider');
    }
    return context;
};
