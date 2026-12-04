-- Abo Elnaga Store - Initial Database Schema
-- PostgreSQL 16+ with PostGIS for geofencing

-- Enable extensions
CREATE EXTENSION IF NOT EXISTS "uuid-ossp";
CREATE EXTENSION IF NOT EXISTS "pgcrypto";
CREATE EXTENSION IF NOT EXISTS "postgis";

-- ============================================
-- USERS & AUTHENTICATION
-- ============================================

CREATE TABLE users (
    id UUID PRIMARY KEY DEFAULT uuid_generate_v4(),
    email VARCHAR(255) UNIQUE NOT NULL,
    password_hash VARCHAR(255) NOT NULL,
    role VARCHAR(20) NOT NULL CHECK (role IN ('admin', 'merchant', 'driver')),
    merchant_id UUID,
    full_name VARCHAR(255),
    phone VARCHAR(20),
    is_active BOOLEAN DEFAULT true,
    is_verified BOOLEAN DEFAULT false,
    avatar_url VARCHAR(500),
    last_login_at TIMESTAMPTZ,
    created_at TIMESTAMPTZ DEFAULT NOW(),
    updated_at TIMESTAMPTZ DEFAULT NOW()
);

CREATE INDEX idx_users_email ON users(email);
CREATE INDEX idx_users_role ON users(role);
CREATE INDEX idx_users_merchant_id ON users(merchant_id);

-- ============================================
-- MERCHANTS (التجار)
-- ============================================

CREATE TABLE merchants (
    id UUID PRIMARY KEY DEFAULT uuid_generate_v4(),
    user_id UUID UNIQUE NOT NULL REFERENCES users(id) ON DELETE CASCADE,
    shop_name VARCHAR(255) NOT NULL,
    shop_name_en VARCHAR(255),
    commercial_register VARCHAR(20) UNIQUE NOT NULL,
    tax_number VARCHAR(20) UNIQUE NOT NULL,
    address TEXT NOT NULL,
    area VARCHAR(100),
    city VARCHAR(100),
    latitude DECIMAL(10, 8),
    longitude DECIMAL(11, 8),
    region_id UUID,
    contact_person VARCHAR(255),
    contact_phone VARCHAR(20),
    contact_email VARCHAR(255),
    credit_limit INTEGER DEFAULT 0,
    payment_terms_days INTEGER DEFAULT 14,
    current_balance INTEGER DEFAULT 0,
    status VARCHAR(30) DEFAULT 'pending_verification' CHECK (status IN ('active', 'suspended', 'blocked', 'pending_verification')),
    min_order_value INTEGER DEFAULT 0,
    notes TEXT,
    verified_at TIMESTAMPTZ,
    created_at TIMESTAMPTZ DEFAULT NOW(),
    updated_at TIMESTAMPTZ DEFAULT NOW()
);

CREATE INDEX idx_merchants_user_id ON merchants(user_id);
CREATE INDEX idx_merchants_region_id ON merchants(region_id);
CREATE INDEX idx_merchants_status ON merchants(status);

-- ============================================
-- DRIVERS (المندوبين)
-- ============================================

CREATE TABLE drivers (
    id UUID PRIMARY KEY DEFAULT uuid_generate_v4(),
    user_id UUID UNIQUE NOT NULL REFERENCES users(id) ON DELETE CASCADE,
    employee_number VARCHAR(50) UNIQUE,
    full_name VARCHAR(255) NOT NULL,
    phone VARCHAR(20),
    national_id VARCHAR(14),
    license_number VARCHAR(50),
    license_expiry DATE,
    vehicle_type VARCHAR(20) CHECK (vehicle_type IN ('motorcycle', 'van', 'truck')),
    vehicle_plate VARCHAR(20),
    vehicle_model VARCHAR(100),
    capacity_kg INTEGER,
    capacity_volume INTEGER,
    status VARCHAR(20) DEFAULT 'active' CHECK (status IN ('active', 'inactive', 'on_leave', 'suspended')),
    region_id UUID,
    current_latitude DECIMAL(10, 8),
    current_longitude DECIMAL(11, 8),
    last_location_update TIMESTAMPTZ,
    cash_on_hand INTEGER DEFAULT 0,
    float_amount INTEGER DEFAULT 0,
    shift_start_at TIMESTAMPTZ,
    shift_end_at TIMESTAMPTZ,
    created_at TIMESTAMPTZ DEFAULT NOW(),
    updated_at TIMESTAMPTZ DEFAULT NOW()
);

CREATE INDEX idx_drivers_user_id ON drivers(user_id);
CREATE INDEX idx_drivers_region_id ON drivers(region_id);
CREATE INDEX idx_drivers_status ON drivers(status);

-- ============================================
-- REGIONS (المناطق الجغرافية)
-- ============================================

