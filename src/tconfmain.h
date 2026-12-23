/*
 * Copyright (C) 2025, 2026 by Andreas Theofilu <andreas@theosys.at>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software Foundation,
 * Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301  USA
 */
#ifndef TCONFMAIN_H
#define TCONFMAIN_H

#include <QString>
#include <QDateTime>
#include <QList>
#include <QColor>
#include <QFont>

#include "tpaneltypes.h"
#include "tpagehandler.h"

namespace ConfigMain
{
    typedef struct PROJECTINFO_t
    {
        bool protection{false};
        QString password;
        QString jobName;
        QString panelType;
        QSize panelSize;
        QString revision;
        QString designer;
        QString dealer;
        QString company;
        QString copyright;
        QString comment;
        QDateTime date;
        QDateTime lastDate;
        QString logLevel;
        QString logFile;
    }PROJECTINFO_t;

    typedef struct FILELIST_t
    {
        QString mapFile;
        QString colorFile;
        QString fontFile;
        QString themeFile;
        QString buttonFile;
        QString appFile;
        QString logFile;
        QString iconFile;           // G4 backward compatibility
        QStringList paletteFiles;   // G4 backward compatibility
    }FILELIST_t;

    typedef struct SETUP_t
    {
        int portCount{21};
        int setupPort{0};
        QString powerUpPage;
        QList<QString> powerUpPopups;
        QString startupString;
        QString wakeupString;
        QString sleepString;
        QString shutdownString;
        QString idlePage;
        QString inactivityPage;
        int idleTimeout{0};
        int screenWidth{1920};
        int screenHeight{1024};
        bool screenRotate{false};
        int batteryLevelPort{0};
        int batteryLevelCode{100};
        int marqeeSpeed{1};
        QString fontName;
        int fontSize{10};
    }SETUP_t;

    typedef struct PAGEENTRY_t
    {
        QString name;
        int pageID{0};
        Page::PAGE_TYPE type{Page::PT_UNKNOWN};
        QString file;
        QString group;
        bool isValid{true};
        PANELTYPE_t popupType{PN_UNDEFINED};
    }PAGEENTRY_t;

    typedef struct SUBPAGEITEMS_t
    {
        int index{0};
        QString pageName;
        int pageID{0};
    }SUBPAGEITEMS_t;

    typedef struct SUBPAGESET_t
    {
        int id{0};
        QString name;
        int pgWidth{0};
        int pgHeight{0};
        QList<SUBPAGEITEMS_t> items;
    }SUBPAGESET_t;

    typedef struct MAPLIST_t
    {
        int id{0};
        QString map;
    }MAPLIST_t;

    typedef struct DATAMAP_t
    {
        QString type;
        QString sort;
        QString dynMapName;
        QList<MAPLIST_t> dataMap;
        QStringList sortList;
    }DATAMAP_t;

    // Structure to define access to devices like cameras etc.
    typedef struct RESOURCE_t
    {
        QString type;
        QString name;
        QString protocol;
        QString host;
        QString path;
        QString file;
        QString user;
        QString password;
        QString format;
        int refreshRate{0};
        bool refreshStart{false};
        QList<DATAMAP_t> dataMapList;   // for listviews
    }RESOURCE_t;

    typedef enum
    {
        DM_UNKOWN,
        DM_LISTVIEW
    }TYPEDATAMAP_t;

    typedef enum
    {
        SORT_NONE,
        SORT_ASC,
        SORT_DESC,
        SORT_ADVANCED
    }SORTMAP_t;

