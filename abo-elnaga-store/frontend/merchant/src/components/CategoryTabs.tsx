'use client';

import { cn } from '@/lib/utils';

interface Category {
  id: string;
  name: string;
  name_en: string;
  image_url?: string;
  icon_name?: string;
}

interface CategoryTabsProps {
  categories: Category[];
  selectedCategory: string | null;
  onChange: (categoryId: string | null) => void;
}

const categoryIcons: Record<string, React.ReactNode> = {
  'food': <svg className="w-5 h-5" fill="none" stroke="currentColor" viewBox="0 0 24 24"><path strokeLinecap="round" strokeLinejoin="round" strokeWidth={2} d="M12 6V4m0 2a2 2 0 100 4m0-4a2 2 0 110 4m-6 8a2 2 0 100-4m0 4a2 2 0 110-4m0 4v2m0-6V4m6 6v10m6-2a2 2 0 100-4m0 4a2 2 0 110-4m0 4v2m0-6V4" /></svg>,
  'oil': <svg className="w-5 h-5" fill="none" stroke="currentColor" viewBox="0 0 24 24"><path strokeLinecap="round" strokeLinejoin="round" strokeWidth={2} d="M12 3v18m0 0l6-6M12 21l-6-6" /></svg>,
  'beverages': <svg className="w-5 h-5" fill="none" stroke="currentColor" viewBox="0 0 24 24"><path strokeLinecap="round" strokeLinejoin="round" strokeWidth={2} d="M12 3v18m0 0l6-6M12 21l-6-6" /></svg>,
  'dairy': <svg className="w-5 h-5" fill="none" stroke="currentColor" viewBox="0 0 24 24"><path strokeLinecap="round" strokeLinejoin="round" strokeWidth={2} d="M12 3v18m0 0l6-6M12 21l-6-6" /></svg>,
  'snacks': <svg className="w-5 h-5" fill="none" stroke="currentColor" viewBox="0 0 24 24"><path strokeLinecap="round" strokeLinejoin="round" strokeWidth={2} d="M12 3v18m0 0l6-6M12 21l-6-6" /></svg>,
  'cleaning': <svg className="w-5 h-5" fill="none" stroke="currentColor" viewBox="0 0 24 24"><path strokeLinecap="round" strokeLinejoin="round" strokeWidth={2} d="M12 3v18m0 0l6-6M12 21l-6-6" /></svg>,
  'paper': <svg className="w-5 h-5" fill="none" stroke="currentColor" viewBox="0 0 24 24"><path strokeLinecap="round" strokeLinejoin="round" strokeWidth={2} d="M12 3v18m0 0l6-6M12 21l-6-6" /></svg>,
};

export function CategoryTabs({ categories, selectedCategory, onChange }: CategoryTabsProps) {
  return (
    <div className="overflow-x-auto pb-4 -mx-4 px-4 lg:mx-0 lg:px-0">
      <div className="flex gap-2 min-w-max">
        <button
          onClick={() => onChange(null)}
          className={cn(
            'flex-shrink-0 px-4 py-2 rounded-full text-sm font-medium transition-all whitespace-nowrap',
            selectedCategory === null
              ? 'bg-primary-600 text-white shadow-lg'
              : 'bg-white text-navy-700 border border-navy-200 hover:bg-navy-50'
          )}
        >
          كل الأقسام
        </button>
        {categories.map((category) => (
          <button
            key={category.id}
            onClick={() => onChange(category.id)}
            className={cn(
              'flex-shrink-0 flex items-center gap-2 px-4 py-2 rounded-full text-sm font-medium transition-all whitespace-nowrap',
              selectedCategory === category.id
                ? 'bg-primary-600 text-white shadow-lg'
                : 'bg-white text-navy-700 border border-navy-200 hover:bg-navy-50'
            )}
          >
            {category.icon_name && categoryIcons[category.icon_name] ? (
              categoryIcons[category.icon_name]
            ) : category.image_url ? (
              <img src={category.image_url} alt="" className="w-5 h-5 rounded-full object-cover" />
            ) : (
              <svg className="w-5 h-5" fill="none" stroke="currentColor" viewBox="0 0 24 24">
                <path strokeLinecap="round" strokeLinejoin="round" strokeWidth={2} d="M7 20l4-16m2 16l4-16M6 9l14-2M6 9l-3 18a2 2 0 002 2h10a2 2 0 002-2L21 9" />
              </svg>
            )}
            {category.name}
          </button>
        ))}
      </div>
    </div>
  );
}