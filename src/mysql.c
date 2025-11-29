/*
** $Id: mysql.c,v 0.2 nov de 2025 Adalberto $

** Basic mysql library access for Prisma.
* 
*  Prisma is a modification of lua interpreter that increases new functions and traslates them to pt_BR
*  instead english
--[[[
   \fonte MySQL
   \resumo Biblioteca MySQL binding para linguagem Prisma.
   \autor Adalberto
   \versao mysql-0.2

]]
*/






#define __version__ "mysql para Prisma mysql-0.2"

#define __ver_maior 0
#define __ver_menor 2

#include <string.h>
//#include <my_global.h>

#include <mysql.h>

typedef char my_bool;
#include <mysql.h>
#include "prisma.h" //prisma headers..
#include "lauxlib.h"
#include "prismalib.h"

// --- Tipos ---
#ifndef uint
typedef unsigned int uint;
#endif

#ifndef ulong
typedef unsigned long ulong;
#endif

// --- Macros de Verificação ---

#define check_tab(L, idx) \
    luaL_checktype(L, (idx), LUA_TTABLE)

#define aux_check_lightuserdata(L, idx) \
    luaL_checktype(L, (idx), LUA_TLIGHTUSERDATA)

#define LMSQL_ERROR(L, userdata, msg) \
    if (!(userdata)) luaL_error(L, (msg))


// --- Macros de Manipulação de Tabela (Safe Mode) ---
#define field_push_str(L, str, field) \
    do { lua_pushstring(L, str); lua_setfield(L, -2, field); } while(0)

#define field_push_num(L, num, field) \
    do { lua_pushnumber(L, num); lua_setfield(L, -2, field); } while(0)

#define field_push_int(L, num, field) \
    do { lua_pushinteger(L, num); lua_setfield(L, -2, field); } while(0)

#define field_push_tab(L, idx, field) \
    do { lua_pushvalue(L, idx); lua_setfield(L, -2, field); } while(0)

#define field_push_cfunc(L, func, field) \
    do { lua_pushcfunction(L, func); lua_setfield(L, -2, field); } while(0)



void *check_lighud(lua_State*L,int idx){
	aux_check_lightuserdata(L, idx);
	return lua_touserdata(L, idx);	
}

/*
--[[[
\fn mysql.crie_bd
\resumo Cria um novo banco de dados no servidor conectado.

\param conexao {tabela} - O objeto de conexão retornado por mysql.conecte().
\param nome_bd {string} - O nome do banco de dados a ser criado.
\obs Por segurança, este nome não pode conter crases (`) ou ponto e vírgula (;).
\param se_nao_existe {numero|nulo} - (Opcional) Se for 1, adiciona a cláusula "IF NOT EXISTS".

\retorno err {string|nulo} - Retorna nulo em caso de sucesso, ou uma string com a mensagem de erro em caso de falha.

\h3 Exemplo:
\codigo
    
    local host, user, senha, nome_bd = 'localhost','root','senha';
    local sock = '/opt/lampp/var/mysql/mysql.sock'; //usado no Linux, em Windows deixe nulo.
                                                 
    local con, err = mysql.conecte(host, user, senha, nulo, nulo, sock);
    
    se err entao erro(err); fim
    
    // Tenta criar o banco 'sistema_v1'
    // O argumento '1' evita erro se o banco já existir
    err = mysql.crie_bd(con, "sistema_v1", 1);

    se err entao
        imprima("Falha ao criar banco: " .. err);
    senao
        imprima("Banco criado ou verificado com sucesso!");
    fim
\codigo--
]]
  funcao con:crie_bd()
*/

static int p_mysql_create_db (lua_State*L){
    check_tab(L, 1);
    lua_getfield(L,1,"con");
    MYSQL *con=check_lighud(L,-1);
    LMSQL_ERROR(L,con,"conexao MySQL invalida"); 
 
    size_t len;
    const char *bd = luaL_checklstring(L,2,&len);
 
    /* por segurança, evitando sql injection */
    if (strchr(bd, '`') || strchr(bd, ';')) {
        lua_pushstring(L, "Erro: Nome do banco de dados contem caracteres invalidos.");
        return 1;
    }
 
    char mode[30] = " ";//empty string - default
 
    const char *fmt = "CREATE DATABASE%s `%s`";
    int m_exists = 0; if(lua_isnumber(L,3)) m_exists = luaL_checknumber(L,3);
    
    if(m_exists==1) strcpy(mode, (char*)" IF NOT EXISTS ");
 
 
    // Calcula o bytes necessários:
    int bytes_needed = snprintf(NULL, 0, fmt, mode, bd); // Calcula o tamanho necessário
 
    char cmd[256];
    char * cmd_ptr = cmd;
 
    if (bytes_needed > 256){
	    cmd_ptr = (char*)malloc(bytes_needed + 1);
    }
 
    if (cmd_ptr == NULL) { /* handle error */
        lua_pushstring(L, "Erro: memoria insuficiente.");
        return 1;
    }

    snprintf(cmd_ptr, bytes_needed + 1, fmt, mode, bd);
 
    int ret = mysql_query(con, cmd_ptr); 
    if (cmd_ptr != cmd) {
	    free(cmd_ptr);
    }
 
    if(ret) {
	    lua_pushstring(L, mysql_error(con));//error msg
	    return 1;
    }
 
    // SUCESSO: Retorna nil (Para manter compatibilidade)
    lua_pushnil(L);
    return 1;
}


/*
--[[[
\fn con:feche
\resumo Fecha a conexão com o servidor MySQL e libera os recursos alocados.

\param conexao {tabela} - O objeto de conexão retornado por mysql.conecte(). Pode ser chamada como método: con:feche().

\retorno nulo - A função não retorna nenhum valor.

\obs Esta função é segura. Ao ser executada, ela define internamente a conexão como nula. Se você tentar fechar a mesma conexão duas vezes, a segunda chamada será ignorada silenciosamente, evitando erros fatais.

\h3 Exemplo:
\codigo
    local con, err = mysql.conecte("localhost", "root", "senha");
    se err entao erro(err) fim

    -- ... usa o banco ...

    con:feche(); -- Fecha a conexão
    
    -- Se tentar usar ou fechar de novo, é seguro:
    con:feche(); -- Não faz nada, não dá erro.
\codigo--
]]
funcao con:feche()
*/

static int p_mysql_close(lua_State*L){
    check_tab(L, 1);
    
    // 1. Obtém a conexão
    lua_getfield(L, 1, "con");
    if (lua_isnil(L, -1)) {
        lua_pop(L, 1); // Limpa o nil da pilha
        return 0;      // Retorna silenciosamente, sem erro
    }
	
    MYSQL *con = check_lighud(L, -1);
    
    // Remove o userdata da pilha (boa prática)
    lua_pop(L, 1); 

    // 2. Verifica se já não está fechada ou nula
    if (con == NULL) {
        // Se já estiver fechada, apenas retorna (ou lança erro se preferir)
        return 0; 
    }

    // Fecha a conexão real
    mysql_close(con);

    // [SEGURANÇA] Define o campo "con" da tabela como nil
    // Isso impede uso posterior ou fechamento duplo
    lua_pushnil(L);
    lua_setfield(L, 1, "con");

    return 0;
}


/*
--[[[
\fn mysql.obt_cliente_info
\resumo Retorna uma string representando a versão da biblioteca cliente MySQL instalada.

<p>
Esta função não requer uma conexão ativa, pois retorna a informação da DLL ou biblioteca Shared Object (.so) do MySQL que o Prisma está usando.
</p>

\param nenhum - Não recebe argumentos.

\retorno info {string} - Uma string contendo a versão (ex: "10.5.8-MariaDB" ou "8.0.23").

\h3 Exemplo:
\codigo
    local info = mysql.obt_cliente_info();
    imprima("Versão da Lib MySQL: " .. info);
\codigo--
]]

funcao mysql.obt_cliente_info()
*/
static int p_mysql_get_client_info(lua_State*L){
  lua_pushstring(L,mysql_get_client_info());
  return 1;	
}



/*
--[[[
\fn con:erro
\resumo Retorna a mensagem de erro da última operação MySQL executada na conexão.

<p>
Esta função consulta o estado interno da conexão e retorna uma string descrevendo o último erro ocorrido.
Se não houve erro na operação anterior, retorna uma string vazia "".
</p>

\param conexao {tabela} - O objeto de conexão retornado por mysql.conecte().

\retorno msg {string} - A descrição do erro ou string vazia.

\h3 Exemplo:
\codigo
    local con = mysql.conecte("localhost", "root", "senha");
    //-- Tenta selecionar uma tabela que não existe
    con:exec("SELECT * FROM tabela_fantasma");
    
    //-- Pega o erro detalhado
    local msg = con:erro();
    
    se msg != "" entao
        imprima("Ocorreu um erro: " .. msg); -- "Table 'tabela_fantasma' doesn't exist"
    fim
\codigo--
]]
funcao con:erro(con)
*/
static int p_mysql_error(lua_State*L){
    check_tab(L, 1);
    lua_getfield(L, 1, "con");
    MYSQL *con = check_lighud(L, -1);
    
    // Limpa a pilha (remove o userdata) antes de continuar
    lua_pop(L, 1); 
    
    LMSQL_ERROR(L, con, "conexao MySQL invalida"); 
    
    lua_pushstring(L, mysql_error(con));
    return 1;
}


/*
--[[[
\fn con:execute
\resumo Envia um comando SQL para ser executado pelo servidor.

<p>
Esta função é ideal para comandos que não retornam linhas de dados, como INSERT, UPDATE, DELETE ou CREATE.
Embora possa ser usada para SELECT, ela não retorna os dados diretamente (use mysql.use_resultado para isso posteriormente).
</p>

\param conexao {tabela} - O objeto de conexão retornado por mysql.conecte(). Passado como parâmetro `este` quando chamado em modo objeto: con:execute(query);
\param query {string} - A instrução SQL a ser executada.

\retorno err {string|nulo} - Retorna nulo em caso de sucesso, ou uma string com a mensagem de erro em caso de falha.

\h3 Exemplo:
\codigo
    local con = mysql.conecte("localhost", "root", "senha", "loja");
    
    -- Atualizando um registro
    local err = con:execute("UPDATE produtos SET preco = 10.50 WHERE id = 99");
    
    se err entao
        imprima("Erro no Update: " .. err);
    senao
        imprima("Preço atualizado com sucesso!");
    fim
\codigo--
]]

funcao con:execute()
*/

static int p_mysql_query(lua_State*L){
    check_tab(L, 1);
    lua_getfield(L, 1, "con");
    MYSQL *con = check_lighud(L, -1);
    
    // Limpa o userdata da pilha
    lua_pop(L, 1);
    
    LMSQL_ERROR(L, con, "conexao MySQL invalida"); 
    
    // Obtém a string E o tamanho dela (seguro para binários)
    size_t len;
    const char *query = luaL_checklstring(L, 2, &len);

    // Usa real_query passando o tamanho exato
    if (mysql_real_query(con, query, len))
    {
       lua_pushstring(L, mysql_error(con));
       return 1;
    }
    
    lua_pushnil(L); // Sucesso = nil
    return 1;
}



//============================= results and fiels
/*
--[[[
\fn resultado:num_campos
\resumo Retorna o número de colunas (campos) contidos no resultado da consulta.

<p>
Esta função é útil quando você faz um "SELECT *" e precisa saber quantas colunas vieram,
ou para iterar dinamicamente sobre os dados de uma linha sem saber o esquema da tabela previamente.
</p>

\param nenhum - Chamado como método do objeto resultado.

\retorno num {numero} - O número de colunas (ex: 3 para "id, nome, email").

\h3 Exemplo:
\codigo
    local res = con:execute("SELECT id, nome, email FROM usuarios");
    
    se res entao
        local total_colunas = res:num_campos();
        imprima("Total de colunas retornadas: " .. total_colunas); // Saída: 3
        
        local lin;
        
        enquanto 1 inicio 
            lin = res:obt_linha();
            se lin entao //se linha nao for nulo. 
                
            para i=1, total_colunas inicio  //usando o total_colunas no comando 'para'
                imprimaf("%s    ", lin[i]) 
            fim;
            poe'';//para imprimir uma linha em branco no terminal.
        senao
            quebre; //quebra o laco enquanto...
        fim
    fim //fim enquanto
        
        res:feche();
    fim
\codigo--
]]

funcao resultado:num_campos()
*/

static int p_mysql_num_fields (lua_State*L){
    check_tab(L, 1);
    lua_getfield(L, 1, "res");
    
    MYSQL_RES *result = (MYSQL_RES*)check_lighud(L, -1);
    
    // Limpa a pilha
    lua_pop(L, 1);

    // CORREÇÃO: Mensagem de erro ajustada para a função correta
    LMSQL_ERROR(L, result, "resultado invalido em resultado:num_campos()");

    // Retorna o número de colunas
    unsigned int num_fields = mysql_num_fields(result);
    lua_pushinteger(L, num_fields);
    
    return 1;
}


/*
--[[[
\fn resultado:obt_linha
\resumo Lê e retorna a próxima linha de dados do conjunto de resultados como uma tabela Lua indexada.

<p>
Esta função é tipicamente chamada dentro de um laço (loop) para iterar sobre todas as linhas retornadas por uma consulta.
Se o conjunto de resultados contiver dados binários (BLOB), o uso interno de mysql_fetch_lengths garante que os dados sejam transferidos corretamente para o Lua.
</p>

\param nenhum - Chamado como método do objeto resultado.

\retorno linha {tabela|nulo} - Retorna uma tabela indexada (iniciando em 1) contendo os valores da linha.
    \obs Se não houver mais linhas para ler, retorna **nulo**.

\h3 Exemplo de Iteração:
\codigo
    local res = con:obt_resultado();

    se res entao
        local linha;
        
        enquanto 1 inicio
            linha = res:obt_linha();
            
            se nao linha entao
                quebre; -- Sai do loop quando não há mais linhas
            fim

            -- Imprime a primeira coluna da linha lida
            imprima("ID: " .. linha[1]); 
        fim
        
        res:feche();
    fim
\codigo--
]]

funcao resultado:obt_linha()
*/
static int p_mysql_fetch_row (lua_State*L){
	check_tab(L, 1);
	lua_getfield(L,1,"res");
    MYSQL_RES *result = (MYSQL_RES*)check_lighud(L,-1);
    
    lua_pop(L, 1); /*  tirando o 'res' da pilha */
    
    LMSQL_ERROR(L,result,"resultado invalido para res:obt_linha()");
	int num_fields = mysql_num_fields(result);
	
	MYSQL_ROW row ;
	row = mysql_fetch_row(result);
	
	unsigned long *len = mysql_fetch_lengths(result);
    if(row){ 
	 lua_createtable(L,num_fields,0);   
     int i=0;
     for(i = 0; i < num_fields; i++)
     {
		//printf("%s\n", row[i] ? row[i] : "NULO");
		 lua_pushlstring (L, row[i] ? row[i] : "NULO", len[i]);
        //lua_pushstring(L, row[i] ? row[i] : "NULO");
        lua_rawseti(L,-2,i+1);//+1 because in Prisma the first element starts with 1 not 0;
     }
     return 1;//the table already is on top of stack.    
   }else{
	 lua_pushnil(L);//caso nao haja um row o retorno é nulo.
   }
   return 1;
}


