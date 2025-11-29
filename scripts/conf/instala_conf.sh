if [ "$instalar" = "sim" ]; then
    echo "Digite sua senha para instalar ou Ctrl+C para sair:"
    
    if sudo cp "${OUT_BIN_PATH}${nomelib}" "${PRISMACLIB}"; then
        echo "Arquivo instalado com sucesso."
    else
        echo "Erro ao copiar o arquivo!"
        exit 1
    fi

    echo "Processo terminado... ENTER para sair..."
    read -r g
fi
