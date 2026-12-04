'use client';

import { formatCurrency, formatDateTime, getOrderStatusLabel, getOrderStatusColor } from '@/lib/utils';
import { cn } from '@/lib/utils';
import { Package, Truck, User, Clock, MoreVertical } from 'lucide-react';

const mockOrders = [
  { id: '1', order_number: 'ORD-2024-001234', merchant_name: 'سوبر ماركت الأمل', driver_name: 'أحمد محمد', status: 'out_for_delivery', total_amount: 2450, created_at: Date.now() - 3600000 },
  { id: '2', order_number: 'ORD-2024-001233', merchant_name: 'بقاله النور', driver_name: 'محمد علي', status: 'confirmed', total_amount: 1200, created_at: Date.now() - 7200000 },
  { id: '3', order_number: 'ORD-2024-001232', merchant_name: 'سوق barat', driver_name: 'كريم حسن', status: 'pending', total_amount: 3100, created_at: Date.now() - 10800000 },
  { id: '4', order_number: 'ORD-2024-001231', merchant_name: 'هايبر ماركت', driver_name: 'سامي عبد الله', status: 'delivered', total_amount: 5600, created_at: Date.now() - 86400000 },
  { id: '5', order_number: 'ORD-2024-001230', merchant_name: 'محل التوفير', driver_name: 'خالد محمد', status: 'preparing', total_amount: 890, created_at: Date.now() - 172800000 },
];

export function RecentOrders() {
  return (
    <div className="card">
      <div className="p-4 border-b border-navy-200 flex items-center justify-between">
        <h3 className="text-lg font-semibold text-navy-900">أحدث الطلبات</h3>
        <button className="text-sm text-primary-600 hover:text-primary-700 font-medium">عرض الكل</button>
      </div>
      <div className="overflow-x-auto">
        <table className="w-full">
          <thead className="bg-navy-50">
            <tr>
              <th className="px-4 py-3 text-right font-medium text-navy-700">الطلب</th>
              <th className="px-4 py-3 text-right font-medium text-navy-700">التاجر</th>
              <th className="px-4 py-3 text-right font-medium text-navy-700">المندوب</th>
              <th className="px-4 py-3 text-right font-medium text-navy-700">الحالة</th>
              <th className="px-4 py-3 text-right font-medium text-navy-700">المبلغ</th>
              <th className="px-4 py-3 text-right font-medium text-navy-700">الوقت</th>
            </tr>
          </thead>
          <tbody>
            {mockOrders.map((order) => (
              <tr key={order.id} className="border-t border-navy-100 hover:bg-navy-50">
                <td className="px-4 py-3">
                  <div className="font-mono text-sm text-navy-900">{order.order_number}</div>
                </td>
                <td className="px-4 py-3">
                  <div className="flex items-center gap-2">
                    <div className="w-8 h-8 rounded-full bg-primary-100 flex items-center justify-center text-primary-600 text-sm font-medium">
                      {order.merchant_name.charAt(0)}
                    </div>
                    <span className="text-navy-900 text-sm">{order.merchant_name}</span>
                  </div>
                </td>
                <td className="px-4 py-3">
                  <div className="flex items-center gap-2">
                    <div className="w-8 h-8 rounded-full bg-green-100 flex items-center justify-center text-green-600 text-sm font-medium">
                      {order.driver_name.charAt(0)}
                    </div>
                    <span className="text-navy-600 text-sm">{order.driver_name}</span>
                  </div>
                </td>
                <td className="px-4 py-3">
                  <span className={cn('badge', getOrderStatusColor(order.status))}>
                    {getOrderStatusLabel(order.status)}
                  </span>
                </td>
                <td className="px-4 py-3 text-navy-900 font-medium">{formatCurrency(order.total_amount)}</td>
                <td className="px-4 py-3 text-navy-500 text-sm">{formatRelativeTime(order.created_at)}</td>
              </tr>
            ))}
          </tbody>
        </table>
      </div>
    </div>
  );
}

function formatRelativeTime(timestamp: number): string {
  const diff = Date.now() - timestamp;
  const mins = Math.floor(diff / 60000);
  const hours = Math.floor(diff / 3600000);
  const days = Math.floor(diff / 86400000);

  if (mins < 1) return 'الآن';
  if (mins < 60) return `منذ ${mins} دقيقة`;
  if (hours < 24) return `منذ ${hours} ساعة`;
  return `منذ ${days} يوم`;
}