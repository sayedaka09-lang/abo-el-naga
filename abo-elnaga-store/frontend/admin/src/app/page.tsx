'use client';

import { useEffect, useState } from 'react';
import { useRouter } from 'next/navigation';
import { useQuery } from '@tanstack/react-query';
import { api } from '@/lib/api';
import { useAuthStore, useUIStore } from '@/lib/store';
import { AdminLayout } from '@/components/AdminLayout';
import { DashboardStats } from '@/components/DashboardStats';
import { RecentOrders } from '@/components/RecentOrders';
import { TopProducts } from '@/components/TopProducts';
import { DriverPerformance } from '@/components/DriverPerformance';
import { LowStockAlert } from '@/components/LowStockAlert';
import { AgingReport } from '@/components/AgingReport';
import { formatCurrency, formatNumber } from '@/lib/utils';
import { cn } from '@/lib/utils';
import {
  LayoutDashboard,
  Users,
  Package,
  Truck,
  ShoppingCart,
  BarChart2,
  AlertTriangle,
  Settings,
  LogOut,
  CreditCard,
  Wallet,
  Award,
  MapPin,
  FileText,
  Bell,
  ChevronDown,
} from 'lucide-react';

export default function AdminDashboard() {
  const router = useRouter();
  const { user, isAuthenticated, logout } = useAuthStore();
  const { sidebarOpen, setSidebarOpen, notifications, removeNotification } = useUIStore();
  const [activeTab, setActiveTab] = useState<'dashboard' | 'merchants' | 'orders' | 'drivers' | 'products' | 'inventory' | 'settlements' | 'reports' | 'regions' | 'settings'>('dashboard');

  const { data: dashboard } = useQuery({
    queryKey: ['admin-dashboard'],
    queryFn: () => api.get('/admin/dashboard'),
    enabled: isAuthenticated,
    refetchInterval: 30000,
  });

  const { data: agingReport } = useQuery({
    queryKey: ['aging-report'],
    queryFn: () => api.get('/admin/reports/aging'),
    enabled: isAuthenticated && activeTab === 'reports',
  });

  useEffect(() => {
    if (!isAuthenticated) {
      router.push('/login');
    }
  }, [isAuthenticated, router]);

  const navigation = [
    { id: 'dashboard', label: 'لوحة التحكم', icon: LayoutDashboard },
    { id: 'merchants', label: 'التجار', icon: Users, badge: dashboard?.data?.active_merchants },
    { id: 'orders', label: 'الطلبات', icon: Package, badge: dashboard?.data?.pending_orders },
    { id: 'drivers', label: 'المندوبين', icon: Truck, badge: dashboard?.data?.active_drivers },
    { id: 'products', label: 'المنتجات', icon: ShoppingCart, badge: dashboard?.data?.total_products },
    { id: 'inventory', label: 'المخزون', icon: BarChart2 },
    { id: 'settlements', label: 'الإقفالات', icon: CreditCard },
    { id: 'reports', label: 'التقارير', icon: FileText },
    { id: 'regions', label: 'المناطق', icon: MapPin },
    { id: 'settings', label: 'الإعدادات', icon: Settings },
  ];

  if (!isAuthenticated) {
    return null;
  }

  const renderTabContent = () => {
    switch (activeTab) {
      case 'dashboard':
        return (
          <div className="space-y-6">
            <DashboardStats stats={dashboard?.data} />
            <div className="grid grid-cols-1 lg:grid-cols-2 gap-6">
              <RecentOrders />
              <TopProducts />
            </div>
            <div className="grid grid-cols-1 lg:grid-cols-2 gap-6">
              <DriverPerformance />
              <LowStockAlert />
            </div>
          </div>
        );
      case 'merchants':
        return <MerchantsTab />;
      case 'orders':
        return <OrdersTab />;
      case 'drivers':
        return <DriversTab />;
      case 'products':
        return <ProductsTab />;
      case 'inventory':
        return <InventoryTab />;
      case 'settlements':
        return <SettlementsTab />;
      case 'reports':
        return <ReportsTab agingReport={agingReport?.data?.aging_report || []} />;
      case 'regions':
        return <RegionsTab />;
      case 'settings':
        return <SettingsTab />;
      default:
        return null;
    }
  };

  return (
    <div className="min-h-screen bg-navy-50">
      {/* Mobile Header */}
      <header className="fixed top-0 left-0 right-0 z-40 bg-white border-b border-navy-200 lg:hidden">
        <div className="flex items-center justify-between h-16 px-4">
          <button
            onClick={() => setSidebarOpen(true)}
            className="p-2 rounded-lg text-navy-600 hover:bg-navy-100"
            aria-label="فتح القائمة"
          >
            <LayoutDashboard className="w-6 h-6" />
          </button>
          <div className="flex items-center gap-2">
            <img src="/logo.png" alt="Abo Elnaga" className="h-8 w-auto" />
            <span className="font-bold text-navy-900 text-lg">أبو النجا - أدمن</span>
          </div>
        </div>
      </header>

      {/* Sidebar */}
      <aside
        className={cn(
          'fixed inset-y-0 left-0 z-50 w-64 bg-white border-r border-navy-200 transform transition-transform duration-300 lg:translate-x-0',
          sidebarOpen ? 'translate-x-0' : '-translate-x-full'
        )}
        aria-label="القائمة الجانبية"
      >
        <div className="flex flex-col h-full">
          <div className="flex items-center justify-between h-16 px-4 border-b border-navy-200 lg:hidden">
            <div className="flex items-center gap-2">
              <img src="/logo.png" alt="Abo Elnaga" className="h-8 w-auto" />
              <span className="font-bold text-navy-900 text-lg">أبو النجا</span>
            </div>
            <button
              onClick={() => setSidebarOpen(false)}
              className="p-2 rounded-lg text-navy-600 hover:bg-navy-100"
              aria-label="إغلاق القائمة"
            >
              <svg className="w-6 h-6" fill="none" stroke="currentColor" viewBox="0 0 24 24">
                <path strokeLinecap="round" strokeLinejoin="round" strokeWidth={2} d="M6 18L18 6M6 6l12 12" />
              </svg>
            </button>
          </div>

          <div className="flex-1 overflow-y-auto py-4 px-3 space-y-1">
            {navigation.map((item) => (
              <button
                key={item.id}
                onClick={() => {
                  setActiveTab(item.id);
                  setSidebarOpen(false);
                }}
                className={cn(
                  'flex items-center gap-3 px-3 py-2.5 rounded-lg text-navy-700 font-medium transition-all',
                  activeTab === item.id
                    ? 'bg-primary-50 text-primary-700'
                    : 'hover:bg-navy-100 hover:text-navy-900'
                )}
              >
                <item.icon className="w-5 h-5 flex-shrink-0" />
                <span className="flex-1 text-right">{item.label}</span>
                {item.badge && (
                  <span className={cn(
                    'px-2 py-0.5 text-xs font-bold rounded-full',
                    typeof item.badge === 'number' && item.badge > 0
                      ? 'bg-primary-100 text-primary-700'
                      : 'bg-navy-100 text-navy-600'
                  )}>
                    {typeof item.badge === 'number' && item.badge > 99 ? '99+' : item.badge}
                  </span>
                )}
              </button>
            ))}
          </div>

          <div className="p-3 border-t border-navy-200">
            <div className="flex items-center gap-3 px-3 py-2">
              <div className="w-10 h-10 rounded-full bg-navy-100 flex items-center justify-center">
                <svg className="w-5 h-5 text-navy-600" fill="none" stroke="currentColor" viewBox="0 0 24 24">
                  <path strokeLinecap="round" strokeLinejoin="round" strokeWidth={2} d="M16 7a4 4 0 11-8 0 4 4 0 018 0zM12 14a7 7 0 00-7 7h14a7 7 0 00-7-7z" />
                </path>
                </svg>
              </div>
              <div className="flex-1 min-w-0 text-right">
                <p className="font-medium text-navy-900 truncate">{user?.full_name || 'مدير النظام'}</p>
                <p className="text-xs text-navy-500">{user?.email}</p>
              </div>
            </div>
            <button
              onClick={() => {
                logout();
                router.push('/login');
              }}
              className="w-full flex items-center justify-center gap-2 px-3 py-2 text-navy-600 hover:bg-navy-100 rounded-lg text-sm font-medium transition-colors"
            >
              <LogOut className="w-5 h-5" />
              تسجيل الخروج
            </button>
          </div>
        </div>
      </aside>

      {sidebarOpen && (
        <div
          className="fixed inset-0 bg-black/50 z-40 lg:hidden"
          onClick={() => setSidebarOpen(false)}
          aria-hidden="true"
        />
      )}

      {/* Main Content */}
      <main className="lg:ml-64 min-h-screen pt-16 lg:pt-0">
        <AdminLayout>
          {renderTabContent()}
        </AdminLayout>
      </main>

      {/* Notifications */}
      {notifications.map((notification) => (
        <div
          key={notification.id}
          className={cn(
            'fixed bottom-4 left-4 z-50 flex items-center gap-3 px-4 py-3 rounded-xl shadow-lg border animate-slide-in max-w-sm',
            notification.type === 'success' && 'bg-green-50 text-green-900 border-green-200',
            notification.type === 'error' && 'bg-red-50 text-red-900 border-red-200',
            notification.type === 'warning' && 'bg-yellow-50 text-yellow-900 border-yellow-200',
            notification.type === 'info' && 'bg-blue-50 text-blue-900 border-blue-200'
          )}
        >
          <span className="flex-1">{notification.message}</span>
          <button
            onClick={() => removeNotification(notification.id)}
            className="p-1 rounded hover:bg-black/10"
          >
            <svg className="w-5 h-5" fill="none" stroke="currentColor" viewBox="0 0 24 24">
              <path strokeLinecap="round" strokeLinejoin="round" strokeWidth={2} d="M6 18L18 6M6 6l12 12" />
            </svg>
          </button>
        </div>
      ))}
    </div>
  );
}

