#pragma once

#include <drogon/HttpController.h>
#include <services/AuthService.h>

using namespace drogon;

class AuthController : public HttpController<AuthController> {
public:
    AuthController();

    METHOD_LIST_BEGIN
    ADD_METHOD_TO(AuthController::login, "/login", Post);
    ADD_METHOD_TO(AuthController::registerMerchant, "/register/merchant", Post);
    ADD_METHOD_TO(AuthController::refresh, "/refresh", Post);
    ADD_METHOD_TO(AuthController::logout, "/logout", Post);
    ADD_METHOD_TO(AuthController::changePassword, "/change-password", Post);
    ADD_METHOD_TO(AuthController::forgotPassword, "/forgot-password", Post);
    ADD_METHOD_TO(AuthController::resetPassword, "/reset-password", Post);
    ADD_METHOD_TO(AuthController::verifyEmail, "/verify-email", Post);
    ADD_METHOD_TO(AuthController::resendVerification, "/resend-verification", Post);
    ADD_METHOD_TO(AuthController::me, "/me", Get);
    METHOD_LIST_END

    void login(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void registerMerchant(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void refresh(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void logout(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void changePassword(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void forgotPassword(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void resetPassword(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void verifyEmail(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void resendVerification(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void me(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);

private:
    std::unique_ptr<services::AuthService> authService_;
};
