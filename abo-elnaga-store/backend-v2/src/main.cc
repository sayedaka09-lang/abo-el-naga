// Abo Elnaga API - minimal working core. Plain SQL through Drogon's DbClient.
#include <drogon/drogon.h>
#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <openssl/hmac.h>
#include <cstdlib>
#include <ctime>

using namespace drogon;
using drogon::orm::DrogonDbException;
using drogon::orm::Result;
using Callback = std::function<void(const HttpResponsePtr &)>;

static std::string env(const char *name, const std::string &fallback = "") {
    const char *v = std::getenv(name);
    return v && *v ? v : fallback;
}

// ---------- JSON helpers ----------
static HttpResponsePtr reply(const Json::Value &body, HttpStatusCode code = k200OK) {
    auto r = HttpResponse::newHttpJsonResponse(body);
    r->setStatusCode(code);
    return r;
}
static HttpResponsePtr fail(HttpStatusCode code, const std::string &message) {
    Json::Value j;
    j["success"] = false;
    j["message"] = message;
    return reply(j, code);
}
// The query returns one column holding JSON built by PostgreSQL.
static HttpResponsePtr rawJson(const Result &rows) {
    auto r = HttpResponse::newHttpResponse();
    r->setContentTypeCode(CT_APPLICATION_JSON);
    r->setBody(rows[0][0].as<std::string>());
    return r;
}
static auto dbError(Callback cb) {
    return [cb](const DrogonDbException &e) {
        LOG_ERROR << e.base().what();
        cb(fail(k500InternalServerError, "Database error"));
    };
}

// ---------- JWT (HS256) ----------
static std::string b64url(const std::string &in) {
    std::string out(4 * ((in.size() + 2) / 3) + 1, '\0');
    int n = EVP_EncodeBlock(reinterpret_cast<unsigned char *>(&out[0]),
                            reinterpret_cast<const unsigned char *>(in.data()),
                            static_cast<int>(in.size()));
    out.resize(n);
    for (auto &c : out) c = c == '+' ? '-' : c == '/' ? '_' : c;
    while (!out.empty() && out.back() == '=') out.pop_back();
    return out;
}
static std::string sign(const std::string &data) {
    const auto key = env("JWT_SECRET");
    unsigned char mac[EVP_MAX_MD_SIZE];
    unsigned int len = 0;
    HMAC(EVP_sha256(), key.data(), static_cast<int>(key.size()),
         reinterpret_cast<const unsigned char *>(data.data()), data.size(), mac, &len);
    return b64url(std::string(reinterpret_cast<char *>(mac), len));
}
// payload = "<user id>|<expiry unix time>"
static std::string makeToken(const std::string &userId) {
    auto head = b64url(R"({"alg":"HS256","typ":"JWT"})");
    Json::Value p;
    p["sub"] = userId;
    p["exp"] = static_cast<Json::Int64>(std::time(nullptr) + 24 * 3600);
    Json::StreamWriterBuilder w;
    w["indentation"] = "";
    auto data = head + "." + b64url(Json::writeString(w, p));
    return data + "." + sign(data);
}
// Returns the user id, or "" if the token is invalid or expired.
static std::string readToken(const HttpRequestPtr &req) {
    const std::string h = req->getHeader("authorization");
    if (h.rfind("Bearer ", 0) != 0) return "";
    const auto token = h.substr(7);
    const auto a = token.find('.'), b = token.rfind('.');
    if (a == std::string::npos || a == b) return "";
    const auto expected = sign(token.substr(0, b)), got = token.substr(b + 1);
    if (expected.size() != got.size() ||
        CRYPTO_memcmp(expected.data(), got.data(), got.size()) != 0) return "";
    auto payload = token.substr(a + 1, b - a - 1);
    for (auto &c : payload) c = c == '-' ? '+' : c == '_' ? '/' : c;
    while (payload.size() % 4) payload += '=';
    const auto text = utils::base64Decode(payload);
    Json::Value p;
    Json::CharReaderBuilder rb;
    std::unique_ptr<Json::CharReader> reader(rb.newCharReader());
    if (!reader->parse(text.data(), text.data() + text.size(), &p, nullptr)) return "";
    if (p["exp"].asInt64() < std::time(nullptr)) return "";
    return p["sub"].asString();
}

