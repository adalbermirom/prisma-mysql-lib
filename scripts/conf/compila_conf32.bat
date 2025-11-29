@SET DLL_SUFIXO=1.0.dll
@SET BIN=bin32\\
@set PATH=%PATH%;C:\\MinGW\\bin\\;
@SET COMPILADOR=C:\\MinGW\\bin\\gcc.exe
@SET CC=C:\\MinGW\\bin\\gcc.exe
@SET CPP=C:\\MinGW\\bin\\g++.exe

@SET INCLUDE_PRISMA=.\\include\\
@SET DLL_PRISMA_PATH=.\\dist\\

REM coloque a prisma1.0.dll prisma na pasta pasta 'dist' que fica na raiz do repositório prisma mysql 
REM no Win é necessário linkar nessa dll.
@SET DLL_PRISMA=.\\dist\\prisma1.0.dll
@SET DLL_BIN_PATH=.\\dist\\


mkdir %DLL_BIN_PATH%
mkdir %bin%
rm %bin%*.dll