CREATE TABLE regions (
    id UUID PRIMARY KEY DEFAULT uuid_generate_v4(),
    name VARCHAR(100) NOT NULL,
    name_en VARCHAR(100),
    description TEXT,
    polygon_geojson JSONB,
    min_order_value INTEGER DEFAULT 500,
    delivery_fee INTEGER DEFAULT 0,
    free_delivery_threshold INTEGER DEFAULT 1000,
    delivery_schedule JSONB,
    is_active BOOLEAN DEFAULT true,
    sort_order INTEGER DEFAULT 0,
    created_at TIMESTAMPTZ DEFAULT NOW(),
    updated_at TIMESTAMPTZ DEFAULT NOW()
);

CREATE INDEX idx_regions_is_active ON regions(is_active);

-- ============================================
-- CATEGORIES (الأقسام)
-- ============================================

CREATE TABLE categories (
    id UUID PRIMARY KEY DEFAULT uuid_generate_v4(),
    parent_id UUID REFERENCES categories(id) ON DELETE SET NULL,
    name VARCHAR(100) NOT NULL,
    name_en VARCHAR(100),
    description TEXT,
    image_url VARCHAR(500),
    icon_name VARCHAR(50),
    sort_order INTEGER DEFAULT 0,
    is_active BOOLEAN DEFAULT true,
    created_at TIMESTAMPTZ DEFAULT NOW(),
    updated_at TIMESTAMPTZ DEFAULT NOW()
);

CREATE INDEX idx_categories_parent_id ON categories(parent_id);
CREATE INDEX idx_categories_is_active ON categories(is_active);

-- ============================================
-- PRODUCTS (المنتجات)
-- ============================================

CREATE TABLE products (
    id UUID PRIMARY KEY DEFAULT uuid_generate_v4(),
    category_id UUID REFERENCES categories(id) ON DELETE SET NULL,
    sku VARCHAR(50) UNIQUE,
    barcode VARCHAR(50) UNIQUE,
    name VARCHAR(255) NOT NULL,
    name_en VARCHAR(255),
    description TEXT,
    image_url VARCHAR(500),
    brand VARCHAR(100),
    tax_rate INTEGER DEFAULT 14,
    base_unit_id UUID,
    current_stock INTEGER DEFAULT 0,
    reserved_stock INTEGER DEFAULT 0,
    min_stock_level INTEGER DEFAULT 10,
    max_stock_level INTEGER DEFAULT 1000,
    status VARCHAR(20) DEFAULT 'active' CHECK (status IN ('active', 'inactive', 'discontinued')),
    track_expiry BOOLEAN DEFAULT false,
    sort_order INTEGER DEFAULT 0,
    created_at TIMESTAMPTZ DEFAULT NOW(),
    updated_at TIMESTAMPTZ DEFAULT NOW()
);

CREATE INDEX idx_products_category_id ON products(category_id);
CREATE INDEX idx_products_status ON products(status);
CREATE INDEX idx_products_sku ON products(sku);
CREATE INDEX idx_products_barcode ON products(barcode);

-- ============================================
-- PRODUCT UNITS (وحدات المنتج)
-- ============================================

CREATE TABLE product_units (
    id UUID PRIMARY KEY DEFAULT uuid_generate_v4(),
    product_id UUID NOT NULL REFERENCES products(id) ON DELETE CASCADE,
    name VARCHAR(50) NOT NULL,
    name_en VARCHAR(50),
    pieces_per_unit INTEGER NOT NULL DEFAULT 1,
    base_price INTEGER NOT NULL,
    sort_order INTEGER DEFAULT 0,
    is_active BOOLEAN DEFAULT true,
    created_at TIMESTAMPTZ DEFAULT NOW(),
    updated_at TIMESTAMPTZ DEFAULT NOW()
);

CREATE INDEX idx_product_units_product_id ON product_units(product_id);

-- ============================================
-- PRODUCT PRICE TIERS (الأسعار المتدرجة)
-- ============================================

CREATE TABLE product_price_tiers (
    id UUID PRIMARY KEY DEFAULT uuid_generate_v4(),
    product_id UUID NOT NULL REFERENCES products(id) ON DELETE CASCADE,
    unit_id UUID NOT NULL REFERENCES product_units(id) ON DELETE CASCADE,
    min_quantity INTEGER NOT NULL,
    max_quantity INTEGER DEFAULT 0,
    price_per_unit INTEGER NOT NULL,
    is_active BOOLEAN DEFAULT true,
    created_at TIMESTAMPTZ DEFAULT NOW(),
    updated_at TIMESTAMPTZ DEFAULT NOW()
);

CREATE INDEX idx_product_price_tiers_product_id ON product_price_tiers(product_id);
CREATE INDEX idx_product_price_tiers_unit_id ON product_price_tiers(unit_id);

