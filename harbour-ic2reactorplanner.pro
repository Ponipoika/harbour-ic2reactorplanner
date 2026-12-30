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
    qml/pages/LanguagePickerPage.qml \
    qml/pages/SchemasPage.qml \
    rpm/harbour-ic2reactorplanner.changes \
    rpm/harbour-ic2reactorplanner.spec \
    translations/*.ts \
    qml/images/components/*.png \
    harbour-ic2reactorplanner.desktop

SAILFISHAPP_ICONS = 86x86 108x108 128x128 172x172

CONFIG += sailfishapp_i18n

TRANSLATIONS += \
    translations/harbour-ic2reactorplanner-ca_ES.ts \
    translations/harbour-ic2reactorplanner-cs_CZ.ts \
    translations/harbour-ic2reactorplanner-da_DK.ts \
    translations/harbour-ic2reactorplanner-de_DE.ts \
    translations/harbour-ic2reactorplanner-et_EE.ts \
    translations/harbour-ic2reactorplanner-en_GB.ts \
    translations/harbour-ic2reactorplanner-en_US.ts \
    translations/harbour-ic2reactorplanner-es_ES.ts \
    translations/harbour-ic2reactorplanner-es_BO.ts \
    translations/harbour-ic2reactorplanner-fr_FR.ts \
    translations/harbour-ic2reactorplanner-it_IT.ts \
    translations/harbour-ic2reactorplanner-lv_LV.ts \
    translations/harbour-ic2reactorplanner-lt_LT.ts \
    translations/harbour-ic2reactorplanner-hu_HU.ts \
    translations/harbour-ic2reactorplanner-nl_NL.ts \
    translations/harbour-ic2reactorplanner-nb_NO.ts \
    translations/harbour-ic2reactorplanner-pl_PL.ts \
    translations/harbour-ic2reactorplanner-pt_PT.ts \
    translations/harbour-ic2reactorplanner-pt_BR.ts \
    translations/harbour-ic2reactorplanner-ro_RO.ts \
    translations/harbour-ic2reactorplanner-sk_SK.ts \
    translations/harbour-ic2reactorplanner-sl_SI.ts \
    translations/harbour-ic2reactorplanner-fi_FI.ts \
    translations/harbour-ic2reactorplanner-sv_SE.ts \
    translations/harbour-ic2reactorplanner-vi_VN.ts \
    translations/harbour-ic2reactorplanner-tr_TR.ts \
    translations/harbour-ic2reactorplanner-nl_BE.ts \
    translations/harbour-ic2reactorplanner-el_GR.ts \
    translations/harbour-ic2reactorplanner-bg_BG.ts \
    translations/harbour-ic2reactorplanner-ru_RU.ts \
    translations/harbour-ic2reactorplanner-tt_RU.ts \
    translations/harbour-ic2reactorplanner-uk_UA.ts \
    translations/harbour-ic2reactorplanner-mr_IN.ts \
    translations/harbour-ic2reactorplanner-hi_IN.ts \
    translations/harbour-ic2reactorplanner-bn_IN.ts \
    translations/harbour-ic2reactorplanner-pa_IN.ts \
    translations/harbour-ic2reactorplanner-gu_IN.ts \
    translations/harbour-ic2reactorplanner-ta_IN.ts \
    translations/harbour-ic2reactorplanner-te_IN.ts \
    translations/harbour-ic2reactorplanner-kn_IN.ts \
    translations/harbour-ic2reactorplanner-ml_IN.ts \
    translations/harbour-ic2reactorplanner-ja_JP.ts \
    translations/harbour-ic2reactorplanner-zh_CN.ts \
    translations/harbour-ic2reactorplanner-zh_TW.ts \
    translations/harbour-ic2reactorplanner-zh_HK.ts
