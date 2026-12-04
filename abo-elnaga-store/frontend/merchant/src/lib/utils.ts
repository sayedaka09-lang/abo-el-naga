import { clsx, type ClassValue } from 'clsx';
import { twMerge } from 'tailwind-merge';

export function cn(...inputs: ClassValue[]) {
  return twMerge(clsx(inputs));
}

export function formatCurrency(amount: number, currency = 'EGP'): string {
  return new Intl.NumberFormat('ar-EG', {
    style: 'currency',
    currency,
    minimumFractionDigits: 0,
    maximumFractionDigits: 0,
  }).format(amount);
}

export function formatNumber(num: number): string {
  return new Intl.NumberFormat('ar-EG').format(num);
}

export function formatDate(date: string | number | Date, options?: Intl.DateTimeFormatOptions): string {
  const d = new Date(date);
  return new Intl.DateTimeFormat('ar-EG', {
    year: 'numeric',
    month: 'long',
    day: 'numeric',
    ...options,
  }).format(d);
}

export function formatDateTime(date: string | number | Date): string {
  const d = new Date(date);
  return new Intl.DateTimeFormat('ar-EG', {
    year: 'numeric',
    month: 'short',
    day: 'numeric',
    hour: '2-digit',
    minute: '2-digit',
  }).format(d);
}

export function formatRelativeTime(date: string | number | Date): string {
  const d = new Date(date);
  const now = new Date();
  const diffMs = now.getTime() - d.getTime();
  const diffMins = Math.floor(diffMs / 60000);
  const diffHours = Math.floor(diffMs / 3600000);
  const diffDays = Math.floor(diffMs / 86400000);

  if (diffMins < 1) return 'الآن';
  if (diffMins < 60) return `منذ ${diffMins} دقيقة`;
  if (diffHours < 24) return `منذ ${diffHours} ساعة`;
  if (diffDays < 7) return `منذ ${diffDays} يوم`;
  return formatDate(d);
}

export function getOrderStatusLabel(status: string): string {
  const statuses: Record<string, string> = {
    pending: 'قيد الانتظار',
    confirmed: 'مؤكد',
    preparing: 'قيد التجهيز',
    assigned: 'تم تعيين مندوب',
    out_for_delivery: 'قيد التوصيل',
    delivered: 'تم التسليم',
    partially_delivered: 'تسليم جزئي',
    cancelled: 'ملغي',
    returned: 'مرتجع',
  };
  return statuses[status] || status;
}

export function getOrderStatusColor(status: string): string {
  const colors: Record<string, string> = {
    pending: 'badge-warning',
    confirmed: 'badge-info',
    preparing: 'badge-info',
    assigned: 'badge-info',
    out_for_delivery: 'badge-info',
    delivered: 'badge-success',
    partially_delivered: 'badge-warning',
    cancelled: 'badge-danger',
    returned: 'badge-danger',
  };
  return colors[status] || 'badge-gray';
}

export function getPaymentStatusLabel(status: string): string {
  const statuses: Record<string, string> = {
    pending: 'قيد الدفع',
    paid: 'مدفوع',
    partial: 'مدفوع جزئياً',
    refunded: 'مسترد',
    failed: 'فشل الدفع',
  };
  return statuses[status] || status;
}

export function getPaymentTypeLabel(type: string): string {
  const types: Record<string, string> = {
    cash: 'نقدي',
    credit: 'آجل',
    wallet: 'محفظة',
    mixed: 'مختلط',
  };
  return types[type] || type;
}

export function validateEgyptianPhone(phone: string): boolean {
  const cleaned = phone.replace(/\D/g, '');
  return /^(01)[0-9]{9}$/.test(cleaned);
}

export function formatEgyptianPhone(phone: string): string {
  const cleaned = phone.replace(/\D/g, '');
  if (cleaned.length === 11) {
    return cleaned.replace(/(\d{3})(\d{3})(\d{4})/, '$1 $2 $3');
  }
  return phone;
}

export function validateCommercialRegister(cr: string): boolean {
  return /^\d{5,10}$/.test(cr);
}

export function validateTaxNumber(tax: string): boolean {
  return /^\d{9,10}$/.test(tax);
}

export function calculateDiscount(originalPrice: number, discountedPrice: number): number {
  if (originalPrice === 0) return 0;
  return Math.round(((originalPrice - discountedPrice) / originalPrice) * 100);
}

export function debounce<T extends (...args: unknown[]) => unknown>(
  func: T,
  wait: number
): (...args: Parameters<T>) => void {
  let timeout: NodeJS.Timeout | null = null;
  return (...args: Parameters<T>) => {
    if (timeout) clearTimeout(timeout);
    timeout = setTimeout(() => func(...args), wait);
  };
}

export function generateOrderNumber(): string {
  const now = new Date();
  const random = Math.floor(Math.random() * 9000) + 1000;
  return `ORD-${now.getFullYear()}${(now.getMonth() + 1).toString().padStart(2, '0')}${now.getDate().toString().padStart(2, '0')}-${random}`;
}

export function generateId(): string {
  return Math.random().toString(36).substring(2, 15) + Math.random().toString(36).substring(2, 15);
}