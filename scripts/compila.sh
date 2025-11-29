

############## DEFINIÇÕES DO NOME DA LIB #####################
instalar=sim
src_path="src"
nome="mysql";
fontes=" ";#coloque aqui os sources C a serem compilados juntos caso houver mais de um arquivo *.c
libs=" `mysql_config --cflags --libs` "; #coloque aqui bibiotecas prar linkar incluindo path delas se necessário, ex.:   -lm -lreadline etc.
objetos=" "; #coloque aqui arquivos objetos, caso tenha que compilar sources separadamente (arquivos *.o);
##############################################################

























. ./scripts/conf/compila_conf.sh;  #faz todo o processo de compilação a partir dos nomes acima.
. ./scripts/conf/instala_conf.sh; #para instalar





















