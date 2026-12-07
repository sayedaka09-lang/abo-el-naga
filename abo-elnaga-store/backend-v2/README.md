# Abo Elnaga API (minimal working core)

## Run (Docker Desktop), from this folder
1. `copy .env.example .env`, then edit `.env` and set your own two values.
2. `docker compose up --build`
3. In a second terminal, set the admin password (the seeded one does not work):

   docker compose exec db psql -U abo_elnaga -d abo_elnaga -c "update users set password_hash=crypt('PUT-A-NEW-PASSWORD', gen_salt('bf',12)) where email='admin@aboelnaga.com';"

4. Open http://localhost:8080/health  -> {"status":"healthy"}

## Works
- GET  /health
- POST /api/v1/auth/login   {"email","password"}
- GET  /api/v1/auth/me
- GET  /api/v1/products/categories
- GET  /api/v1/products     (?category_id= &search=)

## Not built yet
Registration, token refresh, orders, pricing tiers, offers, inventory, wallet,
drivers, settlements, reports, role checks for admin routes, rate limiting.
