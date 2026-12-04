'use client';

import { formatNumber } from '@/lib/utils';
import { cn } from '@/lib/utils';
import { AlertTriangle, Package, AlertCircle, MinusCircle } from 'lucide-react';

const mockLowStock = [
  { id: '1', name: 'أرز بسمتي 5 كجم', category: 'مواد غذائية', current_stock: 12, reorder_level: 50, unit: 'قطعة', status: 'critical' },
  { id: '2', name: 'زيت دوار الشمس 1 لتر', category: 'زيوت وسمن', current_stock: 25, reorder_level: 100, unit: 'قطعة', status: 'low' },
  { id: '3', name: 'سكر أبيض 500 جم', category: 'مواد غذائية', current_stock: 8, reorder_level: 30, unit: 'قطعة', status: 'critical' },
  { id: '4', name: 'شاي ليبتون 50 كيس', category: 'مشروبات', current_stock: 15, reorder_level: 40, unit: 'علبة', status: 'low' },
  { id: '5', name: 'جبنة بيضاء 250 جم', category: 'ألبان وأجبان', current_stock: 5, reorder_level: 20, unit: 'قطعة', status: 'critical' },
  { id: '6', name: 'مسحوق غسيل 1 كجم', category: 'منظفات', current_stock: 18, reorder_level: 50, unit: 'قطعة', status: 'low' },
];

export function LowStockAlert() {
  const criticalCount = mockLowStock.filter(p => p.status === 'critical').length;
  const lowCount = mockLowStock.filter(p => p.status === 'low').length;

  return (
    <div className="card">
      <div className="p-4 border-b border-navy-200 flex items-center justify-between">
        <h3 className="text-lg font-semibold text-navy-900 flex items-center gap-2">
          <AlertTriangle className="w-5 h-5 text-red-500" />
          تنبيهات المخزون المنخفض
        </h3>
        <div className="flex items-center gap-2">
          <span className={cn('badge', 'bg-red-100 text-red-800')}>{criticalCount} حرج</span>
          <span className={cn('badge', 'bg-yellow-100 text-yellow-800')}>{lowCount} منخفض</span>
        </div>
      </div>
      <div className="overflow-x-auto">
        <table className="w-full">
          <thead className="bg-navy-50">
            <tr>
              <th className="px-4 py-3 text-right font-medium text-navy-700">المنتج</th>
              <th className="px-4 py-3 text-right font-medium text-navy-700">الفئة</th>
              <th className="px-4 py-3 text-right font-medium text-navy-700">المخزون الحالي</th>
              <th className="px-4 py-3 text-right font-medium text-navy-700">حد إعادة الطلب</th>
              <th className="px-4 py-3 text-right font-medium text-navy-700">النقص</th>
              <th className="px-4 py-3 text-right font-medium text-navy-700">الحالة</th>
            </tr>
          </thead>
          <tbody>
            {mockLowStock.map((product) => (
              <tr key={product.id} className="border-t border-navy-100 hover:bg-navy-50">
                <td className="px-4 py-3">
                  <div className="flex items-center gap-2">
                    <div className="w-8 h-8 rounded-lg bg-navy-100 flex items-center justify-center">
                      <Package className="w-5 h-5 text-navy-500" />
                    </div>
                    <span className="text-navy-900 font-medium">{product.name}</span>
                  </div>
                </td>
                <td className="px-4 py-3 text-navy-500 text-sm">{product.category}</td>
                <td className="px-4 py-3">
                  <span className={cn(
                    'font-bold',
                    product.status === 'critical' ? 'text-red-600' : 'text-yellow-600'
                  )}>
                    {formatNumber(product.current_stock)} {product.unit}
                  </span>
                </td>
                <td className="px-4 py-3 text-navy-600">{formatNumber(product.reorder_level)} {product.unit}</td>
                <td className="px-4 py-3">
                  <span className={cn(
                    'font-medium',
                    product.status === 'critical' ? 'text-red-600' : 'text-yellow-600'
                  )}>
                    {formatNumber(product.reorder_level - product.current_stock)} {product.unit}
                  </span>
                </td>
                <td className="px-4 py-3">
                  <span className={cn(
                    'badge',
                    product.status === 'critical' ? 'bg-red-100 text-red-800' : 'bg-yellow-100 text-yellow-800'
                  )}>
                    {product.status === 'critical' ? 'حرج' : 'منخفض'}
                  </span>
                </td>
              </tr>
            ))}
          </tbody>
        </table>
      </div>
      <div className="p-4 bg-navy-50 border-t border-navy-200">
        <button className="btn-secondary w-full flex items-center justify-center gap-2">
          <Package className="w-4 h-4" />
          إنشاء أوامر شراء للمنتجات الناقصة
        </button>
      </div>
    </div>
  );
}