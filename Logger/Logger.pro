QT +=  concurrent widgets
# 指定构建模板
TEMPLATE = lib

# 指定目标文件名
TARGET = glog

# 配置信息
CONFIG += staticlib


CONFIG(debug,debug|release){
    DESTDIR = $$PWD/../lib/Debug
}
CONFIG(release,debug|release){
    DESTDIR = $$PWD/../lib/Release
}



# The following define makes your compiler emit warnings if you use
# any Qt feature that has been marked deprecated (the exact warnings
# depend on your compiler). Please consult the documentation of the
# deprecated API in order to know how to port your code away from it.
DEFINES += QT_DEPRECATED_WARNINGS HAVE_SNPRINTF HAVE_SNPRINTF GLOG_NO_ABBREVIATED_SEVERITIES GOOGLE_GLOG_DLL_DECL=

# You can also make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
# You can also select to disable deprecated APIs only up to a certain version of Qt.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

win32 {
    message("win")

    DEFINES += OS_WIN

    INCLUDEPATH += $$PWD/windows

    HEADERS += windows/config.h \
               windows/port.h \
               windows/glog/log_severity.h \
               windows/glog/logging.h \
               windows/glog/raw_logging.h \
               windows/glog/stl_logging.h \
               windows/glog/vlog_is_on.h \

    SOURCES += windows/port.cc \
               signalhandler.cc \
}

android{
    DEFINES += OS_ANDROID
    message("android")

    TARGET = glog_$${QT_ARCH}

    INCLUDEPATH += $$PWD/android

    HEADERS += android/config.h \
               android/glog/log_severity.h \
               android/glog/logging.h \
               android/glog/raw_logging.h \
               android/glog/stl_logging.h \
               android/glog/vlog_is_on.h \

    SOURCES += signalhandler.cc \
}

linux: !android | macx {
    message("linux or macx")
    DEFINES += _DARWIN_C_SOURCE
    INCLUDEPATH += $$PWD/mac

    HEADERS += mac/config.h \
               mac/glog/log_severity.h \
               mac/glog/logging.h \
               mac/glog/raw_logging.h \
               mac/glog/stl_logging.h \
               mac/glog/vlog_is_on.h \

    SOURCES += signalhandler.cc \
}

HEADERS += base/mutex.h \
           base/commandlineflags.h  \
           base/googleinit.h        \
           symbolize.h \
           utilities.h \
           demangle.h \
           CLog.h \
           CLog.h

SOURCES += demangle.cc \
           raw_logging.cc \
           logging.cc \
           symbolize.cc \
           utilities.cc \
           vlog_is_on.cc \
           CLog.cpp

!isEmpty(target.path): INSTALLS += target
