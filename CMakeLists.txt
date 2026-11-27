cmake_minimum_required(VERSION 3.20)
project(Lab3_OOP LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_compile_options(-Wall -Wextra)

# ЛР8 п.1: класи ЛР3–ЛР7 – спільна бібліотека для консольної і GUI-версії.
add_library(payment_core STATIC
        credit_card.cpp
        client.cpp
        order.cpp
        payment.cpp
        administrator.cpp
        bank_account.cpp
        current_account.cpp
        savings_account.cpp
        credit_account.cpp
        installment_plan.cpp
        insurance.cpp
        loyalty_program.cpp
        premium_account.cpp
        exceptions.cpp
        financial_product.cpp
        legacy_transaction.cpp
        transfer_transaction.cpp
        product_store.cpp
        service.cpp
        payment_record.cpp
        functors.cpp)
target_include_directories(payment_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(Lab3_OOP
        main.cpp
        lab5_demo.cpp
        lab6_demo.cpp
        lab7_demo.cpp)
target_link_libraries(Lab3_OOP PRIVATE payment_core)

# ЛР8 п.1: GUI-ціль лише за наявності Qt 6 – консольна збирається і без нього.
find_package(Qt6 6.5 QUIET COMPONENTS Widgets Svg)
if(Qt6_FOUND)
    qt_standard_project_setup()
    set(CMAKE_AUTORCC ON)

    qt_add_executable(PaymentSystemGui WIN32
            gui/main_gui.cpp
            gui/bank_system.h gui/bank_system.cpp
            gui/cout_capture.h gui/cout_capture.cpp
            gui/qt_helpers.h gui/qt_helpers.cpp
            gui/section_window.h gui/section_window.cpp
            gui/main_window.h gui/main_window.cpp gui/main_window.ui
            gui/clients_window.h gui/clients_window.cpp gui/clients_window.ui
            gui/products_window.h gui/products_window.cpp gui/products_window.ui
            gui/orders_payments_window.h gui/orders_payments_window.cpp
            gui/orders_payments_window.ui
            gui/administrator_window.h gui/administrator_window.cpp
            gui/administrator_window.ui
            gui/analytics_window.h gui/analytics_window.cpp
            gui/analytics_window.ui
            gui/files_window.h gui/files_window.cpp gui/files_window.ui
            gui/client_dialog.h gui/client_dialog.cpp gui/client_dialog.ui
            gui/product_dialog.h gui/product_dialog.cpp gui/product_dialog.ui
            gui/amount_dialog.h gui/amount_dialog.cpp gui/amount_dialog.ui
            gui/order_dialog.h gui/order_dialog.cpp gui/order_dialog.ui
            gui/about_dialog.h gui/about_dialog.cpp gui/about_dialog.ui
            gui/resources/resources.qrc
            gui/resources/app.rc)
    target_include_directories(PaymentSystemGui PRIVATE gui)
    target_link_libraries(PaymentSystemGui PRIVATE
            payment_core Qt6::Widgets Qt6::Svg)

    # ЛР8 п.1: копіює DLL Qt і MinGW поруч із .exe, щоб він запускався сам.
    get_target_property(_qmake Qt6::qmake IMPORTED_LOCATION)
    get_filename_component(_qt_bin "${_qmake}" DIRECTORY)
    find_program(WINDEPLOYQT windeployqt HINTS "${_qt_bin}")
    if(WINDEPLOYQT)
        add_custom_command(TARGET PaymentSystemGui POST_BUILD
                COMMAND "${WINDEPLOYQT}" --no-translations --compiler-runtime
                        --no-system-d3d-compiler --no-system-dxc-compiler
                        --no-opengl-sw
                        --verbose 0 "$<TARGET_FILE:PaymentSystemGui>"
                COMMENT "windeployqt: копіювання бібліотек Qt")
    endif()
endif()
