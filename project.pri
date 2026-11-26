!isEmpty(PROJECT_PRI_INCLUDED):error("project.pri already included")
PROJECT_PRI_INCLUDED = 1

# 定义项目版本号
VERSION = 4.1.0.0

DEFINES += LVC_TEST

CONFIG += c++11
CONFIG += skip_target_version_ext
CONFIG -= qml_debug

##################################
# Release版本下禁止编译器优化
QMAKE_CXXFLAGS_RELEASE += -O0
QMAKE_CFLAGS_RELEASE += -O0
##################################

##################################
# Release版本下 使用QT的钩子函数打印日志生效
#DEFINES += QT_MESSAGELOGCONTEXT
##################################

defineReplace(qtLibraryTargetName) {
   unset(LIBRARY_NAME)
   LIBRARY_NAME = $$1
   CONFIG(debug, debug|release) {
      !debug_and_release|build_pass {
          mac:RET = $$member(LIBRARY_NAME, 0)_debug
              else:RET = $$member(LIBRARY_NAME, 0)d
      }
   }
   isEmpty(RET):RET = $$LIBRARY_NAME
   return($$RET)
}

defineReplace(qtLibraryName) {
   RET = $$qtLibraryTargetName($$1)
#   win32 {
#      VERSION_LIST = $$split(PROJECT_VERSION, .)
#      RET = $$RET$$first(VERSION_LIST)
#   }
   return($$RET)
}


defineReplace(qtStaticLibraryName) {
   RET = $$qtLibraryTargetName($$1)
   return($$RET)
}

defineTest(minQtVersion) {
    maj = $$1
    min = $$2
    patch = $$3
    isEqual(QT_MAJOR_VERSION, $$maj) {
        isEqual(QT_MINOR_VERSION, $$min) {
            isEqual(QT_PATCH_VERSION, $$patch) {
                return(true)
            }
            greaterThan(QT_PATCH_VERSION, $$patch) {
                return(true)
            }
        }
        greaterThan(QT_MINOR_VERSION, $$min) {
            return(true)
        }
    }
    greaterThan(QT_MAJOR_VERSION, $$maj) {
        return(true)
    }
    return(false)
}

defineReplace(stripSrcDir) {
    return($$relative_path($$absolute_path($$1, $$OUT_PWD), $$_PRO_FILE_PWD_))
}

# 单元测试相关
QTC_BUILD_TESTS = $$(QTC_BUILD_TESTS)
!isEmpty(QTC_BUILD_TESTS):TEST = $$QTC_BUILD_TESTS

!isEmpty(BUILD_TESTS):TEST = 1

isEmpty(TEST):CONFIG(debug, debug|release) {
#    !debug_and_release|build_pass {
#        TEST = 1
#    }
}

isEmpty(PROJECT_LIBRARY_BASENAME) {
    PROJECT_LIBRARY_BASENAME = lib
}

equals(TEST, 1) {
    QT +=testlib
    DEFINES += WITH_TESTS
}

# 定义项目源文件目录地址
PROJECT_SOURCE_TREE = $$PWD


# 定义项目编译目录地址
isEmpty(PROJECT_BUILD_TREE) {
    sub_dir = $$_PRO_FILE_PWD_
    sub_dir ~= s,^$$re_escape($$PWD),,
    PROJECT_BUILD_TREE = $$clean_path($$OUT_PWD)
    PROJECT_BUILD_TREE ~= s,$$re_escape($$sub_dir)$,,
}

# 项目编译可执行文件目录路径
win32 {
CONFIG(debug, debug|release) {
    PROJECT_BIN_PATH = $$PROJECT_SOURCE_TREE/bin/Debug
}
else {
    PROJECT_BIN_PATH = $$PROJECT_SOURCE_TREE/bin/Release
}
}
unix {
CONFIG(debug, debug|release) {
    PROJECT_BIN_PATH = $$PROJECT_SOURCE_TREE/bin/Debug_Linux
}
else {
    PROJECT_BIN_PATH = $$PROJECT_SOURCE_TREE/bin/Release_Linux
}
}

# 生成文件路径
PROJECT_APP_PATH        = $$PROJECT_BIN_PATH
PROJECT_LIB_PATH        = $$PROJECT_BIN_PATH
PROJECT_PLUGIN_PATH     = $$PROJECT_BIN_PATH/plugin
PROJECT_STATICLIB_PATH  = $$PROJECT_BIN_PATH/lib
PROJECT_DOC_PATH        = $$PROJECT_BIN_PATH/doc
PROJECT_DATA_PATH       = $$PROJECT_BIN_PATH/data

# 相对路劲
RELATIVE_PLUGIN_PATH = $$relative_path($$PROJECT_PLUGIN_PATH, $$PROJECT_BIN_PATH)
RELATIVE_DOC_PATH = $$relative_path($$PROJECT_DOC_PATH, $$PROJECT_BIN_PATH)
RELATIVE_DATA_PATH = $$relative_path($$PROJECT_DATA_PATH, $$PROJECT_BIN_PATH)
RELATIVE_STATICLIB_PATH = $$relative_path($$PROJECT_STATICLIB_PATH, $$PROJECT_BIN_PATH)


# 接口头文件路径
PROJECT_INCLUDE_PATH = $$PROJECT_SOURCE_TREE/include
INCLUDEPATH += $$PROJECT_INCLUDE_PATH
DESTDIR = $$PROJECT_BIN_PATH