/*
--[[[
\fn resultado:feche
\resumo Libera explicitamente a memória alocada pelo resultado de uma consulta MySQL.

<p>
O Prisma possui um gerenciador de memória automático (Garbage Collector) que eventualmente fechará resultados não utilizados.
No entanto, ao processar consultas que retornam muitas linhas ("datasets" grandes), é uma boa prática chamar esta função
assim que terminar de ler os dados. Isso devolve a memória ao sistema operacional imediatamente, mantendo o consumo de RAM baixo.
</p>

\param nenhum - Esta função é chamada como método do objeto resultado (ex: res:feche()).

\retorno nulo - A função não retorna nenhum valor.

\obs Esta função é "idempotente" e segura. Isso significa que se você chamar `res:feche()` duas vezes por engano, ou se o coletor de lixo já tiver limpado o objeto, a função detectará isso e não causará erro.

\h3 Exemplo Prático:
\codigo

    local host, user, senha, nome_bd = 'localhost','root','senha','testedb';
    local sock = '/opt/lampp/var/mysql/mysql.sock';
    local con, err = mysql.conecte(host, user, senha, nome_bd,nulo,sock);
 
    se nao con entao 
        erro(err); 
    fim
    
    // Faz uma consulta pesada
    local err = con:exec("SELECT * FROM Carros");
    
    se err entao 
        erro(err);     
    fim
 
    local resultado, err = con:obt_resultado(); //pegando o resultado executado acima.
    
    se nao resultado entao 
        erro(err); 
    fim
 
    //se preferir use:
    // num_campos = msql.num_campos(resultado);//dá na mesma, ou siga o modelo objeto:
    local num_campos = resultado:num_campos();//pegando o numero de campos na tabela Carros.
 
    local lin;
    
    enquanto 1 inicio //pegando cada linha a partir do resultado.
        lin = resultado:obt_linha();//lin é uma tabela prisma contendo os valores dos campos da linha lida 
        
        se lin entao     
            para i = 1, num_campos inicio 
                imprimaf("%s    ", lin[i]) 
            fim
            poe'';//para imprimir uma linha em branco no terminal.
        senao
            quebre; //quebra o laco enquanto...
        fim
    fim 
    resultado:feche();//liberando o retorno de leitura mysql.
    con:feche(); //liberando a conexao mysql.
    
\codigo--
]]

funcao resultado:feche()

*/

static int p_mysql_free_result (lua_State*L){
	/*Checamos se é tabela*/
    check_tab(L, 1);
    
    /* Colocamos o campo "res" da tabela no topo:*/
    lua_getfield(L, 1, "res");
   
    /* Se  campo res no topo não é lightuserdata então: já foi liberado antes
     * ou não é um objeto result */
    if(!lua_islightuserdata(L, -1)){ 
        lua_pop(L, 1); /* retiramos o que colocamos na pilha: o campo res*/
        return 0;
    }
  
    MYSQL_RES *result = (MYSQL_RES*)lua_touserdata(L, -1);
    
    
    if(result){
        mysql_free_result(result);
        /* Define result.res = nil para não sofrer double free */
        lua_pushnil(L);
        lua_setfield(L, 1, "res");
    }
    
    /* Aqui Limpa o userdata que trouxemos com getfield "res" */
    lua_pop(L, 1); 
    /* sem retornos */
    return 0;
}

/*
--[[[
\fn con:ultimo_id
\resumo Retorna o ID gerado automaticamente pela última consulta INSERT.

<p>
Esta função recupera o valor gerado para uma coluna `AUTO_INCREMENT` na última operação de inserção realizada por esta conexão.
É segura para uso em ambientes com múltiplos usuários (concorrentes), pois retorna o ID específico da sessão atual, não o último ID global do banco.
</p>

\param conexao {tabela} - O objeto de conexão. Pode ser usada como método: `con:ultimo_id()`.

\retorno id {numero} - O número do ID gerado. Se a última consulta não gerou um ID (ex: foi um UPDATE ou SELECT), retorna 0.

\h3 Exemplo Prático:
\codigo
    -- 1. Insere um novo carro (o ID é gerado automaticamente pelo banco)
    local err = con:execute("INSERT INTO Carros (Nome, Preco) VALUES ('Ferrari', 900000)");
    
    se err entao erro(err) fim

    -- 2. Descobre qual foi o ID gerado para essa Ferrari
    local id_novo = con:ultimo_id();

    imprima("O ID do novo carro é: " .. id_novo);
    
    -- 3. Usa esse ID para vincular em outra tabela (ex: Acessórios)
    con:execute("INSERT INTO Acessorios (CarroID, Nome) VALUES (" .. id_novo .. ", 'Rodas Esportivas')");
\codigo--
]]

funcao con:ultimo_id()

*/
static int p_mysql_insert_id (lua_State*L){
 check_tab(L, 1);
 lua_getfield(L,1,"con");
 MYSQL *con=check_lighud(L,-1);
 lua_pop(L, 1);
 LMSQL_ERROR(L,con,"conexao MySQL invalida para :ultimo_id()");
 lua_pushinteger(L, mysql_insert_id(con));
 return 1;
}

/*
--[[[
\fn resultado:obt_coluna
\resumo Retorna uma lista contendo os nomes de todas as colunas do resultado.

<p>
Esta função é útil para descobrir o "cabeçalho" da tabela retornada, permitindo criar relatórios dinâmicos onde você imprime o nome da coluna antes dos dados.
</p>

\param nenhum - Chamado como método do objeto resultado.

\retorno nomes {tabela} - Uma tabela indexada contendo strings com os nomes dos campos.

\h3 Exemplo Prático:
\codigo
    local res = con:execute("SELECT id, nome, email FROM usuarios");
    
    se res entao
        //-- Pega os nomes ("id", "nome", "email")
        local colunas = res:obt_coluna();
        
        //-- Imprime o cabeçalho
        imprimaf("| %s | %s | %s |\n", colunas[1], colunas[2], colunas[3]);
        imprima("------------------------------");

        //-- Depois imprime os dados...
        local linha = res:obt_linha();
        // ... resto do loop ...
        
        res:feche();
    fim
\codigo--
]]

funcao resultado:obt_coluna()
*/
static int p_obt_campo(lua_State*L){
    check_tab(L, 1);
    lua_getfield(L, 1, "res");
    MYSQL_RES *result = (MYSQL_RES*)check_lighud(L, -1);
    
    // Limpa a pilha
    lua_pop(L, 1);

    // Ajustei a mensagem de erro para o nome provável da função Lua
    LMSQL_ERROR(L, result, "resultado invalido para res:obt_coluna()");
    
    unsigned int num_fields = mysql_num_fields(result);
    
    // Cria tabela otimizada (tamanho exato do array)
    lua_createtable(L, num_fields, 0);
    
    unsigned int i;
    MYSQL_FIELD *field;
    
    for(i = 0; i < num_fields; i++)
    {
        // Pega os metadados da coluna i
        field = mysql_fetch_field_direct(result, i);
        
        lua_pushstring(L, field->name);
        lua_rawseti(L, -2, i+1); // Ajuste para base-1 do Prisma
    }
    
    return 1;
}


/*
--[[[
\fn con:proximo
\resumo Prepara a conexão para ler o próximo conjunto de resultados (em caso de multi-queries ou Stored Procedures).

<p>
Esta função é utilizada quando uma única execução (execute ou execute_real) gera múltiplos resultados. 
Isso acontece, por exemplo, se você enviar uma string SQL contendo vários comandos separados por ponto e vírgula 
(ex: "SELECT * FROM A; SELECT * FROM B") ou ao chamar Stored Procedures.
</p>

\param conexao {tabela} - O objeto de conexão. Pode ser usada como método: `con:proximo()`.

\retorno estado {numero} - Um código indicando o estado da operação:
\lista
 0: Sucesso, existem mais resultados para ler.
-1: Sucesso, mas NÃO existem mais resultados.
>0: Ocorreu um erro (o número é o código do erro).
\lista--

\h3 Exemplo Prático (Multi-Query):
\codigo
    //-- Habilita multi-statements na conexão (flag 65536 ou CLIENTE_MULTI_CMD)
    //-- Nota: É preciso habilitar isso na conexão para funcionar!
    
    //-- Envia dois SELECTs de uma vez
    con:execute("SELECT 'Primeiro'; SELECT 'Segundo'");

    //-- Processa o primeiro resultado
    local res = con:obt_resultado();
    imprima(res:obt_linha()[1]); //-- Imprime "Primeiro"
    res:feche();

    //-- Verifica se tem mais
    local status = con:proximo();

    se status == 0 entao
        //-- Processa o segundo resultado
        res = con:obt_resultado();
        imprima(res:obt_linha()[1]); //-- Imprime "Segundo"
        res:feche();
    fim
\codigo--
]]

funcao con:proximo()

*/
static int p_mysql_next_result(lua_State*L){
    check_tab(L, 1);
    lua_getfield(L, 1, "con");
    MYSQL *con = check_lighud(L, -1);
    
    // Limpa a pilha
    lua_pop(L, 1);

    LMSQL_ERROR(L, con, "conexao MySQL invalida para :proximo()");
    
    // Retorna inteiro (códigos de status são inteiros: 0, -1, >0)
    lua_pushinteger(L, mysql_next_result(con));
    return 1;
}

/*
--[[[
\fn mysql.escape_string
\resumo Trata uma string para que ela possa ser usada com segurança dentro de um comando SQL.

<p>
Esta função escapa caracteres especiais (como aspas simples, aspas duplas, barras invertidas) levando em conta o conjunto de caracteres (charset) atual da conexão.
É fundamental usar esta função ao construir queries concatenando strings para evitar falhas de sintaxe e ataques de injeção de SQL (SQL Injection).
</p>

\param conexao {tabela} - O objeto de conexão. Pode ser usada como método: `con:escape_string()`.
\param texto {string} - O texto original da query para ser feito o escape dos caracteres.

\retorno texto_seguro {string} - A string tratada, pronta para ser colocada entre aspas na query SQL.

\h3 Exemplo de Segurança:
\codigo
    local nome_usuario = "D'agua & Cia"; -- Note a aspa simples no meio

    // ERRADO (Vai dar erro de sintaxe no SQL):
    // local sql = "INSERT INTO clientes VALUES ('" .. nome_usuario .. "')";

    // CORRETO (Seguro):
    local nome_seguro = con:escape_string(nome_usuario); -- Vira "D\'agua & Cia"
    local sql = "INSERT INTO clientes VALUES ('" .. nome_seguro .. "')";
    
    con:execute(sql);
\codigo--
]]
funcao con:escape_string(str)
*/

static int p_mysql_real_escape_string (lua_State*L){
    check_tab(L, 1);
    lua_getfield(L, 1, "con");
    MYSQL *con = check_lighud(L, -1);
    
    // Limpa a pilha (Userdata)
    lua_pop(L, 1);

    LMSQL_ERROR(L, con, "conexao MySQL invalida para con:escape_string()");
    
    size_t size = 0;
    const char *s = luaL_checklstring(L, 2, &size);
    
    // O MySQL exige um buffer de (2 * tamanho + 1)
    size_t buffer_len = (2 * size) + 1;

    // Buffer estático rápido (ex: 4KB)
    char stack_buf[4096];
    char *buffer = stack_buf;

    // Se precisar de mais que 4KB, aloca na Heap
    if (buffer_len > 4096) {
        buffer = (char*)malloc(buffer_len);
        if (buffer == NULL) {
            lua_pushnil(L);
            lua_pushstring(L, "Erro: Memoria insuficiente para escapar string.");
            return 2; 
        }
    }

    // formatando a string (escape) e pegando o tamanho final dela:
    unsigned long new_len = mysql_real_escape_string(con, buffer, s, size);
    
    //colocando a string formatada na pilha para retornar
    lua_pushlstring(L, buffer, new_len);

    // Se usamos malloc, libera agora
    if (buffer != stack_buf) {
        free(buffer);
    }

    return 1;
}


/*
--[[[
\fn mysql.real_execute
\resumo Envia um comando SQL binário para o servidor.

<p>
Diferente da função `execute` normal, esta função utiliza o tamanho exato da string fornecida, permitindo o envio de dados que contenham bytes nulos (\0).
É a função ideal para inserir dados binários (BLOBs), como imagens ou arquivos criptografados.
</p>

\param conexao {tabela} - O objeto de conexão.
\param query {string} - A instrução SQL (pode conter bytes binários).

\retorno err {string|nulo} - Retorna nulo em caso de sucesso, ou uma string com a mensagem de erro.

\h3 Exemplo (Inserindo Binário):
\codigo
    -- Suponha que 'dados_binarios' tenha bytes nulos no meio
    local dados_binarios = string.car(10, 0, 20, 0, 30); 
    
    -- Precisamos escapar os dados primeiro
    local dados_seguros = con:escape_string(dados_binarios);
    
    -- Monta a query
    local sql = "INSERT INTO arquivos (conteudo) VALUES ('" .. dados_seguros .. "')";
    
    -- Usa real_execute para garantir que o tamanho seja respeitado
    local err = con:real_execute(sql);
    
    se err entao erro(err) fim
\codigo--
]]

     funcao con:real_execute(query)
*/

