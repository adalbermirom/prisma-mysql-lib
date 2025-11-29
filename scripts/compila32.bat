@echo off

CALL .\\scripts\\conf\\compila_conf32.bat

@mkdir %bin%
cls

REM Necessário ter o MinGW instalado e todos os arquivos do MySQL client (dlls e libs)
REM Vou deixar um link na página prisma mysql no github.

@SET LIB_NOME=mysql
@SET LIB_FONTES=src\\mysql.c
@SET LIBS_PARAMS=-IMYSQL32\\include\\ -LMYSQL32\\lib\\ -lmysql  --disable-stdcall-fixup
@SET MYSQL_DLL=MYSQL32\\lib\\libmysql.dll


echo "criando lib %LIB_NOME%%DLL_SUFIXO%"

rem variáveis abaixo estão no arquivo ..\\compila_conf.bat


%compilador% -O2 -shared -o %bin%lib%lib_nome%%dll_sufixo% %lib_fontes% %LIBS_PARAMS% -I%include_prisma% %dll_prisma%


COPY %bin%lib%LIB_NOME%%DLL_SUFIXO%  %DLL_BIN_PATH%lib%LIB_NOME%%DLL_SUFIXO%

COPY %MYSQL_DLL%  %DLL_PRISMA_PATH%

echo "processo terminado"

PAUSE
