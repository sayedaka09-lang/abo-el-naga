'use client';

import { useState } from 'react';
import { cn, formatCurrency } from '@/lib/utils';
import { useCartStore } from '@/lib/store';
import { merchantApi } from '@/lib/api';
import { toast } from 'react-hot-toast';
import { ShoppingCart, Plus, Minus, Tag, Gift, Sparkles } from 'lucide-react';

interface Product {
  id: string;
  name: string;
  name_en?: string;
  description?: string;
  image_url?: string;
  brand?: string;
  tax_rate: number;
  base_unit_id: number;
  current_stock: number;
  reserved_stock: number;
  status: string;
  units: Array<{
    id: string;
    name: string;
    name_en: string;
    pieces_per_unit: number;
    base_price: number;
    price_tiers: Array<{
      min_quantity: number;
      max_quantity: number;
      price_per_unit: number;
    }>;
  }>;
  offers: Array<{
    id: string;
    name: string;
    type: string;
    buy_quantity: number;
    get_quantity: number;
    discount_value: number;
  }>;
}

interface ProductGridProps {
  products: Product[];
}

export function ProductGrid({ products }: ProductGridProps) {
  const { addItem, items: cartItems } = useCartStore();
  const [expandedProduct, setExpandedProduct] = useState<string | null>(null);
  const [loadingPrices, setLoadingPrices] = useState<Record<string, boolean>>({});

  const getCartQuantity = (productId: string, unitId: string) => {
    const item = cartItems.find(i => i.product_id === productId && i.unit_id === unitId);
    return item?.quantity || 0;
  };

  const handleAddToCart = async (product: Product, unit: Product['units'][0], quantity: number = 1) => {
    const key = `${product.id}-${unit.id}`;
    setLoadingPrices(prev => ({ ...prev, [key]: true }));

    try {
      // Calculate price with tier
      const pricingRes = await merchantApi.calculateCart([
        { product_id: product.id, unit_id: unit.id, quantity }
      ]);

      const pricing = pricingRes.data;

      // Find best offer
      let appliedOffer = undefined;
      if (product.offers.length > 0) {
        const offer = product.offers[0]; // Simplified - take first active offer
        appliedOffer = {
          offer_id: offer.id,
          name: offer.name,
          type: offer.type,
          discount_amount: pricing.discount,
          cashback_amount: pricing.cashback,
          free_items: offer.type === 'buy_x_get_y' ? offer.get_quantity : 0,
        };
      }

      addItem({
        product_id: product.id,
        product_name: product.name,
        product_image: product.image_url,
        unit_id: unit.id,
        unit_name: unit.name,
        unit_name_en: unit.name_en,
        pieces_per_unit: unit.pieces_per_unit,
        quantity,
        pieces_quantity: quantity * unit.pieces_per_unit,
        unit_price: pricing.total / quantity, // effective unit price after discounts
        line_total: pricing.subtotal,
        tax_amount: pricing.tax,
        discount_amount: pricing.discount,
        applied_offer: appliedOffer,
      });

      toast.success(`تم إضافة ${product.name} (${unit.name}) للسلة`, {
        icon: '🛒',
      });
    } catch (error) {
      toast.error('فشل إضافة المنتج للسلة');
    } finally {
      setLoadingPrices(prev => ({ ...prev, [key]: false }));
    }
  };

  const handleQuantityChange = (product: Product, unit: Product['units'][0], delta: number) => {
    const currentQty = getCartQuantity(product.id, unit.id);
    const newQty = Math.max(0, currentQty + delta);
    if (newQty === 0) {
      useCartStore.getState().removeItem(product.id, unit.id);
    } else {
      useCartStore.getState().updateQuantity(product.id, unit.id, newQty);
    }
  };

  if (products.length === 0) {
    return (
      <div className="text-center py-16 text-navy-500">
        <svg className="w-16 h-16 mx-auto mb-4 text-navy-300" fill="none" stroke="currentColor" viewBox="0 0 24 24">
          <path strokeLinecap="round" strokeLinejoin="round" strokeWidth={1.5} d="M20 7l-8-4-8 4m16 0l-8 4m8-4v10l-8 4m0-10L4 7m8 4v10M4 7v10l8 4" />
        </svg>
        <p className="text-lg">لا توجد منتجات في هذا القسم</p>
      </div>
    );
  }

  return (
    <div className="grid grid-cols-2 sm:grid-cols-3 lg:grid-cols-4 xl:grid-cols-5 gap-4">
      {products.map((product) => (
        <ProductCard
          key={product.id}
          product={product}
          onAddToCart={handleAddToCart}
          onQuantityChange={handleQuantityChange}
          getCartQuantity={getCartQuantity}
          expanded={expandedProduct === product.id}
          onToggleExpand={() => setExpandedProduct(expandedProduct === product.id ? null : product.id)}
          loading={loadingPrices[`${product.id}-${product.units[0]?.id}`]}
        />
      ))}
    </div>
  );
}