static int p_mysql_real_query(lua_State*L){
    check_tab(L, 1);
    lua_getfield(L, 1, "con");
    MYSQL *con = check_lighud(L, -1);
    
    // Limpa a pilha
    lua_pop(L, 1);

    LMSQL_ERROR(L, con, "conexao MySQL invalida para :real_exec()");
    
    size_t len = 0;
    
    // checklstring pega o tamanho exato incluindo bytes \0 embutidos.
    const char* query = luaL_checklstring(L, 2, &len);
    
    if (mysql_real_query(con, query, len))
    {
       lua_pushstring(L, mysql_error(con));
       return 1;
    }
    
    // SUCESSO: Retorna nil para manter o padrão "se err entao"
    lua_pushnil(L);
    return 1;
}

/*
--[[[
\fn resultado:obt_tam
\resumo Retorna uma tabela contendo o tamanho (em bytes) de cada coluna da linha atual.

<p>
Esta função é extremamente rápida e útil para saber o tamanho de dados binários (BLOBs) ou strings longas antes de processá-los.
</p>

\obs **Importante:** Esta função só funciona **após** você ter lido uma linha com `res:obt_linha()`. Se chamada antes, retorna nulo.

\param nenhum - Chamado como método do objeto resultado.

\retorno tamanhos {tabela|nulo} - Uma tabela indexada onde cada posição contém o tamanho em bytes do campo correspondente.

\h3 Exemplo Prático:
\codigo
    local res = con:execute("SELECT id, foto_blob FROM usuarios");

    se res entao
        enquanto 1 inicio
            -- 1. Lê a linha (obrigatório antes de pedir o tamanho)
            local linha = res:obt_linha();
            se nao linha entao quebre fim
            
            -- 2. Pega os tamanhos desta linha específica
            local tamanhos = res:obt_tam();
            
            -- tamanhos[1] é o tamanho do ID
            -- tamanhos[2] é o tamanho da foto_blob
            imprimaf("ID: %s (Tam: %d bytes) | Foto: %d bytes\n", 
                     linha[1], tamanhos[1], tamanhos[2]);
        fim
        res:feche();
    fim
\codigo--
]]
     funcao resultado:obt_tam()
*/

static int p_mysql_fetch_lengths (lua_State*L){
    check_tab(L, 1);
    lua_getfield(L, 1, "res");
    MYSQL_RES *result = (MYSQL_RES*)check_lighud(L, -1);
    
    // Limpa a pilha
    lua_pop(L, 1);

    LMSQL_ERROR(L, result, "resultado invalido para res:obt_tam()");
    
    // Retorna NULL se mysql_fetch_row não foi chamado antes!
    unsigned long *lengths = mysql_fetch_lengths(result);
    
    if (!lengths) {
        // Retorna nil se não houver linha atual
        lua_pushnil(L);
        return 1;
    }

    unsigned int num_fields = mysql_num_fields(result);
    unsigned int i;

    // Cria a tabela já com o tamanho certo
    lua_createtable(L, num_fields, 0);
    
    for(i = 0; i < num_fields; i++)
    {
        lua_pushinteger(L, lengths[i]);
        lua_rawseti(L, -2, i + 1); // Ajuste para índice 1 do Prisma
    }

    return 1;
}


/*
--[[[
\fn con:num_erro
\resumo Retorna o código numérico do último erro ocorrido.

<p>
Enquanto `mysql.erro()` retorna uma descrição em texto, esta função retorna o ID do erro.
É a forma recomendada de tratar erros programaticamente (ex: tentar reconectar se o erro for "Server Gone Away" ou avisar usuário se for "Duplicate Entry").
</p>

\param conexao {tabela} - O objeto de conexão. Pode ser usada como método: `con:num_erro()`.

\retorno codigo {numero} - O número do erro (0 significa que não houve erro).

\h3 Códigos Comuns:
\lista
1045: Acesso negado (Senha errada).
1062: Entrada duplicada (Violação de chave única/primária).
2006: MySQL server has gone away (Conexão caiu).
1146: Tabela não existe.
\lista--

\h3 Exemplo Prático (Tratando Duplicidade):
\codigo
    -- Tenta inserir um usuário com email que já existe (campo UNIQUE)
    local err = con:execute("INSERT INTO usuarios (email) VALUES ('teste@email.com')");

    se err entao
        local codigo = con:num_erro();
        
        se codigo == 1062 entao
            imprima("Aviso: Este email já está cadastrado!");
        senao se codigo == 2006 entao
            imprima("Aviso: A conexão caiu, tentando reconectar...");
            -- logica de reconexão aqui
        senao
            imprima("Erro desconhecido (" .. codigo .. "): " .. err);
        fim
    fim
\codigo--
]]

    funcao con:num_erro()

*/
static int p_mysql_errno (lua_State*L){
    check_tab(L, 1);
    lua_getfield(L, 1, "con");
    MYSQL *con = check_lighud(L, -1);
    
    // Limpa a pilha
    lua_pop(L, 1);

    LMSQL_ERROR(L, con, "conexao MySQL invalida para :num_erro()");
    
    // Retorna Inteiro 
    unsigned int err = mysql_errno(con);
    lua_pushinteger(L, err);
    
    return 1;
}


/*
--[[[
\fn con:conte_campos
\resumo Retorna o número de colunas da última consulta executada na conexão.

<p>
Esta função é diferente de `resultado:num_campos`. Ela é usada na **conexão** para verificar a natureza da última query.
Se retornar 0, significa que a query foi um comando que não gera tabela (como INSERT, UPDATE, DELETE).
Se retornar > 0, significa que a query deveria ter gerado um resultado (como SELECT, SHOW).
</p>

\param conexao {tabela} - O objeto de conexão. Pode ser usada como método: `con:conte_campos()`.

\retorno num {numero} - O número de colunas esperadas.

\h3 Exemplo Prático (Diagnóstico):
\codigo
    -- Executa algo genérico (não sabemos se é SELECT ou INSERT)
    con:execute(sql_desconhecido);
    
    -- Tenta pegar resultado
    local res = con:obt_resultado();

    se nao res entao
        -- Se não veio resultado, por que?
        local colunas = con:conte_campos();
        
        se colunas == 0 entao
            imprima("Foi um comando sem retorno (INSERT/UPDATE). Sucesso.");
        senao
            imprima("Era para ter retornado dados, mas falhou! Erro real.");
        fim
    fim
\codigo--
]]
    funcao con:conte_campos()
*/
static int p_mysql_field_count (lua_State*L){
    check_tab(L, 1);
    lua_getfield(L, 1, "con");
    MYSQL *con = check_lighud(L, -1);
    
    // Limpa a pilha
    lua_pop(L, 1);

    
    LMSQL_ERROR(L, con, "conexao MySQL invalida para :conte_campos()");
    
    unsigned int count = mysql_field_count(con);
    
    // Retorna inteiro
    lua_pushinteger(L, count);
    return 1;
}

/*
--[[[
\fn con:def_car
\resumo Define o conjunto de caracteres (Charset) padrão para a conexão atual.

<p>
Esta função é vital para garantir que acentos, emojis e caracteres especiais sejam gravados e lidos corretamente.
O padrão recomendado hoje em dia é "utf8mb4".
</p>

\param conexao {tabela} - O objeto de conexão. Pode ser usada como método: `con:def_car()`.
\param charset {string} - O nome do conjunto de caracteres (ex: "utf8", "utf8mb4", "latin1").

\retorno err {string|nulo} - Retorna nulo em caso de sucesso, ou uma mensagem de erro se o charset for inválido.

\h3 Exemplo Prático:
\codigo
    local con = mysql.conecte("localhost", "root", "senha");

    -- Define para UTF-8 (Suporte a acentos e emojis)
    local err = con:def_car("utf8mb4");

    se err entao
        imprima("Erro ao definir charset: " .. err);
    senao
        imprima("Conexão configurada para UTF-8!");
    fim
\codigo--
]]
    funcao con:def_car(str_car)
*/

static int p_mysql_set_character_set(lua_State*L){
    check_tab(L, 1);
    lua_getfield(L, 1, "con");
    MYSQL *con = check_lighud(L, -1);
    
    // Limpa a pilha
    lua_pop(L, 1);

    LMSQL_ERROR(L, con, "conexao MySQL invalida para :def_car()");
    
    // Pega o charset (ex: "utf8mb4")
    const char *cs_name = luaL_checkstring(L, 2);

    // Tenta definir
    if (mysql_set_character_set(con, cs_name)) {
        // SE FALHAR (retorno != 0):
        // Retorna a mensagem de erro para manter padrão com con:exec()
        // Ex: "Can't initialize character set xyz"
        lua_pushstring(L, mysql_error(con));
        return 1;
    }

    // SUCESSO: Retorna nil
    lua_pushnil(L);
    return 1;
}


/*
--[[[
\fn con:obt_car_info
\resumo Retorna uma tabela contendo informações detalhadas sobre o conjunto de caracteres (Charset) ativo.

<p>
Esta função é útil para depuração, para verificar se a conexão está realmente usando o charset que você espera (ex: UTF-8) e qual regra de ordenação (Collation) está sendo aplicada.
</p>

\param conexao {tabela} - O objeto de conexão.

\retorno info {tabela} - Uma tabela com os seguintes campos:
\lista
charset: Nome do conjunto de caracteres (ex: "utf8mb4").
collate: Nome da regra de ordenação (ex: "utf8mb4_general_ci").
dir: Diretório onde as definições de charset estão salvas.
coment: Descrição legível do charset.
numero: ID numérico interno do charset.
mbcar_tam_min: Tamanho mínimo de um caractere em bytes.
mbcar_tam_max: Tamanho máximo de um caractere em bytes.
\lista--

\h3 Exemplo Prático:
\codigo
    local info = con:obt_car_info();
    
    imprimaf("Charset: %s\n", info.charset);
    imprimaf("Collation: %s\n", info.collate);
    imprimaf("Max Bytes por Caractere: %d\n", info.mbcar_tam_max);
\codigo--
]]

   funcao con:obt_car_info();
*/
static int p_mysql_get_character_set_info(lua_State*L){
    check_tab(L, 1);
    lua_getfield(L, 1, "con");
    MYSQL *con = check_lighud(L, -1);
    
    // Limpa a pilha
    lua_pop(L, 1);

    LMSQL_ERROR(L, con, "conexao MySQL invalida para :obt_car_info()");
    
    MY_CHARSET_INFO cs;
    mysql_get_character_set_info(con, &cs);
    
    // Cria a tabela de retorno
    lua_createtable(L, 0, 7); 
    
    // Mapeamento mais claro:
    field_push_str(L, cs.csname,   "charset");       // Ex: utf8mb4
    field_push_str(L, cs.name,     "collate");       // Ex: utf8mb4_general_ci
    field_push_str(L, cs.dir,      "dir");           // Diretório dos charsets
    field_push_str(L, cs.comment,  "coment");        // Comentário/Descrição
    field_push_num(L, cs.number,   "numero");        // ID numérico
    field_push_int(L, cs.mbminlen, "mbcar_tam_min"); // Tamanho mínimo (byte)
    field_push_int(L, cs.mbmaxlen, "mbcar_tam_max"); // Tamanho máximo (byte)

    return 1;
}

/*
--[[[
\fn mysql.obt_cliente_versao
\resumo Retorna a versão da biblioteca cliente MySQL como um número inteiro.

<p>
Diferente de `obt_cliente_info` (que retorna uma string formatada), esta função retorna um número ideal para comparações lógicas no código (ex: verificar se a versão é superior a 5.0).
O formato segue a fórmula: (Major * 10000) + (Minor * 100) + Patch.
Exemplo: 10.5.8 retorna 100508.
</p>

\param nenhum - Não recebe argumentos.

\retorno versao {numero} - O número da versão.

\h3 Exemplo Prático:
\codigo
    local ver = mysql.obt_cliente_versao();
    
    imprimaf("Versão Numérica: %d\n", ver);

    -- Exemplo de verificação de compatibilidade
    se ver < 50500 entao
        imprima("Aviso: Sua biblioteca MySQL é muito antiga (anterior a 5.5.0).");
    senao
        imprima("Biblioteca compatível.");
    fim
\codigo--
]]

   funcao mysql.obt_cliente_versao()

*/

static int p_mysql_get_client_version(lua_State*L){
    unsigned long ver = mysql_get_client_version();
    lua_pushinteger(L, ver);
    return 1;
}

/*
--[[[
\fn con:obt_host_info
\resumo Retorna uma string descrevendo o tipo de conexão e o host utilizado.

<p>
Esta função informa como o cliente está se comunicando com o servidor. 
Pode indicar uma conexão via rede ("TCP/IP") ou uma conexão local via arquivo ("Localhost via UNIX socket").
</p>

\param conexao {tabela} - O objeto de conexão. Ou em modo objeto con:obt_host_info();

\retorno info {string} - A descrição da conexão (ex: "Localhost via UNIX socket").

\h3 Exemplo Prático:
\codigo
    local info = con:obt_host_info();
    imprima("Tipo de Conexão: " .. info);
\codigo--
]]
    funcao con:obt_host_info()
*/
static int p_mysql_get_host_info (lua_State*L){
    check_tab(L, 1);
    lua_getfield(L, 1, "con");
    MYSQL *con = check_lighud(L, -1);
    
    // Limpa a pilha
    lua_pop(L, 1);

    LMSQL_ERROR(L, con, "conexao MySQL invalida para :host_info()");
    
    lua_pushstring(L, mysql_get_host_info(con));
    return 1;
}


