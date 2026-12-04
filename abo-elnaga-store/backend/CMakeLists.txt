cmake_minimum_required(VERSION 3.16)
project(abo_elnaga_backend VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Build types
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

# Compiler warnings
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  add_compile_options(-Wall -Wextra -Wpedantic -Wshadow -Wnon-virtual-dtor -Wold-style-cast -Wcast-align -Wunused -Woverloaded-virtual -Wconversion -Wsign-conversion -Wnull-dereference -Wdouble-promotion -Wformat=2 -Wno-unknown-pragmas)
elseif(MSVC)
  add_compile_options(/W4 /permissive- /EHsc)
endif()

# Find packages
find_package(PkgConfig REQUIRED)
pkg_check_modules(POSTGRESQL REQUIRED libpq)
pkg_check_modules(OPENSSL REQUIRED openssl)
pkg_check_modules(JSON REQUIRED jsoncpp)
pkg_check_modules(UUID REQUIRED uuid)

# Drogon - fetch from git if not found
find_package(drogon CONFIG)
if(NOT drogon_FOUND)
  message(STATUS "Drogon not found, fetching from GitHub...")
  include(FetchContent)
  FetchContent_Declare(
    drogon
    GIT_REPOSITORY https://github.com/drogonframework/drogon
    GIT_TAG        v1.9.3
  )
  FetchContent_MakeAvailable(drogon)
endif()

# Add executable
add_executable(abo_elnaga_backend
  src/main.cc
  src/controllers/AuthController.cc
  src/controllers/MerchantController.cc
  src/controllers/AdminController.cc
  src/controllers/ProductController.cc
  src/controllers/OrderController.cc
  src/controllers/DriverController.cc
  src/controllers/ReportController.cc
  src/filters/AuthFilter.cc
  src/filters/RBACFilter.cc
  src/plugins/DatabasePlugin.cc
  src/plugins/RedisPlugin.cc
  src/plugins/JWTPlugin.cc
  src/services/AuthService.cc
  src/services/ProductService.cc
  src/services/OrderService.cc
  src/services/DriverService.cc
  src/services/ReportService.cc
  src/services/PricingService.cc
  src/services/SettlementService.cc
  src/utils/DatabaseUtils.cc
  src/utils/ValidationUtils.cc
  src/utils/DateUtils.cc
  src/models/User.cc
  src/models/Merchant.cc
  src/models/Product.cc
  src/models/Order.cc
  src/models/Driver.cc
  src/models/Inventory.cc
  src/models/Settlement.cc
)

target_include_directories(abo_elnaga_backend PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/src
  ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(abo_elnaga_backend PRIVATE
  drogon::drogon
  ${POSTGRESQL_LIBRARIES}
  ${OPENSSL_LIBRARIES}
  ${JSON_LIBRARIES}
  ${UUID_LIBRARIES}
  pthread
  dl
)

# Copy config file to build directory
configure_file(${CMAKE_CURRENT_SOURCE_DIR}/config.json ${CMAKE_CURRENT_BINARY_DIR}/config.json COPYONLY)

# Install
install(TARGETS abo_elnaga_backend RUNTIME DESTINATION bin)
install(FILES config.json DESTINATION etc/abo_elnaga)