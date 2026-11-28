import { useContext } from 'react';
import { PresetContext } from '../contexts/PresetContext';

export const usePresets = () => {
  const context = useContext(PresetContext);
  if (context === undefined) {
    throw new Error('usePresets must be used within a PresetProvider');
  }
  return context;
};