/*
--[[[
\fn con:obt_proto_info
\resumo Retorna a versão do protocolo de comunicação utilizado na conexão atual.

<p>
Esta versão refere-se ao protocolo de rede (TCP/IP ou Socket) usado para a troca de dados. 
Em servidores MySQL modernos, este valor geralmente é 10.
</p>

\param conexao {tabela} - O objeto de conexão. Ou em modo objeto con:obt_proto_info();

\retorno versao {numero} - Um número inteiro representando a versão do protocolo.

\h3 Exemplo Prático:
\codigo
    local proto = con:obt_proto_info();
    imprima("Versão do Protocolo: " .. proto); -- Geralmente imprime 10
\codigo--
]]
    funcao con:obt_proto_info()
*/
static int p_mysql_get_proto_info(lua_State*L){
    check_tab(L, 1);
    lua_getfield(L, 1, "con");
    MYSQL *con = check_lighud(L, -1);
    
    // Limpa a pilha
    lua_pop(L, 1);

    LMSQL_ERROR(L, con, "conexao MySQL invalida para :obt_proto_info()");
    
    unsigned int ret = mysql_get_proto_info(con);
    lua_pushinteger(L, ret);
    return 1;
}


/*
--[[[
\fn con:obt_serv_info
\resumo Retorna uma string com a versão do servidor MySQL conectado.

<p>
Diferente de `obt_cliente_info` (que diz a versão da sua biblioteca local), esta função informa a versão do banco de dados remoto.
É útil para verificar compatibilidade de recursos (ex: saber se o servidor suporta JSON nativo ou certas sintaxes SQL).
</p>

\param conexao {tabela} - O objeto de conexão.

\retorno info {string} - A versão do servidor (ex: "8.0.23" ou "10.5.9-MariaDB").

\h3 Exemplo Prático:
\codigo
    local ver_servidor = con:obt_serv_info();
    local ver_cliente  = mysql.obt_cliente_info();
    
    imprimaf("Cliente (Lib): %s | Servidor (DB): %s", ver_cliente, ver_servidor);
\codigo--
]]

funcao con:obt_serv_info()
*/

static int p_mysql_get_server_info (lua_State*L){
    check_tab(L, 1);
    lua_getfield(L, 1, "con");
    MYSQL *con = check_lighud(L, -1);
    
    // Limpa a pilha
    lua_pop(L, 1);

    LMSQL_ERROR(L, con, "conexao MySQL invalida para :obt_serv_info()");
    
    lua_pushstring(L, mysql_get_server_info(con));
    return 1;
}


/*
--[[[
\fn con:obt_serv_versao
\resumo Retorna a versão do servidor MySQL como um número inteiro.

<p>
Esta função é ideal para lógica de programação (ex: `se versao >= 80000 entao ...`), evitando a necessidade de "parsear" strings.
O formato segue a fórmula: (Major * 10000) + (Minor * 100) + Patch.
Por exemplo, se o servidor for versão 5.7.33, esta função retorna 50733.
</p>

\param conexao {tabela} - O objeto de conexão. Pode ser no estilo objeto con:obt_serv_versao().

\retorno versao {numero} - O número da versão do servidor.

\h3 Exemplo Prático:
\codigo
    local ver = con:obt_serv_versao();
    
    -- O suporte nativo a JSON foi adicionado no MySQL 5.7.8 (50708)
    se ver >= 50708 entao
        imprima("Servidor suporta JSON nativo. Usando json_extract...");
        -- ...
    senao
        imprima("Servidor antigo. Usando fallback de texto...");
    fim
\codigo--
]]

funcao con:obt_serv_versao()
*/

static int p_mysql_get_server_version (lua_State*L){
    check_tab(L, 1);
    lua_getfield(L, 1, "con");
    MYSQL *con = check_lighud(L, -1);
    
    // Limpa a pilha
    lua_pop(L, 1);

    LMSQL_ERROR(L, con, "conexao MySQL invalida para :obt_serv_versao()");
    
    unsigned long ret = mysql_get_server_version(con);
    lua_pushinteger(L, ret);
    return 1;
}



/*
--[[[
\fn con:obt_ssl_cipher()
\resumo Retorna o nome da cifra de criptografia SSL usada na conexão atual.

<p>
Se a conexão com o banco de dados estiver protegida por SSL (Secure Socket Layer), esta função retorna o nome do algoritmo de criptografia utilizado (ex: "DHE-RSA-AES256-SHA").
Se a conexão não for segura (texto plano), retorna **nulo**.
</p>

\param conexao {tabela} - O objeto de conexão. Ou como objeto con:obt_cifra_ssl().

\retorno cifra {string|nulo} - O nome da cifra ou nulo se não houver SSL.

\h3 Exemplo Prático:
\codigo
    local cifra = con:obt_ssl_cipher();
    
    se cifra entao
        imprima("Conexão Segura! Criptografia: " .. cifra);
    senao
        imprima("Atenção: Conexão não criptografada.");
    fim
\codigo--
]]

    funcao con:obt_ssl_cipher()
*/

static int p_mysql_get_ssl_cipher(lua_State*L){
    check_tab(L, 1);
    lua_getfield(L, 1, "con");
    MYSQL *con = check_lighud(L, -1);
    
    // Limpa a pilha
    lua_pop(L, 1);

    LMSQL_ERROR(L, con, "conexao MySQL invalida para :obt_cifra_ssl()");
    
    const char *cipher = mysql_get_ssl_cipher(con);
    
    if (cipher) {
        lua_pushstring(L, cipher);
    } else {
        // Se não estiver usando SSL, retorna nil
        lua_pushnil(L);
    }
    
    return 1;
}


/*
--[[[
\fn mysql.hex_string
\resumo Converte uma string (ou dados binários) para sua representação Hexadecimal.

<p>
Esta função é útil quando você precisa salvar dados binários em uma coluna BLOB via SQL manual.
Ela converte cada byte da string de entrada em dois caracteres hexadecimais (0-9, A-F).
Nota: Ela não adiciona o prefixo `X` ou aspas, apenas os dados brutos.
</p>

\param dados {string} - A string ou conteúdo binário a ser convertido.

\retorno hex {string} - A string resultante codificada em hexadecimal.
\retorno tam {numero} - O tamanho da string resultante.

\h3 Exemplo Prático:
\codigo
    local binario = "ABC";
    local hex, tam = mysql.hex_string(binario);
    
    imprimaf("Original: %s | Hex: %s", binario, hex); 
    -- Saída: Original: ABC | Hex: 414243
    
    -- Usando em uma Query SQL manual:
    local sql = "INSERT INTO tabela (dados) VALUES (X'" .. hex .. "')";
    con:execute(sql);
\codigo--
]]

    funcao mysql.hex_string(dados)
*/

static int p_mysql_hex_string(lua_State*L){
    size_t length = 0;
    const char *from = luaL_checklstring(L, 1, &length);
    
    // Fórmula oficial do MySQL: tamanho * 2 + 1 (null terminator)
    unsigned long needed_size = length * 2 + 1;
    
    // Buffer na Stack (Rápido) - 2KB
    char stack_buf[2048];
    char *toPtr = stack_buf;
    
    // Se precisar de mais que 2KB, vai para a Heap
    if(needed_size > sizeof(stack_buf)){
        toPtr = (char*) malloc(needed_size);
        if (toPtr == NULL) {
            lua_pushnil(L);
            lua_pushstring(L, "Erro: Memoria insuficiente para conversao hex.");
            return 2;
        }
    }
    
    // Converte
    unsigned long ret_len = mysql_hex_string(toPtr, from, length);
    
    // Retorna a string e o tamanho
    // Usamos pushlstring pois já sabemos o tamanho (mais rápido)
    lua_pushlstring(L, toPtr, ret_len); 
    lua_pushinteger(L, ret_len);
    
    // Limpa se usou malloc
    if (toPtr != stack_buf){
        free(toPtr);
    }
    
    return 2;
}



/*
--[[[
\fn con:info
\resumo Retorna uma string informativa sobre a consulta mais recente.

<p>
Esta função é útil para obter detalhes sobre consultas que alteram dados, mas não retornam linhas.
Por exemplo, após um `UPDATE`, ela retorna algo como: "Rows matched: 40 Changed: 40 Warnings: 0".
Se a consulta anterior não produzir informações adicionais (como um `SELECT`), retorna **nulo**.
</p>

\param conexao {tabela} - O objeto de conexão. Ou em modo objeto: con:info();

\retorno msg {string|nulo} - A string de informação ou nulo.

\h3 Exemplo Prático:
\codigo
    -- Faz um UPDATE em massa
    con:execute("UPDATE usuarios SET ativo = 1 WHERE data_registro < '2020-01-01'");
    
    -- Pega o relatório do que aconteceu
    local info = con:info();
    
    se info entao
        imprima("Relatório do Update: " .. info);
        -- Saída típica: "Rows matched: 15  Changed: 15  Warnings: 0"
    senao
        imprima("Nenhuma informação extra disponível.");
    fim
\codigo--
]]
    funcao con:info() 
*/
static int p_mysql_info(lua_State*L){
    check_tab(L, 1);
    lua_getfield(L, 1, "con");
    MYSQL *con = check_lighud(L, -1);
    
    // Limpa a pilha
    lua_pop(L, 1);

    LMSQL_ERROR(L, con, "conexao MySQL invalida para :info()");
    
    const char *info = mysql_info(con);
    
    if (info) {
        lua_pushstring(L, info);
    } else {
        // Se não houver info disponível (ex: após um SELECT simples), retorna nil
        lua_pushnil(L);
    }
    
    return 1;
}

/*
--[[[
\fn mysql.fim_lib
\resumo Finaliza a biblioteca MySQL C API e libera toda a memória global alocada.

<p>
Esta função deve ser chamada apenas ao encerrar a aplicação. Ela limpa as estruturas internas inicializadas por `mysql.inicio_lib()` ou implicitamente pelo `mysql.conecte()`.
Geralmente, o sistema operacional limpa a memória ao fechar o processo, então o uso desta função é opcional em scripts simples, mas recomendada em aplicações complexas para evitar vazamento de memória (memory leaks) em ferramentas de detecção.
</p>

\obs **Perigo:** Nunca chame esta função se ainda houver conexões abertas ou threads utilizando o MySQL. Isso causará o fechamento abrupto do programa.

\param nenhum - Não recebe argumentos.

\retorno nulo - Não retorna valor.

\h3 Exemplo de Ciclo de Vida:
\codigo
    -- Início do programa
    mysql.inicio_lib(); -- (Opcional, pois conecte faz isso)

    -- ... usa o banco, faz conexões, consultas ...
    
    -- Fim do programa (Cleanup)
    mysql.fim_lib();
\codigo--
]]

funcao mysql.fim_lib()

*/
static int p_mysql_library_end (lua_State*L){
 mysql_library_end();
 return 0;
}

/*
--[[[
\fn mysql.inicio_lib
\resumo Inicializa a biblioteca MySQL globalmente.

<p>
Esta função prepara os drivers internos. Deve ser usada no início da aplicação, especialmente em ambientes com múltiplas threads.
</p>

\retorno err {nulo|numero} - Retorna **nulo** em caso de sucesso. Em caso de falha, retorna o **código numérico** do erro.

\h3 Exemplo:
\codigo
    local err = mysql.inicio_lib();
    
    se err entao
        imprima("Erro fatal na lib MySQL: " .. err);
        sis.saia(1);
    fim
\codigo--
]]
    funcao mysql.inicio_lib()
*/

static int p_mysql_library_init (lua_State*L){
    int ret = mysql_library_init(0, NULL, NULL);
    
    if (ret == 0) {
        // Sucesso = nulo (para o 'if err' funcionar)
        lua_pushnil(L);
    } else {
        // Falha = retorna o código de erro (inteiro)
        lua_pushinteger(L, ret);
    }
    
    return 1;
}

/*
--[[[
\fn con:mais_resultados
\resumo Verifica se existem mais resultados disponíveis para leitura na conexão atual.

<p>
Esta função é usada em conjunto com `con:proximo()` ao processar múltiplas consultas enviadas de uma só vez ou resultados de Stored Procedures.
Ela retorna `verdadeiro` se houver mais tabelas de resultado esperando para serem lidas, e `falso` se o resultado atual for o último.
</p>

\param conexao {tabela} - O objeto de conexão. Pode ser usada como método: `con:mais_resultados()`.

\retorno tem_mais {booleano} - Retorna verdadeiro se houver mais resultados, falso caso contrário.

\h3 Exemplo Prático (Loop Seguro):
\codigo
    con:execute("CALL MinhaProcedureQueRetorna3Tabelas()");

    enquanto 1 inicio
        -- 1. Processa o resultado atual
        local res = con:obt_resultado();
        se res entao
             -- ... lê as linhas ...
             res:feche();
        fim

        -- 2. Verifica se tem mais antes de tentar avançar
        se con:mais_resultados() entao
             con:proximo(); -- Avança o ponteiro interno para a próxima tabela
        senao
             quebre; -- Acabou
        fim
    fim
\codigo--
]]
    funcao con:mais_resultados()

*/

static int p_mysql_more_results(lua_State*L){
    check_tab(L, 1);
    lua_getfield(L, 1, "con");
    MYSQL *con = check_lighud(L, -1);
    
    // Limpa a pilha
    lua_pop(L, 1);

    LMSQL_ERROR(L, con, "conexao MySQL invalida para :mais_resultados()");
    
    // Retorna verdadeiro ou falso
    lua_pushboolean(L, mysql_more_results(con));
    return 1;
}
/*

--[[[
\fn resultado:num_linhas

\resumo Retorna a quantidade de linhas retornadas pela consulta.

<p>
Esta função é útil para saber antecipadamente quantos registros foram encontrados (ex: para calcular paginação ou exibir "Total de registros: X").
</p>

\obs Esta função funciona corretamente apenas para resultados armazenados em buffer (o padrão do Prisma, via `store_result`). 
Se você usar resultados não bufferizados (`use_result`), esta função retornará 0 até que todas as linhas tenham sido lidas.

\param nenhum - Chamado como método do objeto resultado.

\retorno total {numero} - O número total de linhas no conjunto de resultados.

\h3 Exemplo Prático:
\codigo
    local res = con:execute("SELECT * FROM clientes WHERE ativo = 1");
    
    se res entao
        local total = res:num_linhas();
        
        se total == 0 entao
            imprima("Nenhum cliente ativo encontrado.");
        senao
            imprima("Encontrados " .. total .. " clientes ativos.");
            -- ... inicia o loop para ler ...
        fim
        
        res:feche();
    fim
\codigo--
]]
    funcao resultado:num_linhas()
*/

