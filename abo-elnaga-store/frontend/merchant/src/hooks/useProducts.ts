import { useQuery } from '@tanstack/react-query';
import { api } from '@/lib/api';

interface Category {
  id: string;
  name: string;
  name_en: string;
  description?: string;
  image_url?: string;
  icon_name?: string;
  sort_order: number;
  is_active: boolean;
}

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

export function useCategories() {
  return useQuery({
    queryKey: ['categories'],
    queryFn: async () => {
      const res = await api.get('/products/categories', {
        params: { active: true, include_children: false }
      });
      return res.data;
    },
    staleTime: 1000 * 60 * 10, // 10 minutes
  });
}

export function useProducts(categoryId?: string, search?: string) {
  return useQuery({
    queryKey: ['products', categoryId, search],
    queryFn: async () => {
      const res = await api.get('/products', {
        params: {
          category_id: categoryId,
          search,
          status: 'active',
          limit: 100,
          sort_by: 'sort_order',
          sort_order: 'asc',
        }
      });
      return res.data;
    },
    enabled: !search || search.length >= 2,
    staleTime: 1000 * 60 * 5, // 5 minutes
  });
}

export function useProduct(id: string) {
  return useQuery({
    queryKey: ['product', id],
    queryFn: async () => {
      const res = await api.get(`/products/${id}`);
      return res.data;
    },
    enabled: !!id,
    staleTime: 1000 * 60 * 5,
  });
}

export function useProductPrice(productId: string, unitId: string, quantity: number) {
  return useQuery({
    queryKey: ['product-price', productId, unitId, quantity],
    queryFn: async () => {
      const res = await api.post(`/products/${productId}/price`, {
        unit_id: unitId,
        quantity,
      });
      return res.data;
    },
    enabled: !!productId && !!unitId && quantity > 0,
    staleTime: 1000 * 60 * 2,
  });
}