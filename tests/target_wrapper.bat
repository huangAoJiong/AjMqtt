@echo off
SetLocal EnableDelayedExpansion
(set PATH=E:\win10SoftWare\Qt\Qt5.12.8\5.12.8\mingw73_64\bin;!PATH!)
if defined QT_PLUGIN_PATH (
    set QT_PLUGIN_PATH=E:\win10SoftWare\Qt\Qt5.12.8\5.12.8\mingw73_64\plugins;!QT_PLUGIN_PATH!
) else (
    set QT_PLUGIN_PATH=E:\win10SoftWare\Qt\Qt5.12.8\5.12.8\mingw73_64\plugins
)
%*
EndLocal
