@echo off
setlocal

:: 设置编译器路径
set MSVC_PATH="C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Tools\MSVC\14.39.33519\bin\Hostx64\x64"
set PATH=%MSVC_PATH%;%PATH%

:: 创建输出目录
if not exist "build" mkdir build
if not exist "output" mkdir output

:: 编译源文件
cl /EHsc /std:c++17 /I. ^
    main.cpp ^
    Model.cpp ^
    OverlappingModel.cpp ^
    SimpleTiledModel.cpp ^
    BitmapHelper.cpp ^
    tinyxml2.cpp ^
    /link gdiplus.lib ^
    /out:build\WaveFunctionCollapse.exe

:: 复制资源文件
xcopy /E /Y ..\samples build\samples\
xcopy /E /Y ..\tilesets build\tilesets\
copy ..\samples.xml build\samples.xml

echo Build completed!
pause