static int p_mysql_num_rows (lua_State*L){
    check_tab(L, 1);
    lua_getfield(L, 1, "res");
    MYSQL_RES *result = (MYSQL_RES*)check_lighud(L, -1);
    
    // Limpa a pilha
    lua_pop(L, 1);

    LMSQL_ERROR(L, result, "resultado invalido para :num_linhas()");  
    
    unsigned long long ret = mysql_num_rows(result);
    
    // Retorna como inteiro
    lua_pushinteger(L, (lua_Integer)ret);
    return 1;
}


/*
--[[[
\fn con:ping
\resumo Verifica se a conexão com o servidor ainda está ativa.

<p>
Tenta reconectar automaticamente se a conexão tiver caído.
</p>

\param conexao {tabela} - O objeto de conexão.

\retorno err {string|nulo} - <b>Nulo</b> em sucesso. Em falha, retorna a **mensagem** de erro.
\retorno cod {numero|nulo} - (Opcional) Em falha, retorna também o **código numérico** do erro (ex: 2006).

\h3 Exemplo Simples:
\codigo
    local err = con:ping();
    se err entao erro(err) fim
\codigo--

\h3 Exemplo Avançado (Auto-Reconnect):
\codigo
    local err, codigo = con:ping();
    
    se err entao
        imprima("Erro: " .. err);
        
        -- Se o erro for "Server Gone Away" (2006), tenta reconectar
        se codigo == 2006 entao
             imprima("Tentando reconectar...");
             -- logica de reconexão...
        fim
    fim
\codigo--
]]

    funcao con:ping()
*/
static int p_mysql_ping(lua_State*L){
    check_tab(L, 1);
    lua_getfield(L, 1, "con");
    MYSQL *con = check_lighud(L, -1);
    
    lua_pop(L, 1); // Higiene de pilha

    LMSQL_ERROR(L, con, "conexao MySQL invalida para :ping()");
    
    int ret = mysql_ping(con);
    
    if(ret != 0) {
        // FALHA: Retorna a mensagem descritiva (ex: "MySQL server has gone away")
        lua_pushstring(L, mysql_error(con));
        lua_pushinteger(L, ret);
        return 2;
    }
    
    // SUCESSO: Retorna nil
    lua_pushnil(L);
    return 1;
}

/*
--[[[
\fn con:atualize
\resumo Limpa tabelas ou caches internos do servidor MySQL (Flush).

<p>
Esta função envia um comando ao servidor para recarregar tabelas, logs ou permissões. É o equivalente programático aos comandos SQL <b>FLUSH PRIVILEGES</b>, <b>FLUSH TABLES</b>, etc.
O argumento de opções é uma máscara de bits. Se não for informado, o padrão é atualizar as permissões (REFRESH_GRANT).
</p>

\param conexao {tabela} - O objeto de conexão. Ou como método: con:atualize();
\param opcoes {numero|nulo} - (Opcional) Um número representando a soma das opções de limpeza.

\retorno err {string|nulo} - <b>Nulo</b> em sucesso. Em falha, retorna a mensagem de erro.
\retorno cod {numero|nulo} - Em falha, retorna o código numérico.

\h3 Exemplo Prático:
\codigo
    -- Atualiza as permissões (útil após criar usuários manualmente)
    local err = con:atualizar(); 

    se err entao
        imprima("Erro ao atualizar privilégios: " .. err);
    senao
        imprima("Privilégios recarregados com sucesso!");
    fim
\codigo--

\h3 Outro exemplo:

\codigo
local con, err = mysql.conecte("localhost", "root", "senha", "banco")

se nao con entao
    erro("Falha na Conexão: " .. err)
fim

-- 1. Executa o comando de alteração de privilégio
-- A nova permissão é escrita no disco, mas ainda não está ativa na memória do servidor.
local sql_grant = "GRANT SELECT ON banco.* TO 'novo_usuario'@'%' IDENTIFIED BY 'nova_senha'"
con:execute(sql_grant)

-- 2. Força o MySQL a recarregar as tabelas de permissões
-- Isso torna a nova permissão (do novo_usuario) imediatamente ativa.
local err_atualize = con:atualize(mysql.ATUALIZE_PRIVILEGIOS)

se err_atualize entao
    imprima("Erro ao atualizar privilégios: " .. err_atualize)
senao
    imprima("Permissões recarregadas com sucesso (FLUSH PRIVILEGES).")
fim

con:feche()
\codigo--
]]

    funcao con:atualize()
*/
static int p_mysql_refresh(lua_State*L){
    check_tab(L, 1);
    lua_getfield(L, 1, "con");
    MYSQL *con = check_lighud(L, -1);
    
    // Higiene de pilha
    lua_pop(L, 1);

    LMSQL_ERROR(L, con, "conexao MySQL invalida para :atualizar()");
    
    // Padrão: REFRESH_GRANT (atualiza permissões)
    unsigned int options = REFRESH_GRANT;
    
    // Se o usuário passou opções (bitmask), usamos elas
    if(lua_isnumber(L, 2)) {
        options = (unsigned int)luaL_checkinteger(L, 2);
    }

    int ret = mysql_refresh(con, options);
    
    if(ret != 0) {
        // FALHA: Retorna Mensagem e Código
        lua_pushstring(L, mysql_error(con));
        lua_pushinteger(L, ret);
        return 2;
    }
    
    // SUCESSO: Retorna nil
    lua_pushnil(L);
    return 1;
}

/*
--[[[
\fn con:selecione_bd
\resumo Altera o banco de dados padrão (Default Database) para a conexão atual.

<p>
Esta função é equivalente ao comando SQL <b>USE nome_do_banco</b>.
É útil quando você conecta sem especificar um banco ou quando precisa alternar entre bancos diferentes usando a mesma conexão TCP.
</p>

\param conexao {tabela} - O objeto de conexão. Ou como objeto: con:selecione_bd();
\param nome_bd {string} - O nome do banco de dados a ser selecionado.

\retorno err {string|nulo} - <b>Nulo</b> em sucesso. Em falha, retorna a mensagem de erro.
\retorno cod {numero|nulo} - Em falha, retorna o código numérico do erro.

\h3 Exemplo Prático:
\codigo
    -- Conecta apenas no servidor, sem escolher banco
    local con = mysql.conecte("localhost", "root", "senha");

    -- Seleciona o banco de vendas
    local err = con:selecione_bd("vendas_2023");
    
    se err entao
        imprima("Erro ao entrar no banco: " .. err);
    senao
        imprima("Banco selecionado com sucesso!");
    fim
\codigo--
]]

    funcao con:selecione_bd(nome_bd)
*/
static int p_mysql_select_db(lua_State*L){
    check_tab(L, 1);
    lua_getfield(L, 1, "con");
    MYSQL *con = check_lighud(L, -1);
    
    // Limpa o userdata da pilha!
    lua_pop(L, 1);

    LMSQL_ERROR(L, con, "conexao MySQL invalida para :selecione_bd()");
    
    // Tenta selecionar o banco
    int ret = mysql_select_db(con, luaL_checkstring(L, 2));
    
    if(ret != 0) {
        // FALHA: Retorna Mensagem e Código
        lua_pushstring(L, mysql_error(con)); // Ex: "Unknown database 'teste'"
        lua_pushinteger(L, mysql_errno(con)); // Ex: 1049
        return 2;
    }
    
    // SUCESSO: Retorna nil
    lua_pushnil(L);
    return 1;
}



/*
--[[[
\fn con:num_avisos
\resumo Retorna o número de avisos (warnings) gerados pela última consulta.

<p>
Avisos são problemas não fatais que ocorrem durante a execução de um comando SQL.
Exemplos comuns incluem: cortar dados para caber em uma coluna (Truncated data), inserir valores inválidos em datas (0000-00-00), ou divisão por zero.
A consulta é executada com sucesso, mas esta função retorna um número maior que 0 para alertar sobre essas ocorrências.
</p>

\param conexao {tabela} - O objeto de conexão.

\retorno total {numero} - O número de avisos gerados.

\h3 Exemplo Prático:
\codigo
    -- Tenta inserir um nome muito longo numa coluna VARCHAR(5)
    con:execute("INSERT INTO usuarios (nome) VALUES ('NomeMuitoLongo')");
    
    local avisos = con:num_avisos();
    
    se avisos > 0 entao
        imprima("Cuidado! A query gerou " .. avisos .. " avisos (possível perda de dados).");
        
        -- Dica: Para ver quais foram os avisos, você pode executar:
        -- local res = con:execute("SHOW WARNINGS");
    fim
\codigo--
]]

    funcao con:num_avisos()
*/

static int p_mysql_warning_count (lua_State*L){
    check_tab(L, 1);
    lua_getfield(L, 1, "con");
    MYSQL *con = check_lighud(L, -1);
    
    // Limpa o userdata da pilha para deixá-la igual ao começo da função.
    lua_pop(L, 1);

    LMSQL_ERROR(L, con, "conexao MySQL invalida para :num_avisos()");
    
    unsigned int ret = mysql_warning_count(con);
    lua_pushinteger(L, ret);
    return 1;
}

/*
--[[[
\fn con:estado
\resumo Retorna o código de erro no formato padronizado SQLSTATE.

<p>
Diferente de `num_erro` (que retorna códigos específicos do MySQL, como 1062) ou `erro` (que retorna texto), 
esta função retorna uma string de 5 caracteres definida pelo padrão ANSI SQL.
Isso é útil se você estiver escrevendo um sistema que precisa ser portável entre diferentes tipos de bancos de dados, pois muitos erros (como violação de chave estrangeira ou tabela inexistente) compartilham o mesmo SQLSTATE.
</p>

\param conexao {tabela} - O objeto de conexão. Ou modo objeto: con:estado();

\retorno estado {string} - O código SQLSTATE (ex: "00000" para sucesso, "42S02" para tabela não encontrada).

\h3 Exemplo Prático:
\codigo
    local err = con:execute("SELECT * FROM TabelaInexistente");
    
    se err entao
        local estado = con:estado();
        local codigo = con:num_erro();
        
        imprimaf("Erro MySQL: %d | SQLSTATE: %s\n", codigo, estado);
        -- Saída: Erro MySQL: 1146 | SQLSTATE: 42S02
    fim
\codigo--
]]

    funcao con:estado()

*/
static int p_mysql_sqlstate (lua_State*L){
    check_tab(L, 1);
    lua_getfield(L, 1, "con");
    MYSQL *con = check_lighud(L, -1);
    
    // Higiene de pilha
    lua_pop(L, 1);

    LMSQL_ERROR(L, con, "conexao MySQL invalida para :estado_sql()");
    
    // Retorna string (ex: "42S02")
    lua_pushstring(L, mysql_sqlstate(con));
    return 1;
}

/*
--[[[
\fn con:def_ssl
\resumo Configura os certificados para estabelecer uma conexão segura (SSL/TLS).

<p>
Esta função define os caminhos para os arquivos de chave e certificado. 
<b>Importante:</b> Esta configuração deve ser feita <b>antes</b> da conexão ser estabelecida fisicamente. 
Se você usar `mysql.conecte`, a conexão já estará aberta. Esta função serve para configurar uma reconexão ou se você utilizar um fluxo de `init` separado.
</p>

\param conexao {tabela} - O objeto de conexão.
\param chave {string|nulo} - Caminho para o arquivo de chave privada (key file).
\param cert {string|nulo} - Caminho para o arquivo de certificado público (cert file).
\param ca {string|nulo} - Caminho para o arquivo da Autoridade Certificadora (CA file).
\param ca_path {string|nulo} - Caminho para um diretório contendo arquivos CA confiáveis.
\param cifra {string|nulo} - Lista de cifras permitidas para criptografia.

\retorno sucesso {booleano} - Retorna verdadeiro se os parâmetros foram aceitos.

\h3 Exemplo Teórico:
\codigo
    -- 1. Inicia o objeto vazio:
    local con = mysql.novo(); //funcao mysql.novo() a partir de mysql-0.2
    
    -- 2. Configura SSL
    con:def_ssl(
        "/etc/mysql/client-key.pem",
        "/etc/mysql/client-cert.pem",
        "/etc/mysql/ca-cert.pem"
    );
    
    -- 3. Conecta
    con:conecte("host", "user", "senha", "db");
\codigo--
]]

    funcao con:def_ssl(chave, cert, ca, ca_path, cifra)
*/

static int p_mysql_ssl_set(lua_State *L) {
    // 1. Verificações Iniciais
    check_tab(L, 1);
    lua_getfield(L, 1, "con");
    MYSQL *con = check_lighud(L, -1);
    lua_pop(L, 1); // Boa prática: Limpa o userdata da pilha
    
    LMSQL_ERROR(L, con, "conexao MySQL invalida");

    // 2. Argumentos Opcionais (muito mais limpo com luaL_optstring)
    // Se o argumento for nil ou omitido, retorna NULL automaticamente.
    const char *key    = luaL_optstring(L, 2, NULL);
    const char *cert   = luaL_optstring(L, 3, NULL);
    const char *ca     = luaL_optstring(L, 4, NULL);
    const char *capath = luaL_optstring(L, 5, NULL);
    const char *cipher = luaL_optstring(L, 6, NULL);

    // 3. Configura SSL
    // Nota: Isso não valida os arquivos agora, apenas prepara para o connect.
    mysql_ssl_set(con, key, cert, ca, capath, cipher);

    // 4. Retorno
    lua_pushboolean(L, 1); // Retorna verdadeiro (comando aceito)
    return 1;
}

//wrapp: SELECT FROM BD
/*
 * Função utilitária para facilitar o uso do select
 * prisma: 
 * mysql.selecione('*','Carros'); = 'SELECT * FROM Carros';
 * mysql.selecione('Nome, Preco', 'Carros'); = 'SELECT Nome, Preco FROM Carros';
--[[[
\fn mysql.selecione
\resumo Seleciona em uma tabela do banco de dados e retorna o resultado.
\param oque {string} - O que vai ser selecionado, exemplo: "*" ou o campo da tabela.
\param onde {string} - Onde, em qual tabela será a seleção.
\param cond {string|nulo} - A condição em linguagem SQL ou nulo, pois é opcional.

\retorno ret {nulo|string} - nulo em sucesso, string erro em falha.

\h3 Após essa função ser executada com sucesso basta pegar o resultado:
\codigo
    local err = con:selecione("Nome, Preco", "Carros");//--> 'SELECT Nome, Preco FROM Carros
    se err entao erro(err); fim //trata o erro
    local resultado, err = con:obt_resultado();//pegando o resultado executado acima.
\codigo--
]]

funcao con:selecione(oque, onde, cond)

// */