-- ============================================
-- PRODUCT OFFERS (العروض)
-- ============================================

CREATE TABLE product_offers (
    id UUID PRIMARY KEY DEFAULT uuid_generate_v4(),
    product_id UUID NOT NULL REFERENCES products(id) ON DELETE CASCADE,
    name VARCHAR(100) NOT NULL,
    type VARCHAR(30) NOT NULL CHECK (type IN ('buy_x_get_y', 'cashback', 'discount_percent', 'discount_fixed', 'free_shipping')),
    buy_quantity INTEGER DEFAULT 0,
    get_quantity INTEGER DEFAULT 0,
    discount_value INTEGER DEFAULT 0,
    max_usage_per_order INTEGER DEFAULT 0,
    valid_from TIMESTAMPTZ NOT NULL,
    valid_to TIMESTAMPTZ NOT NULL,
    is_active BOOLEAN DEFAULT true,
    created_at TIMESTAMPTZ DEFAULT NOW(),
    updated_at TIMESTAMPTZ DEFAULT NOW()
);

CREATE INDEX idx_product_offers_product_id ON product_offers(product_id);
CREATE INDEX idx_product_offers_active ON product_offers(is_active, valid_from, valid_to);

-- ============================================
-- ORDERS (الطلبات)
-- ============================================

CREATE TABLE orders (
    id UUID PRIMARY KEY DEFAULT uuid_generate_v4(),
    order_number VARCHAR(30) UNIQUE NOT NULL,
    merchant_id UUID NOT NULL REFERENCES merchants(id) ON DELETE RESTRICT,
    driver_id UUID REFERENCES drivers(id) ON DELETE SET NULL,
    status VARCHAR(30) DEFAULT 'pending' CHECK (status IN ('pending', 'confirmed', 'preparing', 'assigned', 'out_for_delivery', 'delivered', 'partially_delivered', 'cancelled', 'returned')),
    payment_type VARCHAR(20) NOT NULL CHECK (payment_type IN ('cash', 'credit', 'wallet', 'mixed')),
    payment_status VARCHAR(20) DEFAULT 'pending' CHECK (payment_status IN ('pending', 'paid', 'partial', 'refunded', 'failed')),
    subtotal INTEGER NOT NULL,
    tax_amount INTEGER NOT NULL,
    discount_amount INTEGER DEFAULT 0,
    total_amount INTEGER NOT NULL,
    paid_amount INTEGER DEFAULT 0,
    due_amount INTEGER DEFAULT 0,
    wallet_used INTEGER DEFAULT 0,
    cashback_earned INTEGER DEFAULT 0,
    loyalty_points_earned INTEGER DEFAULT 0,
    delivery_address TEXT,
    delivery_latitude DECIMAL(10, 8),
    delivery_longitude DECIMAL(11, 8),
    delivery_notes TEXT,
    promised_delivery_at TIMESTAMPTZ,
    confirmed_at TIMESTAMPTZ,
    assigned_at TIMESTAMPTZ,
    out_for_delivery_at TIMESTAMPTZ,
    delivered_at TIMESTAMPTZ,
    cancelled_at TIMESTAMPTZ,
    cancellation_reason TEXT,
    created_at TIMESTAMPTZ DEFAULT NOW(),
    updated_at TIMESTAMPTZ DEFAULT NOW()
);

CREATE INDEX idx_orders_merchant_id ON orders(merchant_id);
CREATE INDEX idx_orders_driver_id ON orders(driver_id);
CREATE INDEX idx_orders_status ON orders(status);
CREATE INDEX idx_orders_created_at ON orders(created_at);
CREATE INDEX idx_orders_order_number ON orders(order_number);

-- ============================================
-- ORDER ITEMS (بنود الطلب)
-- ============================================

CREATE TABLE order_items (
    id UUID PRIMARY KEY DEFAULT uuid_generate_v4(),
    order_id UUID NOT NULL REFERENCES orders(id) ON DELETE CASCADE,
    product_id UUID NOT NULL REFERENCES products(id) ON DELETE RESTRICT,
    unit_id UUID NOT NULL REFERENCES product_units(id) ON DELETE RESTRICT,
    quantity INTEGER NOT NULL,
    pieces_quantity INTEGER NOT NULL,
    unit_price INTEGER NOT NULL,
    line_total INTEGER NOT NULL,
    tax_amount INTEGER DEFAULT 0,
    discount_amount INTEGER DEFAULT 0,
    applied_offer_id UUID REFERENCES product_offers(id) ON DELETE SET NULL,
    delivered_quantity INTEGER DEFAULT 0,
    returned_quantity INTEGER DEFAULT 0,
    created_at TIMESTAMPTZ DEFAULT NOW(),
    updated_at TIMESTAMPTZ DEFAULT NOW()
);

