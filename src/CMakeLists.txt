cmake_minimum_required(VERSION 3.26)

project(tsurface VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS LinguistTools)
qt_standard_project_setup(I18N_TRANSLATED_LANGUAGES en de gr)
qt6_add_translations(tsurface QM_FILES_OUTPUT_VARIABLE qm_files)

find_package(QT NAMES Qt6 REQUIRED COMPONENTS Widgets Core Gui Network Xml)
find_package(Qt6 REQUIRED COMPONENTS Widgets Core Gui Network Xml)

if(${QT_VERSION_MAJOR} LESS 6)
    message(FATAL_ERROR "Qt with version ${QT_VERSION} is not supported!")
endif()

if(APPLE)
    link_directories("/opt/homebrew/opt/libarchive/lib")
    link_directories("/opt/homebrew/opt/fontconfig/lib")
    link_directories("/opt/homebrew/opt/openssl/lib")
    include_directories("/opt/homebrew/opt/libarchive/include")
    include_directories("/opt/homebrew/opt/fontconfig/include")
    include_directories("/opt/homebrew/opt/openssl/include")
    set(LibArchive_INCLUDE_DIR "/opt/homebrew/opt/libarchive/include")
endif(APPLE)

# Add the source directory to the automatically included directories.
# This is needed to solve the directory path for the customized widgets included
# some dialogs.
message(STATUS "Including directory: ${PROJECT_SOURCE_DIR}/")
include_directories(${PROJECT_SOURCE_DIR}/)

find_package(OpenSSL REQUIRED)
find_package(LibArchive REQUIRED)
find_package(Fontconfig REQUIRED)

