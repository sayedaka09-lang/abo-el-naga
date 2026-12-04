import axios, { AxiosError, InternalAxiosRequestConfig } from 'axios';

const API_URL = process.env.NEXT_PUBLIC_API_URL || 'http://localhost:8080';

export const api = axios.create({
  baseURL: `${API_URL}/api/v1`,
  headers: {
    'Content-Type': 'application/json',
  },
  timeout: 30000,
});

api.interceptors.request.use(
  (config: InternalAxiosRequestConfig) => {
    if (typeof window !== 'undefined') {
      const token = localStorage.getItem('access_token');
      if (token && config.headers) {
        config.headers.Authorization = `Bearer ${token}`;
      }
    }
    return config;
  },
  (error) => Promise.reject(error)
);

let isRefreshing = false;
let failedQueue: Array<{
  resolve: (value: unknown) => void;
  reject: (reason: unknown) => void;
}> = [];

const processQueue = (error: unknown, token: string | null = null) => {
  failedQueue.forEach((prom) => {
    if (error) prom.reject(error);
    else prom.resolve(token);
  });
  failedQueue = [];
};

api.interceptors.response.use(
  (response) => response,
  async (error: AxiosError) => {
    const originalRequest = error.config as InternalAxiosRequestConfig & { _retry?: boolean };

    if (error.response?.status === 401 && !originalRequest._retry) {
      if (isRefreshing) {
        return new Promise((resolve, reject) => {
          failedQueue.push({ resolve, reject });
        })
          .then((token) => {
            if (originalRequest.headers) originalRequest.headers.Authorization = `Bearer ${token}`;
            return api(originalRequest);
          })
          .catch((err) => Promise.reject(err));
      }

      originalRequest._retry = true;
      isRefreshing = true;

      try {
        const refreshToken = localStorage.getItem('refresh_token');
        if (!refreshToken) throw new Error('No refresh token');

        const response = await axios.post(`${API_URL}/api/v1/auth/refresh`, {
          refresh_token: refreshToken,
        });

        const { access_token, refresh_token: newRefreshToken } = response.data;
        localStorage.setItem('access_token', access_token);
        localStorage.setItem('refresh_token', newRefreshToken);

        if (originalRequest.headers) originalRequest.headers.Authorization = `Bearer ${access_token}`;
        processQueue(null, access_token);
        return api(originalRequest);
      } catch (err) {
        processQueue(err, null);
        if (typeof window !== 'undefined') {
          localStorage.removeItem('access_token');
          localStorage.removeItem('refresh_token');
          localStorage.removeItem('user');
          window.location.href = '/login';
        }
        return Promise.reject(err);
      } finally {
        isRefreshing = false;
      }
    }

    return Promise.reject(error);
  }
);

export const authApi = {
  login: (email: string, password: string) =>
    api.post('/auth/login', { email, password }),

  registerMerchant: (data: {
    email: string;
    password: string;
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
  }) => api.post('/auth/register/merchant', data),

  refresh: (refreshToken: string) =>
    api.post('/auth/refresh', { refresh_token: refreshToken }),

  logout: () => api.post('/auth/logout'),

  changePassword: (oldPassword: string, newPassword: string) =>
    api.post('/auth/change-password', { old_password: oldPassword, new_password: newPassword }),

  forgotPassword: (email: string) =>
    api.post('/auth/forgot-password', { email }),

  resetPassword: (email: string, code: string, newPassword: string) =>
    api.post('/auth/reset-password', { email, code, new_password: newPassword }),

  verifyEmail: (code: string) =>
    api.post('/auth/verify-email', { code }),

  resendVerification: () =>
    api.post('/auth/resend-verification'),

  me: () => api.get('/auth/me'),
};

export const merchantApi = {
  getProfile: () => api.get('/merchant/profile'),
  updateProfile: (data: Record<string, unknown>) => api.put('/merchant/profile', data),
  getShop: () => api.get('/merchant/shop'),
  updateShop: (data: Record<string, unknown>) => api.put('/merchant/shop', data),

  getOrders: (params?: { status?: string; limit?: number; offset?: number }) =>
    api.get('/merchant/orders', { params }),

  getOrder: (id: string) => api.get(`/merchant/orders/${id}`),

  createOrder: (data: {
    payment_type: string;
    delivery_address: string;
    delivery_latitude: number;
    delivery_longitude: number;
    delivery_notes?: string;
    promised_delivery_at: string;
    wallet_amount?: number;
    items: Array<{
      product_id: string;
      unit_id: string;
      quantity: number;
      pieces_quantity: number;
      unit_price: number;
      line_total: number;
      tax_amount: number;
      discount_amount: number;
      applied_offer_id?: string;
    }>;
  }) => api.post('/merchant/orders', data),

  cancelOrder: (id: string, reason: string) =>
    api.post(`/merchant/orders/${id}/cancel`, { reason }),

  reorder: (id: string) => api.post(`/merchant/orders/${id}/reorder`),

  getInvoices: () => api.get('/merchant/invoices'),
  getInvoice: (id: string) => api.get(`/merchant/invoices/${id}`),
  downloadInvoice: (id: string) => api.get(`/merchant/invoices/${id}/download`, { responseType: 'blob' }),

  getStatement: (from?: string, to?: string) =>
    api.get('/merchant/statement', { params: { from, to } }),

  getWallet: () => api.get('/merchant/wallet'),
  getWalletTransactions: () => api.get('/merchant/wallet/transactions'),

  getLoyalty: () => api.get('/merchant/loyalty'),
  getLoyaltyTransactions: () => api.get('/merchant/loyalty/transactions'),
  redeemLoyalty: (points: number, rewardId: string) =>
    api.post('/merchant/loyalty/redeem', { points, reward_id: rewardId }),

  calculateCart: (items: Array<{ product_id: string; unit_id: string; quantity: number }>) =>
    api.post('/merchant/cart/calculate', { items }),
};

export const productApi = {
  getCategories: (params?: { active?: boolean; include_children?: boolean }) =>
    api.get('/products/categories', { params }),

  getCategory: (id: string) => api.get(`/products/categories/${id}`),

  getProducts: (params?: {
    category_id?: string;
    search?: string;
    status?: string;
    limit?: number;
    offset?: number;
    sort_by?: string;
    sort_order?: string;
  }) => api.get('/products', { params }),

  getProduct: (id: string) => api.get(`/products/${id}`),

  searchProducts: (query: string) => api.get('/products/search', { params: { q: query } }),

  getProductUnits: (id: string) => api.get(`/products/${id}/units`),

  getProductPriceTiers: (id: string) => api.get(`/products/${id}/price-tiers`),

  getProductOffers: (id: string) => api.get(`/products/${id}/offers`),

  calculatePrice: (id: string, unitId: string, quantity: number) =>
    api.post(`/products/${id}/price`, { unit_id: unitId, quantity }),
};

export default api;