CREATE INDEX idx_order_items_order_id ON order_items(order_id);
CREATE INDEX idx_order_items_product_id ON order_items(product_id);

-- ============================================
-- INVOICES (الفواتير الضريبية)
-- ============================================

CREATE TABLE invoices (
    id UUID PRIMARY KEY DEFAULT uuid_generate_v4(),
    order_id UUID UNIQUE NOT NULL REFERENCES orders(id) ON DELETE RESTRICT,
    invoice_number VARCHAR(30) UNIQUE NOT NULL,
    uuid UUID UNIQUE NOT NULL DEFAULT uuid_generate_v4(),
    status VARCHAR(20) DEFAULT 'draft' CHECK (status IN ('draft', 'issued', 'cancelled', 'rejected')),
    total_amount INTEGER NOT NULL,
    tax_amount INTEGER NOT NULL,
    einvoice_status VARCHAR(20) DEFAULT 'pending' CHECK (einvoice_status IN ('pending', 'submitted', 'accepted', 'rejected', 'cancelled')),
    einvoice_response JSONB,
    issued_at TIMESTAMPTZ,
    submitted_at TIMESTAMPTZ,
    created_at TIMESTAMPTZ DEFAULT NOW(),
    updated_at TIMESTAMPTZ DEFAULT NOW()
);

CREATE INDEX idx_invoices_order_id ON invoices(order_id);
CREATE INDEX idx_invoices_status ON invoices(status);

-- ============================================
-- WAREHOUSES (المخازن)
-- ============================================

CREATE TABLE warehouses (
    id UUID PRIMARY KEY DEFAULT uuid_generate_v4(),
    name VARCHAR(100) NOT NULL,
    name_en VARCHAR(100),
    address TEXT,
    manager_id UUID REFERENCES users(id) ON DELETE SET NULL,
    phone VARCHAR(20),
    is_main BOOLEAN DEFAULT false,
    is_active BOOLEAN DEFAULT true,
    created_at TIMESTAMPTZ DEFAULT NOW(),
    updated_at TIMESTAMPTZ DEFAULT NOW()
);

-- ============================================
-- INVENTORY STOCK (مخزون الأصناف)
-- ============================================

CREATE TABLE inventory_stock (
    id UUID PRIMARY KEY DEFAULT uuid_generate_v4(),
    warehouse_id UUID NOT NULL REFERENCES warehouses(id) ON DELETE CASCADE,
    product_id UUID NOT NULL REFERENCES products(id) ON DELETE CASCADE,
    unit_id UUID NOT NULL REFERENCES product_units(id) ON DELETE CASCADE,
    quantity_on_hand INTEGER DEFAULT 0,
    quantity_reserved INTEGER DEFAULT 0,
    quantity_incoming INTEGER DEFAULT 0,
    quantity_damaged INTEGER DEFAULT 0,
    reorder_level INTEGER DEFAULT 10,
    max_level INTEGER DEFAULT 1000,
    last_counted_at TIMESTAMPTZ,
    created_at TIMESTAMPTZ DEFAULT NOW(),
    updated_at TIMESTAMPTZ DEFAULT NOW(),
    UNIQUE (warehouse_id, product_id, unit_id)
);

CREATE INDEX idx_inventory_stock_warehouse_id ON inventory_stock(warehouse_id);
CREATE INDEX idx_inventory_stock_product_id ON inventory_stock(product_id);

-- ============================================
-- STOCK MOVEMENTS (حركات المخزون)
-- ============================================

CREATE TABLE stock_movements (
    id UUID PRIMARY KEY DEFAULT uuid_generate_v4(),
    warehouse_id UUID NOT NULL REFERENCES warehouses(id) ON DELETE CASCADE,
    product_id UUID NOT NULL REFERENCES products(id) ON DELETE CASCADE,
    unit_id UUID NOT NULL REFERENCES product_units(id) ON DELETE CASCADE,
    type VARCHAR(20) NOT NULL CHECK (type IN ('in', 'out', 'transfer', 'adjustment', 'return', 'damage', 'expiry')),
    quantity INTEGER NOT NULL,
    unit_cost INTEGER DEFAULT 0,
    reference_type VARCHAR(30),
    reference_id UUID,
    batch_number VARCHAR(50),
    expiry_date TIMESTAMPTZ,
    notes TEXT,
    created_by UUID REFERENCES users(id) ON DELETE SET NULL,
    created_at TIMESTAMPTZ DEFAULT NOW()
);

CREATE INDEX idx_stock_movements_warehouse_id ON stock_movements(warehouse_id);
CREATE INDEX idx_stock_movements_product_id ON stock_movements(product_id);
CREATE INDEX idx_stock_movements_reference ON stock_movements(reference_type, reference_id);
CREATE INDEX idx_stock_movements_created_at ON stock_movements(created_at);

