'use client';

import { useEffect, useState } from 'react';
import { useRouter } from 'next/navigation';
import { useQuery } from '@tanstack/react-query';
import toast from 'react-hot-toast';
import { api } from '@/lib/api';
import { useAuthStore, useCartStore, useUIStore } from '@/lib/store';
import { Layout } from '@/components/Layout';
import { CategoryTabs } from '@/components/CategoryTabs';
import { ProductGrid } from '@/components/ProductGrid';
import { CartDrawer } from '@/components/CartDrawer';
import { SearchBar } from '@/components/SearchBar';
import { OfferBanner } from '@/components/OfferBanner';
import { useCategories, useProducts } from '@/hooks/useProducts';
import { formatCurrency, getOrderStatusLabel, getOrderStatusColor } from '@/lib/utils';
import { cn } from '@/lib/utils';
import {
  LayoutDashboard,
  ShoppingCart,
  Package,
  Truck,
  CreditCard,
  Wallet,
  Award,
  Settings,
  LogOut,
  User,
  Home,
  ReceiptText,
  BarChart2,
  Bell,
} from 'lucide-react';

export default function MerchantDashboard() {
  const router = useRouter();
  const { user, merchant, isAuthenticated, accessToken, logout } = useAuthStore();
  const { sidebarOpen, setSidebarOpen, notifications, removeNotification } = useUIStore();
  const { items: cartItems, total, setPricing } = useCartStore();

  const [activeTab, setActiveTab] = useState<'home' | 'orders' | 'invoices' | 'statement' | 'wallet' | 'loyalty' | 'settings'>('home');
  const [searchQuery, setSearchQuery] = useState('');
  const [selectedCategory, setSelectedCategory] = useState<string | null>(null);

  // Fetch data
  const { data: categories } = useCategories();
  const { data: products } = useProducts(selectedCategory || undefined, searchQuery);
  const { data: wallet } = useQuery({
    queryKey: ['wallet'],
    queryFn: () => merchantApi.getWallet(),
    enabled: isAuthenticated,
  });
  const { data: loyalty } = useQuery({
    queryKey: ['loyalty'],
    queryFn: () => merchantApi.getLoyalty(),
    enabled: isAuthenticated,
  });
  const { data: orders } = useQuery({
    queryKey: ['orders', activeTab],
    queryFn: () => merchantApi.getOrders({ status: activeTab === 'orders' ? undefined : activeTab }),
    enabled: isAuthenticated && activeTab !== 'home',
  });

  // Check auth
  useEffect(() => {
    if (!isAuthenticated) {
      router.push('/login');
    }
  }, [isAuthenticated, router]);

  // Update cart pricing when items change
  useEffect(() => {
    if (cartItems.length > 0) {
      merchantApi.calculateCart(cartItems.map(item => ({
        product_id: item.product_id,
        unit_id: item.unit_id,
        quantity: item.quantity,
      }))).then(res => {
        setPricing({
          subtotal: res.data.subtotal,
          totalDiscount: res.data.discount,
          taxAmount: res.data.tax,
          total: res.data.total,
          cashbackEarned: res.data.cashback,
          loyaltyPointsEarned: res.data.loyalty_points,
          appliedOffers: [],
        });
      }).catch(() => {});
    }
  }, [cartItems, setPricing]);

  const navigation = [
    { id: 'home', label: 'الرئيسية', icon: Home },
    { id: 'orders', label: 'طلباتي', icon: Package, badge: orders?.data?.total || 0 },
    { id: 'invoices', label: 'الفواتير', icon: ReceiptText },
    { id: 'statement', label: 'كشف الحساب', icon: BarChart2 },
    { id: 'wallet', label: 'المحفظة', icon: Wallet, badge: wallet?.data?.wallet?.balance || 0 },
    { id: 'loyalty', label: 'الولاء', icon: Award, badge: loyalty?.data?.loyalty?.current_points || 0 },
    { id: 'settings', label: 'الإعدادات', icon: Settings },
  ];

  if (!isAuthenticated) {
    return null;
  }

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
            <span className="font-bold text-navy-900 text-lg">أبو النجا</span>
          </div>
          <div className="flex items-center gap-2">
            <button className="relative p-2 rounded-lg text-navy-600 hover:bg-navy-100" aria-label="السلة">
              <ShoppingCart className="w-6 h-6" />
              {cartItems.length > 0 && (
                <span className="absolute -top-1 -right-1 bg-primary-600 text-white text-xs w-5 h-5 rounded-full flex items-center justify-center">
                  {cartItems.length}
                </span>
              )}
            </button>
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
          {/* Logo */}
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

          {/* User Info */}
          <div className="p-3 border-t border-navy-200">
            <div className="flex items-center gap-3 px-3 py-2">
              <div className="w-10 h-10 rounded-full bg-primary-100 flex items-center justify-center">
                {user?.avatar_url ? (
                  <img src={user.avatar_url} alt="" className="w-10 h-10 rounded-full" />
                ) : (
                  <User className="w-5 h-5 text-primary-600" />
                )}
              </div>
              <div className="flex-1 min-w-0 text-right">
                <p className="font-medium text-navy-900 truncate">{merchant?.shop_name || user?.full_name}</p>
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

      {/* Overlay */}
      {sidebarOpen && (
        <div
          className="fixed inset-0 bg-black/50 z-40 lg:hidden"
          onClick={() => setSidebarOpen(false)}
          aria-hidden="true"
        />
      )}

      {/* Main Content */}
      <main className="lg:ml-64 min-h-screen pt-16 lg:pt-0">
        <div className="container py-6">
          {activeTab === 'home' && (
            <HomeTab
              categories={categories?.data?.categories || []}
              products={products?.data?.products || []}
              selectedCategory={selectedCategory}
              onCategoryChange={setSelectedCategory}
              searchQuery={searchQuery}
              onSearchChange={setSearchQuery}
            />
          )}

          {activeTab === 'orders' && (
            <OrdersTab orders={orders?.data?.orders || []} />
          )}

          {activeTab === 'invoices' && (
            <InvoicesTab />
          )}

          {activeTab === 'statement' && (
            <StatementTab />
          )}

          {activeTab === 'wallet' && (
            <WalletTab wallet={wallet?.data?.wallet} />
          )}

          {activeTab === 'loyalty' && (
            <LoyaltyTab loyalty={loyalty?.data?.loyalty} />
          )}

          {activeTab === 'settings' && (
            <SettingsTab user={user} merchant={merchant} />
          )}
        </div>
      </main>

      {/* Cart Drawer */}
      <CartDrawer />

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

// Tab Components
function HomeTab({ categories, products, selectedCategory, onCategoryChange, searchQuery, onSearchChange }: any) {
  return (
    <div className="space-y-6">
      {/* Welcome Header */}
      <div className="bg-gradient-to-r from-primary-600 to-primary-700 rounded-2xl p-6 text-white">
        <div className="flex flex-col lg:flex-row lg:items-center lg:justify-between gap-4">
          <div>
            <h1 className="text-2xl lg:text-3xl font-bold">مرحباً بعودتك!</h1>
            <p className="text-primary-100 mt-1">تصفح منتجاتنا واطلب بسهولة</p>
          </div>
          <div className="flex items-center gap-4">
            <div className="bg-white/10 backdrop-blur-sm rounded-xl p-4 text-center">
              <p className="text-sm text-primary-100">الحد الأدنى للطلب</p>
              <p className="text-xl font-bold">500 ج.م</p>
            </div>
            <div className="bg-white/10 backdrop-blur-sm rounded-xl p-4 text-center">
              <p className="text-sm text-primary-100">رصيد المحفظة</p>
              <p className="text-xl font-bold">1,250 ج.م</p>
            </div>
          </div>
        </div>
      </div>

      {/* Offers Banner */}
      <OfferBanner />

      {/* Search */}
      <SearchBar value={searchQuery} onChange={onSearchChange} />

      {/* Categories */}
      <CategoryTabs categories={categories} selectedCategory={selectedCategory} onChange={onCategoryChange} />

      {/* Products */}
      <ProductGrid products={products} />
    </div>
  );
}

function OrdersTab({ orders }: any) {
  return (
    <div className="space-y-4">
      <div className="flex items-center justify-between">
        <h2 className="text-xl font-bold text-navy-900">طلباتي</h2>
        <span className="text-navy-500">{orders.length} طلب</span>
      </div>
      <div className="card overflow-hidden">
        <table className="w-full">
          <thead className="bg-navy-50">
            <tr>
              <th className="px-4 py-3 text-right font-medium text-navy-700">رقم الطلب</th>
              <th className="px-4 py-3 text-right font-medium text-navy-700">التاريخ</th>
              <th className="px-4 py-3 text-right font-medium text-navy-700">الحالة</th>
              <th className="px-4 py-3 text-right font-medium text-navy-700">الإجمالي</th>
              <th className="px-4 py-3 text-right font-medium text-navy-700">المدفوع</th>
              <th className="px-4 py-3 text-right font-medium text-navy-700">الإجراءات</th>
            </tr>
          </thead>
          <tbody>
            {orders.map((order: any) => (
              <tr key={order.id} className="border-t border-navy-100 hover:bg-navy-50">
                <td className="px-4 py-3 text-navy-900 font-mono">{order.order_number}</td>
                <td className="px-4 py-3 text-navy-600">{formatDateTime(order.created_at)}</td>
                <td className="px-4 py-3">
                  <span className={cn('badge', getOrderStatusColor(order.status))}>
                    {getOrderStatusLabel(order.status)}
                  </span>
                </td>
                <td className="px-4 py-3 text-navy-900 font-medium">{formatCurrency(order.total_amount)}</td>
                <td className="px-4 py-3 text-navy-600">{formatCurrency(order.paid_amount)}</td>
                <td className="px-4 py-3">
                  <button className="text-primary-600 hover:text-primary-700 text-sm font-medium">عرض التفاصيل</button>
                </td>
              </tr>
            ))}
            {orders.length === 0 && (
              <tr>
                <td colSpan={6} className="px-4 py-12 text-center text-navy-500">
                  لا توجد طلبات
                </td>
              </tr>
            )}
          </tbody>
        </table>
      </div>
    </div>
  );
}

function InvoicesTab() {
  return (
    <div className="space-y-4">
      <h2 className="text-xl font-bold text-navy-900">الفواتير</h2>
      <div className="card p-8 text-center text-navy-500">
        <ReceiptText className="w-12 h-12 mx-auto mb-4 text-navy-300" />
        <p>قريباً: عرض وتحميل الفواتير الضريبية</p>
      </div>
    </div>
  );
}

function StatementTab() {
  return (
    <div className="space-y-4">
      <h2 className="text-xl font-bold text-navy-900">كشف الحساب</h2>
      <div className="card p-8 text-center text-navy-500">
        <BarChart2 className="w-12 h-12 mx-auto mb-4 text-navy-300" />
        <p>قريباً: كشف حساب مفصل مع المديونيات</p>
      </div>
    </div>
  );
}

function WalletTab({ wallet }: any) {
  return (
    <div className="space-y-4">
      <div className="flex items-center justify-between">
        <h2 className="text-xl font-bold text-navy-900">المحفظة</h2>
      </div>
      <div className="card p-6">
        <div className="text-center">
          <p className="text-navy-500 text-sm">الرصيد المتاح</p>
          <p className="text-4xl font-bold text-navy-900 mt-2">{formatCurrency(wallet?.balance || 0)}</p>
          <p className="text-navy-500 text-sm mt-2">رصيد معلق: {formatCurrency(wallet?.pending_balance || 0)}</p>
        </div>
        <div className="mt-6 grid grid-cols-2 gap-4">
          <button className="btn-primary">شحن المحفظة</button>
          <button className="btn-secondary">سجل المعاملات</button>
        </div>
      </div>
    </div>
  );
}

function LoyaltyTab({ loyalty }: any) {
  return (
    <div className="space-y-4">
      <div className="flex items-center justify-between">
        <h2 className="text-xl font-bold text-navy-900">برنامج الولاء</h2>
      </div>
      <div className="card p-6">
        <div className="flex items-center justify-between">
          <div>
            <p className="text-navy-500 text-sm">نقاطك الحالية</p>
            <p className="text-4xl font-bold text-primary-600 mt-1">{formatNumber(loyalty?.current_points || 0)} نقطة</p>
          </div>
          <div className="bg-primary-100 rounded-xl p-4">
            <Award className="w-10 h-10 text-primary-600" />
          </div>
        </div>
        <div className="mt-6 grid grid-cols-3 gap-4 text-center">
          <div className="p-4 bg-navy-50 rounded-lg">
            <p className="text-2xl font-bold text-navy-900">{formatNumber(loyalty?.lifetime_points_earned || 0)}</p>
            <p className="text-xs text-navy-500">نقاط مكتسبة</p>
          </div>
          <div className="p-4 bg-navy-50 rounded-lg">
            <p className="text-2xl font-bold text-navy-900">{formatNumber(loyalty?.lifetime_points_redeemed || 0)}</p>
            <p className="text-xs text-navy-500">نقاط مستخدمة</p>
          </div>
          <div className="p-4 bg-navy-50 rounded-lg">
            <p className="text-2xl font-bold text-navy-900">500</p>
            <p className="text-xs text-navy-500">للاستبدال القادم</p>
          </div>
        </div>
        <button className="btn-primary w-full mt-4">استبدال النقاط</button>
      </div>
    </div>
  );
}

function SettingsTab({ user, merchant }: any) {
  return (
    <div className="space-y-6 max-w-2xl">
      <h2 className="text-xl font-bold text-navy-900">الإعدادات</h2>

      <div className="card p-6">
        <h3 className="text-lg font-semibold text-navy-900 mb-4">معلومات الحساب</h3>
        <div className="space-y-4">
          <div>
            <label className="label">البريد الإلكتروني</label>
            <input type="email" className="input" value={user?.email} readOnly />
          </div>
          <div>
            <label className="label">الاسم الكامل</label>
            <input type="text" className="input" value={user?.full_name} readOnly />
          </div>
          <div>
            <label className="label">رقم الهاتف</label>
            <input type="tel" className="input" value={user?.phone} readOnly />
          </div>
        </div>
      </div>

      {merchant && (
        <div className="card p-6">
          <h3 className="text-lg font-semibold text-navy-900 mb-4">معلومات المحل</h3>
          <div className="space-y-4">
            <div>
              <label className="label">اسم المحل</label>
              <input type="text" className="input" value={merchant.shop_name} readOnly />
            </div>
            <div>
              <label className="label">السجل التجاري</label>
              <input type="text" className="input" value={merchant.commercial_register} readOnly />
            </div>
            <div>
              <label className="label">الرقم الضريبي</label>
              <input type="text" className="input" value={merchant.tax_number} readOnly />
            </div>
            <div>
              <label className="label">العنوان</label>
              <input type="text" className="input" value={merchant.address} readOnly />
            </div>
            <div>
              <label className="label">حد الائتمان</label>
              <input type="text" className="input" value={formatCurrency(merchant.credit_limit)} readOnly />
            </div>
            <div>
              <label className="label">مهلة السداد</label>
              <input type="text" className="input" value={`${merchant.payment_terms_days} يوم`} readOnly />
            </div>
          </div>
        </div>
      )}

      <div className="card p-6">
        <h3 className="text-lg font-semibold text-navy-900 mb-4">تغيير كلمة المرور</h3>
        <form className="space-y-4">
          <div>
            <label className="label">كلمة المرور الحالية</label>
            <input type="password" className="input" placeholder="••••••••" />
          </div>
          <div>
            <label className="label">كلمة المرور الجديدة</label>
            <input type="password" className="input" placeholder="••••••••" />
          </div>
          <div>
            <label className="label">تأكيد كلمة المرور الجديدة</label>
            <input type="password" className="input" placeholder="••••••••" />
          </div>
          <button type="submit" className="btn-primary w-full">حفظ التغييرات</button>
        </form>
      </div>
    </div>
  );
}