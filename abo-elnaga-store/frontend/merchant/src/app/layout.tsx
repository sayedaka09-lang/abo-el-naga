import type { Metadata } from 'next';
import { Inter, Tajawal } from 'next/font/google';
import './globals.css';
import { Providers } from './providers';

const inter = Inter({
  subsets: ['latin'],
  variable: '--font-inter',
});

const tajawal = Tajawal({
  subsets: ['arabic'],
  weight: ['300', '400', '500', '700', '800'],
  variable: '--font-tajawal',
});

export const metadata: Metadata = {
  title: 'متجر أبو النجا - بوابة التاجر',
  description: 'نظام إدارة التوزيع بالجملة - أبو النجا',
  keywords: ['تجارة جملة', 'توزيع', 'إدارة مخزون', 'طلبات', 'مبيعات'],
  authors: [{ name: 'Abo Elnaga Store' }],
  creator: 'Abo Elnaga Store',
  publisher: 'Abo Elnaga Store',
  formatDetection: {
    telephone: false,
  },
  metadataBase: new URL('https://merchant.aboelnaga.com'),
  openGraph: {
    type: 'website',
    locale: 'ar_EG',
    url: 'https://merchant.aboelnaga.com',
    siteName: 'Abo Elnaga Store',
    title: 'متجر أبو النجا - بوابة التاجر',
    description: 'نظام إدارة التوزيع بالجملة',
    images: [
      {
        url: '/logo.png',
        width: 1200,
        height: 630,
        alt: 'Abo Elnaga Store',
      },
    ],
  },
  twitter: {
    card: 'summary_large_image',
    title: 'متجر أبو النجا - بوابة التاجر',
    description: 'نظام إدارة التوزيع بالجملة',
    images: ['/logo.png'],
  },
  robots: {
    index: false,
    follow: false,
  },
  manifest: '/manifest.json',
  appleWebApp: {
    capable: true,
    statusBarStyle: 'default',
    title: 'أبو النجا',
  },
};

export default function RootLayout({
  children,
}: {
  children: React.ReactNode;
}) {
  return (
    <html lang="ar" dir="rtl" className={`${inter.variable} ${tajawal.variable} antialiased`}>
      <head>
        <link rel="preconnect" href="https://fonts.googleapis.com" />
        <link rel="preconnect" href="https://fonts.gstatic.com" crossOrigin="anonymous" />
        <link rel="manifest" href="/manifest.json" />
        <link rel="apple-touch-icon" href="/icon-192.png" />
        <meta name="theme-color" content="#ea580c" />
        <meta name="viewport" content="width=device-width, initial-scale=1, maximum-scale=1, user-scalable=no" />
      </head>
      <body className="min-h-screen bg-navy-50 font-arabic">
        <Providers>{children}</Providers>
      </body>
    </html>
  );
}