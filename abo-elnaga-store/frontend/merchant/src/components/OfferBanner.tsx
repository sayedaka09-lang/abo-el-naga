'use client';

import { cn } from '@/lib/utils';
import { Gift, Sparkles, Tag, Clock, Truck, Wallet } from 'lucide-react';

interface Offer {
  id: string;
  name: string;
  type: 'buy_x_get_y' | 'discount_percent' | 'cashback' | 'free_shipping';
  description: string;
  icon: 'gift' | 'sparkles' | 'tag' | 'truck' | 'wallet';
  color: 'primary' | 'green' | 'blue' | 'purple' | 'orange';
  validUntil?: string;
}

const mockOffers: Offer[] = [
  {
    id: '1',
    name: 'اشتري 2 واحصل على 1 مجاناً',
    type: 'buy_x_get_y',
    description: 'على جميع منتجات الأرز والزيوت',
    icon: 'gift',
    color: 'primary',
  },
  {
    id: '2',
    name: 'خصم 15% على المنظفات',
    type: 'discount_percent',
    description: 'خصم مباشر عند شراء 3 قطع أو أكثر',
    icon: 'sparkles',
    color: 'green',
  },
  {
    id: '3',
    name: 'كاش باك 5% على المشروبات',
    type: 'cashback',
    description: 'يرجع لرصيدك في المحفظة تلقائياً',
    icon: 'wallet',
    color: 'blue',
  },
  {
    id: '4',
    name: 'توصيل مجاني للطلبات فوق 1000 ج.م',
    type: 'free_shipping',
    description: 'وفر رسوم التوصيل',
    icon: 'truck',
    color: 'purple',
  },
];

const iconMap = {
  gift: Gift,
  sparkles: Sparkles,
  tag: Tag,
  truck: Truck,
  wallet: Wallet,
};

const colorMap = {
  primary: 'from-primary-500 to-primary-600',
  green: 'from-green-500 to-green-600',
  blue: 'from-blue-500 to-blue-600',
  purple: 'from-purple-500 to-purple-600',
  orange: 'from-orange-500 to-orange-600',
};

const bgColorMap = {
  primary: 'bg-primary-50 border-primary-200',
  green: 'bg-green-50 border-green-200',
  blue: 'bg-blue-50 border-blue-200',
  purple: 'bg-purple-50 border-purple-200',
  orange: 'bg-orange-50 border-orange-200',
};

export function OfferBanner() {
  return (
    <div className="overflow-x-auto pb-4 -mx-4 px-4 lg:mx-0 lg:px-0">
      <div className="flex gap-3 min-w-max">
        {mockOffers.map((offer) => (
          <div
            key={offer.id}
            className={cn(
              'flex-shrink-0 w-72 lg:w-80 rounded-2xl border p-4 relative overflow-hidden',
              bgColorMap[offer.color]
            )}
          >
            {/* Background decoration */}
            <div className="absolute top-0 right-0 w-24 h-24 opacity-10">
              <svg viewBox="0 0 100 100" className="w-full h-full">
                <circle cx="50" cy="50" r="40" className={cn('text-primary-500', offer.color !== 'primary' && 'text-green-500')} />
              </svg>
            </div>

            {/* Icon */}
            <div className={cn(
              'w-12 h-12 rounded-xl flex items-center justify-center mb-3 relative z-10',
              `bg-gradient-to-br ${colorMap[offer.color]}`
            )}>
              <iconMap[offer.icon] className="w-6 h-6 text-white" />
            </div>

            {/* Content */}
            <div className="relative z-10">
              <h4 className="font-bold text-navy-900 text-sm mb-1 line-clamp-1">{offer.name}</h4>
              <p className="text-navy-600 text-xs mb-2 line-clamp-2">{offer.description}</p>

              {offer.validUntil && (
                <div className="flex items-center gap-1 text-xs text-navy-500">
                  <Clock className="w-3 h-3" />
                  <span>صالح حتى: {new Date(offer.validUntil).toLocaleDateString('ar-EG')}</span>
                </div>
              )}
            </div>
          </div>
        ))}
      </div>
    </div>
  );
}