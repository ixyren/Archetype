import React, { createContext, useState, useEffect, ReactNode } from 'react';

type Theme = 'default' | 'minimal';

interface ThemeContextType {
    theme: Theme;
    setTheme: (theme: Theme) => void;
}

export const ThemeContext = createContext<ThemeContextType | undefined>(undefined);

interface ThemeProviderProps {
    children: ReactNode;
}

export const ThemeProvider: React.FC<ThemeProviderProps> = ({ children }) => {
    const [theme, setThemeState] = useState<Theme>(() => {
        const saved = localStorage.getItem('folder-manager-theme');
        return (saved as Theme) || 'default';
    });

    useEffect(() => {
        // Update body class
        document.body.className = `theme-${theme}`;
        // Save to localStorage
        localStorage.setItem('folder-manager-theme', theme);
    }, [theme]);

    const setTheme = (newTheme: Theme) => {
        setThemeState(newTheme);
    };

    return (
        <ThemeContext.Provider value={{ theme, setTheme }}>
            {children}
        </ThemeContext.Provider>
    );
};
