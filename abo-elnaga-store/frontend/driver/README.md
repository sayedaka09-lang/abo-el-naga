# Driver Mobile App - Abo Elnaga Store

تطبيق المندوب المحمول - Flutter / React Native

## 📱 Tech Stack Options

### Option 1: Flutter (Recommended)
- **Language**: Dart 3+
- **State**: Riverpod / BLoC
- **Navigation**: GoRouter
- **Offline**: SQLite (sqflite) + Background Sync
- **Maps**: Google Maps Flutter / Mapbox
- **Camera**: image_picker / mobile_scanner
- **Push**: Firebase Messaging
- **Build**: `flutter build apk --release` / `flutter build ios --release`

### Option 2: React Native (Expo)
- **Language**: TypeScript
- **State**: Zustand + React Query
- **Navigation**: Expo Router
- **Offline**: SQLite (expo-sqlite) + Background Sync
- **Maps**: react-native-maps + Google Maps
- **Camera**: expo-camera / expo-barcode-scanner
- **Push**: expo-notifications
- **Build**: `eas build --platform android/ios`

## 🏗️ Project Structure (Flutter)

```
driver_app/
├── lib/
│   ├── main.dart
│   ├── core/
│   │   ├── constants/
│   │   ├── theme/
│   │   ├── router/
│   │   ├── services/
│   │   │   ├── api_service.dart
│   │   │   ├── auth_service.dart
│   │   │   ├── storage_service.dart
│   │   │   ├── sync_service.dart
│   │   │   ├── location_service.dart
│   │   │   └── notification_service.dart
│   │   ├── utils/
│   │   └── widgets/
│   ├── features/
│   │   ├── auth/
│   │   ├── dashboard/
│   │   ├── orders/
│   │   ├── delivery/
│   │   ├── collections/
│   │   ├── expenses/
│   │   ├── settlement/
│   │   └── profile/
│   └── shared/
│       ├── models/
│       └── providers/
├── assets/
│   ├── images/
│   └── fonts/
├── android/
├── ios/
├── pubspec.yaml
└── README.md
```

## 🔐 Authentication Flow

```
App Launch
    ↓
Check Stored Tokens
    ↓
Valid? ──No──→ Login Screen (Phone + OTP)
    ↓ Yes
Load Driver Profile
    ↓
Main Dashboard
```

## 📦 Offline-First Architecture

### Local Database (SQLite)
```sql
-- Orders assigned to driver
CREATE TABLE local_orders (
    id TEXT PRIMARY KEY,
    order_number TEXT,
    merchant_name TEXT,
    address TEXT,
    latitude REAL,
    longitude REAL,
    status TEXT,
    items_json TEXT,
    total_amount INTEGER,
    due_amount INTEGER,
    promised_delivery_at INTEGER,
    synced_at INTEGER
);

-- Pending actions queue
CREATE TABLE sync_queue (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    action_type TEXT, -- 'deliver', 'return', 'collect', 'expense'
    payload_json TEXT,
    created_at INTEGER,
    retries INTEGER DEFAULT 0
);

-- Driver location cache
CREATE TABLE location_log (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    latitude REAL,
    longitude REAL,
    accuracy REAL,
    timestamp INTEGER,
    synced INTEGER DEFAULT 0
);
```

### Sync Strategy
1. **Immediate**: Delivery proof, collections → queue for instant sync when online
2. **Batched**: Location updates → batch every 30 seconds
3. **Periodic**: Full sync every 5 minutes when online
4. **Conflict Resolution**: Server wins for orders; local wins for location logs

## 🎯 Core Features

### 1. Dashboard (الشاشة الرئيسية)
- Today's orders count (pending/completed)
- Cash to collect vs collected
- Cash on hand vs float
- Quick actions: Start shift, View orders, Scan barcode

### 2. Orders List (طلبات اليوم)
- Filter: All / Pending / Out for Delivery / Completed
- Sort: By route sequence / Time / Distance
- Pull-to-refresh
- Offline indicator

### 3. Order Detail (تفاصيل الطلب)
- Customer info (name, phone, address)
- Items with quantities & prices
- Payment type & due amount
- Actions: Start Delivery, Call Customer, Navigate

### 4. Delivery Flow (التسليم)
```
Out for Delivery
    ↓
Arrive at Location (GPS verify)
    ↓
Select Items to Deliver (adjust quantities)
    ↓
Record Proof:
  - Signature (canvas)
  - OTP (SMS to merchant)
  - Photo (products at doorstep)
  - Barcode scan
    ↓
Record Collection (Cash/Partial/Debt)
    ↓
Submit → Sync to Server
```

### 5. Returns (المرتجعات)
- Select items to return
- Reason: Damaged / Wrong Item / Customer Refused / Expired
- Photo evidence
- Auto-adjusts order total

### 6. Collections (التحصيلات)
- Cash collection recording
- Partial payment support
- Debt collection from previous orders
- Receipt generation (PDF)

