# Abo Elnaga Store - Wholesale Distribution Management System

نظام إدارة التوزيع بالجملة لمتجر أبو النجا - نظام متكامل لإدارة التجار، المندوبين، المخزون، الطلبات، والتحصيلات.

## 🏗️ Architecture Overview

```
┌─────────────────┐     ┌─────────────────┐     ┌─────────────────┐
│  Merchant App   │     │   Admin App     │     │  Driver App     │
│  (Next.js 14)   │     │  (Next.js 14)   │     │  (Flutter/     │
│  PWA Ready      │     │  Dashboard      │     │   React Native) │
└────────┬────────┘     └────────┬────────┘     └────────┬────────┘
         │                       │                       │
         └───────────────────────┼───────────────────────┘
                                 │
                    ┌────────────▼────────────┐
                    │     NGINX Reverse       │
                    │      Proxy (SSL)        │
                    └────────────┬────────────┘
                                 │
                    ┌────────────▼────────────┐
                    │   C++ Backend (Drogon)  │
                    │   REST API + WebSocket  │
                    └────────────┬────────────┘
                                 │
         ┌───────────────────────┼───────────────────────┐
         │                       │                       │
┌────────▼────────┐    ┌────────▼────────┐    ┌────────▼────────┐
│  PostgreSQL 16  │    │     Redis 7     │    │  External APIs  │
│  (Data + GIS)   │    │ (Cache/Sessions)│    │ (Payments/SMS)  │
└─────────────────┘    └─────────────────┘    └─────────────────┘
```

## 🚀 Tech Stack

### Backend (Core)
- **Language**: C++20 with Drogon Framework
- **Database**: PostgreSQL 16 with PostGIS
- **Cache**: Redis 7
- **Auth**: JWT (HS256) with Refresh Tokens
- **API**: RESTful with OpenAPI/Swagger

### Frontend
- **Merchant Portal**: Next.js 14 (App Router) + TypeScript + Tailwind CSS
- **Admin Dashboard**: Next.js 14 + TypeScript + Tailwind CSS
- **Driver App**: Flutter / React Native (planned)
- **State**: Zustand + TanStack Query
- **PWA**: Service Worker + Web App Manifest

### Infrastructure
- **Containerization**: Docker + Docker Compose
- **Reverse Proxy**: Nginx with SSL/TLS
- **CI/CD**: GitHub Actions
- **Monitoring**: Prometheus + Grafana (planned)

## 📋 Features

### 🏪 Merchant Portal (التاجر)
- ✅ **Product Catalog**: Categories, search, barcode scan, tiered pricing
- ✅ **Smart Cart**: Min order validation, offers (Buy X Get Y, cashback), real-time pricing
- ✅ **Orders**: Create, track, reorder, cancel, invoices download
- ✅ **Wallet**: Store credit, cashback, transaction history
- ✅ **Loyalty**: Points earning/redemption, expiry tracking
- ✅ **Account Statement**: Credit sales, due dates, aging report
- ✅ **PWA**: Offline-capable, installable, push notifications

### 🎛️ Admin Dashboard (الإدارة)
- ✅ **Real-time Dashboard**: Revenue, orders, merchants, drivers, stock alerts
- ✅ **Merchant Management**: CRUD, credit limits, payment terms, status control
- ✅ **Order Management**: Review, assign drivers, print, status updates
- ✅ **Driver Management**: CRUD, status, location tracking
- ✅ **Product/Inventory**: CRUD, price tiers, offers, Excel price upload
- ✅ **Warehouse Ops**: Stock levels, movements, purchase orders, dispatch notes
- ✅ **Daily Settlements**: Driver cash reconciliation, discrepancy handling
- ✅ **Reports**: Sales, top products, driver performance, aging, cash flow, tax
- ✅ **Regions/Geofencing**: Delivery zones, min orders, schedules

### 🚚 Driver Operations (المندوب) - Planned
- 📱 **Route Optimization**: Google Routes API, nearest neighbor + 2-opt
- 📦 **Delivery Management**: Partial delivery, returns, proof (signature/OTP/photo)
- 💰 **Collections**: Cash, partial, debt collection at doorstep
- 📋 **End-of-Day Settlement**: Cash reconciliation, expenses, discrepancy
- 📍 **Real-time Tracking**: Location updates, shift management

## 🗄️ Database Schema

Key tables:
- **users** - Authentication & roles
- **merchants** - Trader profiles, credit limits, balances
- **drivers** - Driver profiles, vehicles, shifts
- **products** - Catalog with units, price tiers, offers
- **orders** - Full lifecycle with items, payments, delivery
- **invoices** - E-invoice compliant
- **inventory_stock** - Multi-warehouse, reservations
- **wallets/transactions** - Store credit & cashback
- **loyalty** - Programs, points, transactions
- **driver_settlements** - Daily cash reconciliation
- **regions** - Geofencing with PostGIS polygons

## 🛠️ Quick Start

### Prerequisites
- Docker 24+ & Docker Compose 2+
- 4GB+ RAM, 20GB+ disk
- Domain with SSL (for production)

### Development
```bash
# Clone and configure
git clone <repo>
cd abo-elnaga-store
cp .env.example .env
# Edit .env with your values

# Start all services
docker-compose up -d

# View logs
docker-compose logs -f backend
```

### Access Points
- **Merchant App**: http://localhost:3000
- **Admin Dashboard**: http://localhost:3001
- **API Backend**: http://localhost:8080
- **API Docs**: http://localhost:8080/swagger
- **Health Check**: http://localhost:8080/health

