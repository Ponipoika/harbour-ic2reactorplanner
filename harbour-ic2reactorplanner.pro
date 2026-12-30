# The name of your application
TARGET = harbour-ic2reactorplanner

CONFIG += sailfishapp c++11

INCLUDEPATH += src

HEADERS += \
    src/core/types.h \
    src/core/simulator.h \
    src/core/tokencodec.h \
    src/core/generator.h \
    src/core/materials.h \
    src/core/reactorbridge.h

SOURCES += \
    src/harbour-ic2reactorplanner.cpp \
    src/core/types.cpp \
    src/core/simulator.cpp \
    src/core/tokencodec.cpp \
    src/core/generator.cpp \
    src/core/materials.cpp \
    src/core/reactorbridge.cpp

DISTFILES += qml/harbour-ic2reactorplanner.qml \
    qml/cover/CoverPage.qml \
    qml/pages/FirstPage.qml \
    qml/pages/ComponentPickerPage.qml \
    qml/pages/GeneratorPage.qml \
    qml/pages/TokenPage.qml \
    qml/pages/DetailsPage.qml \
    qml/pages/VersionPickerPage.qml \
    qml/pages/SchemasPage.qml \
    rpm/harbour-ic2reactorplanner.changes \
    rpm/harbour-ic2reactorplanner.spec \
    translations/*.ts \
    qml/images/components/*.png \
    harbour-ic2reactorplanner.desktop

SAILFISHAPP_ICONS = 86x86 108x108 128x128 172x172

CONFIG += sailfishapp_i18n

TRANSLATIONS += translations/harbour-ic2reactorplanner-de.ts