// Tab Components (Placeholders with basic structure)
function MerchantsTab() {
  return (
    <div className="space-y-4">
      <div className="flex items-center justify-between">
        <h2 className="text-xl font-bold text-navy-900">إدارة التجار</h2>
        <button className="btn-primary">إضافة تاجر</button>
      </div>
      <div className="card overflow-hidden">
        <table className="w-full">
          <thead className="bg-navy-50">
            <tr>
              <th className="px-4 py-3 text-right font-medium text-navy-700">المحل</th>
              <th className="px-4 py-3 text-right font-medium text-navy-700">المنطقة</th>
              <th className="px-4 py-3 text-right font-medium text-navy-700">الحالة</th>
              <th className="px-4 py-3 text-right font-medium text-navy-700">حد الائتمان</th>
              <th className="px-4 py-3 text-right font-medium text-navy-700">الرصيد الحالي</th>
              <th className="px-4 py-3 text-right font-medium text-navy-700">الإجراءات</th>
            </tr>
          </thead>
          <tbody>
            <tr>
              <td colSpan={6} className="px-4 py-12 text-center text-navy-500">قيد التطوير</td>
            </tr>
          </tbody>
        </table>
      </div>
    </div>
  );
}

function OrdersTab() {
  return (
    <div className="space-y-4">
      <h2 className="text-xl font-bold text-navy-900">إدارة الطلبات</h2>
      <div className="card p-8 text-center text-navy-500">
        <Package className="w-12 h-12 mx-auto mb-4 text-navy-300" />
        <p>قيد التطوير: مراجعة الطلبات، تعيين المندوبين، الطباعة</p>
      </div>
    </div>
  );
}

