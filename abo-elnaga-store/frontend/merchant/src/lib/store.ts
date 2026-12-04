import { create } from 'zustand';
import { persist } from 'zustand/middleware';

interface User {
  id: string;
  email: string;
  role: 'merchant' | 'admin' | 'driver';
  full_name: string;
  phone: string;
  avatar_url?: string;
}

interface Merchant {
  id: string;
  user_id: string;
  shop_name: string;
  shop_name_en: string;
  commercial_register: string;
  tax_number: string;
  address: string;
  area: string;
  city: string;
  latitude: number;
  longitude: number;
  region_id: string;
  contact_person: string;
  contact_phone: string;
  contact_email: string;
  credit_limit: number;
  payment_terms_days: number;
  current_balance: number;
  status: string;
  min_order_value: number;
  notes?: string;
}

interface CartItem {
  product_id: string;
  product_name: string;
  product_image?: string;
  unit_id: string;
  unit_name: string;
  unit_name_en: string;
  pieces_per_unit: number;
  quantity: number;
  pieces_quantity: number;
  unit_price: number;
  line_total: number;
  tax_amount: number;
  discount_amount: number;
  applied_offer?: {
    offer_id: string;
    name: string;
    type: string;
    discount_amount: number;
    cashback_amount: number;
    free_items: number;
  };
}

interface AuthState {
  user: User | null;
  merchant: Merchant | null;
  accessToken: string | null;
  refreshToken: string | null;
  isAuthenticated: boolean;
  setAuth: (data: { user: User; merchant?: Merchant; access_token: string; refresh_token: string }) => void;
  logout: () => void;
  updateUser: (user: Partial<User>) => void;
  updateMerchant: (merchant: Partial<Merchant>) => void;
}

export const useAuthStore = create<AuthState>()(
  persist(
    (set) => ({
      user: null,
      merchant: null,
      accessToken: null,
      refreshToken: null,
      isAuthenticated: false,
      setAuth: (data) =>
        set({
          user: data.user,
          merchant: data.merchant || null,
          accessToken: data.access_token,
          refreshToken: data.refresh_token,
          isAuthenticated: true,
        }),
      logout: () =>
        set({
          user: null,
          merchant: null,
          accessToken: null,
          refreshToken: null,
          isAuthenticated: false,
        }),
      updateUser: (userData) =>
        set((state) => ({
          user: state.user ? { ...state.user, ...userData } : null,
        })),
      updateMerchant: (merchantData) =>
        set((state) => ({
          merchant: state.merchant ? { ...state.merchant, ...merchantData } : null,
        })),
    }),
    {
      name: 'abo-elnaga-auth',
      partialize: (state) => ({
        user: state.user,
        merchant: state.merchant,
        accessToken: state.accessToken,
        refreshToken: state.refreshToken,
        isAuthenticated: state.isAuthenticated,
      }),
    }
  )
);

interface CartState {
  items: CartItem[];
  subtotal: number;
  totalDiscount: number;
  taxAmount: number;
  total: number;
  cashbackEarned: number;
  loyaltyPointsEarned: number;
  appliedOffers: CartItem['applied_offer'][];
  addItem: (item: CartItem) => void;
  removeItem: (productId: string, unitId: string) => void;
  updateQuantity: (productId: string, unitId: string, quantity: number) => void;
  clearCart: () => void;
  setPricing: (pricing: {
    subtotal: number;
    totalDiscount: number;
    taxAmount: number;
    total: number;
    cashbackEarned: number;
    loyaltyPointsEarned: number;
    appliedOffers: CartItem['applied_offer'][];
  }) => void;
}

export const useCartStore = create<CartState>()(
  persist(
    (set) => ({
      items: [],
      subtotal: 0,
      totalDiscount: 0,
      taxAmount: 0,
      total: 0,
      cashbackEarned: 0,
      loyaltyPointsEarned: 0,
      appliedOffers: [],
      addItem: (item) =>
        set((state) => {
          const existingIndex = state.items.findIndex(
            (i) => i.product_id === item.product_id && i.unit_id === item.unit_id
          );
          if (existingIndex >= 0) {
            const newItems = [...state.items];
            newItems[existingIndex] = { ...newItems[existingIndex], ...item };
            return { items: newItems };
          }
          return { items: [...state.items, item] };
        }),
      removeItem: (productId, unitId) =>
        set((state) => ({
          items: state.items.filter((i) => !(i.product_id === productId && i.unit_id === unitId)),
        })),
      updateQuantity: (productId, unitId, quantity) =>
        set((state) => ({
          items: state.items.map((i) =>
            i.product_id === productId && i.unit_id === unitId ? { ...i, quantity, pieces_quantity: quantity * i.pieces_per_unit, line_total: quantity * i.unit_price } : i
          ),
        })),
      clearCart: () =>
        set({
          items: [],
          subtotal: 0,
          totalDiscount: 0,
          taxAmount: 0,
          total: 0,
          cashbackEarned: 0,
          loyaltyPointsEarned: 0,
          appliedOffers: [],
        }),
      setPricing: (pricing) =>
        set({
          subtotal: pricing.subtotal,
          totalDiscount: pricing.totalDiscount,
          taxAmount: pricing.taxAmount,
          total: pricing.total,
          cashbackEarned: pricing.cashbackEarned,
          loyaltyPointsEarned: pricing.loyaltyPointsEarned,
          appliedOffers: pricing.appliedOffers,
        }),
    }),
    {
      name: 'abo-elnaga-cart',
    }
  )
);

interface UIState {
  sidebarOpen: boolean;
  setSidebarOpen: (open: boolean) => void;
  toggleSidebar: () => void;
  notifications: Array<{ id: string; message: string; type: 'success' | 'error' | 'warning' | 'info' }>;
  addNotification: (notification: Omit<UIState['notifications'][0], 'id'>) => void;
  removeNotification: (id: string) => void;
}

export const useUIStore = create<UIState>((set) => ({
  sidebarOpen: false,
  setSidebarOpen: (open) => set({ sidebarOpen: open }),
  toggleSidebar: () => set((state) => ({ sidebarOpen: !state.sidebarOpen })),
  notifications: [],
  addNotification: (notification) =>
    set((state) => ({
      notifications: [...state.notifications, { ...notification, id: Date.now().toString() }],
    })),
  removeNotification: (id) =>
    set((state) => ({
      notifications: state.notifications.filter((n) => n.id !== id),
    })),
}));