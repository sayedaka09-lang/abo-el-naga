'use client';

import { useState, useEffect } from 'react';
import { cn } from '@/lib/utils';
import { Search, Barcode, Mic, X } from 'lucide-react';

interface SearchBarProps {
  value: string;
  onChange: (value: string) => void;
}

export function SearchBar({ value, onChange }: SearchBarProps) {
  const [isFocused, setIsFocused] = useState(false);
  const [showVoice, setShowVoice] = useState(false);
  const [showBarcode, setShowBarcode] = useState(false);
  const [barcodeValue, setBarcodeValue] = useState('');
  const debouncedValue = useDebounce(value, 300);

  useEffect(() => {
    onChange(debouncedValue);
  }, [debouncedValue, onChange]);

  const handleSearch = (query: string) => {
    onChange(query);
  };

  const handleBarcodeScan = () => {
    // In a real app, this would open the camera
    // For now, simulate with prompt
    const code = prompt('أدخل رقم الباركود أو امسحه بالكاميرا:');
    if (code) {
      setBarcodeValue(code);
      onChange(code);
      setShowBarcode(false);
    }
  };

  return (
    <div className="relative">
      <div className="relative">
        <Search className={cn(
          'absolute right-4 top-1/2 -translate-y-1/2 text-navy-400 transition-colors',
          isFocused && 'text-primary-600'
        )} />
        <input
          type="text"
          value={value}
          onChange={(e) => handleSearch(e.target.value)}
          onFocus={() => setIsFocused(true)}
          onBlur={() => setIsFocused(false)}
          placeholder="ابحث عن منتج بالاسم، الباركود، أو الكود..."
          className={cn(
            'input pr-12 pl-12',
            isFocused && 'ring-2 ring-primary-500 border-transparent'
          )}
          autoComplete="off"
        />
        <button
          onClick={() => onChange('')}
          className={cn(
            'absolute left-4 top-1/2 -translate-y-1/2 text-navy-400 hover:text-navy-600 transition-colors',
            !value && 'hidden'
          )}
        >
          <X className="w-5 h-5" />
        </button>
      </div>

      {/* Action Buttons */}
      <div className="flex items-center gap-2 mt-2">
        <button
          onClick={handleBarcodeScan}
          className={cn(
            'flex items-center gap-2 px-3 py-2 bg-white border border-navy-200 rounded-lg text-navy-700 text-sm font-medium transition-all',
            showBarcode && 'border-primary-500 bg-primary-50'
          )}
        >
          <Barcode className="w-5 h-5" />
          باركود
        </button>

        <button
          onClick={() => {
            // Voice search would use Web Speech API
            if ('webkitSpeechRecognition' in window || 'SpeechRecognition' in window) {
              const SpeechRecognition = window.SpeechRecognition || window.webkitSpeechRecognition;
              const recognition = new SpeechRecognition();
              recognition.lang = 'ar-EG';
              recognition.onresult = (event) => {
                const transcript = event.results[0][0].transcript;
                handleSearch(transcript);
              };
              recognition.start();
            } else {
              alert('متصفحك لا يدعم البحث الصوتي');
            }
          }}
          className={cn(
            'flex items-center gap-2 px-3 py-2 bg-white border border-navy-200 rounded-lg text-navy-700 text-sm font-medium transition-all'
          )}
        >
          <Mic className="w-5 h-5" />
          صوتي
        </button>
      </div>

      {/* Barcode Input Modal */}
      {showBarcode && (
        <div className="fixed inset-0 bg-black/50 z-50 flex items-center justify-center p-4">
          <div className="bg-white rounded-2xl p-6 max-w-md w-full animate-scale-in">
            <h3 className="text-lg font-bold text-navy-900 mb-4 text-center">مسح الباركود</h3>
            <div className="space-y-4">
              <div>
                <label className="label">رقم الباركود</label>
                <input
                  type="text"
                  value={barcodeValue}
                  onChange={(e) => setBarcodeValue(e.target.value)}
                  className="input text-center text-lg font-mono tracking-wider"
                  placeholder="0123456789012"
                  autoFocus
                />
              </div>
              <div className="flex gap-2">
                <button
                  onClick={() => {
                    handleSearch(barcodeValue);
                    setShowBarcode(false);
                    setBarcodeValue('');
                  }}
                  disabled={!barcodeValue}
                  className="btn-primary flex-1"
                >
                  بحث
                </button>
                <button
                  onClick={() => {
                    setShowBarcode(false);
                    setBarcodeValue('');
                  }}
                  className="btn-secondary flex-1"
                >
                  إلغاء
                </button>
              </div>
            </div>
          </div>
        </div>
      )}
    </div>
  );
}

function useDebounce<T>(value: T, delay: number): T {
  const [debouncedValue, setDebouncedValue] = useState<T>(value);

  useEffect(() => {
    const handler = setTimeout(() => {
      setDebouncedValue(value);
    }, delay);

    return () => {
      clearTimeout(handler);
    };
  }, [value, delay]);

  return debouncedValue;
}