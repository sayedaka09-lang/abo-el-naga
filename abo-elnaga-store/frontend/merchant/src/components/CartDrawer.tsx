'use client';

import { useState } from 'react';
import { cn, formatCurrency } from '@/lib/utils';
import { useCartStore } from '@/lib/store';
import { merchantApi } from '@/lib/api';
import { useAuthStore } from '@/lib/store';
import { useRouter } from 'next/navigation';
import { toast } from 'react-hot-toast';
import { X, Trash2, Plus, Minus, ShoppingCart, CreditCard, Wallet, ArrowRight, CheckCircle } from 'lucide-react';

export function CartDrawer() {
  const { items, subtotal, totalDiscount, taxAmount, total, cashbackEarned, loyaltyPointsEarned, clearCart, removeItem, updateQuantity, setPricing } = useCartStore();
  const { merchant } = useAuthStore();
  const router = useRouter();
  const [isOpen, setIsOpen] = useState(false);
  const [paymentType, setPaymentType] = useState<'cash' | 'credit' | 'wallet' | 'mixed'>('cash');
  const [walletAmount, setWalletAmount] = useState(0);
  const [deliveryNotes, setDeliveryNotes] = useState('');
  const [submitting, setSubmitting] = useState(false);
  const [showSuccess, setShowSuccess] = useState(false);

  const availableWallet = merchant?.current_balance || 0; // This should come from wallet API
  const maxWalletUsage = Math.min(total, availableWallet);

  const toggleDrawer = () => {
    setIsOpen(!isOpen);
    if (!isOpen && items.length === 0) {
      toast.error('السلة فارغة');
    }
  };

  const handleSubmitOrder = async () => {
    if (items.length === 0) return;
    if (!merchant) return;

    // Check minimum order
    const minOrder = 500; // Should come from region settings
    if (subtotal < minOrder) {
      toast.error(`الحد الأدنى للطلب ${formatCurrency(minOrder)}`);
      return;
    }

    // Validate wallet amount
    if (paymentType === 'wallet' || paymentType === 'mixed') {
      if (walletAmount > maxWalletUsage) {
        toast.error(`الرصيد المتاح في المحفظة: ${formatCurrency(maxWalletUsage)}`);
        return;
      }
    }

    setSubmitting(true);

    try {
      const orderData = {
        payment_type: paymentType,
        delivery_address: merchant.address,
        delivery_latitude: merchant.latitude,
        delivery_longitude: merchant.longitude,
        delivery_notes: deliveryNotes,
        promised_delivery_at: new Date(Date.now() + 24 * 60 * 60 * 1000).toISOString(),
        wallet_amount: paymentType === 'wallet' || paymentType === 'mixed' ? walletAmount : 0,
        items: items.map(item => ({
          product_id: item.product_id,
          unit_id: item.unit_id,
          quantity: item.quantity,
          pieces_quantity: item.pieces_quantity,
          unit_price: item.unit_price,
          line_total: item.line_total,
          tax_amount: item.tax_amount,
          discount_amount: item.discount_amount,
          applied_offer_id: item.applied_offer?.offer_id,
        })),
      };

      const res = await merchantApi.createOrder(orderData);

      if (res.data.success) {
        clearCart();
        setShowSuccess(true);
        toast.success('تم إنشاء الطلب بنجاح!', { icon: '✅' });

        setTimeout(() => {
          setShowSuccess(false);
          setIsOpen(false);
          router.push('/orders');
        }, 3000);
      } else {
        toast.error(res.data.message || 'فشل إنشاء الطلب');
      }
    } catch (error: any) {
      toast.error(error.response?.data?.message || 'حدث خطأ أثناء إنشاء الطلب');
    } finally {
      setSubmitting(false);
    }
  };

  if (items.length === 0 && !isOpen) return null;

  return (
    <>
      {/* Success Overlay */}
      {showSuccess && (
        <div className="fixed inset-0 bg-black/50 z-50 flex items-center justify-center p-4">
          <div className="bg-white rounded-2xl p-8 max-w-md w-full text-center animate-scale-in">
            <div className="w-16 h-16 bg-green-100 rounded-full flex items-center justify-center mx-auto mb-4">
              <CheckCircle className="w-8 h-8 text-green-600" />
            </div>
            <h3 className="text-xl font-bold text-navy-900 mb-2">تم إنشاء الطلب بنجاح!</h3>
            <p className="text-navy-500">سيتواصل معك المندوب لتأكيد التوصيل</p>
            <button
              onClick={() => setShowSuccess(false)}
              className="mt-6 btn-primary w-full"
            >
              عرض طلباتي
            </button>
          </div>
        </div>
      )}

      {/* Drawer */}
      <aside
        className={cn(
          'fixed inset-y-0 right-0 z-50 w-full max-w-md bg-white shadow-xl transform transition-transform duration-300 lg:hidden',
          isOpen ? 'translate-x-0' : 'translate-x-full'
        )}
        aria-label="سلة التسوق"
      >
        <div className="flex flex-col h-full">
          {/* Header */}
          <div className="flex items-center justify-between p-4 border-b border-navy-200">
            <h2 className="text-lg font-bold text-navy-900 flex items-center gap-2">
              <ShoppingCart className="w-5 h-5 text-primary-600" />
              سلة التسوق ({items.length})
            </h2>
            <button
              onClick={toggleDrawer}
              className="p-2 rounded-lg text-navy-500 hover:bg-navy-100"
              aria-label="إغلاق السلة"
            >
              <X className="w-5 h-5" />
            </button>
          </div>

          {/* Items */}
          <div className="flex-1 overflow-y-auto p-4 space-y-3">
            {items.map((item, index) => (
              <div key={`${item.product_id}-${item.unit_id}`} className="flex gap-3 p-3 bg-navy-50 rounded-xl">
                <div className="w-16 h-16 rounded-lg bg-white overflow-hidden flex-shrink-0 relative">
                  {item.product_image ? (
                    <img src={item.product_image} alt="" className="w-full h-full object-cover" />
                  ) : (
                    <Package className="w-8 h-8 text-navy-300 mx-auto my-auto" />
                  )}
                  {item.applied_offer && (
                    <span className="absolute top-0 right-0 bg-primary-600 text-white text-xs px-1 py-0.5 rounded-bl">
                      عرض
                    </span>
                  )}
                </div>
                <div className="flex-1 min-w-0">
                  <h4 className="font-medium text-navy-900 text-sm line-clamp-1">{item.product_name}</h4>
                  <p className="text-xs text-navy-500">{item.unit_name} × {item.pieces_per_unit} قطعة</p>
                  <div className="flex items-center gap-2 mt-1">
                    <button
                      onClick={() => updateQuantity(item.product_id, item.unit_id, item.quantity - 1)}
                      className="p-1 bg-white border border-navy-200 rounded text-navy-600 hover:bg-navy-50"
                      aria-label="تقليل"
                    >
                      <Minus className="w-4 h-4" />
                    </button>
                    <span className="w-8 text-center font-bold text-navy-900">{item.quantity}</span>
                    <button
                      onClick={() => updateQuantity(item.product_id, item.unit_id, item.quantity + 1)}
                      className="p-1 bg-white border border-navy-200 rounded text-navy-600 hover:bg-navy-50"
                      aria-label="زيادة"
                    >
                      <Plus className="w-4 h-4" />
                    </button>
                    <span className="text-sm text-primary-600 font-medium ml-auto">{formatCurrency(item.unit_price)}</span>
                  </div>
                </div>
                <button
                  onClick={() => removeItem(item.product_id, item.unit_id)}
                  className="p-2 text-navy-400 hover:text-red-500 hover:bg-red-50 rounded-lg transition-colors"
                  aria-label="حذف"
                >
                  <Trash2 className="w-5 h-5" />
                </button>
              </div>
            ))}

            {items.length === 0 && (
              <div className="text-center py-12 text-navy-500">
                <ShoppingCart className="w-12 h-12 mx-auto mb-3 text-navy-300" />
                <p>السلة فارغة</p>
                <p className="text-sm mt-1">أضف منتجات لتبدأ طلبك</p>
              </div>
            )}
          </div>

          {/* Summary */}
          <div className="border-t border-navy-200 p-4 space-y-3">
            <div className="flex justify-between text-sm">
              <span className="text-navy-600">المجموع الفرعي</span>
              <span className="text-navy-900 font-medium">{formatCurrency(subtotal)}</span>
            </div>
            {totalDiscount > 0 && (
              <div className="flex justify-between text-sm text-green-600">
                <span>الخصومات</span>
                <span className="font-medium">-{formatCurrency(totalDiscount)}</span>
              </div>
            )}
            <div className="flex justify-between text-sm">
              <span className="text-navy-600">الضريبة (14%)</span>
              <span className="text-navy-900 font-medium">{formatCurrency(taxAmount)}</span>
            </div>
            {cashbackEarned > 0 && (
              <div className="flex justify-between text-sm text-green-600">
                <span className="flex items-center gap-1">
                  <CheckCircle className="w-4 h-4" />
                  كاش باك
                </span>
                <span className="font-medium">+{formatCurrency(cashbackEarned)}</span>
              </div>
            )}
            {loyaltyPointsEarned > 0 && (
              <div className="flex justify-between text-sm text-primary-600">
                <span className="flex items-center gap-1">
                  <span>★</span>
                  نقاط ولاء
                </span>
                <span className="font-medium">+{loyaltyPointsEarned} نقطة</span>
              </div>
            )}
            <div className="border-t border-navy-200 pt-2 flex justify-between text-lg font-bold">
              <span className="text-navy-900">الإجمالي</span>
              <span className="text-primary-600">{formatCurrency(total)}</span>
            </div>

            {/* Payment Options */}
            <div className="space-y-3 pt-2">
              <label className="block text-sm font-medium text-navy-700">طريقة الدفع</label>
              <div className="grid grid-cols-2 gap-2">
                {[
                  { value: 'cash', label: 'نقدي', icon: CreditCard },
                  { value: 'credit', label: 'آجل', icon: Wallet },
                  { value: 'wallet', label: 'محفظة', icon: Wallet },
                  { value: 'mixed', label: 'مختلط', icon: ArrowRight },
                ].map(opt => (
                  <button
                    key={opt.value}
                    onClick={() => setPaymentType(opt.value as any)}
                    className={cn(
                      'p-3 rounded-lg border-2 text-sm font-medium transition-all flex items-center justify-center gap-2',
                      paymentType === opt.value
                        ? 'border-primary-500 bg-primary-50 text-primary-700'
                        : 'border-navy-200 text-navy-700 hover:border-navy-300'
                    )}
                  >
                    <opt.icon className="w-4 h-4" />
                    {opt.label}
                  </button>
                ))}
              </div}

              {(paymentType === 'wallet' || paymentType === 'mixed') && (
                <div className="space-y-2">
                  <label className="block text-sm font-medium text-navy-700">
                    المبلغ من المحفظة (المتاح: {formatCurrency(maxWalletUsage)})
                  </label>
                  <input
                    type="number"
                    min="0"
                    max={maxWalletUsage}
                    step="1"
                    value={walletAmount}
                    onChange={(e) => setWalletAmount(Math.min(parseInt(e.target.value) || 0, maxWalletUsage))}
                    className="input"
                    placeholder="مبلغ المحفظة"
                  />
                </div>
              )}
            </div>

            {/* Delivery Notes */}
            <div>
              <label className="block text-sm font-medium text-navy-700 mb-1">ملاحظات التوصيل</label>
              <textarea
                value={deliveryNotes}
                onChange={(e) => setDeliveryNotes(e.target.value)}
                rows={2}
                className="input"
                placeholder="أي ملاحظات للمندوب (طابق، بوابة، إلخ)..."
              />
            </div>

            {/* Submit Button */}
            <button
              onClick={handleSubmitOrder}
              disabled={submitting || items.length === 0}
              className="btn-primary w-full py-3 text-lg"
            >
              {submitting ? (
                <span className="flex items-center justify-center gap-2">
                  <svg className="w-5 h-5 animate-spin" fill="none" viewBox="0 0 24 24">
                    <circle className="opacity-25" cx="12" cy="12" r="10" stroke="currentColor" strokeWidth="4" />
                    <path className="opacity-75" fill="currentColor" d="M4 12a8 8 0 018-8V0C5.373 0 0 5.373 0 12h4z" />
                  </svg>
                  جاري إنشاء الطلب...
                </span>
              ) : (
                <>
                  تأكيد الطلب: {formatCurrency(total)}
                </>
              )}
            </button>

            <p className="text-xs text-navy-500 text-center">
              بالطلب توافق على الشروط والأحكام
            </p>
          </div>
        </div>
      </aside>

      {/* Overlay */}
      {isOpen && (
        <div
          className="fixed inset-0 bg-black/50 z-40 lg:hidden"
          onClick={toggleDrawer}
          aria-hidden="true"
        />
      )}
    </>
  );
}