-- ============================================
-- PURCHASE ORDERS (أوامر الشراء)
-- ============================================

CREATE TABLE purchase_orders (
    id UUID PRIMARY KEY DEFAULT uuid_generate_v4(),
    po_number VARCHAR(30) UNIQUE NOT NULL,
    vendor_id UUID,
    warehouse_id UUID NOT NULL REFERENCES warehouses(id) ON DELETE RESTRICT,
    status VARCHAR(20) DEFAULT 'draft' CHECK (status IN ('draft', 'sent', 'confirmed', 'partial_received', 'received', 'cancelled')),
    subtotal INTEGER DEFAULT 0,
    tax_amount INTEGER DEFAULT 0,
    total_amount INTEGER DEFAULT 0,
    expected_date TIMESTAMPTZ,
    ordered_at TIMESTAMPTZ,
    received_at TIMESTAMPTZ,
    notes TEXT,
    created_by UUID REFERENCES users(id) ON DELETE SET NULL,
    created_at TIMESTAMPTZ DEFAULT NOW(),
    updated_at TIMESTAMPTZ DEFAULT NOW()
);

-- ============================================
-- PURCHASE ORDER ITEMS
-- ============================================

CREATE TABLE purchase_order_items (
    id UUID PRIMARY KEY DEFAULT uuid_generate_v4(),
    purchase_order_id UUID NOT NULL REFERENCES purchase_orders(id) ON DELETE CASCADE,
    product_id UUID NOT NULL REFERENCES products(id) ON DELETE RESTRICT,
    unit_id UUID NOT NULL REFERENCES product_units(id) ON DELETE RESTRICT,
    quantity_ordered INTEGER NOT NULL,
    quantity_received INTEGER DEFAULT 0,
    unit_cost INTEGER NOT NULL,
    line_total INTEGER NOT NULL,
    created_at TIMESTAMPTZ DEFAULT NOW(),
    updated_at TIMESTAMPTZ DEFAULT NOW()
);

-- ============================================
-- DISPATCH NOTES (أذون الصرف)
-- ============================================

CREATE TABLE dispatch_notes (
    id UUID PRIMARY KEY DEFAULT uuid_generate_v4(),
    dispatch_number VARCHAR(30) UNIQUE NOT NULL,
    warehouse_id UUID NOT NULL REFERENCES warehouses(id) ON DELETE RESTRICT,
    driver_id UUID REFERENCES drivers(id) ON DELETE SET NULL,
    order_id UUID REFERENCES orders(id) ON DELETE SET NULL,
    status VARCHAR(20) DEFAULT 'draft' CHECK (status IN ('draft', 'confirmed', 'dispatched', 'completed', 'cancelled')),
    dispatched_at TIMESTAMPTZ,
    completed_at TIMESTAMPTZ,
    notes TEXT,
    created_by UUID REFERENCES users(id) ON DELETE SET NULL,
    created_at TIMESTAMPTZ DEFAULT NOW(),
    updated_at TIMESTAMPTZ DEFAULT NOW()
);

-- ============================================
-- DISPATCH NOTE ITEMS
-- ============================================

CREATE TABLE dispatch_note_items (
    id UUID PRIMARY KEY DEFAULT uuid_generate_v4(),
    dispatch_note_id UUID NOT NULL REFERENCES dispatch_notes(id) ON DELETE CASCADE,
    product_id UUID NOT NULL REFERENCES products(id) ON DELETE RESTRICT,
    unit_id UUID NOT NULL REFERENCES product_units(id) ON DELETE RESTRICT,
    quantity_dispatched INTEGER NOT NULL,
    quantity_delivered INTEGER DEFAULT 0,
    quantity_returned INTEGER DEFAULT 0,
    created_at TIMESTAMPTZ DEFAULT NOW(),
    updated_at TIMESTAMPTZ DEFAULT NOW()
);

-- ============================================
-- WALLETS (محافظ التجار)
-- ============================================

CREATE TABLE wallets (
    id UUID PRIMARY KEY DEFAULT uuid_generate_v4(),
    merchant_id UUID UNIQUE NOT NULL REFERENCES merchants(id) ON DELETE CASCADE,
    balance INTEGER DEFAULT 0,
    pending_balance INTEGER DEFAULT 0,
    currency VARCHAR(3) DEFAULT 'EGP',
    last_transaction_at TIMESTAMPTZ,
    created_at TIMESTAMPTZ DEFAULT NOW(),
    updated_at TIMESTAMPTZ DEFAULT NOW()
);

-- ============================================
-- WALLET TRANSACTIONS
-- ============================================

