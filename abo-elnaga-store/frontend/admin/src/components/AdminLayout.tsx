'use client';

import { ReactNode } from 'react';

export function AdminLayout({ children }: { children: ReactNode }) {
  return (
    <div className="container py-6">
      {children}
    </div>
  );
}