qt_add_executable(tsurface
    main.cpp
    tsurface.cpp
    tsurface.ui
    terror.cpp
    terror.h
    tconfig.cpp
    tconfig.h
    tconfmain.cpp
    tconfmain.h
    tpaneltypes.h
    tpaneltypes.cpp
    tpagetree.h
    tpagetree.cpp
    tpagehandler.cpp
    tpagehandler.h
    tobjecthandler.cpp
    tobjecthandler.h
    tpopuplist.cpp
    tpopuplist.h
    tpopuplist.ui
    tfonts.cpp
    tfonts.h
    tgraphics.cpp
    tgraphics.h
    tmisc.h
    tmisc.cpp
    tmaps.cpp
    tmaps.h
    tcrypt.cpp
    tcrypt.h
    base64.cpp
    base64.h
    tsurfacereader.cpp
    tsurfacereader.h
    tsurfacewriter.cpp
    tsurfacewriter.h
    tnewprojectdialog.cpp
    tnewprojectdialog.h
    tnewprojectdialog.ui
    tprojectproperties.cpp
    tprojectproperties.h
    tprojectproperties.ui
    taddpagedialog.cpp
    taddpagedialog.h
    taddpagedialog.ui
    taddpopupdialog.cpp
    taddpopupdialog.h
    taddpopupdialog.ui
    tresourcedialog.cpp
    tresourcedialog.h
    tresourcedialog.ui
    trenamefiledialog.cpp
    trenamefiledialog.h
    trenamefiledialog.ui
    tdynamicimagedialog.cpp
    tdynamicimagedialog.h
    tdynamicimagedialog.ui
    tdynamicdatadialog.cpp
    tdynamicdatadialog.h
    tdynamicdatadialog.ui
    tdatamapdialog.cpp
    tdatamapdialog.h
    tdatamapdialog.ui
    ttextboxdialog.cpp
    ttextboxdialog.h
    ttextboxdialog.ui
    tcharactermapdialog.cpp
    tcharactermapdialog.h
    tcharacterwidget.cpp
    tcharacterwidget.h
    tdownloader.cpp
    tdownloader.h
    tpropertiesgeneral.cpp
    tpropertiesgeneral.h
    tpropertiesprogramming.cpp
    tpropertiesprogramming.h
    tpropertiesstates.cpp
    tpropertiesstates.h
    tpropertiesevents.h
    tpropertiesevents.cpp
    tworkspacehandler.cpp
    tworkspacehandler.h
    ttexteditdialog.cpp
    ttexteditdialog.h
    ttexteditdialog.ui
    tvalidateport.cpp
    tvalidateport.h
    tcanvaswidget.cpp
    tcanvaswidget.h
    tresizablewidget.cpp
    tresizablewidget.h
    tbitmapdialog.cpp
    tbitmapdialog.h
    tbitmapdialog.ui
    telementwidgetcombo.cpp
    telementwidgetcombo.h
    tbitmapselectdialog.cpp
    tbitmapselectdialog.h
    tbitmapselectdialog.ui
    tgradientcolordialog.cpp
    tgradientcolordialog.h
    tgradientcolordialog.ui
    tpreferencesdialog.cpp
    tpreferencesdialog.h
    tpreferencesdialog.ui
    tsoundselectdialog.cpp
    tsoundselectdialog.h
    tsoundselectdialog.ui
    tsubpagesetdialog.cpp
    tsubpagesetdialog.h
    tsubpagesetdialog.ui
    tlistviewcomponentsdialog.cpp
    tlistviewcomponentsdialog.h
    tlistviewcomponentsdialog.ui
    teventactionsdialog.cpp
    teventactionsdialog.h
    teventactionsdialog.ui
    tcustomactiondialog.cpp
    tcustomactiondialog.h
    tcustomactiondialog.ui
    tpalettedialog.cpp
    tpalettedialog.h
    tpalettedialog.ui
    tdroptargetdialog.cpp
    tdroptargetdialog.h
    tdroptargetdialog.ui
    telementbitmapselector.cpp
    telementbitmapselector.h
    telementwidgettext.cpp
    telementwidgettext.h
    telementwidgetfont.cpp
    telementwidgetfont.h
    telementtexteffect.cpp
    telementtexteffect.h
    telementbordername.cpp
    telementbordername.h
    telementgradientcolors.cpp
    telementgradientcolors.h
    telementlineedit.cpp
    telementlineedit.h
    telementspinbox.cpp
    telementspinbox.h
    telementspinboxdouble.cpp
    telementspinboxdouble.h
    telementcolorselector.cpp
    telementcolorselector.h
    telementsound.cpp
    telementsound.h
    telementsinglebitmap.cpp
    telementsinglebitmap.h
    telementlistviewcomponents.cpp
    telementlistviewcomponents.h
    telementevent.cpp
    telementevent.h
    telementspintext.cpp
    telementspintext.h
    telementspincustom.cpp
    telementspincustom.h
    tcheckerboardwidget.h
    tcheckerboardwidget.cpp
    tsubviewarea.cpp
    tsubviewarea.h
    tlistviewmock.cpp
    tlistviewmock.h
    tdrawobject.cpp
    tdrawobject.h
    tdrawtext.h
    tdrawtext.cpp
    tdrawimage.h
    tdrawimage.cpp
    tdrawborder.cpp
    tdrawborder.h
    tdrawbgslider.cpp
    tdrawbgslider.h
    tconverticons.cpp
    tconverticons.h
    tconvertcolors.cpp
    tconvertcolors.h
    tcustomitem.cpp
    tcustomitem.h
    tcombobutton.cpp
    tcombobutton.h
    tlineeditelide.cpp
    tlineeditelide.h
    tcolorpicker.cpp
    tcolorpicker.h
    tpalette.cpp
    tpalette.h
    tcolorfield.cpp
    tcolorfield.h
    tcolorpreview.cpp
    tcolorpreview.h
    tcolorbrightnesspicker.cpp
    tcolorbrightnesspicker.h
    tcolordialog.cpp
    tcolordialog.h
    tcolorpaletteswatch.cpp
    tcolorpaletteswatch.h
    tqmap.cpp
    tqmap.h
    tundoredo.cpp
    tundoredo.h
    tfsfreader.cpp
    tfsfreader.h
    readtp4.cpp
    readtp4.h
    expand.cpp
    expand.h
    tscramble.cpp
    tscramble.h
    tpageelements.cpp
    tpageelements.h
    tsurface.qrc
    borders.qrc
    sliders.qrc
    fonts.qrc
    sounds.qrc
)

# Use the Widgets module from Qt 6.
target_link_libraries(tsurface PRIVATE Qt6::Core Qt6::Widgets Qt6::Network Qt6::Xml archive fontconfig ssl crypto z)

# Install the executable
install(TARGETS tsurface DESTINATION bin)
install(FILES ${qm_files} DESTINATION /usr/share/tsurface)
