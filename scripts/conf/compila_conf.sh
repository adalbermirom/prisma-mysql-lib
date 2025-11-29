#!/bin/bash

# ===============================
# Configurações de compilação
# ===============================

DLL_SUFIXO=1.0.so
CC=gcc
CPP=g++

INCLUDE_PRISMA="./include/"
OUT_BIN_PATH="./dist/"

PRISMACLIB="/usr/local/lib/prisma/1.0/clib"

nomelib="lib${nome}${DLL_SUFIXO}"
nomec="${nome}.c ${fontes}"

if [ -n "$src_path" ]; then
    #nomelib="lib${nome}${DLL_SUFIXO}"
    nomec="${src_path}/${nomec}"
fi



echo "Compilando $nomelib ..."

if [ -n "$DEBUG" ]; then
    # DEBUG ativado
    CFLAGS="-fPIC -shared -g -O0 -DDEBUG"
    LDFLAGS="$libs"
    echo "Modo DEBUG ativado"
else
    # Release (padrão)
    CFLAGS="-fPIC -shared -O2 -DNDEBUG"
    LDFLAGS="$libs"
    echo "Modo RELEASE (padrão)"
fi

#Criando a pasta destino:
if [ -n "$OUT_BIN_PATH" ]; then
    echo mkdir -p "${OUT_BIN_PATH}"
    mkdir -p "${OUT_BIN_PATH}"
fi

# Compilação
echo $CC $CFLAGS $objetos -o "${OUT_BIN_PATH}$nomelib" $nomec -I$INCLUDE_PRISMA $LDFLAGS

$CC $CFLAGS $objetos -o "${OUT_BIN_PATH}$nomelib" $nomec -I$INCLUDE_PRISMA $LDFLAGS

# Strip somente em release
if [ -z "$DEBUG" ]; then
    strip --strip-unneeded "${OUT_BIN_PATH}$nomelib"
fi

echo "Compilação finalizada!"

echo "Verifique a pasta ${OUT_BIN_PATH}"
