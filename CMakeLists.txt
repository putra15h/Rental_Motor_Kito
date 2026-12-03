cmake_minimum_required(VERSION 3.16)
project(RentalMotor VERSION 1.1.0 LANGUAGES CXX)

if(WIN32)
    enable_language(RC)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# --- PAKSA PENCARIAN QT KE FOLDER INSTALASI ---
# Sesuaikan path ini dengan lokasi Qt Anda jika berbeda
set(CMAKE_PREFIX_PATH "C:/Qt/6.10.3/mingw_64" CACHE STRING "Qt Path")

find_package(Qt6 REQUIRED COMPONENTS Widgets Sql PrintSupport Charts Network)

qt_add_executable(RentalMotor
    main.cpp
    database.h database.cpp
    mainwindow.h mainwindow.cpp
    dashboardwidget.h dashboardwidget.cpp
    motorwidget.h motorwidget.cpp
    motorimage.h
    rentalwidget.h rentalwidget.cpp
    pengembalianwidget.h pengembalianwidget.cpp
    notadialog.h notadialog.cpp
    laporanwidget.h laporanwidget.cpp
    logindialog.h logindialog.cpp
    exporthelper.h exporthelper.cpp
    mapwidget.h mapwidget.cpp
    gpswidget.h gpswidget.cpp
    resources.qrc
    app_icon.rc
)

target_link_libraries(RentalMotor PRIVATE
    Qt6::Widgets
    Qt6::Sql
    Qt6::PrintSupport
    Qt6::Charts
    Qt6::Network
)

set_target_properties(RentalMotor PROPERTIES
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
)

# Salin folder foto_motor ke samping RentalMotor.exe setelah build
add_custom_command(TARGET RentalMotor POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/foto_motor $<TARGET_FILE_DIR:RentalMotor>/foto_motor)

# Aturan install (opsional)
install(TARGETS RentalMotor RUNTIME DESTINATION .)