    typedef struct DATASOURCE_t
    {
        QString name;
        QString protocol;       // HTTP, HTTPS
        QString host;
        QString path;
        QString file;
        QString user;
        QString password;
        int refreshRate{0};
        bool force{false};      // True data is forced
        QString format;         // xport-s | csv | csv-headers
        // Datamap
        TYPEDATAMAP_t type{DM_UNKOWN};
        SORTMAP_t sort{SORT_NONE};
        QString mapIdT1;        // Column name?
        QString mapIdT2;        // Column name?
        QString mapIdI1;        // Image to show (optional)
        QStringList sortOrder;
        QString sortQuery;      // Only if sort order = SORT_ADVANCED
        bool live{false};       // Internal use; TRUE = there was a successfull live data request.
        // For CSV specifying
        QString delimiter;      // The delimiter for the columns of a CSV
        bool quoted{false};     // TRUE = The string is quoted with a character
        int headlines{0};       // The number of headlines
    }DATASOURCE_t;

    typedef struct PALETTELIST_t
    {
        QString name;
        QString file;
        int paletteID{0};
    }PALETTELIST_t;

    typedef struct DGITEMS_t    // drop goup items
    {
            int index{0};       // index number
            int pgID{0};        // page ID
            QString pgName;     // name of page
            int btnID{0};       // button ID
            QString btnName;    // name of button
            int port{0};        // port number of button
            int code{0};        // channel number of button
    }DGITEMS_t;

    typedef struct DROPGROUPS_t
    {
        int id{0};                  // ID of drop group
        QString name;               // name of drop group
        QList<DGITEMS_t> dgItems;   // All items (buttons) ordered to the group
    }DROPGROUPS_t;

    typedef struct CONFMAIN_t
    {
        int fileVersion{1};
        QString fileName;
        PROJECTINFO_t projectInfo;
        FILELIST_t fileList;
        SETUP_t setup;
        QList<PAGEENTRY_t> pageList;
        QList<PAGEENTRY_t> popupList;
        QList<SUBPAGESET_t> subPageSet;
        QList<RESOURCE_t> resourceList;
        QList<DATASOURCE_t> dataSourceList;
        QList<PALETTELIST_t> paletteList;
        QList<DROPGROUPS_t> dropgroups;
    }CONFMAIN_t;
};

class QDomElement;

class TConfMain
{
    public:
        TConfMain();
        ~TConfMain();

        static TConfMain& Current();
        static void clear();

        void createNew(const QString& file, const QString& pname, const QString& project);
        void addPage(const QString& name, int num);
        void addPopup(const QString& name, int num);
        void renamePage(int num, const QString& name);
        void renamePopup(int num, const QString& name);
        void deletePage(const QString& name);
        void deletePopup(const QString& name);
        void deleteDragDropGroup(const QString &name);
        bool readProject(const QString& path);
        void saveProject();
        void removeDynamicImage(const QString& name);
        void removeDynamicData(const QString& name);
        bool isAMX() { return mAMX; }
        bool isG5() { return mG5; }
        bool isSubpage(int pageID);
        void reset();

