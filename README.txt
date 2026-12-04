NetBoX - README
Redes de Computadores | LEIC Alameda
1.º Semestre 2026/2027
Fase III

1. DESCRICAO

Este projeto implementa a aplicacao User da plataforma distribuida NetBoX,
utilizando a interface sockets em C. A aplicacao permite aos utilizadores
registar/iniciar sessao no Directory Server (DS), publicar e remover ficheiros,
consultar os recursos existentes, consultar as versoes de um recurso e transferir
ficheiros diretamente de outros utilizadores.

O DS e fornecido pelos docentes. Guarda os utilizadores, sessoes e metadados
dos recursos, mas nao armazena o conteudo dos ficheiros. A transferencia dos
ficheiros e realizada diretamente entre aplicacoes User, atraves de TCP.

2. CONTEUDO DO PROJETO

- user.c: ponto de entrada da aplicacao, argumentos de execucao, interface de
  comandos e multiplexagem entre o terminal e o servidor TCP com select().
- auxiliar.c: validacao de parametros e funcoes auxiliares/terminacao.
- auxiliar_udp.c: comunicacao UDP com o Directory Server e operacoes de
  autenticacao, publicacao, remocao, listagem e localizacao.
- auxiliar_tcp.c: comunicacao TCP com o Directory Server, consulta de versoes,
  cliente de transferencia e servidor TCP para pedidos de outros peers.
- auxiliar.h: declaracoes, estruturas, constantes e prototipos partilhados.
- Makefile: compilacao do executavel user.

3. COMPILACAO

No diretorio do projeto, executar:

    make

O Makefile utiliza gcc com as opcoes -Wall -Wextra -g e gera o executavel
"user" no diretorio atual.

Para remover o executavel e os ficheiros objeto:

    make clean

4. EXECUCAO

A aplicacao e iniciada com:

    ./user -m peerport [-n DSIP] [-p DSport]

Argumentos:
- -m peerport: obrigatorio. Porta TCP local onde a aplicacao aceita pedidos
  de transferencia de ficheiros de outros utilizadores.
- -n DSIP: opcional. Endereco IPv4/nome da maquina do Directory Server.
  Por omissao: tejo.tecnico.ulisboa.pt.
- -p DSport: opcional. Porta UDP do Directory Server.
  Por omissao: 59000.

Exemplo:

    ./user -m 6000

Exemplo com parametros do servidor explicitos:

    ./user -m 6000 -n tejo.tecnico.ulisboa.pt -p 59000

A porta indicada em -m deve estar disponivel e acessivel por outros peers.
Cada instancia da aplicacao deve utilizar uma porta peer adequada ao seu
ambiente de rede.

5. COMANDOS DISPONIVEIS

Os comandos sao introduzidos na linha de comandos da aplicacao.

    login UID password
        Inicia sessao no DS. Se o UID ainda nao estiver registado, o DS
        regista o utilizador. UID tem 6 digitos e password tem 8 caracteres
        alfanumericos.

    logout
        Termina a sessao atual. Os recursos publicados permanecem registados
        no DS, mas o utilizador deixa de estar disponivel como peer.

    unregister
        Remove o registo do utilizador no DS e termina a sessao.

    publish filename label
        Publica no DS um ficheiro existente no diretorio local. O label
        identifica a versao/recurso (por exemplo, 480p ou 1080p).

    remove filename
        Remove do DS a publicacao do ficheiro efetuada pelo utilizador atual.

    list
        Apresenta os nomes dos recursos conhecidos pelo DS.

    versions filename
        Consulta por TCP as versoes/publicacoes do ficheiro e apresenta,
        para cada peer, UID, tamanho, label, data de publicacao e disponibilidade.

    where filename UID
        Solicita ao DS, por UDP, a localizacao de um utilizador que publica
        o ficheiro indicado. E necessario indicar o UID do publicador.

    get filename
        Consulta as versoes, escolhe o primeiro peer indicado como disponivel,
        solicita a sua localizacao ao DS e transfere o ficheiro diretamente
        por TCP. O ficheiro recebido e guardado no diretorio de trabalho atual,
        com o mesmo nome.

    exit
        Termina a aplicacao. E necessario executar logout antes de sair.

6. REGRAS E LIMITES DOS PARAMETROS

De acordo com o enunciado da Fase III:

- UID: exatamente 6 digitos decimais.
- Password: exatamente 8 caracteres ASCII alfanumericos.
- Portas: numeros decimais entre 1 e 65535.
- Filename: maximo de 24 caracteres, incluindo o ponto e a extensao;
  nome base composto por letras, digitos, '-' e '_'; extensao com exatamente
  3 caracteres alfanumericos.
- Label: entre 1 e 20 caracteres, usando letras, digitos, '-' e '_'.
- Tamanho maximo de ficheiro: 10 000 000 bytes.
- A resposta do comando list pode conter, no maximo, 50 nomes de ficheiros.

Os ficheiros a publicar devem estar no diretorio de trabalho da aplicacao.
Os ficheiros recebidos pelo comando get sao igualmente escritos nesse diretorio.

7. COMUNICACAO E FUNCIONAMENTO

A aplicacao utiliza:
- UDP entre User e DS para login, logout, unregister, publish, remove, list
  e pedidos de localizacao (where).
- TCP entre User e DS para consultar as versoes de um recurso (versions).
- TCP entre User e outro User para descarregar ficheiros (get) e para servir
  pedidos de transferencia recebidos.

A aplicacao cria um socket UDP para comunicar com o DS e um socket TCP
servidor na porta peerport. O ciclo principal utiliza select() para acompanhar
a entrada do utilizador e as ligacoes TCP recebidas. As operacoes iniciadas
por comandos sao processadas pela aplicacao e as respostas recebidas sao
apresentadas no terminal.

8. NOTAS DE UTILIZACAO

- O Directory Server tem de estar em execucao e acessivel na rede.
- Para transferir ficheiros entre duas instancias, o peer que disponibiliza
  o ficheiro tem de estar ligado, ter iniciado sessao e ter o ficheiro no seu
  diretorio de trabalho.
- O ficheiro tem de ser publicado no DS antes de poder ser descoberto pelos
  restantes utilizadores.
- O comando get seleciona automaticamente o primeiro peer que aparece como
  disponivel na consulta de versoes.
- Os comandos de publicacao, remocao e gestao de sessao dependem de uma sessao
  valida, conforme as respostas do DS.
- A aplicacao apresenta mensagens de erro quando deteta parametros invalidos,
  respostas inesperadas ou falhas de comunicacao.

9. AMBIENTE DE DESENVOLVIMENTO

O projeto esta escrito em C e utiliza sockets BSD/POSIX e chamadas de sistema
como socket(), bind(), connect(), sendto(), recvfrom(), read(), write(),
listen(), accept() e select(). A compilacao e efetuada com gcc atraves do
Makefile fornecido.

Recomenda-se compilar e testar no ambiente Linux utilizado nas aulas de
laboratorio, conforme indicado no enunciado.