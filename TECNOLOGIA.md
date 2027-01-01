# TuxFiles: tecnologia

[In English](TECHNOLOGY.md) · [README](README.md)

> Este documento descreve a versão 0.5.0, publicada nas [releases](https://github.com/ramosbiro/tuxfiles/releases).

O TuxFiles é um gerenciador de arquivos com a mesma aparência e o mesmo funcionamento em todo desktop Linux. A parte difícil não é mostrar pastas: é mover e substituir os arquivos de uma pessoa sem nunca perder um, com o disco cheio, o cabo desconectado ou a tarefa cancelada no meio, enquanto a janela continua respondendo.

## Stack

| Camada | Tecnologia | Por quê |
|---|---|---|
| Núcleo | C++20 e Qt 6.4 ou mais novo | Acesso direto às chamadas de sistema do Linux, com uma versão mínima do Qt que não exige o sistema mais novo. |
| Interface | QML com Qt Quick, estilo "Basic" | O programa desenha a si mesmo, e por isso é igual no KDE, no GNOME ou em qualquer outro ambiente. |
| Operações com arquivos | Chamadas do Linux (`renameat2`, `FICLONE`, `copy_file_range`, `syncfs`) | Controle sobre cada passo e sobre cada erro. |
| Discos | UDisks2, por D-Bus | Monta e ejeta sem que o programa rode como root. |
| Pastas de outros computadores | GVfs (`gio`) ou KIO FUSE, com o `smbclient` para conferir antes | Usa o que o ambiente já tem. |
| Ícones | SVG pintado por JavaScript no `QJSEngine` | O mesmo código de pintura do TuxStyle, sem reescrever em C++. |
| Compilação e testes | CMake, Ninja e Qt Test | As ferramentas usuais de um projeto Qt. |

## Arquitetura

```mermaid
flowchart TD
  qml["Interface QML"] --> app["App: área de transferência, prévia, ajustes"]
  qml --> folder["Folder: lista e busca"]
  qml --> work["Work: fila de tarefas"]
  qml --> places["Places: discos"]
  qml --> server["Server: SMB e SFTP"]
  qml --> look["Style: aparência e ícones"]
  work --> trash["Trash: formato do freedesktop.org"]
  folder --> trash
  work --> kernel["Chamadas de sistema do Linux"]
  places --> udisks["UDisks2"]
  server --> gvfs["GVfs ou KIO FUSE"]
  look --> tuxstyle["Modo do TuxStyle, se em uso"]
```

O núcleo é uma biblioteca separada da interface, no [CMakeLists.txt](CMakeLists.txt), e os testes o usam sem abrir janela. Cada classe C++ cuida de um assunto e é oferecida ao QML por propriedades e sinais.

O trabalho demorado fica fora da thread da interface. As cópias rodam em uma thread própria, as pastas são lidas em um pool, e os discos são medidos um a um, de modo que um servidor sem resposta não segura os outros.

## Decisões de engenharia

1. **Meio arquivo nunca tem o nome final.** Uma cópia interrompida poderia deixar um arquivo quebrado com aparência de inteiro. O [work.cpp](src/work.cpp) copia para um nome temporário ao lado do destino e só renomeia no fim. Se a tarefa é cancelada ou falha, o temporário é apagado.
2. **O original só sai quando o novo está no disco.** Mover para outro disco é copiar e depois apagar, e o sistema ainda pode ter a cópia só na memória. Antes de apagar, o programa chama `syncfs` no destino. Se algo não pôde ser lido ou copiado, o original fica.
3. **Nunca por cima de algo sem querer.** Entre conferir que um nome está livre e usá-lo, outro programa pode ocupá-lo. A troca de nome usa `renameat2` com `RENAME_NOREPLACE`, que faz as duas coisas em um passo, com alternativa para discos sem esse recurso. Quando a pessoa escolhe substituir, o arquivo antigo vai para a lixeira, e só depois que o novo está inteiro.
4. **A cópia mais rápida que cada disco permite.** O programa pede primeiro um clone, que no Btrfs e no XFS é imediato e não ocupa espaço a mais. Depois tenta `copy_file_range`, dentro do kernel, e por último a leitura e a gravação comuns. A pessoa não precisa escolher nada.
5. **Uma lista que não pula.** Recarregar a pasta inteira a cada mudança perde a rolagem e a seleção. O [folder.cpp](src/folder.cpp) compara o que era mostrado com o que existe agora, e insere, move ou remove só as linhas que mudaram. Com 200 mudanças ou mais, recomeça a lista, o que custa menos.
6. **Um pintor para dois programas.** Os ícones são desenhados só no [TuxStyle](https://github.com/ramosbiro/tuxstyle), e o [tools/icons.py](tools/icons.py) traz os desenhos e o JavaScript que os colore. O [style.cpp](src/style.cpp) executa esse código no motor do Qt, completando as funções que versões antigas não têm. Um modo do TuxStyle dá o mesmo resultado nos dois.
7. **Partes opcionais encontradas em execução.** O desfoque atrás da janela só existe no KDE. O [haze.cpp](src/haze.cpp) procura a biblioteca do KDE quando o programa abre, em vez de exigi-la na compilação. O mesmo programa abre no GNOME, sem dependência faltando.

## Números

Contados neste repositório, versão 0.4.0.

| O quê | Quantidade |
|---|---|
| C++ em `src/` | 3.760 linhas em 21 arquivos |
| QML | 1.985 linhas em 22 arquivos |
| Funções de teste | 19 (uma delas só roda com um servidor real) |
| Combinações testadas quando o nome já existe | 8 (copiar e mover, com quatro respostas) |
| Desenhos de ícone / nomes que eles atendem | 174 / 1.008 |
| Idiomas / textos em cada um | 18 / 333 |

## Qualidade e publicação

- [Os testes](tests/tests.cpp) trabalham com arquivos de verdade, em uma pasta temporária com lixeira própria. Cobrem copiar, mover, desfazer, conflitos, lixeira, busca, cancelar no meio e mover para outro disco.
- Também conferem que apagar não segue links, que uma pasta não é movida para dentro dela mesma e que um arquivo que não pode ser lido não é tirado de onde estava.
- O código é compilado com `-Wall -Wextra`.
- O GitHub Actions compila no Fedora 45 e no Debian 12, roda os testes nos dois e, a cada tag, publica os pacotes com as somas SHA-256.
- **Atualização:** a cópia instalada na pasta pessoal se atualiza sozinha. Ela consulta o GitHub uma vez por hora enquanto a janela está aberta, confere o SHA-256 e pede a versão ao programa novo, neste sistema, antes de trocar o antigo. A próxima janela já é a nova. Um pacote do sistema precisa da senha, e por isso ali é um botão. Um programa compilado pelo código só avisa.

## Privacidade e segurança

- Não há conta, telemetria nem dados de uso no código.
- **O que sai para a rede:** a procura por versão nova, que pode ser desligada nos ajustes, e o que a pessoa pede: a conexão a uma pasta de outro computador e a instalação do TuxStyle.
- O TuxStyle é baixado da release mais recente dele e só é instalado se o SHA-256 conferir.
- **Senhas de servidores:** não são gravadas nos ajustes. Uma senha recusada não é tentada de novo automaticamente, para não bloquear uma conta. Os endereços dos servidores ficam guardados.
- **Permissões:** o programa roda como usuário comum. Para montar um disco, o UDisks2 decide se a senha do sistema é necessária.
- Os programas são abertos com uma lista de argumentos, sem shell, e assim um nome de arquivo estranho é só um nome.
- Os ajustes do TuxStyle, que outros programas podem gravar, são conferidos antes do uso.

## Limites conhecidos

- Os pacotes prontos são para o Fedora 45 e os sistemas derivados dele, e para o Debian 12 e 13 e o Ubuntu 24.04. Nos outros, é preciso compilar.
- O acesso a uma partição que só o root lê foi testado com ext4 e FAT. O kernel não oferece isso para todos os sistemas de arquivos.
- Em árabe os textos estão traduzidos, mas a janela não é espelhada.
- O desfazer vale enquanto o programa está aberto, e guarda as últimas 50 ações.
- A cópia mantém permissões, datas, links e os atributos estendidos do usuário, mas não o dono nem as listas de controle de acesso.
- Arquivos especiais, como pipes e dispositivos, não são copiados.
- A busca percorre as pastas a cada vez, sem índice, e para em 5.000 resultados. A busca dentro dos arquivos cobre só texto, até 8 MiB por arquivo.
- Pastas de outros computadores precisam do GVfs ou do KIO FUSE instalado. PDF, vídeo e som na prévia precisam das partes opcionais listadas no [README](README.md#better-with).

## Licença e créditos

- TuxFiles: [GPL-3.0-or-later](LICENSE).
- Ícones de linha: [Tabler Icons](https://tabler.io/icons), MIT ([licença](data/LICENSE-tabler)).
- Desenhos dos ícones e o código que os pinta: [TuxStyle](https://github.com/ramosbiro/tuxstyle), GPL-3.0-or-later, do mesmo autor.
- Usados do sistema, não distribuídos aqui: Qt 6, UDisks2, GVfs, KIO FUSE, `smbclient` e `poppler-utils`.