CREATE TABLE wallet_transactions (
    id UUID PRIMARY KEY DEFAULT uuid_generate_v4(),
    wallet_id UUID NOT NULL REFERENCES wallets(id) ON DELETE CASCADE,
    type VARCHAR(20) NOT NULL CHECK (type IN ('credit', 'debit', 'hold', 'release', 'cashback', 'refund')),
    amount INTEGER NOT NULL,
    balance_after INTEGER NOT NULL,
    reference_type VARCHAR(30),
    reference_id UUID,
    description TEXT,
    status VARCHAR(20) DEFAULT 'completed' CHECK (status IN ('pending', 'completed', 'failed', 'cancelled')),
    processed_at TIMESTAMPTZ,
    created_at TIMESTAMPTZ DEFAULT NOW()
);

CREATE INDEX idx_wallet_transactions_wallet_id ON wallet_transactions(wallet_id);
CREATE INDEX idx_wallet_transactions_created_at ON wallet_transactions(created_at);

-- ============================================
-- LOYALTY PROGRAMS
-- ============================================

CREATE TABLE loyalty_programs (
    id UUID PRIMARY KEY DEFAULT uuid_generate_v4(),
    name VARCHAR(100) NOT NULL,
    name_en VARCHAR(100),
    description TEXT,
    points_per_currency_unit INTEGER DEFAULT 1,
    min_points_to_redeem INTEGER DEFAULT 100,
    points_expiry_months INTEGER DEFAULT 12,
    status VARCHAR(20) DEFAULT 'active' CHECK (status IN ('active', 'inactive')),
    valid_from TIMESTAMPTZ NOT NULL,
    valid_to TIMESTAMPTZ NOT NULL,
    created_at TIMESTAMPTZ DEFAULT NOW(),
    updated_at TIMESTAMPTZ DEFAULT NOW()
);

-- ============================================
-- MERCHANT LOYALTY
-- ============================================

CREATE TABLE merchant_loyalty (
    id UUID PRIMARY KEY DEFAULT uuid_generate_v4(),
    merchant_id UUID UNIQUE NOT NULL REFERENCES merchants(id) ON DELETE CASCADE,
    program_id UUID NOT NULL REFERENCES loyalty_programs(id) ON DELETE RESTRICT,
    current_points INTEGER DEFAULT 0,
    lifetime_points_earned INTEGER DEFAULT 0,
    lifetime_points_redeemed INTEGER DEFAULT 0,
    last_activity_at TIMESTAMPTZ,
    created_at TIMESTAMPTZ DEFAULT NOW(),
    updated_at TIMESTAMPTZ DEFAULT NOW()
);

-- ============================================
-- LOYALTY TRANSACTIONS
-- ============================================

CREATE TABLE loyalty_transactions (
    id UUID PRIMARY KEY DEFAULT uuid_generate_v4(),
    merchant_id UUID NOT NULL REFERENCES merchants(id) ON DELETE CASCADE,
    program_id UUID NOT NULL REFERENCES loyalty_programs(id) ON DELETE RESTRICT,
    type VARCHAR(20) NOT NULL CHECK (type IN ('earn', 'redeem', 'expire', 'adjust', 'bonus')),
    points INTEGER NOT NULL,
    balance_after INTEGER NOT NULL,
    reference_type VARCHAR(30),
    reference_id UUID,
    description TEXT,
    expires_at TIMESTAMPTZ,
    created_at TIMESTAMPTZ DEFAULT NOW()
);

CREATE INDEX idx_loyalty_transactions_merchant_id ON loyalty_transactions(merchant_id);

-- ============================================
-- DRIVER SETTLEMENTS (إقفالات المندوبين)
-- ============================================

CREATE TABLE driver_settlements (
    id UUID PRIMARY KEY DEFAULT uuid_generate_v4(),
    driver_id UUID NOT NULL REFERENCES drivers(id) ON DELETE RESTRICT,
    date DATE NOT NULL,
    opening_float INTEGER DEFAULT 0,
    total_sales INTEGER DEFAULT 0,
    cash_collections INTEGER DEFAULT 0,
    credit_collections INTEGER DEFAULT 0,
    returns_value INTEGER DEFAULT 0,
    expenses INTEGER DEFAULT 0,
    expected_cash INTEGER DEFAULT 0,
    actual_cash INTEGER DEFAULT 0,
    discrepancy INTEGER DEFAULT 0,
    status VARCHAR(20) DEFAULT 'pending' CHECK (status IN ('pending', 'approved', 'disputed')),
    notes TEXT,
    settled_at TIMESTAMPTZ,
    approved_at TIMESTAMPTZ,
    approved_by UUID REFERENCES users(id) ON DELETE SET NULL,
    created_at TIMESTAMPTZ DEFAULT NOW(),
    updated_at TIMESTAMPTZ DEFAULT NOW(),
    UNIQUE (driver_id, date)
);

