cmake_minimum_required(VERSION 3.21)
project(SableHealth VERSION 0.9.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
find_package(Qt6 6.4 REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2 Test Network Concurrent DBus)
find_package(Threads REQUIRED)
find_program(CARGO cargo REQUIRED)

set(RUST_TARGET_DIR "${CMAKE_CURRENT_BINARY_DIR}/cargo")
set(RUST_LIB "${RUST_TARGET_DIR}/release/${CMAKE_STATIC_LIBRARY_PREFIX}sablehealth_core${CMAKE_STATIC_LIBRARY_SUFFIX}")
add_custom_command(OUTPUT "${RUST_LIB}"
  COMMAND "${CMAKE_COMMAND}" -E env "CARGO_TARGET_DIR=${RUST_TARGET_DIR}"
          "${CARGO}" build --locked --offline --release
  WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/core"
  DEPENDS core/src/analytics.rs core/src/lib.rs core/src/summary.rs core/src/provider.rs core/src/provenance.rs core/src/history.rs core/Cargo.toml core/Cargo.lock rust-toolchain.toml
  VERBATIM)
add_custom_target(sablehealth_rust DEPENDS "${RUST_LIB}")
add_library(sablehealth_core STATIC IMPORTED GLOBAL)
set_target_properties(sablehealth_core PROPERTIES IMPORTED_LOCATION "${RUST_LIB}")
add_dependencies(sablehealth_core sablehealth_rust)

qt_add_executable(sablehealth src/main.cpp)
set(QML_FILES qml/Main.qml qml/HealthApp.qml qml/ActionButton.qml qml/MetricCard.qml qml/HistoryChart.qml qml/OriginCard.qml qml/RangeChart.qml qml/HistoryScreen.qml qml/SleepGraph.qml qml/SleepScreen.qml)
foreach(QML_FILE IN LISTS QML_FILES)
  get_filename_component(QML_NAME "${QML_FILE}" NAME)
  set_source_files_properties("${QML_FILE}" PROPERTIES QT_RESOURCE_ALIAS "${QML_NAME}")
endforeach()
qt_add_qml_module(sablehealth
  URI Sable.Health
  VERSION 1.0
  RESOURCE_PREFIX /qt/qml
  OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/Sable/Health"
  QML_FILES ${QML_FILES}
  SOURCES src/HealthModel.h src/HealthModel.cpp src/Preferences.h src/Preferences.cpp src/HealthFormat.h src/HealthFormat.cpp src/HealthExplorer.cpp src/Core.h src/GoogleHealth.h src/GoogleHealth.cpp src/GoogleSources.cpp src/GoogleSources.h src/GoogleHistory.cpp src/GoogleHistory.h src/GoogleTransport.cpp src/GoogleTransport.h src/NativeAccount.h src/NativeAccount.cpp src/AccountPersistence.cpp src/CredentialStore.cpp src/CredentialStore.h)
target_include_directories(sablehealth PRIVATE src)
target_link_libraries(sablehealth PRIVATE
  Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::Network Qt6::Concurrent Qt6::DBus
  sablehealth_core Threads::Threads ${CMAKE_DL_LIBS})
add_dependencies(sablehealth sablehealth_rust)

option(SABLEHEALTH_COVERAGE "Instrument the C++ translation units for coverage" OFF)
if(SABLEHEALTH_COVERAGE)
  if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    message(FATAL_ERROR "C++ coverage requires GCC")
  endif()
  target_compile_options(sablehealth PRIVATE --coverage)
  target_link_options(sablehealth PRIVATE --coverage)
endif()

include(CTest)
option(SABLEHEALTH_TARGET_UI_QA "Build separate test-only UI executable for native device preview" OFF)
if(BUILD_TESTING OR SABLEHEALTH_TARGET_UI_QA)
  qt_add_executable(ui_test tests/ui_test.cpp src/HealthModel.cpp src/HealthModel.h src/Preferences.h src/Preferences.cpp src/HealthFormat.h src/HealthFormat.cpp src/HealthExplorer.cpp
    src/GoogleHealth.cpp src/GoogleSources.cpp src/GoogleSources.h src/GoogleHistory.cpp src/GoogleHistory.h src/GoogleTransport.cpp src/GoogleTransport.h src/GoogleHealth.h src/NativeAccount.cpp src/NativeAccount.h src/AccountPersistence.cpp src/CredentialStore.cpp src/CredentialStore.h)
  target_include_directories(ui_test PRIVATE src)
  qt_add_resources(ui_test ui_qml PREFIX "/qt/qml/Sable/Health" FILES ${QML_FILES})
  target_link_libraries(ui_test PRIVATE Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick
    Qt6::QuickControls2 Qt6::Test Qt6::Network Qt6::Concurrent Qt6::DBus
    sablehealth_core Threads::Threads ${CMAKE_DL_LIBS})
  add_dependencies(ui_test sablehealth_rust)
  if(SABLEHEALTH_COVERAGE)
    target_compile_options(ui_test PRIVATE --coverage)
    target_link_options(ui_test PRIVATE --coverage)
  endif()
  qt_add_executable(model_test tests/model_test.cpp src/HealthModel.cpp src/HealthModel.h src/Preferences.h src/Preferences.cpp src/HealthFormat.h src/HealthFormat.cpp src/HealthExplorer.cpp src/GoogleHealth.cpp src/GoogleSources.cpp src/GoogleSources.h src/GoogleHistory.cpp src/GoogleHistory.h src/GoogleTransport.cpp src/GoogleTransport.h src/GoogleHealth.h src/NativeAccount.cpp src/NativeAccount.h src/AccountPersistence.cpp src/CredentialStore.cpp src/CredentialStore.h)
  target_include_directories(model_test PRIVATE src)
  target_link_libraries(model_test PRIVATE Qt6::Core Qt6::Gui Qt6::Qml Qt6::Test Qt6::Network Qt6::Concurrent Qt6::DBus
    sablehealth_core Threads::Threads ${CMAKE_DL_LIBS})
  add_dependencies(model_test sablehealth_rust)
  if(SABLEHEALTH_COVERAGE)
    target_compile_options(model_test PRIVATE --coverage)
    target_link_options(model_test PRIVATE --coverage)
  endif()

  qt_add_executable(google_health_test tests/google_health_test.cpp src/GoogleHealth.cpp src/GoogleSources.cpp src/GoogleSources.h src/GoogleHistory.cpp src/GoogleHistory.h src/GoogleTransport.cpp src/GoogleTransport.h src/GoogleHealth.h src/NativeAccount.cpp src/NativeAccount.h src/AccountPersistence.cpp src/CredentialStore.cpp src/CredentialStore.h)
  target_include_directories(google_health_test PRIVATE src)
  target_link_libraries(google_health_test PRIVATE Qt6::Core Qt6::Gui Qt6::Network Qt6::Test Qt6::Concurrent Qt6::DBus
    sablehealth_core Threads::Threads ${CMAKE_DL_LIBS})
  add_dependencies(google_health_test sablehealth_rust)
  if(SABLEHEALTH_COVERAGE)
    target_compile_options(google_health_test PRIVATE --coverage)
    target_link_options(google_health_test PRIVATE --coverage)
  endif()

  qt_add_executable(history_test tests/history_test.cpp src/Preferences.cpp src/Preferences.h
    src/GoogleHealth.cpp src/GoogleHealth.h src/GoogleHistory.cpp src/GoogleHistory.h
    src/GoogleSources.cpp src/GoogleSources.h src/GoogleTransport.cpp src/GoogleTransport.h src/NativeAccount.cpp src/NativeAccount.h src/AccountPersistence.cpp src/CredentialStore.cpp src/CredentialStore.h)
  target_include_directories(history_test PRIVATE src)
  target_link_libraries(history_test PRIVATE Qt6::Core Qt6::Gui Qt6::Network Qt6::Test Qt6::Concurrent Qt6::DBus sablehealth_core Threads::Threads ${CMAKE_DL_LIBS})
  add_dependencies(history_test sablehealth_rust)
  if(SABLEHEALTH_COVERAGE)
    target_compile_options(history_test PRIVATE --coverage)
    target_link_options(history_test PRIVATE --coverage)
  endif()

  qt_add_executable(native_account_test tests/native_account_test.cpp src/NativeAccount.cpp src/NativeAccount.h src/AccountPersistence.cpp src/CredentialStore.cpp src/CredentialStore.h src/GoogleHealth.cpp src/GoogleSources.cpp src/GoogleSources.h src/GoogleHistory.cpp src/GoogleHistory.h src/GoogleTransport.cpp src/GoogleTransport.h src/GoogleHealth.h)
  target_include_directories(native_account_test PRIVATE src)
  target_link_libraries(native_account_test PRIVATE Qt6::Core Qt6::Gui Qt6::Network Qt6::Test Qt6::Concurrent Qt6::DBus sablehealth_core Threads::Threads ${CMAKE_DL_LIBS})
  add_dependencies(native_account_test sablehealth_rust)
  if(SABLEHEALTH_COVERAGE)
    target_compile_options(native_account_test PRIVATE --coverage)
    target_link_options(native_account_test PRIVATE --coverage)
  endif()
  qt_add_executable(credential_store_test tests/credential_store_test.cpp src/CredentialStore.cpp src/CredentialStore.h)
  target_include_directories(credential_store_test PRIVATE src)
  target_link_libraries(credential_store_test PRIVATE Qt6::Core Qt6::DBus Qt6::Test)
  if(SABLEHEALTH_COVERAGE)
    target_compile_options(credential_store_test PRIVATE --coverage)
    target_link_options(credential_store_test PRIVATE --coverage)
  endif()
endif()
if(BUILD_TESTING)
  find_package(Python3 3.11 REQUIRED COMPONENTS Interpreter)
  find_program(DBUS_RUN_SESSION dbus-run-session REQUIRED)
  add_test(NAME model_test COMMAND model_test)
  add_test(NAME google_health_test COMMAND google_health_test)
  add_test(NAME history_test COMMAND history_test)
  add_test(NAME native_account_test COMMAND native_account_test)
  add_test(NAME credential_store_test COMMAND ${DBUS_RUN_SESSION} -- $<TARGET_FILE:credential_store_test>)
  add_test(NAME ui_test COMMAND ui_test)
  set_tests_properties(ui_test PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;SABLEHEALTH_UI_EVIDENCE=${CMAKE_CURRENT_BINARY_DIR}/ui-evidence"
    TIMEOUT 240)

  add_test(NAME cli_boundaries COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_cli.py" "$<TARGET_FILE:sablehealth>")
  set_tests_properties(cli_boundaries PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software" TIMEOUT 45)

  foreach(VIEWPORT 411x411 549x549 432x960)
    add_test(NAME qml_smoke_${VIEWPORT} COMMAND sablehealth --smoke-test --size ${VIEWPORT})
    set_tests_properties(qml_smoke_${VIEWPORT} PROPERTIES
      ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software" TIMEOUT 20)
  endforeach()
endif()

install(TARGETS sablehealth RUNTIME DESTINATION bin)
