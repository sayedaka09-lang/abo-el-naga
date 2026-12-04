'use client';

import { formatCurrency, formatNumber } from '@/lib/utils';
import { cn } from '@/lib/utils';
import { Truck, CheckCircle, Clock, DollarSign, Star, MapPin } from 'lucide-react';

const mockDrivers = [
  { id: '1', name: 'أحمد محمد', vehicle: 'دراجة نارية', orders_today: 15, completed: 14, pending: 1, collections: 12500, on_time_rate: 95, rating: 4.8, status: 'active' },
  { id: '2', name: 'محمد علي', vehicle: 'فان', orders_today: 8, completed: 7, pending: 1, collections: 8900, on_time_rate: 88, rating: 4.5, status: 'active' },
  { id: '3', name: 'كريم حسن', vehicle: 'دراجة نارية', orders_today: 12, completed: 12, pending: 0, collections: 9800, on_time_rate: 100, rating: 4.9, status: 'active' },
  { id: '4', name: 'سامي عبد الله', vehicle: 'فان', orders_today: 6, completed: 5, pending: 1, collections: 5600, on_time_rate: 83, rating: 4.2, status: 'on_leave' },
  { id: '5', name: 'خالد محمد', vehicle: 'دراجة نارية', orders_today: 10, completed: 9, pending: 1, collections: 7200, on_time_rate: 90, rating: 4.6, status: 'active' },
];

export function DriverPerformance() {
  return (
    <div className="card">
      <div className="p-4 border-b border-navy-200 flex items-center justify-between">
        <h3 className="text-lg font-semibold text-navy-900 flex items-center gap-2">
          <Truck className="w-5 h-5 text-primary-600" />
          أداء المندوبين اليوم
        </h3>
      </div>
      <div className="overflow-x-auto">
        <table className="w-full">
          <thead className="bg-navy-50">
            <tr>
              <th className="px-4 py-3 text-right font-medium text-navy-700">المندوب</th>
              <th className="px-4 py-3 text-right font-medium text-navy-700">المركبة</th>
              <th className="px-4 py-3 text-right font-medium text-navy-700">الطلبات</th>
              <th className="px-4 py-3 text-right font-medium text-navy-700">التحصيل</th>
              <th className="px-4 py-3 text-right font-medium text-navy-700">التسليم في الموعد</th>
              <th className="px-4 py-3 text-right font-medium text-navy-700">التقييم</th>
              <th className="px-4 py-3 text-right font-medium text-navy-700">الحالة</th>
            </tr>
          </thead>
          <tbody>
            {mockDrivers.map((driver) => (
              <tr key={driver.id} className="border-t border-navy-100 hover:bg-navy-50">
                <td className="px-4 py-3">
                  <div className="flex items-center gap-2">
                    <div className="w-8 h-8 rounded-full bg-primary-100 flex items-center justify-center text-primary-600 text-sm font-medium">
                      {driver.name.charAt(0)}
                    </div>
                    <span className="text-navy-900 font-medium">{driver.name}</span>
                  </div>
                </td>
                <td className="px-4 py-3 text-navy-600 text-sm">{driver.vehicle}</td>
                <td className="px-4 py-3">
                  <div className="flex items-center gap-2 text-sm">
                    <span className="text-green-600 font-medium">{driver.completed}</span>
                    <span className="text-navy-400">/ {driver.orders_today}</span>
                    {driver.pending > 0 && (
                      <span className="badge-warning">{driver.pending} قيد التنفيذ</span>
                    )}
                  </div>
                </td>
                <td className="px-4 py-3 text-navy-900 font-medium">{formatCurrency(driver.collections)}</td>
                <td className="px-4 py-3">
                  <div className="flex items-center gap-1">
                    <Clock className="w-4 h-4 text-navy-400" />
                    <span className={cn('font-medium', driver.on_time_rate >= 95 ? 'text-green-600' : driver.on_time_rate >= 85 ? 'text-yellow-600' : 'text-red-600')}>
                      {driver.on_time_rate}%
                    </span>
                  </div>
                </td>
                <td className="px-4 py-3">
                  <div className="flex items-center gap-1">
                    <Star className="w-4 h-4 fill-yellow-400 text-yellow-400" />
                    <span className="font-medium">{driver.rating}</span>
                  </div>
                </td>
                <td className="px-4 py-3">
                  <span className={cn(
                    'badge',
                    driver.status === 'active' ? 'bg-green-100 text-green-800' :
                    driver.status === 'on_leave' ? 'bg-yellow-100 text-yellow-800' :
                    'bg-gray-100 text-gray-600'
                  )}>
                    {driver.status === 'active' ? 'نشط' : driver.status === 'on_leave' ? 'في إجازة' : 'غير نشط'}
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