function ProductCard({ product, onAddToCart, onQuantityChange, getCartQuantity, expanded, onToggleExpand, loading }: any) {
  const unit = product.units[0];
  const cartQty = getCartQuantity(product.id, unit.id);
  const availableStock = product.current_stock - product.reserved_stock;
  const inStock = availableStock > 0;
  const lowStock = availableStock <= 10 && availableStock > 0;

  const basePrice = unit.price_tiers[0]?.price_per_unit || unit.base_price;
  const hasDiscount = unit.price_tiers.some((t: any) => t.price_per_unit < unit.base_price && t.min_quantity <= 1);
  const effectivePrice = unit.price_tiers.find((t: any) => t.min_quantity <= 1)?.price_per_unit || basePrice;

  return (
    <article className={cn(
      'card-hover group relative overflow-hidden',
      !inStock && 'opacity-50'
    )}>
      {/* Product Image */}
      <div className="relative aspect-square bg-navy-50 overflow-hidden">
        {product.image_url ? (
          <img
            src={product.image_url}
            alt={product.name}
            className="w-full h-full object-cover transition-transform duration-300 group-hover:scale-105"
            loading="lazy"
          />
        ) : (
          <div className="w-full h-full flex items-center justify-center text-navy-300">
            <Package className="w-12 h-12" />
          </div>
        )}

        {/* Badges */}
        <div className="absolute top-2 right-2 left-2 flex justify-between">
          {product.offers.length > 0 && (
            <span className="bg-primary-600 text-white px-2 py-1 rounded-full text-xs font-medium flex items-center gap-1">
              <Gift className="w-3 h-3" />
              عرض
            </span>
          )}
          {hasDiscount && (
            <span className="bg-red-500 text-white px-2 py-1 rounded-full text-xs font-medium">
              خصم
            </span>
          )}
        </div>

        {/* Stock Status */}
        {!inStock && (
          <div className="absolute inset-0 bg-black/50 flex items-center justify-center">
            <span className="bg-red-600 text-white px-4 py-2 rounded-lg font-medium">غير متوفر</span>
          </div>
        )}

        {lowStock && inStock && (
          <div className="absolute bottom-2 left-2 right-2">
            <span className="bg-yellow-600 text-white px-2 py-1 rounded text-xs font-medium text-center block">
              بقي {availableStock} فقط
            </span>
          </div>
        )}

        {/* Expand Button */}
        <button
          onClick={onToggleExpand}
          className="absolute bottom-2 right-2 p-1.5 bg-white/90 backdrop-blur-sm rounded-full hover:bg-white transition-colors"
          aria-label={expanded ? 'طي التفاصيل' : 'عرض التفاصيل'}
        >
          <svg className={cn('w-5 h-5 text-navy-600 transition-transform', expanded && 'rotate-180')} fill="none" stroke="currentColor" viewBox="0 0 24 24">
            <path strokeLinecap="round" strokeLinejoin="round" strokeWidth={2} d="M19 9l-7 7-7-7" />
          </svg>
        </button>
      </div>

      {/* Product Info */}
      <div className="p-3 space-y-2">
        <div className="flex items-start justify-between gap-2">
          <h3 className="font-medium text-navy-900 line-clamp-2 text-sm flex-1">{product.name}</h3>
          {product.brand && (
            <span className="text-xs text-navy-500 bg-navy-100 px-1.5 py-0.5 rounded whitespace-nowrap flex-shrink-0">
              {product.brand}
            </span>
          )}
        </div>

        {/* Price & Unit Selection */}
        <div className="space-y-2">
          <div className="flex items-center justify-between">
            <span className="text-xl font-bold text-primary-600">{formatCurrency(effectivePrice)}</span>
            {basePrice !== effectivePrice && (
              <span className="text-sm text-navy-400 line-through">{formatCurrency(basePrice)}</span>
            )}
            <span className="text-sm text-navy-500">/{unit.name}</span>
          </div>

          {/* Unit Selector if multiple units */}
          {product.units.length > 1 && (
            <select
              className="input text-sm py-1.5"
              defaultValue={unit.id}
              onChange={(e) => {}}
            >
              {product.units.map((u: any) => (
                <option key={u.id} value={u.id}>
                  {u.name} ({u.pieces_per_unit} قطعة) - {formatCurrency(u.price_tiers[0]?.price_per_unit || u.base_price)}
                </option>
              ))}
            </select>
          )}
        </div>

        {/* Quantity Controls */}
        <div className={cn('flex items-center justify-between pt-2', cartQty > 0 && 'border-t border-navy-100')}>
          {cartQty === 0 ? (
            <button
              onClick={() => onAddToCart(product, unit, 1)}
              disabled={!inStock || loading}
              className={cn(
                'btn-primary flex-1',
                !inStock && 'opacity-50 cursor-not-allowed'
              )}
            >
              {loading ? (
                <svg className="w-5 h-5 animate-spin" fill="none" viewBox="0 0 24 24">
                  <circle className="opacity-25" cx="12" cy="12" r="10" stroke="currentColor" strokeWidth="4" />
                  <path className="opacity-75" fill="currentColor" d="M4 12a8 8 0 018-8V0C5.373 0 0 5.373 0 12h4zm2 5.291A7.962 7.962 0 014 12H0c0 3.042 1.135 5.824 3 7.938l3-2.647z" />
                </svg>
              ) : (
                <>
                  <ShoppingCart className="w-5 h-5 ml-1" />
                  أضف للسلة
                </>
              )}
            </button>
          ) : (
            <div className="flex items-center gap-2">
              <button
                onClick={() => onQuantityChange(product, unit, -1)}
                className="p-2 bg-navy-100 hover:bg-navy-200 rounded-lg text-navy-700 transition-colors"
                aria-label="تقليل الكمية"
              >
                <Minus className="w-5 h-5" />
              </button>
              <span className="w-10 text-center font-bold text-navy-900">{cartQty}</span>
              <button
                onClick={() => onQuantityChange(product, unit, 1)}
                className="p-2 bg-navy-100 hover:bg-navy-200 rounded-lg text-navy-700 transition-colors"
                aria-label="زيادة الكمية"
              >
                <Plus className="w-5 h-5" />
              </button>
              <span className="text-sm text-navy-500 ml-2">× {unit.name}</span>
            </div>
          )}
        </div>

        {/* Offers Display */}
        {expanded && product.offers.length > 0 && (
          <div className="border-t border-navy-100 pt-2 space-y-1">
            {product.offers.map((offer: any) => (
              <div key={offer.id} className="bg-primary-50 rounded-lg p-2 text-xs text-primary-800 flex items-center gap-1">
                <Sparkles className="w-3 h-3" />
                <span>{offer.name}: {offer.type === 'buy_x_get_y' ? `اشتر ${offer.buy_quantity} واحصل على ${offer.get_quantity} مجاناً` : `خصم ${offer.discount_value}%`}</span>
              </div>
            ))}
          </div>
        )}
      </div>
    </article>
  );
}