CREATE INDEX idx_driver_settlements_driver_id ON driver_settlements(driver_id);
CREATE INDEX idx_driver_settlements_date ON driver_settlements(date);
CREATE INDEX idx_driver_settlements_status ON driver_settlements(status);

-- ============================================
-- DRIVER EXPENSES
-- ============================================

CREATE TABLE driver_expenses (
    id UUID PRIMARY KEY DEFAULT uuid_generate_v4(),
    driver_id UUID NOT NULL REFERENCES drivers(id) ON DELETE CASCADE,
    settlement_id UUID REFERENCES driver_settlements(id) ON DELETE SET NULL,
    type VARCHAR(20) NOT NULL CHECK (type IN ('fuel', 'parking', 'toll', 'food', 'other')),
    amount INTEGER NOT NULL,
    description TEXT,
    receipt_url VARCHAR(500),
    status VARCHAR(20) DEFAULT 'pending' CHECK (status IN ('pending', 'approved', 'rejected')),
    expense_date TIMESTAMPTZ NOT NULL,
    approved_at TIMESTAMPTZ,
    approved_by UUID REFERENCES users(id) ON DELETE SET NULL,
    created_at TIMESTAMPTZ DEFAULT NOW(),
    updated_at TIMESTAMPTZ DEFAULT NOW()
);

CREATE INDEX idx_driver_expenses_driver_id ON driver_expenses(driver_id);
CREATE INDEX idx_driver_expenses_settlement_id ON driver_expenses(settlement_id);

-- ============================================
-- DELIVERY PROOFS (إثبات التسليم)
-- ============================================

CREATE TABLE delivery_proofs (
    id UUID PRIMARY KEY DEFAULT uuid_generate_v4(),
    order_id UUID NOT NULL REFERENCES orders(id) ON DELETE CASCADE,
    driver_id UUID NOT NULL REFERENCES drivers(id) ON DELETE RESTRICT,
    type VARCHAR(20) NOT NULL CHECK (type IN ('signature', 'otp', 'photo', 'barcode')),
    data JSONB,
    image_url VARCHAR(500),
    latitude DECIMAL(10, 8),
    longitude DECIMAL(11, 8),
    captured_at TIMESTAMPTZ NOT NULL,
    created_at TIMESTAMPTZ DEFAULT NOW()
);

CREATE INDEX idx_delivery_proofs_order_id ON delivery_proofs(order_id);
CREATE INDEX idx_delivery_proofs_driver_id ON delivery_proofs(driver_id);

-- ============================================
-- TRIGGERS FOR UPDATED_AT
-- ============================================

CREATE OR REPLACE FUNCTION update_updated_at_column()
RETURNS TRIGGER AS $$
BEGIN
    NEW.updated_at = NOW();
    RETURN NEW;
END;
$$ language 'plpgsql';

CREATE TRIGGER update_users_updated_at BEFORE UPDATE ON users FOR EACH ROW EXECUTE FUNCTION update_updated_at_column();
CREATE TRIGGER update_merchants_updated_at BEFORE UPDATE ON merchants FOR EACH ROW EXECUTE FUNCTION update_updated_at_column();
CREATE TRIGGER update_drivers_updated_at BEFORE UPDATE ON drivers FOR EACH ROW EXECUTE FUNCTION update_updated_at_column();
CREATE TRIGGER update_regions_updated_at BEFORE UPDATE ON regions FOR EACH ROW EXECUTE FUNCTION update_updated_at_column();
CREATE TRIGGER update_categories_updated_at BEFORE UPDATE ON categories FOR EACH ROW EXECUTE FUNCTION update_updated_at_column();
CREATE TRIGGER update_products_updated_at BEFORE UPDATE ON products FOR EACH ROW EXECUTE FUNCTION update_updated_at_column();
CREATE TRIGGER update_product_units_updated_at BEFORE UPDATE ON product_units FOR EACH ROW EXECUTE FUNCTION update_updated_at_column();
CREATE TRIGGER update_product_price_tiers_updated_at BEFORE UPDATE ON product_price_tiers FOR EACH ROW EXECUTE FUNCTION update_updated_at_column();
CREATE TRIGGER update_product_offers_updated_at BEFORE UPDATE ON product_offers FOR EACH ROW EXECUTE FUNCTION update_updated_at_column();
CREATE TRIGGER update_orders_updated_at BEFORE UPDATE ON orders FOR EACH ROW EXECUTE FUNCTION update_updated_at_column();
CREATE TRIGGER update_order_items_updated_at BEFORE UPDATE ON order_items FOR EACH ROW EXECUTE FUNCTION update_updated_at_column();
CREATE TRIGGER update_invoices_updated_at BEFORE UPDATE ON invoices FOR EACH ROW EXECUTE FUNCTION update_updated_at_column();
CREATE TRIGGER update_warehouses_updated_at BEFORE UPDATE ON warehouses FOR EACH ROW EXECUTE FUNCTION update_updated_at_column();
CREATE TRIGGER update_inventory_stock_updated_at BEFORE UPDATE ON inventory_stock FOR EACH ROW EXECUTE FUNCTION update_updated_at_column();
CREATE TRIGGER update_purchase_orders_updated_at BEFORE UPDATE ON purchase_orders FOR EACH ROW EXECUTE FUNCTION update_updated_at_column();
CREATE TRIGGER update_dispatch_notes_updated_at BEFORE UPDATE ON dispatch_notes FOR EACH ROW EXECUTE FUNCTION update_updated_at_column();
CREATE TRIGGER update_wallets_updated_at BEFORE UPDATE ON wallets FOR EACH ROW EXECUTE FUNCTION update_updated_at_column();
CREATE TRIGGER update_loyalty_programs_updated_at BEFORE UPDATE ON loyalty_programs FOR EACH ROW EXECUTE FUNCTION update_updated_at_column();
CREATE TRIGGER update_merchant_loyalty_updated_at BEFORE UPDATE ON merchant_loyalty FOR EACH ROW EXECUTE FUNCTION update_updated_at_column();
CREATE TRIGGER update_driver_settlements_updated_at BEFORE UPDATE ON driver_settlements FOR EACH ROW EXECUTE FUNCTION update_updated_at_column();
CREATE TRIGGER update_driver_expenses_updated_at BEFORE UPDATE ON driver_expenses FOR EACH ROW EXECUTE FUNCTION update_updated_at_column();