        // Setter
        void setDefaultPanelType(TPanelType::PANELTYPE_t pt) { mPanType = pt; }
        void setProjectInfo(const ConfigMain::PROJECTINFO_t& pi);
        void setSetup(const ConfigMain::SETUP_t& setup);
        void setFileName(const QString& fn);
        void setPathTemporary(const QString& path) { mPathTemporary = path; }
        void setFileNameAuto(bool a) { mFileNameAuto = a; }
        void setColorBackground(const QColor& col) { mColorBackground = col; }
        void setColorText(const QColor& col) { mColorText = col; }
        void setFontBase(const QFont& font);
        void setFontBaseSize(int size);
        void setFontFileName(const QString& name);
        void setMapsFileName(const QString& name);
        void setIconFileName(const QString& name);
        void setDynamicResource(const ConfigMain::RESOURCE_t& res);
        void setDynamicData(const ConfigMain::DATASOURCE_t& data);
        void setSubPageSet(QList<ConfigMain::SUBPAGESET_t>& set);
        void setAMX(bool amx) { mAMX = amx; }
        void setG5(bool g5) { mG5 = g5; }
        void setDropGroups(const QList<ConfigMain::DROPGROUPS_t> &groups);
        // Getter
        QString getPanelType() { if (mConfMain) return mConfMain->projectInfo.panelType; else return QString(); }
        TPanelType::PANELTYPE_t getDefaultPanelType() { return mPanType; }
        QString getJobName() { if (mConfMain) return mConfMain->projectInfo.jobName; else return QString(); }
        QString getFileName();
        QSize getPanelSize();
        ConfigMain::PROJECTINFO_t getProjectInfo() { if (mConfMain) return mConfMain->projectInfo; else return ConfigMain::PROJECTINFO_t(); }
        bool getFileNameAuto() { return mFileNameAuto; }
        ConfigMain::SETUP_t getSetup() { if (mConfMain) return mConfMain->setup; else return ConfigMain::SETUP_t(); }
        QList<QString> getAllPages();
        QList<QString> getAllPopups();
        QColor& getColorBackground() { return mColorBackground; }
        QColor& getColorText() { return mColorText; }
        QFont getFontBase();
        int getFontBaseSize();
        QString getFontFile() { if (mConfMain) return mConfMain->fileList.fontFile; else return QString(); }
        QString getPathTemporary() { return mPathTemporary; }
        QString getMapsFile() { if (mConfMain) return mConfMain->fileList.mapFile; else return QString(); }
        QString getIconFile() { if (mConfMain) return mConfMain->fileList.iconFile; else return QString(); }
        QString getColorFile() { if (mConfMain) return mConfMain->fileList.colorFile; else return QString(); }
        QStringList getPaletteFiles();
        ConfigMain::RESOURCE_t getDynamicResource(const QString& name);
        QList<ConfigMain::RESOURCE_t> getAllDynamicResources() { if (mConfMain) return mConfMain->resourceList; else return QList<ConfigMain::RESOURCE_t>(); }
        ConfigMain::DATASOURCE_t getDynamicData(const QString& name);
        QList<ConfigMain::DATASOURCE_t>& getAllDynamicData();
        int getSetupPort() { if (mConfMain) return mConfMain->setup.setupPort; else return 0; }
        QString getUrl(const ConfigMain::RESOURCE_t& data);
        QString getUrl(const ConfigMain::DATASOURCE_t& data);
        QStringList getSubPageSets();
        QList<ConfigMain::SUBPAGESET_t> getSubPageSetList(int id = -1);
        int getSubPageID(const QString& name);
        int getNextSubPageSetID();
        QList<ConfigMain::DROPGROUPS_t> getDropGroups();
        int getDragDropGroupID(const QString &name);

        bool haveDynamicResource(const QString& name);

    protected:
        void initConfig(bool force=false);
        bool readProjectAMX(const QString& file);

    private:
        void parseVersionInfo(const QDomElement &versionInfo);
        void parseProjectInfo(const QDomElement &projectInfo);
        void parseSupportFileList(const QDomElement &supportFileList);
        void parsePanelSetup(const QDomElement &panelSetup);
        void parsePageList(const QDomElement &pageList);
        void parseResourceList(const QDomElement &resourceList);
        void parsePaletteList(const QDomElement &paletteList);
        void parseSubPageSet(const QDomElement& subPageSet);
        void parseDropGroups(const QDomElement& subPageSet);

        static TConfMain *mCurrent;

        ConfigMain::CONFMAIN_t *mConfMain{nullptr};
        QString mFileName;          // The path and file name of the project
        QString mPathTemporary;     // Directory which contains the plain files
        QString mJobName;           // Also called project name
        QString mPageName;          // Main page
        TPanelType::PANELTYPE_t mPanType{TPanelType::PAN_VARIA_SL50};
        QColor mColorBackground{qRgb(0xff, 0xff, 0xff)};
        QColor mColorText{qRgb(0, 0, 0)};
        bool mFileNameAuto{false};  // TRUE = File name is auto generated
        bool mAMX{false};           // TRUE = Read a TP4 or TP5 file.
        bool mG5{false};            // If mAMX is TRUE and this is TRUE then we read an AMX G5 file.
};

#endif // TCONFMAIN_H