static int p_mysql_select(lua_State*L){
    check_tab(L, 1);
    lua_getfield(L, 1, "con");
    MYSQL *con = check_lighud(L, -1);
    lua_pop(L, 1); // Limpa a stack (remove o userdata da conexão)
    
    LMSQL_ERROR(L, con, "conexao MySQL invalida");
 
    // Argumentos
    const char *what = luaL_checkstring(L, 2); // Colunas
    const char *from = luaL_checkstring(L, 3); // Tabela
    
     /* por segurança, evitando sql injection */
 if (strchr(from, '`') || strchr(from, ';')) {
    lua_pushstring(L, "Erro: Nome da tabela contem caracteres invalidos.");
    return 1;
 }
    
    const char *extra = "";
    
    if(lua_isstring(L, 4)) extra = luaL_checkstring(L, 4); // WHERE, ORDER BY, etc
 
    // Crases na tabela para segurança básica de identificador
    const char *fmt = "SELECT %s FROM `%s` %s;";
 
    // 1. Calcula tamanho
    int bytes_needed = snprintf(NULL, 0, fmt, what, from, extra);
 
    // 2. Alocação Híbrida (Stack vs Heap)
    char cmd[256];
    char *cmd_ptr = cmd;
 
    if (bytes_needed > 256){
        cmd_ptr = (char*)malloc(bytes_needed + 1);
        if (cmd_ptr == NULL) {
            lua_pushstring(L, "Erro: memoria insuficiente.");
            return 1;
        }
    }
 
    // 3. Constrói a query
    snprintf(cmd_ptr, bytes_needed + 1, fmt, what, from, extra);
 
    // 4. Executa
    int ret = mysql_query(con, cmd_ptr);
    
    // 5. LIBERA A MEMÓRIA
    if (cmd_ptr != cmd) {
        free(cmd_ptr);
    }
 
    // 6. Retorna
    if (ret) {
        // Erro no MySQL
        lua_pushstring(L, mysql_error(con));
        return 1;
    }
    
    // Sucesso
    lua_pushnil(L);
    return 1;    
}


/* 
 * con:mude_usuario(user: string, pass: string [, bd: string]); 
 * 
 os traços e 3 cochetes abre um comentário documentado para minidoc
 (o minidoc é um utilitário que eu fiz em prisma para gerar documentação)
 
--[[[ 
  \fn con:mude_usuario
  \resumo Esta função faz a troca de usuário (login) sem precisar fechar a conexão e abrir novamente.
  \param user {string} - Nome do usuário, deve ser válido para o MySQL server.
  \param pass {string} - É a senha do usuário para o login
  \param bd {string} - O nome do banco de dados.
  
  \retorno ret {nulo|string} - nulo em sucesso ou string de erro em falha.
  
  \h3 Exemplo:
  
  \codigo
    local err = con:mude_usuario('meuUser', 'minhaSenha', 'clientes');
    se err entao  //se o retorno for diferente de nulo há um erro:
        erro (err);
    fim
  \codigo--
]]

funcao con:mude_usuario(user, pass, bd)

aqui: imitamos a declaração da função como seria em Prisma, pois o 
minidoc só rastreia funções do tipo Prisma:  funcao nome_func(args)


 * */
static int p_mysql_change_user (lua_State*L){
 check_tab(L, 1);//tabela?
 lua_getfield(L,1,"con");//obtem tab.con
 MYSQL *con=check_lighud(L,-1); //checa se é lightuserdata
 LMSQL_ERROR(L,con,"conexao MySQL invalida");
 const char *user = luaL_checkstring(L,2);
 const char *password = luaL_checkstring(L,3);
 const char *db = NULL;
 if(lua_isstring(L,4)) db = luaL_checkstring(L,4);
 my_bool ret = mysql_change_user(con,user,password,db);
 if(ret) {
	 lua_pushstring(L,mysql_error(con));//se houver erro retorna
 }
 else {
	 lua_pushnil(L); //senao retorna nulo;
 }
 return 1;
}
//================================= FIM FUNC MYSQL...

//#########################################################################
//#########################################################################
//#########################################################################

//===================  result.metodos:

/** __gc metamétodo para objeto result */
static int p_mysql_result__gc (lua_State*L){
	
    if (!lua_istable(L, 1)) return 0;

    lua_getfield(L, 1, "res");
    
    // Verifica se é um ponteiro válido e não nulo
    if (lua_islightuserdata(L, -1)) {
        MYSQL_RES *result = (MYSQL_RES*)lua_touserdata(L, -1);
        
        // Remove o userdata da pilha
        lua_pop(L, 1); 

        if (result) {
            mysql_free_result(result);
            lua_pushnil(L);
            lua_setfield(L, 1, "res");
        }
    } else {
        // Se já for nil ou outra coisa, só limpa a pilha
        lua_pop(L, 1);
    }

    return 0;
}


static const luaL_Reg result_funcs[] = {
 // {"func_prisma", func_C}, //example.. 
 {"__gc", p_mysql_result__gc},
 {"num_campos", p_mysql_num_fields}, //num n = (result);
 {"obt_linha", p_mysql_fetch_row},//tab = (result);
 {"feche", p_mysql_free_result},
 {"obt_coluna", p_obt_campo},//obt nome das colunas, tab = res:();
 {"obt_tam", p_mysql_fetch_lengths},//tab = res:obt_tam(); 
 {"num_linhas", p_mysql_num_rows}, //num = res:num_linhas();
 {NULL, NULL}
};


void res_create_meta (lua_State *L) {
        luaL_newmetatable (L, "pmysql::res_metatable");
        luaL_newlib(L, result_funcs);      
        /* Metamethods */
        lua_setfield(L, -2, "__index");
}



/*  con:obt_resultado() */
static int p_mysql_store_result(lua_State*L){
  check_tab(L, 1);
  lua_getfield(L,1,"con");  
  MYSQL *con = check_lighud(L,-1);
  LMSQL_ERROR(L,con,"Erro: conexao MySQL invalida");  
  
  MYSQL_RES *result = mysql_store_result(con); /* pega result de mysql */
  
  /* Em caso de falha já sai logo e retorna nulo, err */
  if (result == NULL)
  { 
	  
	/* result é NULL, mas pode ser um comando SQL que não tem retorno, fazemos o teste: */
	/* nulo = ()*/
    if (mysql_field_count(con) == 0) {
            /* Não era pra ter resultado mesmo (ex: foi um INSERT)
               Retorna apenas nil (sem mensagem de erro) */
       lua_pushnil(L);
       return 1;
    }
    /* Erro: retornamos nulo, err = () */
	lua_pushnil(L);
    lua_pushstring(L,mysql_error(con));//retorna mensagem de erro
    return 2;
  }
  
  lua_createtable(L, 0, 1); //criando uma nova tabela para res:metodos.
  
  /* obtém a metatabela do registro: */
  luaL_getmetatable (L, "pmysql::res_metatable");
  lua_setmetatable (L, -2); /* define em res a metatabela */
  
  lua_pushlightuserdata(L,result); /* em purra para pilha como um userdata leve*/
  lua_setfield(L,-2,"res");/* define como campo: res.res = lightuserdata. */
 
 //senao retorna a tabela
  return 1;
}


static int p_mysql_use_result(lua_State*L){
  check_tab(L, 1);
  lua_getfield(L,1,"con");  
  MYSQL *con = check_lighud(L,-1);
  LMSQL_ERROR(L,con,"Erro: conexao MySQL invalida");  
  lua_createtable(L,3,2); //criando uma nova tabela para res:metodos.
  luaL_getmetatable (L, "pmysql::res_metatable");
  lua_setmetatable (L, -2);
  
  MYSQL_RES *result = mysql_use_result(con);
  lua_pushlightuserdata(L,result);
  lua_setfield(L,-2,"res");//res = res.res = lightuserdata.
  
  if (result == NULL)
 { 
    lua_pushstring(L,mysql_error(con));//retorna mensagem de erro
    return 2;
 }else //senao retorna a tabela
  return 1;
}


//ret result of all data bases:
static int p_mysql_list_dbs (lua_State*L){
  check_tab(L, 1);
  lua_getfield(L,1,"con");  
  MYSQL *con = check_lighud(L,-1);
  LMSQL_ERROR(L,con,"Erro: conexao MySQL invalida");  
  lua_createtable(L,3,2); //criando uma nova tabela para res:metodos.
  luaL_getmetatable (L, "pmysql::res_metatable");
  lua_setmetatable (L, -2);  
  const char *wild = NULL;
  if(lua_isstring(L,2)) wild = luaL_checkstring(L,2); 
    
  MYSQL_RES *result = mysql_list_dbs(con,wild);
  
  lua_pushlightuserdata(L,result);
  lua_setfield(L,-2,"res");//res = res.res = lightuserdata.
  
  if (result == NULL)
 { 
    lua_pushstring(L,mysql_error(con));//retorna tabela e mensagem de erro
    return 2;
 }else //senao retorna só a tabela
  return 1;
 
}

//return result dos campos:

static int p_mysql_list_fields(lua_State*L){
  check_tab(L, 1);
  lua_getfield(L,1,"con");  
  MYSQL *con = check_lighud(L,-1);
  LMSQL_ERROR(L,con,"Erro: conexao MySQL invalida");  
  lua_createtable(L,3,2); //criando uma nova tabela para res:metodos.
  luaL_getmetatable (L, "pmysql::res_metatable");
  lua_setmetatable (L, -2);  
  const char *wild = NULL;
  if(lua_isstring(L,2)) wild = luaL_checkstring(L,2); 
    
  MYSQL_RES *result = mysql_list_fields(con,luaL_checkstring(L,2),wild);//param #2 é nome tabela.
  
  lua_pushlightuserdata(L,result);
  lua_setfield(L,-2,"res");//res = res.res = lightuserdata.
  
  if (result == NULL)
 { 
    lua_pushstring(L,mysql_error(con));//retorna tabela e mensagem de erro
    return 2;
 }else //senao retorna só a tabela
  return 1;
 
}

//result of list processes:

static int p_mysql_list_processes(lua_State*L){
  check_tab(L, 1);
  lua_getfield(L,1,"con");  
  MYSQL *con = check_lighud(L,-1);
  LMSQL_ERROR(L,con,"Erro: conexao MySQL invalida");  
  lua_createtable(L,3,2); //criando uma nova tabela para res:metodos.
  luaL_getmetatable (L, "pmysql::res_metatable");
  lua_setmetatable (L, -2);  
      
  MYSQL_RES *result = mysql_list_processes(con);
  
  lua_pushlightuserdata(L,result);
  lua_setfield(L,-2,"res");//res = res.res = lightuserdata.
  
  if (result == NULL)
 { 
    lua_pushstring(L,mysql_error(con));//retorna tabela e mensagem de erro
    return 2;
 }else //senao retorna só a tabela
  return 1;
}

/*
--[[[
\fn con:liste_tabelas
\resumo Retorna um objeto de resultado contendo os nomes das tabelas do banco atual.

<p>
Esta função age como um atalho para o comando SQL <c>SHOW TABLES [LIKE 'padrao']</c>.
O retorno é um objeto de resultado padrão, idêntico ao retornado por <c>con:execute()</c>, permitindo iterar sobre os nomes das tabelas usando <c>:obt_linha()</c>.
</p>

\param padrao {string|nulo} - (Opcional) Um padrão curinga (wildcard) para filtrar nomes (ex: "user%"). Se omitido, lista todas.

\retorno res {tabela|nulo} - Um objeto de resultado contendo a lista de tabelas.
\retorno err {string|nulo} - Mensagem de erro em caso de falha.

\h3 Exemplo Prático:
\codigo
    -- Lista todas as tabelas que começam com 'vendas_'
    local res, err = con:listar_tabelas("vendas_%");

    se res entao
        imprima("Tabelas encontradas:");
        
        enquanto 1 inicio
            local linha = res:obt_linha();
            se nao linha entao quebre fim
            
            -- O nome da tabela vem na primeira coluna
            imprima("- " .. linha[1]);
        end
        
        res:feche(); -- Importante liberar a memória!
    senao
        erro("Erro ao listar: " .. err);
    fim
\codigo--
]]

    funcao con:liste_tabelas(padrao)
*/

//lista tabelas
static int p_mysql_list_tables(lua_State*L){
    check_tab(L, 1);
    lua_getfield(L, 1, "con");
    MYSQL *con = check_lighud(L, -1);
    
    // Higiene de pilha
    lua_pop(L, 1); 

    LMSQL_ERROR(L, con, "conexao MySQL invalida para :liste_tabelas()");
    
    // Argumento opcional simplificado (padrão NULL se não passar nada)
    const char *wild = luaL_optstring(L, 2, NULL);
    
    // Executa o comando
    MYSQL_RES *result = mysql_list_tables(con, wild);

    // VERIFICAÇÃO DE ERRO PRIMEIRO
    if (result == NULL) {
        lua_pushnil(L);
        lua_pushstring(L, mysql_error(con));
        return 2; // Retorna nil, "mensagem de erro"
    }

    // SUCESSO: Só agora criamos o objeto de resultado
    // Isso é genial: reutilizamos a metatabela de resultados (res_metatable)
    // Assim o usuário pode usar :obt_linha(), :num_linhas() nessa lista!
    lua_createtable(L, 0, 1);
    luaL_getmetatable(L, "pmysql::res_metatable");
    lua_setmetatable(L, -2);

    lua_pushlightuserdata(L, result);
    lua_setfield(L, -2, "res");

    return 1; // Retorna apenas o objeto resultado
}



//============================ fim metodos restultado


// __gc metamétodo - Coletor de lixo Prisma/Lua
static int p_mysql_con__gc(lua_State *L) {
    // 1. Tenta pegar o campo "con" sem validar se é tabela (assume que é)
    lua_getfield(L, 1, "con");
    
    // 2. Verifica manualmente se é um ponteiro válido
    if (lua_islightuserdata(L, -1)) {
        MYSQL *con = (MYSQL*)lua_touserdata(L, -1);
        
        // 3. Fecha apenas se não for nulo
        if (con != NULL) {
            mysql_close(con);
        }
    }
    
    return 0;
}


