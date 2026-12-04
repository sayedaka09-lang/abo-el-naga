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
  refresh: (refreshToken: string) =>
    api.post('/auth/refresh', { refresh_token: refreshToken }),
  logout: () => api.post('/auth/logout'),
  me: () => api.get('/auth/me'),
};

export const adminApi = {
  getDashboard: () => api.get('/admin/dashboard'),

  getMerchants: (params?: { status?: string; limit?: number; offset?: number }) =>
    api.get('/admin/merchants', { params }),
  getMerchant: (id: string) => api.get(`/admin/merchants/${id}`),
  updateMerchant: (id: string, data: Record<string, unknown>) => api.put(`/admin/merchants/${id}`, data),
  updateMerchantStatus: (id: string, status: string) =>
    api.patch(`/admin/merchants/${id}/status`, { status }),
  updateCreditLimit: (id: string, creditLimit: number) =>
    api.patch(`/admin/merchants/${id}/credit-limit`, { credit_limit: creditLimit }),
  updatePaymentTerms: (id: string, days: number) =>
    api.patch(`/admin/merchants/${id}/payment-terms`, { payment_terms_days: days }),
  getMerchantCredit: (id: string) => api.get(`/admin/merchants/${id}/credit`),

  getOrders: (params?: { status?: string; merchant_id?: string; driver_id?: string; limit?: number; offset?: number }) =>
    api.get('/admin/orders', { params }),
  getOrder: (id: string) => api.get(`/admin/orders/${id}`),
  updateOrderStatus: (id: string, status: string) =>
    api.patch(`/admin/orders/${id}/status`, { status }),
  assignDriver: (id: string, driverId: string) =>
    api.post(`/admin/orders/${id}/assign-driver`, { driver_id: driverId }),
  printOrder: (id: string) => api.get(`/admin/orders/${id}/print`),

  getDrivers: (params?: { status?: string; limit?: number; offset?: number }) =>
    api.get('/admin/drivers', { params }),
  getDriver: (id: string) => api.get(`/admin/drivers/${id}`),
  updateDriver: (id: string, data: Record<string, unknown>) => api.put(`/admin/drivers/${id}`, data),
  updateDriverStatus: (id: string, status: string) =>
    api.patch(`/admin/drivers/${id}/status`, { status }),

  getProducts: (params?: { category_id?: string; search?: string; status?: string; limit?: number; offset?: number }) =>
    api.get('/admin/products', { params }),
  getProduct: (id: string) => api.get(`/admin/products/${id}`),
  createProduct: (data: Record<string, unknown>) => api.post('/admin/products', data),
  updateProduct: (id: string, data: Record<string, unknown>) => api.put(`/admin/products/${id}`, data),
  deleteProduct: (id: string) => api.delete(`/admin/products/${id}`),
  uploadPrices: (file: File) => {
    const formData = new FormData();
    formData.append('file', file);
    return api.post('/admin/products/upload-prices', formData, {
      headers: { 'Content-Type': 'multipart/form-data' },
    });
  },

  getInventory: (warehouseId?: string) => api.get('/admin/inventory', { params: { warehouse_id: warehouseId } }),
  getLowStock: (warehouseId?: string) => api.get('/admin/inventory/low-stock', { params: { warehouse_id: warehouseId } }),
  getExpiry: (days?: number) => api.get('/admin/inventory/expiry', { params: { days } }),

  createDispatchNote: (data: Record<string, unknown>) => api.post('/admin/dispatch-notes', data),
  getDispatchNotes: (params?: { status?: string; limit?: number; offset?: number }) =>
    api.get('/admin/dispatch-notes', { params }),

  getSettlements: (params?: { status?: string; limit?: number }) =>
    api.get('/admin/settlements', { params }),
  getSettlement: (id: string) => api.get(`/admin/settlements/${id}`),
  approveSettlement: (id: string) => api.post(`/admin/settlements/${id}/approve`),
  rejectSettlement: (id: string, reason: string) =>
    api.post(`/admin/settlements/${id}/reject`, { reason }),
  getDailySettlement: (date: string) => api.get(`/admin/settlements/daily/${date}`),
  getDiscrepancies: (date?: string) => api.get('/admin/settlements/discrepancies', { params: { date } }),

  getSalesReport: (params?: { from?: string; to?: string; group_by?: string }) =>
    api.get('/admin/reports/sales', { params }),
  getTopProducts: (params?: { from?: string; to?: string; limit?: number; sort_by?: string }) =>
    api.get('/admin/reports/top-products', { params }),
  getDriverPerformance: (params?: { from?: string; to?: string }) =>
    api.get('/admin/reports/driver-performance', { params }),
  getAgingReport: () => api.get('/admin/reports/aging'),
  getCashFlow: (params?: { from?: string; to?: string }) =>
    api.get('/admin/reports/cash-flow', { params }),
  getTaxReport: (params?: { from?: string; to?: string }) =>
    api.get('/admin/reports/tax', { params }),

  getRegions: () => api.get('/admin/regions'),
  createRegion: (data: Record<string, unknown>) => api.post('/admin/regions', data),
  updateRegion: (id: string, data: Record<string, unknown>) => api.put(`/admin/regions/${id}`, data),
};

export default api;