'use client';

import { formatCurrency, formatNumber } from '@/lib/utils';
import { cn } from '@/lib/utils';
import { AlertTriangle, AlertCircle, CheckCircle, Users } from 'lucide-react';

interface AgingReportProps {
  data: Array<{
    merchant_id: string;
    shop_name: string;
    current_balance: number;
    credit_limit: number;
    overdue_1_30: number;
    overdue_31_60: number;
    overdue_61_90: number;
    overdue_90_plus: number;
    status: string;
  }>;
}

export function AgingReport({ data }: AgingReportProps) {
  const totalOverdue = data.reduce((sum, m) => sum + m.overdue_1_30 + m.overdue_31_60 + m.overdue_61_90 + m.overdue_90_plus, 0);
  const blockedCount = data.filter(m => m.status === 'blocked').length;
  const overdueCount = data.filter(m => m.status === 'overdue').length;

  return (
    <div className="card">
      <div className="p-4 border-b border-navy-200 flex items-center justify-between">
        <h3 className="text-lg font-semibold text-navy-900 flex items-center gap-2">
          <Users className="w-5 h-5 text-primary-600" />
          تقرير أعمار المديونيات
        </h3>
        <div className="flex items-center gap-4 text-sm">
          <span className="text-red-600 font-medium">إجمالي المتأخر: {formatCurrency(totalOverdue)}</span>
          <span className="badge-danger">{blockedCount} محظور</span>
          <span className="badge-warning">{overdueCount} متأخر</span>
        </div>
      </div>
      <div className="overflow-x-auto">
        <table className="w-full">
          <thead className="bg-navy-50">
            <tr>
              <th className="px-4 py-3 text-right font-medium text-navy-700">التاجر</th>
              <th className="px-4 py-3 text-right font-medium text-navy-700">حد الائتمان</th>
              <th className="px-4 py-3 text-right font-medium text-navy-700">الرصيد الحالي</th>
              <th className="px-4 py-3 text-right font-medium text-navy-700">1-30 يوم</th>
              <th className="px-4 py-3 text-right font-medium text-navy-700">31-60 يوم</th>
              <th className="px-4 py-3 text-right font-medium text-navy-700">61-90 يوم</th>
              <th className="px-4 py-3 text-right font-medium text-navy-700">90+ يوم</th>
              <th className="px-4 py-3 text-right font-medium text-navy-700">الحالة</th>
            </tr>
          </thead>
          <tbody>
            {data.length === 0 ? (
              <tr>
                <td colSpan={8} className="px-4 py-12 text-center text-navy-500">
                  لا توجد بيانات متاحة
                </td>
              </tr>
            ) : (
              data.map((merchant) => (
                <tr key={merchant.merchant_id} className="border-t border-navy-100 hover:bg-navy-50">
                  <td className="px-4 py-3">
                    <div className="flex items-center gap-2">
                      <div className="w-8 h-8 rounded-full bg-primary-100 flex items-center justify-center text-primary-600 text-sm font-medium">
                        {merchant.shop_name.charAt(0)}
                      </div>
                      <span className="text-navy-900 font-medium">{merchant.shop_name}</span>
                    </div>
                  </td>
                  <td className="px-4 py-3 text-navy-600">{formatCurrency(merchant.credit_limit)}</td>
                  <td className="px-4 py-3 text-navy-900 font-medium">{formatCurrency(merchant.current_balance)}</td>
                  <td className="px-4 py-3">{merchant.overdue_1_30 > 0 ? formatCurrency(merchant.overdue_1_30) : '-'}</td>
                  <td className="px-4 py-3">{merchant.overdue_31_60 > 0 ? formatCurrency(merchant.overdue_31_60) : '-'}</td>
                  <td className="px-4 py-3">{merchant.overdue_61_90 > 0 ? formatCurrency(merchant.overdue_61_90) : '-'}</td>
                  <td className="px-4 py-3">{merchant.overdue_90_plus > 0 ? formatCurrency(merchant.overdue_90_plus) : '-'}</td>
                  <td className="px-4 py-3">
                    <span className={cn(
                      'badge',
                      merchant.status === 'blocked' ? 'bg-red-100 text-red-800' :
                      merchant.status === 'overdue' ? 'bg-yellow-100 text-yellow-800' :
                      'bg-green-100 text-green-800'
                    )}>
                      {merchant.status === 'blocked' ? (
                        <>
                          <AlertCircle className="w-3 h-3 ml-1" />
                          محظور
                        </>
                      ) : merchant.status === 'overdue' ? (
                        <>
                          <AlertTriangle className="w-3 h-3 ml-1" />
                          متأخر
                        </>
                      ) : (
                        <>
                          <CheckCircle className="w-3 h-3 ml-1" />
                          منتظم
                        </>
                      )}
                    </span>
                  </td>
                </tr>
              ))
            )}
          </tbody>
        </table>
      </div>
      {data.length > 0 && (
        <div className="p-4 bg-navy-50 border-t border-navy-200 flex flex-wrap gap-2">
          <button className="btn-danger text-sm" disabled={blockedCount === 0}>
            <AlertCircle className="w-4 h-4" />
            حظر {blockedCount} تاجر متخلف
          </button>
          <button className="btn-warning text-sm" disabled={overdueCount === 0}>
            <AlertTriangle className="w-4 h-4" />
            إرسال تنبيهات لـ {overdueCount} تاجر متأخر
          </button>
          <button className="btn-secondary text-sm">
            تصدير التقرير (Excel)
          </button>
        </div>
      )}
    </div>
  );
}