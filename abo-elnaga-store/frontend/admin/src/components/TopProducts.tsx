'use client';

import { formatCurrency, formatNumber } from '@/lib/utils';
import { cn } from '@/lib/utils';
import { Package, TrendingUp, ShoppingCart, DollarSign } from 'lucide-react';

const mockTopProducts = [
  { id: '1', name: 'أرز بسمتي 10 كجم', category: 'مواد غذائية', quantity_sold: 1250, revenue: 187500, margin: 22 },
  { id: '2', name: 'زيت دوار الشمس 1.5 لتر', category: 'زيوت وسمن', quantity_sold: 980, revenue: 147000, margin: 18 },
  { id: '3', name: 'سكر أبيض 1 كجم', category: 'مواد غذائية', quantity_sold: 2100, revenue: 126000, margin: 15 },
  { id: '4', name: 'شاي ليبتون 100 كيس', category: 'مشروبات', quantity_sold: 750, revenue: 112500, margin: 25 },
  { id: '5', name: 'جبنة بيضاء 500 جم', category: 'ألبان وأجبان', quantity_sold: 620, revenue: 93000, margin: 30 },
  { id: '6', name: 'مسحوق غسيل 2.5 كجم', category: 'منظفات', quantity_sold: 540, revenue: 81000, margin: 20 },
  { id: '7', name: 'مكرونة سباجيتي 500 جم', category: 'مواد غذائية', quantity_sold: 1350, revenue: 67500, margin: 12 },
  { id: '8', name: 'عصير مانجو 1 لتر', category: 'مشروبات', quantity_sold: 480, revenue: 57600, margin: 28 },
];

export function TopProducts() {
  return (
    <div className="card">
      <div className="p-4 border-b border-navy-200 flex items-center justify-between">
        <h3 className="text-lg font-semibold text-navy-900 flex items-center gap-2">
          <Package className="w-5 h-5 text-primary-600" />
          أفضل المنتجات مبيعاً
        </h3>
      </div>
      <div className="overflow-x-auto">
        <table className="w-full">
          <thead className="bg-navy-50">
            <tr>
              <th className="px-4 py-3 text-right font-medium text-navy-700">#</th>
              <th className="px-4 py-3 text-right font-medium text-navy-700">المنتج</th>
              <th className="px-4 py-3 text-right font-medium text-navy-700">الفئة</th>
              <th className="px-4 py-3 text-right font-medium text-navy-700">الكمية المباعة</th>
              <th className="px-4 py-3 text-right font-medium text-navy-700">الإيرادات</th>
              <th className="px-4 py-3 text-right font-medium text-navy-700">الهامش</th>
            </tr>
          </thead>
          <tbody>
            {mockTopProducts.map((product, index) => (
              <tr key={product.id} className="border-t border-navy-100 hover:bg-navy-50">
                <td className="px-4 py-3">
                  <span className={cn(
                    'w-6 h-6 rounded-full flex items-center justify-center text-xs font-bold',
                    index < 3 ? 'bg-primary-100 text-primary-700' : 'bg-navy-100 text-navy-600'
                  )}>
                    {index + 1}
                  </span>
                </td>
                <td className="px-4 py-3 text-navy-900 font-medium">{product.name}</td>
                <td className="px-4 py-3 text-navy-500 text-sm">{product.category}</td>
                <td className="px-4 py-3 text-navy-900 font-medium">{formatNumber(product.quantity_sold)}</td>
                <td className="px-4 py-3 text-navy-900 font-medium">{formatCurrency(product.revenue)}</td>
                <td className="px-4 py-3">
                  <span className={cn(
                    'badge',
                    product.margin >= 25 ? 'bg-green-100 text-green-800' :
                    product.margin >= 20 ? 'bg-blue-100 text-blue-800' :
                    'bg-yellow-100 text-yellow-800'
                  )}>
                    {product.margin}%
                  </span>
                </td>
              </tr>
            ))}
          </tbody>
        </table>
      </div>
    </div>
  );
}