int main() {
    if (env("JWT_SECRET").size() < 32) {
        LOG_ERROR << "Set JWT_SECRET to at least 32 characters";
        return 1;
    }
    // libpq also reads PGPASSWORD from the environment.
    const std::string conn = "host=" + env("DB_HOST", "127.0.0.1") +
                             " port=" + env("DB_PORT", "5432") +
                             " dbname=" + env("DB_NAME", "abo_elnaga") +
                             " user=" + env("DB_USER", "abo_elnaga");
    static orm::DbClientPtr db = orm::DbClient::newPgClient(conn, 4);
    const auto origins = "," + env("CORS_ORIGINS", "http://localhost:3000,http://localhost:3001") + ",";

    // CORS for the two frontends
    auto cors = [origins](const HttpRequestPtr &req, const HttpResponsePtr &res) {
        const auto o = req->getHeader("origin");
        if (o.empty() || origins.find("," + o + ",") == std::string::npos) return;
        res->addHeader("Access-Control-Allow-Origin", o);
        res->addHeader("Access-Control-Allow-Headers", "Content-Type, Authorization");
        res->addHeader("Access-Control-Allow-Methods", "GET, POST, PUT, PATCH, DELETE, OPTIONS");
    };
    app().registerPreRoutingAdvice(
        [cors](const HttpRequestPtr &req, AdviceCallback &&stop, AdviceChainCallback &&next) {
            if (req->method() != Options) return next();
            auto res = HttpResponse::newHttpResponse();
            res->setStatusCode(k204NoContent);
            cors(req, res);
            stop(res);
        });
    app().registerPostHandlingAdvice(cors);

    app().registerHandler("/health", [](const HttpRequestPtr &, Callback &&cb) {
        db->execSqlAsync("SELECT '{\"status\":\"healthy\"}'",
                         [cb](const Result &r) { cb(rawJson(r)); }, dbError(cb));
    }, {Get});

    app().registerHandler("/api/v1/auth/login", [](const HttpRequestPtr &req, Callback &&cb) {
        auto j = req->getJsonObject();
        if (!j || !j->isObject() || !(*j)["email"].isString() || !(*j)["password"].isString())
            return cb(fail(k400BadRequest, "Email and password are required"));
        // pgcrypto checks bcrypt; it knows the $2a$ prefix, not $2b$.
        db->execSqlAsync(
            "SELECT id::text, role, COALESCE(full_name,'') AS full_name, email FROM users "
            "WHERE email = $1 AND is_active AND "
            "crypt($2, regexp_replace(password_hash, '^\\$2b\\$', '$2a$')) = "
            "regexp_replace(password_hash, '^\\$2b\\$', '$2a$')",
            [cb](const Result &r) {
                if (r.empty()) return cb(fail(k401Unauthorized, "Wrong email or password"));
                Json::Value out;
                out["success"] = true;
                out["access_token"] = makeToken(r[0]["id"].as<std::string>());
                out["token_type"] = "Bearer";
                out["expires_in"] = 24 * 3600;
                for (const char *f : {"id", "role", "full_name", "email"})
                    out["user"][f] = r[0][f].as<std::string>();
                cb(reply(out));
            },
            dbError(cb), (*j)["email"].asString(), (*j)["password"].asString());
    }, {Post});

    app().registerHandler("/api/v1/auth/me", [](const HttpRequestPtr &req, Callback &&cb) {
        const auto id = readToken(req);
        if (id.empty()) return cb(fail(k401Unauthorized, "Please log in"));
        db->execSqlAsync(
            "SELECT row_to_json(u) FROM (SELECT id, email, role, full_name FROM users "
            "WHERE id::text = $1 AND is_active) u",
            [cb](const Result &r) {
                if (r.empty()) return cb(fail(k401Unauthorized, "Please log in"));
                cb(rawJson(r));
            },
            dbError(cb), id);
    }, {Get});

    app().registerHandler("/api/v1/products/categories", [](const HttpRequestPtr &req, Callback &&cb) {
        if (readToken(req).empty()) return cb(fail(k401Unauthorized, "Please log in"));
        db->execSqlAsync(
            "SELECT COALESCE(json_agg(c ORDER BY c.sort_order), '[]') FROM "
            "(SELECT id, name, name_en, icon_name, sort_order, is_active FROM categories "
            "WHERE is_active) c",
            [cb](const Result &r) { cb(rawJson(r)); }, dbError(cb));
    }, {Get});

    app().registerHandler("/api/v1/products", [](const HttpRequestPtr &req, Callback &&cb) {
        if (readToken(req).empty()) return cb(fail(k401Unauthorized, "Please log in"));
        db->execSqlAsync(
            "SELECT COALESCE(json_agg(x ORDER BY x.sort_order, x.name), '[]') FROM ("
            " SELECT p.id, p.name, p.name_en, p.image_url, p.brand, p.tax_rate, p.current_stock,"
            "  p.reserved_stock, p.status, p.sort_order,"
            "  (SELECT COALESCE(json_agg(json_build_object('id', u.id, 'name', u.name,"
            "     'name_en', u.name_en, 'pieces_per_unit', u.pieces_per_unit,"
            "     'base_price', u.base_price, 'price_tiers', '[]'::json) ORDER BY u.sort_order), '[]')"
            "   FROM product_units u WHERE u.product_id = p.id AND u.is_active) AS units,"
            "  '[]'::json AS offers"
            " FROM products p WHERE p.status = 'active'"
            "  AND ($1 = '' OR p.category_id::text = $1)"
            "  AND ($2 = '' OR strpos(lower(p.name || ' ' || COALESCE(p.name_en,'')), lower($2)) > 0)"
            " LIMIT 100) x",
            [cb](const Result &r) { cb(rawJson(r)); }, dbError(cb),
            req->getParameter("category_id"), req->getParameter("search"));
    }, {Get});

    app().addListener("0.0.0.0", static_cast<uint16_t>(std::stoi(env("PORT", "8080"))));
    app().run();
}
