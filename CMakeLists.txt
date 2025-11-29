# Define a versão mínima do CMake
cmake_minimum_required(VERSION 3.10)

# Define o nome do projeto e a linguagem C
project(prisma_mysql C)

# Define a pasta de saída para a biblioteca compilada (.so)
# O arquivo libmysql1.0.so será colocado diretamente em 'exemplos/' após a compilação.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/exemplos")

# --- 1. Encontrar Dependências ---

# Tenta encontrar a biblioteca Cliente MySQL usando pkg-config
# (Requer que a biblioteca de desenvolvimento do MySQL e o pkg-config estejam instalados)
# Tenta encontrar o utilitário mysql_config no sistema.
# --- 1. Encontrar Dependências (Versão Final com mysql_config) ---

find_program(MYSQL_CONFIG NAMES mysql_config)

if(MYSQL_CONFIG)
    message(STATUS "mysql_config encontrado: ${MYSQL_CONFIG}")
    
    # Captura apenas os CFLAGS (ex: -I/usr/include/mysql)
    execute_process(COMMAND ${MYSQL_CONFIG} --cflags OUTPUT_VARIABLE MYSQL_CFLAGS_OUT)
    
    # Captura apenas os LIBS (ex: -L/usr/lib/... -lmysqlclient...)
    execute_process(COMMAND ${MYSQL_CONFIG} --libs OUTPUT_VARIABLE MYSQL_LIBS_OUT)
    
    # 1. TRATAMENTO CFLAGS: Remove a flag '-I' e o espaço inicial/final para obter o caminho puro.
    string(REGEX REPLACE "^-I" "" MYSQL_INCLUDE_PATH "${MYSQL_CFLAGS_OUT}")
    string(STRIP "${MYSQL_INCLUDE_PATH}" MYSQL_INCLUDE_PATH)

    # 2. TRATAMENTO LIBS: Apenas limpa a string de LIBS (o CMake processará as flags -L e -l)
    string(STRIP "${MYSQL_LIBS_OUT}" MYSQL_LIBRARIES)
    
    # Define as variáveis de inclusão e linkagem para uso
    set(CUSTOM_INCLUDE_DIRS "${MYSQL_INCLUDE_PATH}")
    set(CUSTOM_LIBRARIES "${MYSQL_LIBRARIES}")

else()
    message(FATAL_ERROR "O utilitário 'mysql_config' não foi encontrado.")
endif()

# --- 2. Definir a Biblioteca Compartilhada ---

# Cria o alvo (target) 'mysql_binding' como uma biblioteca compartilhada
add_library(mysql_binding SHARED src/mysql.c)

# --- 3. Definir Propriedades do Alvo ---

# Define o nome final da saída como 'mysql1.0' (resultando em libmysql1.0.so)
set_target_properties(mysql_binding PROPERTIES
    OUTPUT_NAME "mysql1.0"
)

# Adiciona os diretórios de inclusão (headers)
target_include_directories(mysql_binding PUBLIC
    # Seus headers Lua/Prisma
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    # Headers do MySQL (obtidos via mysql_config)
    ${CUSTOM_INCLUDE_DIRS}
)

# --- 4. Linkar Bibliotecas ---

# Linka contra a biblioteca cliente MySQL e a biblioteca Lua
target_link_libraries(mysql_binding PUBLIC
    # Bibliotecas do MySQL (obtidas via mysql_config)
    ${CUSTOM_LIBRARIES}
)


