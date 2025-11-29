@SET DLL_SUFIXO=1.0.dll
@SET BIN=bin64\\

REM troque os caminhos do compilador.
REM ou para agilizar baixe MinGW64 portátil e extaia na pasta C:\\
@set PASTA_COMPILADOR=C:\\MinGW64\\bin

@set PATH=%PATH%;%PASTA_COMPILADOR%;
@SET COMPILADOR=%PASTA_COMPILADOR%\\x86_64-w64-mingw32-gcc
@SET CC=%PASTA_COMPILADOR%\\x86_64-w64-mingw32-gcc
@SET CPP=%PASTA_COMPILADOR%\\x86_64-w64-mingw32-g++
@SET INCLUDE_PRISMA=.\\include\\
@SET DLL_PRISMA_PATH=.\\dist\\

REM coloque a prisma1.0.dll prisma na pasta pasta lib\\ que fica na raiz arsenal_prisma
REM no Win é necessário linkar nessa dll.
@SET DLL_PRISMA=.\\dist\\prisma1.0.dll
@SET DLL_BIN_PATH=.\\dist\\

mkdir %DLL_BIN_PATH%
mkdir %bin%
rm %bin%*.dll

