

# 🚀 Compilação e Uso da Extensão MySQL para Prisma


Este guia detalha os passos para compilar e utilizar a extensão MySQL do Prisma em ambientes Linux e Windows.



## 🐧 Compilação no Linux

Baixe ou clone do github e siga as instruções abaixo:

Para compilar a extensão no Linux, você precisa de um conjunto básico de ferramentas de desenvolvimento (build-essential) e as bibliotecas de cliente do MySQL.


### 1- Instalação das Ferramentas Essenciais

Certifique-se de que o compilador C e as ferramentas de build estejam instaladas.

Distribuições baseadas em Debian (Ubuntu, Mint, Pop!_OS):

```Bash
sudo apt update
sudo apt install build-essential
```

> 💡 Nota: O comando sudo e o nome do gerenciador de pacotes (apt) podem variar dependendo da sua distribuição Linux (por exemplo, dnf no Fedora, pacman no Arch).

*** 

### 2- Instalação das Bibliotecas do MySQL

Você precisa dos headers e das bibliotecas de desenvolvimento do cliente MySQL para que o compilador consiga vincular (linkar) a extensão.

Procure pelo pacote libmysqlclient-dev no seu gerenciador de pacotes (Synaptic, Software Center ou terminal).

Comando Sugerido (Debian/Ubuntu/Mint):

```Bash
sudo apt install libmysqlclient-dev
```

> Para outras distros Linux, é necessário adaptar o comando de instalação.


 ⚠️ `Atenção: A dependência binária (libmysqlclientXX) necessária para a execução (ex: libmysqlclient21) será instalada automaticamente. Certifique-se de instalar o pacote -dev, pois ele inclui os headers necessários para a compilação.`

### 3- Execução do Script de Compilação

Após instalar as dependências, prepare e execute o script de compilação:


Execute o script:

```Bash
bash compila.cmd
# ou 
sh compila.cmd
```

Se a compilação for bem-sucedida, o script criará e instalará o arquivo de biblioteca dinâmica (mysql.so ou libmysql1.0.so) na localização esperada pelo seu ambiente Prisma.

### Compilando com o cmake:

Siga os comandos no terminal:
```bash
mkdir build
cd build
cmake ..
make
```

Ou:

```bash
cmake -S. -Bbuild
cmake --build build

```

## 🖥️ Uso no Windows

A compilação nativa no Windows é complexa devido à necessidade de ferramentas como o MingW64 e as bibliotecas de connector do MySQL.

### 1- Binários Pré-compilados (Método Fácil)

Para facilitar, fornecemos os binários já compilados:

Acesse as pastas bin32 (para arquiteturas de 32 bits) ou bin64 (para 64 bits).

Você encontrará a DLL da extensão Prisma (provavelmente mysql.dll ou libmysql1.0.dll) e a DLL de dependência do MySQL (libmysql.dll ou similar).

### 2- Instalação Manual

Copie os dois arquivos DLL para os locais de execução:

Copie a DLL da extensão Prisma (ex: mysql1.0.dll) para a pasta de bibliotecas de addons do Prisma (geralmente C:\\prisma\\1.0\\bin\\clibs ou similar).

Copie a DLL de dependência do MySQL (ex: libmysql.dll) para a mesma pasta do executável prisma.exe.


### 3. Compilação Manual (Opção Avançada)

Se você optar por compilar manualmente no Windows, será necessário configurar o ambiente, incluindo:

Instalação e configuração do MingW64 ou similar.

Baixar e configurar o MySQL Connector/C (incluindo headers e arquivos .lib e .dll de desenvolvimento).


## 🎯 Conexão Final
Com os arquivos de biblioteca corretamente instalados (seja .so no Linux ou as DLLs no Windows), você pode agora conectar seu programa Prisma ao MySQL!

Atenciosamente,

Adalberto