//============================= con.metodos




/*
--[[[
\fn mysql.conecte
\resumo Estabelece uma conexão com o servidor MySQL.

<p>Esta é a função principal de conexão do Prisma. Ela é versátil e pode funcionar de dois modos:
<br>1. <b>Modo Estático:</b> Cria e retorna uma nova conexão (`mysql.conecte`).
<br>2. <b>Modo Método:</b> Reconecta um objeto existente, fechando a conexão anterior automaticamente (`con:conecte`).</p>

<p>Suporta conexões via <b>TCP/IP</b> (rede) e <b>Socket Unix</b> (local).
Possui também uma trava de segurança SSL opcional.</p>

\param host {string} - Endereço IP ou Hostname (ex: "127.0.0.1").
\param usuario {string} - Nome de usuário do banco.
\param senha {string} - Senha do usuário.
\param banco {string|nulo} - (Opcional) Nome do banco de dados inicial.
\param porta {numero|nulo} - (Opcional) Porta TCP (Padrão: 3306).
\param socket {string|nulo} - (Opcional) Caminho do arquivo socket (Linux).
\param flags {numero|nulo} - (Opcional) Flags de cliente (ex: CLIENT_COMPRESS).
\param forcar_ssl {booleano|nulo} - (Opcional) Se <b>verdadeiro</b>, exige criptografia SSL.

\retorno con {tabela|nulo} - Retorna o objeto de conexão em sucesso, ou <b>nulo</b> em falha.
\retorno err {string|nulo} - Mensagem de erro caso a conexão falhe.

\h3 Exemplo de Reconexão:
\codigo
    local con = mysql.conecte("localhost", "root", "errada");
    -- Falhou. con é nulo.
    
    con = mysql.novo(); -- Cria objeto vazio
    con:conecte("localhost", "root", "certa"); -- Conectou!
    
    -- Quero mudar de usuário na mesma variável:
    con:conecte("localhost", "admin", "admin"); -- Fecha a anterior e reconecta
\codigo--
]]
    funcao mysql.conecte([con,] host, usuario, senha, banco, porta, socket, flags, forcar_ssl)
*/

#define _SIM_ 1
#define _NAO_ 0

         //p_mysql_connect_ssl_check
static int p_mysql_connect_ssl_check (lua_State*L){
    int base = 1; 
    MYSQL *con = NULL;
    int own = _SIM_; // Padrão: Eu sou dono (Static Mode)

    // 1. Detecta se foi chamado como método: con:conecte(...)
    if(lua_type(L, 1) == LUA_TTABLE) {
        lua_getfield(L, 1, "con");
        if (lua_islightuserdata(L, -1)) {
            con = (MYSQL*)lua_touserdata(L, -1);
            base = 2; // Ajusta offset
            own = _NAO_; // Method Mode
        }
        lua_pop(L, 1); 
    }

    // ================= LÓGICA DE RECONEXÃO SEGURA =================
    if (own == _NAO_ && con != NULL) {
        // Se já existe um ponteiro, fechamos ele para evitar vazamento de socket.
        mysql_close(con);
        con = NULL; 
    }

    // Aloca uma NOVA estrutura limpa
    con = mysql_init(NULL);
    
    if (con == NULL) {
        lua_pushnil(L);
        lua_pushstring(L, "Erro fatal: Memoria insuficiente no mysql_init");
        return 2;
    }

    // Se estamos no modo método, precisamos atualizar o ponteiro dentro da tabela AGORA.
    // Se o connect falhar depois, o usuário fica com um objeto desconectado, mas válido (com memória alocada).
    if (own == _NAO_) {
        lua_pushlightuserdata(L, con);
        lua_setfield(L, 1, "con"); // Atualiza o campo 'con' da tabela self (índice 1)
    }
    // ==============================================================

    // 3. Argumentos
    const char *host = luaL_checkstring(L, base);
    const char *user = luaL_checkstring(L, base + 1);
    const char *pass = luaL_checkstring(L, base + 2);
    const char *bd   = luaL_optstring(L, base + 3, NULL);
    
    unsigned int port = 0;
    if(lua_isnumber(L, base + 4)) port = (unsigned int)lua_tonumber(L, base + 4);
    
    const char *socket = luaL_optstring(L, base + 5, NULL);
    
    unsigned long client_flag = 0;
    if(lua_isnumber(L, base + 6)) client_flag = (unsigned long)lua_tonumber(L, base + 6);
    
    

    // 4. Conecta
    MYSQL *ret_con = mysql_real_connect(con, host, user, pass, bd, port, socket, client_flag);

    // 5. Falha na Conexão
    if (ret_con == NULL) {
        lua_pushnil(L);
        lua_pushstring(L, mysql_error(con));
        
        // Se fui eu que criei (Static), destruo.
        if(own == _SIM_){
            mysql_close(con);
        }
        // Se for Method Mode (_NAO_), NÃO destruímos 'con' aqui. 
        // Nós já atualizamos a tabela lá em cima com o novo ponteiro.
        // O usuário fica com um objeto válido mas desconectado (pode ler o erro ou tentar de novo).
        
        return 2;
    }
    
    int ssl_required = _NAO_;
    
    if(!lua_isnone(L, base+7)){
        ssl_required = lua_toboolean(L, base+7);
    }

    // 6. Verifica Segurança SSL
    #if defined(HAVE_OPENSSL) && !defined(EMBEDDED_LIBRARY)
    
    if (ssl_required) {
        if (!mysql_get_ssl_cipher(ret_con)) {
            lua_pushnil(L);
            lua_pushstring(L, "Erro de Seguranca: --ssl-mode=REQUIRED, mas a conexao nao esta criptografada.");
            mysql_close(ret_con); // Fecha por segurança
            
            // No modo método, o objeto ficará apontando para memória liberada?
            // Sim! Isso é um risco. Devemos zerar na tabela Lua para evitar Crash.
            if (own == _NAO_) {
                 lua_pushnil(L);
                 lua_setfield(L, 1, "con"); // Zera o ponteiro na tabela
            }
            return 2;
        }
        
    }
    #else  /* E se não houver suporte openssl para lib: */
    if (ssl_required) {
		/* ss_require é true, mas não há suporte openssl */
		lua_pushnil(L);
		lua_pushstring(L, "Erro de segurança: --ssl-mode=REQUIRED, mas não há suporte openssl nesta lib.");
		
		mysql_close(ret_con); // Fecha por segurança
		/*objeto con foi passado como parâmetro, já existente, logo marcamos como nulo:*/
	    if (own == _NAO_){
			lua_pushnil(L);
			lua_setfield(L, 1, "con");
		}	
		return 2;		
	}
    #endif

    // 7. Sucesso
    if (own == _NAO_) {
        lua_pushvalue(L, 1); // Retorna self
        return 1;
    }

    // Cria nova tabela (Modo Estático)
    lua_createtable(L, 0, 1);
    luaL_getmetatable(L, "pmysql::con_metatable");
    lua_setmetatable(L, -2);
    lua_pushlightuserdata(L, ret_con);
    lua_setfield(L, -2, "con");

    return 1;
}

#undef _SIM_
#undef _NAO_


static const luaL_Reg connection_methods[] = {
 // {"func_prisma", func_C}, //example..
 {"feche", p_mysql_close},
 {"__gc", p_mysql_con__gc},
 {"obt_cliente_info", p_mysql_get_client_info},
 {"erro", p_mysql_error},
 {"execute", p_mysql_query},
 {"exec", p_mysql_query},//alternative
 {"obt_resultado", p_mysql_store_result},
 {"obt_res", p_mysql_store_result}, //alternative
 {"use_resultado", p_mysql_use_result},//Initiates a row-by-row result set retrieval
 {"use_res", p_mysql_use_result},//alternativa
 {"ultimo_id", p_mysql_insert_id},
 {"proximo", p_mysql_next_result},
 {"escape_string", p_mysql_real_escape_string},
 {"real_execute", p_mysql_real_query},
 {"real_exec", p_mysql_real_query},
 {"num_erro", p_mysql_errno},
 {"conte_campos", p_mysql_field_count},//quando res:num_campos falhar use esta.
 {"def_car", p_mysql_set_character_set},//ret=(con,'utf8'); se ret entao erro(ret) fim;
 {"obt_car_info", p_mysql_get_character_set_info},//tab=con:()
 {"obt_cliente_versao", p_mysql_get_client_version}, //For example, "5.5.55" is returned as 50555.
 {"obt_host_info", p_mysql_get_host_info},//str = con:obt_host_info();
 {"obt_proto_info", p_mysql_get_proto_info},//int protocolo = (con);
 {"obt_serv_info", p_mysql_get_server_info},//obtem versao do servidor string ex: "5.5.55"
 {"obt_serv_versao", p_mysql_get_server_version},//int vers = (con); retorna versao em numero.
 {"obt_ssl_cipher", p_mysql_get_ssl_cipher},//A string naming the encryption cipher used for the connection, or NULL if no cipher is being used.
 {"info", p_mysql_info}, //str=(con);Returns information about the most recently executed query
 {"liste_bds", p_mysql_list_dbs},//retorna ponteiro resultado para ler os dbs.
 {"liste_campos", p_mysql_list_fields}, //tab_res=(con,'tabela'[,wild]);lista os campos
 {"liste_processos", p_mysql_list_processes},//tab_res=(con); retorna processos servidor
 {"liste_tabelas", p_mysql_list_tables},//tab_res=(con[,wild]);//retorna lista de tabelas.
 {"mais_resultados", p_mysql_more_results},//falso ou verdadeiro = (con);
 {"ping", p_mysql_ping}, //testa conexao on
 {"atualize", p_mysql_refresh},//atualiza tab//  ret = (con); ret: nulo=sucesso.
 {"selecione_bd", p_mysql_select_db},//seleciona um banco de dados.  con:('nomebd');
 {"avisos", p_mysql_warning_count},//retorna numero de erros e avisos... apos exec um comando sql.
 {"num_avisos", p_mysql_warning_count},
 {"estado", p_mysql_sqlstate},//pega uma string com 5 chars código de erro ex.: '42S02'
 {"def_ssl", p_mysql_ssl_set}, //define conexao encriptografada em ssl
 {"selec", p_mysql_select},
 {"selecione", p_mysql_select},// mysql.selecione('*','Carros'); = SELECT * FROM Carros
 {"crie_bd", p_mysql_create_db},//create a data base. num ret = (con,'db_name');
 {"mude_usuario", p_mysql_change_user},//muda usuario err = (con,user,pass [,db]);
 {"conecte", p_mysql_connect_ssl_check},//faz a conexao com mysql server.
 {NULL, NULL}
};//fim con.metodos

void con_create_meta (lua_State *L) {
        luaL_newmetatable (L, "pmysql::con_metatable");
        luaL_newlib(L, connection_methods); // criando tabela com metodos da conexao        
        /* Metamethods */
        lua_setfield(L, -2, "__index");
}



/*
{"novo", p_mysql_init}

--[[[
\fn mysql.novo
\resumo Inicializa um objeto de conexão MySQL vazio (sem conectar na rede).

<p>
Esta função aloca a memória necessária para o manipulador do MySQL, mas não estabelece a conexão TCP imediatamente.
Isso é fundamental para configurações avançadas que precisam ser definidas <b>antes</b> do "aperto de mão" (handshake) com o servidor, como Certificados SSL, Timeouts de conexão ou Opções específicas via `con:opcoes()`.
</p>

\retorno con {tabela|nulo} - Retorna o objeto de conexão inicializado ou nulo em erro.
\retorno err {string|nulo} - Mensagem de erro em caso de falha de memória.

\h3 Exemplo de Conexão Segura (SSL):
\codigo
    -- 1. Cria o objeto desconectado
    local con = mysql.novo();

    -- 2. Configura os certificados (Isso precisa ser ANTES de conectar)
    con:def_ssl("client-key.pem", "client-cert.pem", "ca.pem");

    -- 3. Estabelece a conexão
    -- (Assumindo que você tenha implementado um método :conectar ou :real_conectar)
    local sucesso, err = con:conecte("localhost", "root", "senha", "banco");

    se nao sucesso entao
        imprima("Falha ao conectar: " .. err);
    fim
\codigo--
]]

    funcao mysql.novo()

*/

static int p_mysql_init(lua_State*L){
    MYSQL *con = NULL;
    con = mysql_init(NULL);
    
    if (con == NULL) {
            lua_pushnil(L);
            lua_pushstring(L, "Erro: Falha memoria MySQL init.");
            return 2;
    }
    
    lua_createtable(L, 0, 1);
    luaL_getmetatable(L, "pmysql::con_metatable");
    lua_setmetatable(L, -2);
    
    lua_pushlightuserdata(L, con);
    lua_setfield(L, -2, "con");

    return 1; 
}


//================ mysql.metodos()