### Production Deployment
```bash
# 1. Prepare server
# - Ubuntu 22.04 LTS
# - Docker installed
# - Domain pointing to server
# - SSL certificates (Let's Encrypt)

# 2. Configure environment
cp .env.example .env.production
# Fill all production values

# 3. Deploy
docker-compose -f docker-compose.yml -f docker-compose.prod.yml up -d

# 4. Run migrations
docker-compose exec backend ./abo_elnaga_backend --run-migrations

# 5. Setup SSL (Let's Encrypt)
certbot --nginx -d merchant.aboelnaga.com -d admin.aboelnaga.com -d api.aboelnaga.com
```

## 📁 Project Structure

```
abo-elnaga-store/
├── backend/                    # C++ Drogon Backend
│   ├── src/
│   │   ├── controllers/        # API Controllers
│   │   ├── services/           # Business Logic
│   │   ├── models/             # ORM Models
│   │   ├── plugins/            # Drogon Plugins
│   │   ├── filters/            # HTTP Filters
│   │   └── utils/              # Utilities
│   ├── migrations/             # SQL Migrations
│   ├── CMakeLists.txt
│   ├── config.json
│   └── Dockerfile
├── frontend/
│   ├── merchant/               # Merchant Portal (Next.js)
│   │   ├── src/
│   │   │   ├── app/            # App Router Pages
│   │   │   ├── components/     # React Components
│   │   │   ├── hooks/          # Custom Hooks
│   │   │   ├── lib/            # API, Store, Utils
│   │   │   └── types/          # TypeScript Types
│   │   ├── Dockerfile
│   │   └── package.json
│   └── admin/                  # Admin Dashboard (Next.js)
│       ├── src/
│       │   ├── app/
│       │   ├── components/
│       │   └── lib/
│       └── Dockerfile
├── nginx/                      # Nginx Configuration
│   ├── nginx.conf
│   ├── conf.d/
│   └── ssl/
├── docker-compose.yml
├── .env.example
└── README.md
```

## 🔧 Configuration

### Backend (config.json)
```json
{
  "server": { "port": 8080, "threads": 0 },
  "database": { "host": "postgres", "pool_size": 20 },
  "redis": { "host": "redis", "pool_size": 10 },
  "jwt": { "secret": "...", "access_token_expiry_hours": 24 },
  "cors": { "allowed_origins": ["https://merchant.aboelnaga.com", "https://admin.aboelnaga.com"] }
}
```

### Environment Variables
See `.env.example` for all required variables.

## 🧪 Testing

```bash
# Backend tests
cd backend/build && ctest --output-on-failure

# Frontend tests
cd frontend/merchant && npm test
cd frontend/admin && npm test

# E2E tests
npm run test:e2e
```

## 📊 API Documentation

Swagger UI available at `/swagger` when running.

Key endpoints:
- `POST /api/v1/auth/login` - Login
- `POST /api/v1/auth/register/merchant` - Merchant registration
- `GET /api/v1/products` - List products
- `POST /api/v1/merchant/orders` - Create order
- `GET /api/v1/admin/dashboard` - Admin stats
- `POST /api/v1/driver/orders/{id}/deliver` - Record delivery

## 🇪🇬 Egypt-Specific Features

- **E-Invoicing (ETA)**: Compliant with Egyptian Tax Authority
- **Payment Gateways**: Fawry, Paymob integration ready
- **SMS OTP**: Twilio/Unifonic for phone verification
- **Arabic RTL**: Full RTL support with Tajawal font
- **Currency**: EGP with proper formatting
- **Geofencing**: Egyptian governorates/cities
- **Tax**: 14% VAT configurable
- **Data Residency**: PostgreSQL on local/EU servers

## 🔒 Security

- JWT with short expiry + refresh tokens
- bcrypt password hashing (cost 12)
- Rate limiting (Redis-backed)
- CORS restricted to configured origins
- Helmet-style security headers (Nginx)
- Input validation on all endpoints
- SQL injection prevention (ORM)
- RBAC: Admin, Merchant, Driver roles

## 📈 Monitoring

- Health checks: `/health`, `/ready`
- Structured JSON logging
- Prometheus metrics endpoint (planned)
- Sentry error tracking (configure SENTRY_DSN)

## 🚀 Roadmap

### Phase 1 (Core) ✅
- [x] Backend API + Database
- [x] Merchant Portal (Web)
- [x] Admin Dashboard (Web)
- [x] Auth + RBAC
- [x] Docker deployment

### Phase 2 (Mobile & Advanced)
- [ ] Driver Flutter App
- [ ] Offline sync (SQLite + background sync)
- [ ] Google Maps route optimization
- [ ] Push notifications (Firebase)
- [ ] Barcode scanner (camera)

### Phase 3 (Integrations)
- [ ] Fawry/Paymob payment flow
- [ ] ETA E-Invoicing production
- [ ] SMS OTP (Unifonic/Twilio)
- [ ] Email notifications

### Phase 4 (Analytics)
- [ ] BI Dashboard (Metabase/Superset)
- [ ] Predictive stock alerts
- [ ] Customer churn prediction
- [ ] Sales forecasting

## 📝 License

Proprietary - Abo Elnaga Store. All rights reserved.

## 🤝 Support

For technical support: tech@aboelnaga.com
For business inquiries: business@aboelnaga.com

---

**Built with ❤️ for Egyptian wholesale distribution**