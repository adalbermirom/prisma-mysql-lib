@echo off


CALL .\\scripts\\conf\\compila_conf64.bat

@mkdir %bin%
cls

@SET LIB_NOME=mysql
@SET LIB_FONTES=.\\src\\mysql.c
@SET LIBS_PARAMS=-IMYSQL64\\include -LMYSQL64\\lib\\ -lmysql
@SET MYSQL_DLL=MYSQL64\\lib\\libmysql.dll


echo "criando lib %LIB_NOME%%DLL_SUFIXO%"

rem variáveis abaixo estão no arquivo ..\\compila_conf.bat



%compilador% -O2 -shared -o %bin%lib%lib_nome%%dll_sufixo% %lib_fontes% %LIBS_PARAMS% -I%include_prisma% %dll_prisma%


COPY %bin%lib%LIB_NOME%%DLL_SUFIXO%  %DLL_BIN_PATH%lib%LIB_NOME%%DLL_SUFIXO%

COPY %MYSQL_DLL%  %DLL_PRISMA_PATH%

echo "processo terminado"

PAUSE
