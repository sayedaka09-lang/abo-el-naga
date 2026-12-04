'use client';

import { cn, formatCurrency, formatNumber } from '@/lib/utils';
import { Users, Package, Truck, ShoppingCart, CreditCard, Wallet, Award, TrendingUp, TrendingDown } from 'lucide-react';

interface DashboardStatsProps {
  stats?: {
    today_revenue: number;
    today_orders_count: number;
    pending_orders: number;
    delivered_orders: number;
    active_merchants: number;
    active_drivers: number;
    low_stock_alerts: number;
    total_products: number;
  };
}

export function DashboardStats({ stats }: DashboardStatsProps) {
  const statsData = [
    {
      label: 'إيرادات اليوم',
      value: formatCurrency(stats?.today_revenue || 0),
      icon: CreditCard,
      color: 'bg-primary-500',
      bgColor: 'bg-primary-100',
      trend: '+12%',
      trendUp: true,
    },
    {
      label: 'طلبات اليوم',
      value: formatNumber(stats?.today_orders_count || 0),
      icon: Package,
      color: 'bg-blue-500',
      bgColor: 'bg-blue-100',
      trend: '+8%',
      trendUp: true,
    },
    {
      label: 'تجار نشطين',
      value: formatNumber(stats?.active_merchants || 0),
      icon: Users,
      color: 'bg-green-500',
      bgColor: 'bg-green-100',
      trend: '+3%',
      trendUp: true,
    },
    {
      label: 'مندوبين نشطين',
      value: formatNumber(stats?.active_drivers || 0),
      icon: Truck,
      color: 'bg-purple-500',
      bgColor: 'bg-purple-100',
      trend: '0%',
      trendUp: true,
    },
    {
      label: 'منتجات إجمالية',
      value: formatNumber(stats?.total_products || 0),
      icon: ShoppingCart,
      color: 'bg-orange-500',
      bgColor: 'bg-orange-100',
      trend: '+5',
      trendUp: true,
    },
    {
      label: 'تنبيهات مخزون منخفض',
      value: formatNumber(stats?.low_stock_alerts || 0),
      icon: AlertTriangle,
      color: stats && stats.low_stock_alerts > 0 ? 'bg-red-500' : 'bg-gray-400',
      bgColor: stats && stats.low_stock_alerts > 0 ? 'bg-red-100' : 'bg-gray-100',
      trend: stats && stats.low_stock_alerts > 0 ? 'يحتاج إجراء' : 'جيد',
      trendUp: stats && stats.low_stock_alerts === 0,
    },
  ];

  return (
    <div className="grid grid-cols-2 lg:grid-cols-3 xl:grid-cols-6 gap-4">
      {statsData.map((stat, index) => (
        <div key={index} className="card p-5 hover:shadow-md transition-shadow">
          <div className="flex items-center justify-between">
            <div>
              <p className="text-sm text-navy-500 font-medium">{stat.label}</p>
              <p className="text-2xl font-bold text-navy-900 mt-1">{stat.value}</p>
              <div className={cn(
                'flex items-center gap-1 mt-2 text-xs font-medium',
                stat.trendUp ? 'text-green-600' : 'text-red-600'
              )}>
                {stat.trendUp ? <TrendingUp className="w-3 h-3" /> : <TrendingDown className="w-3 h-3" />}
                <span>{stat.trend}</span>
              </div>
            </div>
            <div className={cn('w-12 h-12 rounded-xl flex items-center justify-center', stat.bgColor)}>
              <stat.icon className={cn('w-6 h-6 text-white', stat.color.replace('bg-', 'text-').replace('-500', '-600').replace('-100', '-600'))} />
            </div>
          </div>
        </div>
      ))}
    </div>
  );
}