function DriversTab() {
  return (
    <div className="space-y-4">
      <div className="flex items-center justify-between">
        <h2 className="text-xl font-bold text-navy-900">إدارة المندوبين</h2>
        <button className="btn-primary">إضافة مندوب</button>
      </div>
      <div className="card p-8 text-center text-navy-500">
        <Truck className="w-12 h-12 mx-auto mb-4 text-navy-300" />
        <p>قيد التطوير: إدارة المندوبين، تتبع المواقع، الإقفالات</p>
      </div>
    </div>
  );
}

function ProductsTab() {
  return (
    <div className="space-y-4">
      <div className="flex items-center justify-between">
        <h2 className="text-xl font-bold text-navy-900">إدارة المنتجات</h2>
        <button className="btn-primary">إضافة منتج</button>
      </div>
      <div className="card p-8 text-center text-navy-500">
        <ShoppingCart className="w-12 h-12 mx-auto mb-4 text-navy-300" />
        <p>قيد التطوير: CRUD المنتجات، الأسعار، العروض، رفع الأسعار من Excel</p>
      </div>
    </div>
  );
}

function InventoryTab() {
  return (
    <div className="space-y-4">
      <h2 className="text-xl font-bold text-navy-900">إدارة المخزون</h2>
      <div className="card p-8 text-center text-navy-500">
        <BarChart2 className="w-12 h-12 mx-auto mb-4 text-navy-300" />
        <p>قيد التطوير: المخزون، المناقصات، أوامر الشراء، أذون الصرف</p>
      </div>
    </div>
  );
}

