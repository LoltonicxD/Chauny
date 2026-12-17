cmake_minimum_required(VERSION 3.16)
project(ChaunyRegie VERSION 3.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Network)
# Visionneuse PDF intégrée si le module Qt PDF est installé (sinon : lecteur PDF du système)
find_package(Qt6 OPTIONAL_COMPONENTS Pdf PdfWidgets)

qt_add_executable(ChaunyRegie
    src/main.cpp
    src/Data.h
    src/SeedData.h
    src/Theme.h
    src/DataStore.h src/DataStore.cpp
    src/LoginDialog.h src/LoginDialog.cpp
    src/MainWindow.h src/MainWindow.cpp
    src/DashboardPage.h src/DashboardPage.cpp
    src/StockPage.h src/StockPage.cpp
    src/StockDialog.h src/StockDialog.cpp
    src/PlanningPage.h src/PlanningPage.cpp
    src/EventDialog.h src/EventDialog.cpp
    src/PdfViewer.h src/PdfViewer.cpp
    src/PdfImport.h src/PdfImport.cpp
    src/ScheduleParser.h src/ScheduleParser.cpp
    src/ImportDialog.h src/ImportDialog.cpp
)

target_link_libraries(ChaunyRegie PRIVATE Qt6::Widgets Qt6::Network)

if(Qt6PdfWidgets_FOUND)
    target_link_libraries(ChaunyRegie PRIVATE Qt6::Pdf Qt6::PdfWidgets)
    target_compile_definitions(ChaunyRegie PRIVATE CHAUNY_HAS_QTPDF)
    message(STATUS "Qt PDF trouvé : visionneuse PDF intégrée activée")
else()
    message(STATUS "Qt PDF absent : les PDF s'ouvriront avec le lecteur du système")
endif()

if(MSVC)
    target_compile_options(ChaunyRegie PRIVATE /utf-8)
endif()

set_target_properties(ChaunyRegie PROPERTIES
    WIN32_EXECUTABLE ON
    MACOSX_BUNDLE ON
    OUTPUT_NAME "ChaunyRegie"
)

install(TARGETS ChaunyRegie RUNTIME DESTINATION . BUNDLE DESTINATION .)