### 7. Expenses (المصروفات)
- Categories: Fuel, Parking, Tolls, Food, Other
- Amount + Description
- Receipt photo upload
- Link to settlement

### 8. End-of-Day Settlement (إقفال اليوم)
```
Opening Float: 5000 EGP
+ Cash Collections: 15000 EGP
+ Credit Collections: 3000 EGP
- Returns Value: 500 EGP
- Approved Expenses: 200 EGP
─────────────────────
Expected Cash: 22300 EGP
Actual Cash: [INPUT] 22100 EGP
─────────────────────
Discrepancy: -200 EGP (Shortage)
```

### 9. Route Optimization (تحسين خط السير)
- Google Routes API integration
- Nearest Neighbor + 2-opt algorithm fallback
- Re-optimize on order changes
- Display on map with turn-by-turn

## 🔔 Push Notifications

| Event | Priority | Action |
|-------|----------|--------|
| New order assigned | High | Open order |
| Order cancelled | High | Refresh list |
| Route changed | Medium | View map |
| Shift reminder | Medium | Start shift |
| Settlement due | High | Complete settlement |

## 🛠️ Development Setup

### Flutter
```bash
# Install Flutter SDK
# https://docs.flutter.dev/get-started/install

# Create project
flutter create --org com.aboelnaga --platforms android,ios driver_app

# Add dependencies
flutter pub add dio riverpod go_router sqflite \
  google_maps_flutter image_picker mobile_scanner \
  firebase_messaging flutter_local_notifications \
  signature freezed_annotation json_annotation

flutter pub add --dev build_runner freezed json_serializable

# Generate code
flutter pub run build_runner build --delete-conflicting-outputs

# Run
flutter run
```

### React Native (Expo)
```bash
# Create project
npx create-expo-app driver-app --template typescript

# Add dependencies
expo install expo-router expo-secure-store expo-sqlite \
  expo-location expo-camera expo-barcode-scanner \
  expo-notifications expo-background-fetch \
  react-native-maps react-native-gesture-handler \
  @tanstack/react-query zustand axios

# Development
npx expo start
```

## 📱 Build & Release

### Android (Flutter)
```bash
# Release APK
flutter build apk --release --split-per-abi

# App Bundle (Play Store)
flutter build appbundle --release

# Output: build/app/outputs/bundle/release/app-release.aab
```

### iOS (Flutter)
```bash
# Release
flutter build ios --release

# Archive in Xcode for App Store
```

### Android (Expo)
```bash
eas build --platform android --profile production
```

### iOS (Expo)
```bash
eas build --platform ios --profile production
```

## 🔧 Configuration

### Environment Variables
```dart
// lib/core/constants/app_config.dart
class AppConfig {
  static const String apiBaseUrl = String.fromEnvironment('API_BASE_URL');
  static const String googleMapsApiKey = String.fromEnvironment('GOOGLE_MAPS_API_KEY');
  static const String firebaseProjectId = String.fromEnvironment('FIREBASE_PROJECT_ID');
  static const bool enableLogging = bool.fromEnvironment('ENABLE_LOGGING');
}
```

```bash
# Build with config
flutter build apk --release \
  --dart-define=API_BASE_URL=https://api.aboelnaga.com \
  --dart-define=GOOGLE_MAPS_API_KEY=your_key \
  --dart-define=FIREBASE_PROJECT_ID=your_project \
  --dart-define=ENABLE_LOGGING=false
```

## 📊 API Integration

### Endpoints Used
```
GET  /api/v1/driver/dashboard
GET  /api/v1/driver/orders/today
GET  /api/v1/driver/orders/assigned
GET  /api/v1/driver/orders/{id}
POST /api/v1/driver/route/optimize
POST /api/v1/driver/orders/{id}/out-for-delivery
POST /api/v1/driver/orders/{id}/deliver
POST /api/v1/driver/orders/{id}/return
POST /api/v1/driver/orders/{id}/collect
GET  /api/v1/driver/collections
POST /api/v1/driver/expenses
GET  /api/v1/driver/expenses
GET  /api/v1/driver/settlement/{date}
POST /api/v1/driver/settlement
POST /api/v1/driver/location
POST /api/v1/driver/shift/start
POST /api/v1/driver/shift/end
```

### Request/Response Models
See `lib/shared/models/` for Dart models matching backend API.

## 🧪 Testing

```bash
# Unit tests
flutter test

# Integration tests
flutter test integration_test/

# Golden tests (UI)
flutter test --update-goldens
```

## 📦 CI/CD

See `.github/workflows/ci-cd.yml` for driver app pipeline.

## 📚 Resources

- [Flutter Documentation](https://docs.flutter.dev/)
- [Drogon C++ Framework](https://drogon.docsforge.com/)
- [Next.js 14 App Router](https://nextjs.org/docs/app)
- [Google Routes API](https://developers.google.com/maps/documentation/routes)
- [Egypt ETA E-Invoicing](https://sdk.invoicing.eta.gov.eg/)