-- ============================================
-- SEED DATA
-- ============================================

-- Default admin user (password: admin123 - should be changed)
INSERT INTO users (id, email, password_hash, role, full_name, is_active, is_verified)
VALUES (
    uuid_generate_v4(),
    'admin@aboelnaga.com',
    '$2b$12$LQv3c1yqBWVHxkd0LHAkCOYz6TtxMQJqhN8/LewdBPj/RK.PZvO.S',
    'admin',
    'مدير النظام',
    true,
    true
);

-- Default regions
INSERT INTO regions (id, name, name_en, min_order_value, delivery_fee, free_delivery_threshold, delivery_schedule, is_active, sort_order)
VALUES
    (uuid_generate_v4(), 'القاهرة', 'Cairo', 500, 25, 1000, '{"days": ["sunday", "monday", "tuesday", "wednesday", "thursday"], "start_time": "08:00", "end_time": "20:00"}', true, 1),
    (uuid_generate_v4(), 'الجيزة', 'Giza', 500, 30, 1000, '{"days": ["sunday", "monday", "tuesday", "wednesday", "thursday"], "start_time": "08:00", "end_time": "20:00"}', true, 2),
    (uuid_generate_v4(), 'الإسكندرية', 'Alexandria', 750, 50, 1500, '{"days": ["sunday", "monday", "tuesday", "wednesday", "thursday"], "start_time": "09:00", "end_time": "19:00"}', true, 3);

-- Default categories
INSERT INTO categories (id, name, name_en, icon_name, sort_order, is_active)
VALUES
    (uuid_generate_v4(), 'مواد غذائية', 'Food Stuff', 'food', 1, true),
    (uuid_generate_v4(), 'زيوت وسمن', 'Oils & Ghee', 'oil', 2, true),
    (uuid_generate_v4(), 'مشروبات', 'Beverages', 'beverages', 3, true),
    (uuid_generate_v4(), 'ألبان وأجبان', 'Dairy & Cheese', 'dairy', 4, true),
    (uuid_generate_v4(), 'حلويات وسناكس', 'Sweets & Snacks', 'snacks', 5, true),
    (uuid_generate_v4(), 'منظفات', 'Cleaning', 'cleaning', 6, true),
    (uuid_generate_v4(), 'ورقيات', 'Paper Products', 'paper', 7, true);

-- Default loyalty program
INSERT INTO loyalty_programs (id, name, name_en, description, points_per_currency_unit, min_points_to_redeem, points_expiry_months, status, valid_from, valid_to)
VALUES (
    uuid_generate_v4(),
    'برنامج ولاء أبو النجا',
    'Abo Elnaga Loyalty',
    'اكسب نقطة لكل 10 جنيه مشتريات',
    10,
    100,
    12,
    'active',
    NOW(),
    NOW() + INTERVAL '5 years'
);

-- Default warehouse
INSERT INTO warehouses (id, name, name_en, is_main, is_active)
VALUES (uuid_generate_v4(), 'المخزن الرئيسي', 'Main Warehouse', true, true);