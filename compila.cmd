: << 'END_WIN'
@ECHO OFF
cls
:: Executa em Windows CMD
:: No  win basta dar duplo clique no arquivo
call .\\scripts\\compila.bat

EXIT /B
END_WIN

# Aqui execute em linux
# Para executar este script, use: basch script.cmd
bash ./scripts/compila.sh
exit 