static const luaL_Reg mysql_funcs[] = {
 // {"func_prisma", func_C}, //example..
 {"novo", p_mysql_init},
 /*{"conecte", p_mysql_real_connect},*/
 {"feche", p_mysql_close},
 {"obt_cliente_info", p_mysql_get_client_info},
 {"erro", p_mysql_error},
 {"execute", p_mysql_query},
 {"exec", p_mysql_query},//alternative
 {"obt_resultado", p_mysql_store_result},
 {"obt_res", p_mysql_store_result}, //alternative
 {"use_resultado", p_mysql_use_result},//nao interpreta tudo, lê linha por linha, boa para performance.
 {"use_res", p_mysql_use_result},//alternativa
 {"num_campos", p_mysql_num_fields}, //num n = (result);
 {"obt_linha", p_mysql_fetch_row},//tab = (result);
 {"feche_resultado", p_mysql_free_result},
 {"feche_res", p_mysql_free_result},
 {"ultimo_id", p_mysql_insert_id},
 {"obt_coluna", p_obt_campo},//obt nome das colunas
 {"proximo", p_mysql_next_result},
 {"escape_string", p_mysql_real_escape_string},
 {"real_execute", p_mysql_real_query},
 {"real_exec", p_mysql_real_query},
 {"obt_tam", p_mysql_fetch_lengths}, 
 {"num_erro", p_mysql_errno},
 {"conte_campos", p_mysql_field_count},//quando res:num_campos falhar use esta.
 {"def_car", p_mysql_set_character_set},//ret=(con,'utf8'); se ret entao erro(ret) fim;
 {"obt_car_info", p_mysql_get_character_set_info},//tab=con:()
 {"obt_cliente_versao", p_mysql_get_client_version}, //For example, "5.5.55" is returned as 50555.
 {"obt_host_info", p_mysql_get_host_info},//str = .obt_host_info(con);
 {"obt_proto_info", p_mysql_get_proto_info},//int protocolo = (con);
 {"obt_serv_info", p_mysql_get_server_info},//str=(con);//obtem versao do servidor string ex: "5.5.55"
 {"obt_serv_versao", p_mysql_get_server_version},//int vers = (con); retorna versao em numero.
 {"obt_ssl_cipher", p_mysql_get_ssl_cipher},//A string naming the encryption cipher used for the connection, or NULL if no cipher is being used.
 {"hex_string", p_mysql_hex_string},//str_hex = hex_string(str); //Encode string in hexadecimal format
 {"info", p_mysql_info}, //str=(con);Returns information about the most recently executed query
 {"fim_lib", p_mysql_library_end}, //finaliza mysql library init()
 {"inicio_lib", p_mysql_library_init},//inicializa mysql lib
 {"liste_bds", p_mysql_list_dbs},//retorna ponteiro resultado para ler os dbs.
 {"liste_campos", p_mysql_list_fields}, // tab_res=(con,'tabela'[,'wild']);lista os campos
 {"liste_processos", p_mysql_list_processes},//tab_res=(con); retorna processos servidor
 {"liste_tabelas", p_mysql_list_tables},//tab_res=(con[,wild]);//retorna lista de tabelas.
 {"mais_resultados", p_mysql_more_results},//falso ou verdadeiro = (con);
 {"ping", p_mysql_ping}, //testa conexao on
 {"num_linhas", p_mysql_num_rows}, //numero de linhas em resultado num = (res);
 {"atualize", p_mysql_refresh},//atualiza tab//  ret = (con); ret: nulo=sucesso.
 {"selecione_bd", p_mysql_select_db},//seleciona um banco de dados.  con:('nomebd');
 {"avisos", p_mysql_warning_count},//retorna numero de erros e avisos... apos exec um comando sql.
 {"num_avisos", p_mysql_warning_count},
 {"estado", p_mysql_sqlstate},//pega uma string com 5 chars código de erro ex.: '42S02'
 {"def_ssl", p_mysql_ssl_set}, //define conexao encriptografada em ssl
 {"conecte", p_mysql_connect_ssl_check},//faz a conexao com mysql server.
 {"crie_bd", p_mysql_create_db},//create a data base. num ret = (con,'db_name');
 {"mude_usuario", p_mysql_change_user},//muda usuario err = (con,user,pass [,db]);
 
 {NULL, NULL}
};

//============================ fim mysql.metodos

/* REGISTRANDO O MODULO */


LUA_API int luaopen_mysql (lua_State *L) {
  con_create_meta(L);
  res_create_meta(L);
  luaL_newlib(L, mysql_funcs); // retornando a lib
  lua_pushvalue( L , -1 );
  lua_setglobal( L, "mysql");  
 
  
  /* --[[[
      \var mysql._versao
      \resumo {string} - Define a versão desta lib Prisma.
  ]]
      mysql._versao = __version__;
  */
  lua_pushliteral(L, __version__);
  lua_setfield(L, -2, "_versao");
  
   /* --[[[
      \var mysql._versao_maior
      \resumo {numero} - versão maior (ex.:  0.2 -> 0);
  ]]
      mysql._versao_maior = __ver_maior;
  */
  lua_pushinteger(L, __ver_maior);
  lua_setfield(L, -2, "_versao_maior");
  
   /* --[[[
      \var mysql._versao_menor
      \resumo {string} - versão menor desta lib (ex.: 0.2 -> 2);
  ]]
      mysql._versao_menor = __ver_menor;
  */
  lua_pushinteger(L, __ver_menor);
  lua_setfield(L, -2, "_ver_menor");
  
  
 /* 
--[[[
\var mysql.ATUALIZE_PRIVILEGIOS
<p> <b>{numero}</b> - Constante para <c>con:atualize()</c>. Indica que o servidor deve recarregar as tabelas de permissões, equivalente ao comando SQL <c>FLUSH PRIVILEGES</c>.
</p>

A partir daqui temos as flags, exemplo de como usar:

\codigo exemplo_flag1.prisma

local con, err = mysql.conecte("localhost", "root", "senha", "banco")

se nao con entao
    erro("Falha na Conexão: " .. err)
fim

-- 1. Executa o comando de alteração de privilégio
-- A nova permissão é escrita no disco, mas ainda não está ativa na memória do servidor.
local sql_grant = "GRANT SELECT ON banco.* TO 'novo_usuario'@'%' IDENTIFIED BY 'nova_senha'"
con:execute(sql_grant)

-- 2. Força o MySQL a recarregar as tabelas de permissões
-- Isso torna a nova permissão (do novo_usuario) imediatamente ativa.
local err_atualize = con:atualize(mysql.ATUALIZE_PRIVILEGIOS)

se err_atualize entao
    imprima("Erro ao atualizar privilégios: " .. err_atualize)
senao
    imprima("Permissões recarregadas com sucesso (FLUSH PRIVILEGES).")
fim

con:feche()
\codigo--
]]
    mysql.ATUALIZE_PRIVILEGIOS = REFRESH_GRANT
*/
field_push_num(L,REFRESH_GRANT,"ATUALIZE_PRIVILEGIOS");

/* 
--[[[
\var mysql.ATUALIZE_LOG
<p> <b>{numero}</b> - Constante para <c>con:atualize()</c>. Limpa e recarrega os arquivos de log do servidor. Equivalente ao comando SQL <c>FLUSH LOGS</c>.
</p>
]]
    mysql.ATUALIZE_LOG = REFRESH_LOG
*/
field_push_num(L,REFRESH_LOG,"ATUALIZE_LOG");

/* 
--[[[
\var mysql.ATUALIZE_TABELAS
<p> <b>{numero}</b> - Constante para <c>con:atualize()</c>. Limpa o cache de tabelas. Equivalente ao comando SQL <c>FLUSH TABLES</c>.
</p>
]]
    mysql.ATUALIZE_TABELAS = REFRESH_TABLES
*/
field_push_num(L,REFRESH_TABLES,"ATUALIZE_TABELAS");

/* 
--[[[
\var mysql.ATUALIZE_HOSTS
<p> <b>{numero}</b> - Constante para <c>con:atualize()</c>. Limpa o cache de hosts interno. Equivalente ao comando SQL <c>FLUSH HOSTS</c>.
</p>
]]
    mysql.ATUALIZE_HOSTS = REFRESH_HOSTS
*/
field_push_num(L,REFRESH_HOSTS,"ATUALIZE_HOSTS");

/* 
--[[[
\var mysql.ATUALIZE_STATUS
<p> <b>{numero}</b> - Constante para <c>con:atualize()</c>. Zera as variáveis de status do servidor. Equivalente ao comando SQL <c>FLUSH STATUS</c>.
</p>
]]
    mysql.ATUALIZE_STATUS = REFRESH_STATUS
*/
field_push_num(L,REFRESH_STATUS,"ATUALIZE_STATUS");

/* 
--[[[
\var mysql.ATUALIZE_THREADS
<p> <b>{numero}</b> - Constante para <c>con:atualize()</c>. Limpa o cache de threads.
</p>
]]
    mysql.ATUALIZE_THREADS = REFRESH_THREADS
*/
field_push_num(L,REFRESH_THREADS,"ATUALIZE_THREADS");

/* 
--[[[
\var mysql.ATUALIZE_SLAVE
<p> <b>{numero}</b> - Constante para <c>con:atualize()</c>. Em um servidor de replicação SLAVE, reseta as informações do MASTER e reinicia o slave. Equivalente ao comando SQL <c>RESET SLAVE</c>.
</p>
]]
    mysql.ATUALIZE_SLAVE = REFRESH_SLAVE
*/
field_push_num(L,REFRESH_SLAVE,"ATUALIZE_SLAVE");

/* 
--[[[
\var mysql.ATUALIZE_MASTER
<p> <b>{numero}</b> - Constante para <c>con:atualize()</c>. Em um servidor MASTER, remove arquivos de log binário e trunca o arquivo de índice. Equivalente ao comando SQL <c>RESET MASTER</c>.
</p>
]]
    mysql.ATUALIZE_MASTER = REFRESH_MASTER
*/
field_push_num(L,REFRESH_MASTER,"ATUALIZE_MASTER");


/* 
--[[[
\var mysql.CLIENTE_COMPRIMIR
<p> <b>{numero}</b> - Habilita o uso de compressão no protocolo de comunicação entre o cliente e o servidor.
</p>
]]
    mysql.CLIENTE_COMPRIMIR = CLIENT_COMPRESS
*/
field_push_num(L, CLIENT_COMPRESS,"CLIENTE_COMPRIMIR");

/* 
--[[[
\var mysql.CLIENTE_LINHAS
<p> <b>{numero}</b> - Retorna o número de linhas encontradas (matched) em vez do número de linhas alteradas. Útil após comandos <c>UPDATE</c>.
</p>
]]
    mysql.CLIENTE_LINHAS = CLIENT_FOUND_ROWS
*/
field_push_num(L, CLIENT_FOUND_ROWS,"CLIENTE_LINHAS");

/* 
--[[[
\var mysql.CLIENTE_INGNORE_SIGPIPE
<p> <b>{numero}</b> - Evita que a biblioteca cliente instale um manipulador de sinal <c>SIGPIPE</c>. Isso evita conflitos com manipuladores de sinais instalados pela aplicação.
</p>
]]
    mysql.CLIENTE_INGNORE_SIGPIPE = CLIENT_IGNORE_SIGPIPE
*/
field_push_num(L, CLIENT_IGNORE_SIGPIPE,"CLIENTE_INGNORE_SIGPIPE");

/* 
--[[[
\var mysql.CLIENTE_IGNORE_ESPACO
<p> <b>{numero}</b> - Permite espaços após nomes de funções SQL. Faz com que todos os nomes de funções se tornem palavras reservadas.
</p>
]]
    mysql.CLIENTE_IGNORE_ESPACO = CLIENT_IGNORE_SPACE
*/
field_push_num(L, CLIENT_IGNORE_SPACE,"CLIENTE_IGNORE_ESPACO");

/* 
--[[[
\var mysql.CLIENTE_INTERATIVO
<p> <b>{numero}</b> - Define o tempo limite de inatividade para <c>interactive_timeout</c> (em vez de <c>wait_timeout</c>) antes de fechar a conexão.
</p>
]]
    mysql.CLIENTE_INTERATIVO = CLIENT_INTERACTIVE
*/
field_push_num(L, CLIENT_INTERACTIVE,"CLIENTE_INTERATIVO");

/* 
--[[[
\var mysql.CLIENTE_LOCAL
<p> <b>{numero}</b> - Habilita o manuseio de comandos <c>LOAD DATA LOCAL</c>.
</p>
]]
    mysql.CLIENTE_LOCAL = CLIENT_LOCAL_FILES
*/
field_push_num(L, CLIENT_LOCAL_FILES,"CLIENTE_LOCAL");

/* 
--[[[
\var mysql.CLIENTE_MULTI_RESULTADOS
<p> <b>{numero}</b> - Informa ao servidor que o cliente pode lidar com múltiplos conjuntos de resultados (stored procedures ou multi-statements).
</p>
]]
    mysql.CLIENTE_MULTI_RESULTADOS = CLIENT_MULTI_RESULTS
*/
field_push_num(L, CLIENT_MULTI_RESULTS,"CLIENTE_MULTI_RESULTADOS");

/* 
--[[[
\var mysql.CLIENTE_MULTI_CMD
<p> <b>{numero}</b> - Informa ao servidor que o cliente pode enviar múltiplas declarações SQL em uma única string (separadas por <c>;</c>).
</p>
]]
    mysql.CLIENTE_MULTI_CMD = CLIENT_MULTI_STATEMENTS
*/
field_push_num(L, CLIENT_MULTI_STATEMENTS,"CLIENTE_MULTI_CMD");

/* 
--[[[
\var mysql.CLIENTE_NAO_METODO
<p> <b>{numero}</b> - Não permite a sintaxe <c>db_name.tbl_name.col_name</c> (usado para compatibilidade com ODBC).
</p>
]]
    mysql.CLIENTE_NAO_METODO = CLIENT_NO_SCHEMA
*/
field_push_num(L, CLIENT_NO_SCHEMA,"CLIENTE_NAO_METODO");

/* 
--[[[
\var mysql.CLIENTE_ODBC
<p> <b>{numero}</b> - Flag obsoleta e não utilizada.
</p>
]]
    mysql.CLIENTE_ODBC = CLIENT_ODBC
*/
field_push_num(L, CLIENT_ODBC,"CLIENTE_ODBC");

/* 
--[[[
\var mysql.CLIENTE_SSL
<p> <b>{numero}</b> - Sinaliza o uso de SSL/TLS. Não deve ser definida pelo usuário final; é definida automaticamente após o uso de <c>con:def_ssl()</c>.
</p>
]]
    mysql.CLIENTE_SSL = CLIENT_SSL
*/
field_push_num(L, CLIENT_SSL,"CLIENTE_SSL");

/* 
--[[[
\var mysql.CLIENTE_LEMBRE_OPCOES
<p> <b>{numero}</b> - Faz com que as opções definidas por <c>con:def_opcoes()</c> sejam lembradas após falhas de conexão, permitindo reconectar sem repetir a configuração.
</p>
]]
    mysql.CLIENTE_LEMBRE_OPCOES = CLIENT_REMEMBER_OPTIONS
*/
field_push_num(L, CLIENT_REMEMBER_OPTIONS,"CLIENTE_LEMBRE_OPCOES");
  return 1;
}