function SettlementsTab() {
  return (
    <div className="space-y-4">
      <h2 className="text-xl font-bold text-navy-900">إقفالات المندوبين اليومية</h2>
      <div className="card p-8 text-center text-navy-500">
        <CreditCard className="w-12 h-12 mx-auto mb-4 text-navy-300" />
        <p>قيد التطوير: مراجعة الإقفالات، الموافقة/الرفض، إدارة الفروقات</p>
      </div>
    </div>
  );
}

function ReportsTab({ agingReport }: { agingReport: any[] }) {
  return (
    <div className="space-y-6">
      <h2 className="text-xl font-bold text-navy-900">التقارير والتحليلات</h2>

      <div className="grid grid-cols-1 md:grid-cols-3 gap-4">
        <button className="card-hover p-6 text-center">
          <BarChart2 className="w-10 h-10 mx-auto mb-3 text-primary-600" />
          <h3 className="font-semibold text-navy-900">تقرير المبيعات</h3>
          <p className="text-sm text-navy-500 mt-1">مبيعات يومية/أسبوعية/شهرية</p>
        </button>
        <button className="card-hover p-6 text-center">
          <Package className="w-10 h-10 mx-auto mb-3 text-green-600" />
          <h3 className="font-semibold text-navy-900">أفضل المنتجات</h3>
          <p className="text-sm text-navy-500 mt-1">الأكثر مبيعاً والأعلى ربحية</p>
        </button>
        <button className="card-hover p-6 text-center">
          <Truck className="w-10 h-10 mx-auto mb-3 text-blue-600" />
          <h3 className="font-semibold text-navy-900">أداء المندوبين</h3>
          <p className="text-sm text-navy-500 mt-1">الكفاءة، التحصيل، التسليم</p>
        </button>
      </div>

      {agingReport.length > 0 && (
        <AgingReport data={agingReport} />
      )}
    </div>
  );
}

function RegionsTab() {
  return (
    <div className="space-y-4">
      <div className="flex items-center justify-between">
        <h2 className="text-xl font-bold text-navy-900">إدارة المناطق</h2>
        <button className="btn-primary">إضافة منطقة</button>
      </div>
      <div className="card p-8 text-center text-navy-500">
        <MapPin className="w-12 h-12 mx-auto mb-4 text-navy-300" />
        <p>قيد التطوير: المناطق، الحدود الجغرافية، جداول التوصيل، الحد الأدنى للطلب</p>
      </div>
    </div>
  );
}

function SettingsTab() {
  return (
    <div className="space-y-6 max-w-2xl">
      <h2 className="text-xl font-bold text-navy-900">إعدادات النظام</h2>

      <div className="card p-6">
        <h3 className="text-lg font-semibold text-navy-900 mb-4">إعدادات عامة</h3>
        <div className="space-y-4">
          <div>
            <label className="label">اسم المتجر</label>
            <input type="text" className="input" defaultValue="متجر أبو النجا" />
          </div>
          <div>
            <label className="label">العملة</label>
            <select className="input">
              <option>EGP - جنيه مصري</option>
            </select>
          </div>
          <div>
            <label className="label">نسبة الضريبة الافتراضية</label>
            <input type="number" className="input" defaultValue="14" min="0" max="100" step="0.5" />
          </div>
        </div>
      </div>

      <div className="card p-6">
        <h3 className="text-lg font-semibold text-navy-900 mb-4">إعدادات الإشعارات</h3>
        <div className="space-y-4">
          <label className="flex items-center gap-3">
            <input type="checkbox" className="w-4 h-4 rounded border-navy-300 text-primary-600 focus:ring-primary-500" defaultChecked />
            <span className="text-navy-700">إشعارات الطلبات الجديدة</span>
          </label>
          <label className="flex items-center gap-3">
            <input type="checkbox" className="w-4 h-4 rounded border-navy-300 text-primary-600 focus:ring-primary-500" defaultChecked />
            <span className="text-navy-700">تنبيهات المخزون المنخفض</span>
          </label>
          <label className="flex items-center gap-3">
            <input type="checkbox" className="w-4 h-4 rounded border-navy-300 text-primary-600 focus:ring-primary-500" defaultChecked />
            <span className="text-navy-700">تقارير يومية تلقائية</span>
          </label>
        </div>
      </div>
    </div>
  );
}